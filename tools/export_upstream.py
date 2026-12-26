# SPDX-License-Identifier: MPL-2.0
"""Export a standard LOOM-8 backup or simulator store to upstream 68b855f.

Never edits the source, touches a device or overwrites an existing destination.
See docs/upstream-interchange.md for the supported subset.
"""
import argparse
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


def convert_slot(helper, parts):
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
    result = subprocess.run([helper], input=settings + joined, capture_output=True)
    if result.returncode:
        raise ValueError(result.stderr.decode().strip() or 'conversion failed')
    raw = result.stdout
    n = 71 + struct.unpack_from('<I', raw, 67)[0]
    out = [raw[:n], raw[n:n + PART]]
    for offset in range(n + PART, len(raw), PART - 4):
        out.append(STREAM + raw[offset:offset + PART - 4])
    return out + [b''] * (7 - len(out))


def convert(data, helper):
    is_backup = data.startswith(b'LM8B')
    if is_backup:
        objects, flags, sections = read_backup(data)
    else:
        objects = read_store(data)
    # LFB1 + sixteen zero lengths is an initialized but empty bank.
    if objects.get(FAV) and objects[FAV] != b'LFB1' + bytes(32):
        raise ValueError('private favorites/library present: upstream has no equivalent')
    for slot in range(3):
        ids = range(2 + 7 * slot, 9 + 7 * slot)
        try:
            parts = convert_slot(helper, [objects[i] for i in ids])
        except ValueError as e:
            raise ValueError(f'slot {slot + 1}: {e}') from e
        objects.update(zip(ids, parts))
    if sum(bool(objects[i]) for i in range(2, 25)) > 20:
        raise ValueError('converted projects and presets exceed the upstream flash pool')
    if is_backup:
        image = backup.build([(i, objects[i]) for i in PUBLIC], flags, b'LM8B', 2)
        return backup.join(image, sections)
    return write_store(objects)


def compile_helper(folder):
    helper = Path(folder) / 'upstream_slot'
    subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-DPLAT_HOST', '-Iapp', '-Ibase/include',
                    'tools/upstream_slot.c', '-lz', '-o', helper], cwd=ROOT, check=True)
    return helper


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('destination', type=Path)
    args = parser.parse_args()
    try:
        with tempfile.TemporaryDirectory() as temp:
            result = convert(args.source.read_bytes(), compile_helper(temp))
        with args.destination.open('xb') as out:
            out.write(result)
    except (ValueError, OSError, struct.error, backup.BackupError, subprocess.CalledProcessError) as e:
        parser.exit(1, f'Export refused: {e}\n')
    print(f'Exported upstream v40 {"backup v2" if result.startswith(b"LM8B") else "simulator store"}: '
          f'{args.destination} (private device and editor preferences do not transfer)')


if __name__ == '__main__':
    main()
