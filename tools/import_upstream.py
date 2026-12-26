# SPDX-License-Identifier: MPL-2.0
"""Prepare an upstream LOOM-8 backup (or simulator store) for restoring in the fork.

With its companion (NAME.loom8clips, written by tools/export_upstream.py) beside it,
the result is the fork's original with the upstream file's sample bank. A companion
made for a different or since-changed upstream file is refused: restore with
--upstream-only to take the upstream file as it is. Without a companion the upstream
file is copied unchanged; the fork restores upstream backups directly.
Never edits the sources, touches a device or overwrites an existing destination.
"""
import argparse
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import export_upstream as ex  # noqa: E402

backup = ex.backup


def join(public, companion):
    """upstream file + companion (or None) -> the file for the fork to restore"""
    if companion is None:
        return public
    digest = ex.paired(public)
    if companion.startswith(ex.STORE_PAIR):
        if public.startswith(b'LM8B'):
            raise ValueError('the companion belongs to a simulator store, not a backup')
        if companion[4:36] != digest:
            raise ValueError('the companion was made for a different or since-changed upstream file')
        ex.read_store(companion[36:])
        return companion[36:]
    if not (public.startswith(b'LM8B') and companion.startswith(b'LM8B')):
        raise ValueError('not a backup companion')
    image, sections = backup.split(companion)
    pair = [body for tag, body in sections if tag == ex.PAIR]
    if pair != [digest]:
        raise ValueError('the companion was made for a different or since-changed upstream file')
    ex.read_backup(image)  # versions, objects and checksums
    samples = [s for s in backup.split(public)[1] if s[0] == 'LSMP']
    return backup.join(image, [s for s in sections if s[0] != ex.PAIR] + samples)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path, help='the upstream .loom8 (or simulator store)')
    parser.add_argument('destination', type=Path)
    parser.add_argument('--companion', type=Path, help='default: SOURCE + "clips", when it exists')
    parser.add_argument('--upstream-only', action='store_true', help='ignore any companion')
    args = parser.parse_args()
    extra = args.companion or ex.companion_path(args.source)
    try:
        public = args.source.read_bytes()
        companion = None if args.upstream_only or not (args.companion or extra.exists()) else extra.read_bytes()
        result = join(public, companion)
        with args.destination.open('xb') as out:
            out.write(result)
    except (ValueError, OSError, struct.error, backup.BackupError) as e:
        parser.exit(1, f'Import refused: {e}\n')
    print(f'{args.destination}: ' + (f'the fork\'s original from {extra.name}' if companion else
                                     'the upstream file unchanged; the fork restores it directly'))


if __name__ == '__main__':
    main()
