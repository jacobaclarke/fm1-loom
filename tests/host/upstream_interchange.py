"""Exercise public and private serialization against two independently built simulators."""
import argparse
import os
from pathlib import Path
import random
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import export_upstream as export  # noqa: E402

FORK = ROOT / 'app/build/host/loom_host'
FIXTURES = ROOT / 'tests/fixtures'


def simulate(host, work, script):
    (work / 'test.xy').write_text('wait 300\n' + script + '\n')
    run = subprocess.run([host, 'test.xy', '.'], cwd=work, env=dict(os.environ, LOOM_LOAD='0'),
                         capture_output=True, text=True, timeout=30)
    if run.returncode or 'FAIL' in run.stdout:
        raise AssertionError(f'{host}: {run.stdout[-1200:]} {run.stderr}')


def score():
    # Exercise continuations as well as late pages, the song and MOD.
    rng = random.Random(68)
    extra = '\n'.join(f'notes 2 {p} {s} 0.5 {rng.randrange(32, 125)} {rng.randrange(35, 84)}'
                      for p in range(2, 9) for s in range(1, 65))
    return f'''projnew
bpm 137
knob 2 engine knit
pat 2 1 96 1 60
notes 2 1 5 0.5 100 C4
notes 2 1 70 0.5 80 D4
{extra}
modpat 1 80 4
modlane 1 2 cut glide
modval 1 2 cut 1 50 65 90
scenedef 1 1 1 1 1 1 1 1 1
scenemod 1 1
song 1:3
wait 300'''


CHECK = '''expect tempo 137
expect note 2 1 5 60
expect note 2 1 70 62
expect modlanes 1 1
expect modval 1 2 cut 65 90
expect songlen 1'''


def save(name):
    return f'projsave 2 score\nstoresave {name}.bin\nbackup out:{name}.loom8'


def load(name, suffix, slot=2):
    start = f'storeload {name}.bin' if suffix == 'bin' else f'restore {name}.loom8\nexpect restore_rc 0'
    return f'{start}\nreboot\nwait 400\nprojload {slot}\nwait 300\n'


def check_headers(work, name, private):
    store = export.read_store((work / f'{name}.bin').read_bytes())
    image = (work / f'{name}.loom8').read_bytes()
    backup, _, _ = export.read_backup(image)
    assert struct.unpack_from('<HH', image, 4) == ((4, 25) if private else (2, 24))
    for parts in (store, backup):
        assert struct.unpack_from('<4sI', parts[9]) == (b'LOM8', 169 if private else 40)
        assert struct.unpack_from('<II', parts[10]) == (2, 72140 if private else 71948)
        assert parts[11], 'test project should span multiple objects'


def roundtrips(public, work, helper):
    for name, host in [('public', public), ('private', FORK)]:
        simulate(host, work, score() + '\n' + save(name))
        check_headers(work, name, host == FORK)
    simulate(public, work, 'restore private.loom8\nexpect restore_rc >0')
    simulate(public, work, load('private', 'bin') + 'expect projslot 0')
    simulate(public, work, load('public', 'bin') + CHECK + '\nprojdump reference')
    for ext in ('bin', 'loom8'):
        # Each load runs in a fresh process; a failed restore cannot look like a success.
        simulate(FORK, work, load('public', ext) + CHECK + '\n' + save('migrated'))
        check_headers(work, 'migrated', True)
        for name in ('migrated', 'private'):
            raw = (work / f'{name}.{ext}').read_bytes()
            (work / f'export.{ext}').write_bytes(export.convert(raw, helper))
            simulate(public, work, load('export', ext) + CHECK + '\nprojdump loaded\n' + save('returned'))
            if name == 'migrated':
                # Both dumps made by upstream. Aside from the save counter,
                # compare every pattern byte, track, mix and parameter.
                ref = (work / 'reference').read_bytes()
                got = (work / 'loaded').read_bytes()
                count = 71948 + 36
                assert len(got) > count + 4
                assert ref[:count] == got[:count] and ref[count+4:] == got[count+4:]
            check_headers(work, 'returned', False)
            simulate(FORK, work, load('returned', ext) + CHECK)
        print(f'PASS {ext}: upstream → fork → upstream and fork → upstream → fork')
    check_headers(work, 'export', False)


def refused(data, helper, reason):
    try:
        export.convert(data, helper)
    except (ValueError, export.backup.BackupError) as e:
        assert reason in str(e), e
    else:
        raise AssertionError(f'lossy export accepted: {reason}')


def legacy(public, work, helper):
    # Real pre-merge public trick conditions and private mixed timings.
    tricks = FIXTURES / 'store_v40_tricks'
    play = 'tap PLAY\nbars 4\ntap PLAY\nwait 200\nexpect noteons 8'
    simulate(FORK, work, load(tricks, 'bin', 1) + play + '\n' + save('tricks'))
    converted = export.convert((work / 'tricks.bin').read_bytes(), helper)
    (work / 'tricks-public.bin').write_bytes(converted)
    simulate(public, work, load('tricks-public', 'bin') + play)
    lanes = FIXTURES / 'store_v40_lanes'
    simulate(FORK, work, load(lanes, 'bin') + 'expect modlanes 1 2\nexpect modval 1 2 cut 65 90\n' + save('mixed'))
    for path in (lanes.with_suffix('.bin'), work / 'mixed.loom8'):
        refused(path.read_bytes(), helper, 'different lane timings')
    # Immediately preceding private v40 is exactly the combined payload, without the new tag.
    store = (work / 'private.bin').read_bytes().replace(b'LOM8\xa9\0\0\0', b'LOM8(\0\0\0', 1)
    (work / 'combined.bin').write_bytes(store)
    simulate(FORK, work, load('combined', 'bin') + CHECK)
    (work / 'old-export.bin').write_bytes(export.convert(store, helper))
    simulate(public, work, load('old-export', 'bin') + CHECK)
    # Legacy v3 container with previous private v40 project, before the split.
    parts, flags, _ = export.read_backup((work / 'private.loom8').read_bytes())
    parts[9] = export.read_store(store)[9]
    image = export.backup.build(parts.items(), flags, b'LM8B', 3)
    (work / 'old.loom8').write_bytes(image)
    simulate(FORK, work, load('old', 'loom8') + CHECK)
    converted = export.convert(image, helper)
    (work / 'old-export.loom8').write_bytes(converted)
    simulate(public, work, load('old-export', 'loom8') + CHECK)
    section = [('LSMP', bytes(range(256)))]
    wrapped = export.backup.join(image, section)
    assert export.backup.split(export.convert(wrapped, helper)) == (converted, section)
    print('PASS all three legacy v40 layouts; v3 backup; LSMP retained; conditional tricks play; mixed MOD timing refused')


def samples(public, work, helper):
    # The fork's factory bank is upstream's: user samples at 17..48 both ways. Exercise both ends of the
    # user bank, including a drum, a lock, and an unrelated parameter at the same value.
    simulate(public, work, '''projnew
param 2 0 6
param 2 1 17
param 2 2 17
param 1 0 8
param 1 d11.model 10
param 1 d11.k1 48
lock 2 1 5 e1 48
wait 300
''' + save('samples'))
    def check(first):
        return f'''expect par2.e1 {first}
expect par2.e2 17
expect par1.d11.k1 {first+31}
expect lock 2 1 5 e1 {first+31}
'''
    simulate(FORK, work, load('samples', 'loom8') + check(17) + save('mapped'))
    (work / 'mapped-public.loom8').write_bytes(export.convert((work / 'mapped.loom8').read_bytes(), helper))
    simulate(public, work, load('mapped-public', 'loom8') + check(17))
    # A private format 168 save had Steinway B at 17 and the user samples at 18..49 (fixture made by fee9d0b).
    old = FIXTURES / 'store_v168_steinway'
    moved = '''expect par2.e1 5
expect par3.e1 17
expect par3.e2 18
expect par1.d11.k1 48
expect lock 3 1 5 e1 48
'''
    simulate(FORK, work, load(old, 'bin', 1) + moved + save('steinway'))
    assert struct.unpack_from('<4sI', export.read_store((work / 'steinway.bin').read_bytes())[9]) == (b'LOM8', 169)
    simulate(FORK, work, load('steinway', 'loom8') + moved)
    (work / 'steinway-public.bin').write_bytes(export.convert(old.with_suffix('.bin').read_bytes(), helper))
    simulate(public, work, load('steinway-public', 'bin', 1) + moved)
    print('PASS user samples, kit key and step lock round-trip; format 168 Steinway B saves moved to upstream rows')


def guards(work, helper):
    for script, reason in [
        ('pat 2 1 16 15', 'private scale'),
        ('modpat 1 16 11', 'private scale'),
        ('track 1\ntap SEQ\nspin ALGO 8\nturn ALGO 1\nexpect page Clips\ntapkey w0', 'CLIPS'),
        ('song 1:1\ntap HOME\ntap HOME\nexpect page Song\nturn K3 -1', 'fractional'),
        ('song 1:1\ntap HOME\nexpect page Arrange\npress HOME\nturn K3 4\nrelease HOME', 'pickup'),
    ]:
        simulate(FORK, work, 'projnew\n' + script + '\nwait 300\n' + save('unsupported'))
        refused((work / 'unsupported.loom8').read_bytes(), helper, reason)
    data = (work / 'private.loom8').read_bytes()
    parts, flags, _ = export.read_backup(data)
    parts[26] = b'LFB1' + bytes(32)
    empty = export.backup.build(parts.items(), flags, b'LM8B', 4)
    assert export.convert(empty, helper) == export.convert(data, helper)
    parts[26] = b'library'
    refused(export.backup.build(parts.items(), flags, b'LM8B', 4), helper, 'favorites')
    refused(data[:-1] + bytes([data[-1] ^ 1]), helper, 'CRC')
    refused(export.backup.join(data, [('LSD1', b'')]), helper, 'SD')
    store = bytearray((work / 'private.bin').read_bytes())
    store[store.index(export.read_store(store)[10]) + 8] ^= 1
    refused(bytes(store), helper, 'pattern CRC')
    # A new public format must not pass as a private format just because it is < 169.
    unknown = (work / 'private.bin').read_bytes().replace(b'LOM8\xa9\0\0\0', b'LOM8)\0\0\0', 1)
    (work / 'future.bin').write_bytes(unknown)
    simulate(FORK, work, load('future', 'bin') + 'expect projslot 0')
    refused(unknown, helper, 'unsupported format 41')
    print('PASS private-only features, SD sections, library, future formats and corrupted inputs refused')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('upstream_host', type=Path, help='68b855f app/build/host/loom_host')
    public = parser.parse_args().upstream_host.resolve(strict=True)
    assert not public.samefile(FORK), 'supply a separate upstream simulator'
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        helper = export.compile_helper(work)
        roundtrips(public, work, helper)
        legacy(public, work, helper)
        samples(public, work, helper)
        guards(work, helper)


if __name__ == '__main__':
    main()
