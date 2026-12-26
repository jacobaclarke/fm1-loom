# SPDX-License-Identifier: MPL-2.0
"""Export a standard LOOM-8 backup or simulator store for upstream LOOM-8.

Writes an upstream-readable file and, when the fork saved anything upstream has no
place for, a companion beside it (NAME.loom8clips) holding the fork's original.
tools/import_upstream.py puts the two back together for the fork. --strict refuses
fork-only content instead. Never edits the source, touches a device or overwrites
an existing destination. See docs/upstream-interchange.md.
"""
import argparse
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'base/tools'))
import fm1_backup as backup  # noqa: E402

PUBLIC = list(range(1, 25))  # kits, three seven-object slots, both user preset objects
FAV = 26
PART = backup.PAYLOAD_MAX
STREAM = struct.pack('<I', 2)
PAIR = 'LPUB'          # companion section: SHA-256 of the upstream file's backup image
STORE_PAIR = b'L8SC'   # simulator store companion: tag, SHA-256 of the upstream store, the fork's store
EMPTY_FAV = b'LFB1' + bytes(32)  # an initialized but empty favorites bank


def companion_path(path):
    path = Path(path)
    return path.with_name(path.name + 'clips')


def read_store(data):
    objects = {}
    pos = 0
    while pos < len(data):
        size, = struct.unpack_from('<i', data, pos)
        pos += 4
        if not -1 <= size <= PART or pos + size > len(data):
            raise ValueError('invalid simulator object length')
        objects[len(objects)] = None if size < 0 else data[pos:pos + size]
        pos += max(0, size)
    if len(objects) not in (26, 27):
        raise ValueError('expected a 26 or 27 object simulator store')
    return objects


def write_store(objects):
    return b''.join(struct.pack('<i', -1 if p is None else len(p)) + (p or b'')
                    for p in (objects[i] for i in range(26)))


def read_backup(data):
    image, sections = backup.split(data)
    version, = struct.unpack_from('<H', image, 4)
    if version not in (2, 3, 4):
        raise ValueError(f'unsupported backup version {version}')
    kind = backup.Kind(b'LM8B', version, PUBLIC if version == 2 else PUBLIC + [FAV])
    flags, parts = backup.parse(image, kind)
    if any(p is None for _, p in parts) or [tag for tag, _ in sections] not in ([], ['LSMP']):
        raise ValueError('incomplete, SD or unknown backup sections; need a complete standard backup')
    return dict(parts), flags, sections


def convert_slot(helper, parts, lost=None):
    settings, first, *rest = parts
    if not any(parts):
        return parts
    if not settings or not first or len(first) < 16:
        raise ValueError('missing settings or patterns')
    if len(settings) < 71 or struct.unpack_from('<I', settings, 67)[0] != len(settings) - 71:
        raise ValueError('unexpected settings size; load and resave in the fork first')
    joined = bytearray(first)
    finished = False
    for fragment in rest:
        if not fragment or fragment == STREAM:
            finished = True
            continue
        if finished or not fragment.startswith(STREAM) or (len(joined) - 4) % (PART - 4):
            raise ValueError('invalid continuation')
        joined.extend(fragment[4:])
    result = subprocess.run([helper] + (['--flatten'] if lost is not None else []),
                            input=settings + joined, capture_output=True)
    if result.returncode:
        raise ValueError(result.stderr.decode().strip() or 'conversion failed')
    if lost is not None:
        lost += [line[6:] for line in result.stderr.decode().splitlines() if line.startswith('lost: ')]
    raw = result.stdout
    n = 71 + struct.unpack_from('<I', raw, 67)[0]
    out = [raw[:n], raw[n:n + PART]]
    for offset in range(n + PART, len(raw), PART - 4):
        out.append(STREAM + raw[offset:offset + PART - 4])
    return out + [b''] * (7 - len(out))


def convert(data, helper, lost=None):
    """fork file -> upstream file. lost None: refuse fork-only content; a list: flatten it, naming each loss"""
    is_backup = data.startswith(b'LM8B')
    if is_backup:
        objects, flags, sections = read_backup(data)
    else:
        objects = read_store(data)
    if objects.get(FAV) and objects[FAV] != EMPTY_FAV:
        if lost is None:
            raise ValueError('private favorites/library present: upstream has no equivalent')
        lost.append('pattern favorites and library')
    for slot in range(3):
        ids = range(2 + 7 * slot, 9 + 7 * slot)
        here = None if lost is None else []
        try:
            parts = convert_slot(helper, [objects[i] for i in ids], here)
        except ValueError as e:
            raise ValueError(f'slot {slot + 1}: {e}') from e
        if here:
            lost += [f'slot {slot + 1}: {what}' for what in here]
        objects.update(zip(ids, parts))
    if sum(bool(objects[i]) for i in range(2, 25)) > 20:
        raise ValueError('converted projects and presets exceed the upstream flash pool')
    if is_backup:
        image = backup.build([(i, objects[i]) for i in PUBLIC], flags, b'LM8B', 2)
        return backup.join(image, sections)
    return write_store(objects)


def paired(public):
    """the digest a companion carries: the upstream file's backup image (not its samples), or the whole store"""
    return hashlib.sha256(backup.split(public)[0] if public.startswith(b'LM8B') else public).digest()


def split(data, helper):
    """fork file -> (upstream file, companion or None, [what upstream lacks]). The companion is the fork's
    original (without its sample bank, which the upstream file carries) plus the upstream file's digest"""
    lost = []
    public = convert(data, helper, lost)
    if not lost:
        return public, None, lost
    if data.startswith(b'LM8B'):
        image, sections = backup.split(data)
        own = [(tag, body) for tag, body in sections if tag not in ('LSMP', PAIR)]
        return public, backup.join(image, own + [(PAIR, paired(public))]), lost
    return public, STORE_PAIR + paired(public) + data, lost


def compile_helper(folder):
    helper = Path(folder) / 'upstream_slot'
    subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-DPLAT_HOST', '-Iapp', '-Ibase/include',
                    'tools/upstream_slot.c', '-lz', '-o', helper], cwd=ROOT, check=True)
    return helper


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('destination', type=Path)
    parser.add_argument('--strict', action='store_true',
                        help='refuse fork-only content instead of writing a companion')
    args = parser.parse_args()
    extra = companion_path(args.destination)
    try:
        if not args.strict and extra.exists():
            raise FileExistsError(f'{extra} exists')
        with tempfile.TemporaryDirectory() as temp:
            helper = compile_helper(temp)
            data = args.source.read_bytes()
            result, more, lost = (convert(data, helper), None, []) if args.strict else split(data, helper)
        with args.destination.open('xb') as out:
            out.write(result)
        if more:
            with extra.open('xb') as out:
                out.write(more)
    except (ValueError, OSError, struct.error, backup.BackupError, subprocess.CalledProcessError) as e:
        parser.exit(1, f'Export refused: {e}\n')
    print(f'Exported upstream v40 {"backup v2" if result.startswith(b"LM8B") else "simulator store"}: '
          f'{args.destination}')
    if more:
        print(f'Upstream gets the nearest equivalent of: {"; ".join(lost)}.\n'
              f'The fork\'s original is in {extra}: keep it beside {args.destination.name} and restore both '
              f'in the fork with tools/import_upstream.py.')


if __name__ == '__main__':
    main()
