# SPDX-License-Identifier: MPL-2.0
"""The sources tests/host/upstream_interchange.py exports, made with the fork's simulator alone, and what
tools/export_upstream.py makes of each: for tests/host/upstream_web.mjs, which checks the backup page's port
(app/web/backup/upstream.js) gives the same bytes. Writes DIR/NAME.src, NAME.up, NAME.clips (when there is one),
and prints a JSON list of {name, lost} (or {name, error}).
  python3 tests/host/upstream_web_fixtures.py DIR"""
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import upstream_interchange as ui  # noqa: E402

export = ui.export
backup = export.backup
SAMPLES = [('LSMP', bytes(range(256)))]


def store_backup(store, version=4):
    """a complete backup holding a simulator store's objects (ids as in the store)"""
    objects = export.read_store(store)
    ids = export.PUBLIC + ([export.FAV] if version > 2 else [])
    return backup.build([(i, objects.get(i) or b'') for i in ids], 0, b'LM8B', version)


def main():
    work = Path(sys.argv[1])
    helper = export.compile_helper(work)
    fork = ui.FORK
    sources = {}
    ui.simulate(fork, work, ui.score() + '\n' + ui.save('private'))
    private = (work / 'private.loom8').read_bytes()
    sources['private'] = private
    sources['private-samples'] = backup.join(private, SAMPLES)
    for k, (script, _) in enumerate(ui.GUARDS):
        ui.simulate(fork, work, 'projnew\n' + script + '\nwait 300\n' + ui.save(f'guard{k}'))
        sources[f'guard{k}'] = backup.join((work / f'guard{k}.loom8').read_bytes(), SAMPLES)
    parts, flags, _ = export.read_backup(private)
    parts[26] = b'library'
    sources['favorites'] = backup.build(parts.items(), flags, b'LM8B', 4)
    parts[26] = export.EMPTY_FAV
    sources['empty-favorites'] = backup.build(parts.items(), flags, b'LM8B', 4)
    # legacy layouts: public v40 with tricks, private mixed MOD timings, format 168 (Steinway B), untagged private v40
    for name in ('store_v40_tricks', 'store_v40_lanes', 'store_v168_steinway', 'store_v39'):
        sources[name] = store_backup((ui.FIXTURES / f'{name}.bin').read_bytes())
    combined = (work / 'private.bin').read_bytes().replace(b'LOM8\xa9\0\0\0', b'LOM8(\0\0\0', 1)
    sources['combined-v3'] = store_backup(combined, 3)
    sources['upstream-v2'] = export.convert(private, helper)
    # refused: a damaged backup, an SD section, an unknown format, a partial backup
    sources['bad-crc'] = private[:-1] + bytes([private[-1] ^ 1])
    sources['sd'] = backup.join(private, [('LSD1', b'')])
    sources['future'] = store_backup(combined.replace(b'LOM8(\0\0\0', b'LOM8)\0\0\0', 1))
    parts, flags, _ = export.read_backup(private)
    parts[5] = None
    sources['partial'] = backup.build(parts.items(), flags, b'LM8B', 4)
    report = []
    for name, data in sources.items():
        (work / f'{name}.src').write_bytes(data)
        try:
            up, extra, lost = export.split(data, helper)
        except (ValueError, backup.BackupError) as e:
            report.append({'name': name, 'error': str(e)})
            continue
        (work / f'{name}.up').write_bytes(up)
        if extra:
            (work / f'{name}.clips').write_bytes(extra)
        report.append({'name': name, 'lost': lost})
    print(json.dumps(report))


if __name__ == '__main__':
    main()
