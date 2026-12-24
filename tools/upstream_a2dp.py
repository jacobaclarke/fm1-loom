#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Build the upstream Bluetooth audio edition without overlaying the fork or moving Git refs."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import tarfile
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PINS = {
    '.': '68b855fbd844fe1d308ca1afea5926a2be8ba007',
    'base': 'b38f0492c91aed6a43e5172a44e4ce0c5085af0a',
    'base/bsp': '7b1d4cb99dbc1570870c827359c53f8c47fe743d',
}


def export_sources(dest):
    repo = Path(os.environ.get('LOOM_A2DP_REPO', ROOT))
    for subdir, commit in PINS.items():
        print(f'upstream-a2dp: {subdir} @ {commit}', flush=True)
        with tempfile.TemporaryFile(dir=dest) as archive:
            result = subprocess.run(['git', '--no-replace-objects', '-C', repo / subdir,
                                     'archive', '--format=tar', commit], stdout=archive,
                                    env={**os.environ, 'GIT_NO_LAZY_FETCH': '1'})
            if result.returncode:
                raise SystemExit(f'Cannot export {commit} from {repo / subdir}. '
                                 'See BUILDING.md for the required Git objects (LOOM_A2DP_REPO).')
            archive.seek(0)
            with tarfile.open(fileobj=archive) as files:
                files.extractall(dest / subdir, filter='data')


def main():
    parser = argparse.ArgumentParser(prog='./build.sh --upstream-a2dp', allow_abbrev=False,
                                     description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--host', action='store_true', help='build and run upstream Bluetooth pairing scenario')
    mode.add_argument('--release', metavar='VERSION', help='build a standard FM-1 package')
    args = parser.parse_args()
    if not args.host and not re.fullmatch(r'[0-9]{1,2}\.[0-9]{1,2}(?:\.[0-9]{1,2})?(?:-[A-Za-z0-9]+)?', args.release):
        parser.error('expected --release X.Y[.Z][-suffix]')
    allowed = {'LOOM_A2DP_REPO', 'FM1B_OPEN_TC', 'FM1B_JOBS', 'FM1B_ISOLATE'}
    overrides = sorted(k for k in os.environ if k.startswith(('LOOM_', 'FM1B_', 'XY_')) and k not in allowed)
    if overrides:
        parser.error('upstream-a2dp does not accept build overrides: ' + ', '.join(overrides))
    print('UPSTREAM A2DP: Bluetooth MIDI + audio. Not the fork: no Sketchbook extensions, '
          'USB playback, SMC-PAD integration, MIDI auto-reconnect or other fork-only changes. '
          'Back up before switching. See BUILDING.md.', flush=True)
    out = ROOT / 'build' / 'upstream-a2dp'
    out.mkdir(parents=True, exist_ok=True)
    stem = f'loom-upstream-a2dp-{args.release}'
    if not args.host:
        for suffix in ('.fwsc', '-res.bin', '-app.bin'):
            (out / (stem + suffix)).unlink(missing_ok=True)
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        src = Path(tmp)
        export_sources(src)
        flags = ['--host'] if args.host else ['--release', args.release]
        subprocess.run(['./build.sh', *flags], cwd=src, check=True)
        build = src / 'app/build'
        manifest = build / 'firmware.json'
        features = json.loads(manifest.read_text())['hardware']['features']
        if not {'bluetooth-midi', 'bluetooth-midi-devices', 'bluetooth-audio'} <= set(features):
            raise SystemExit('upstream-a2dp: incomplete Bluetooth feature set')
        if args.host:
            sim = build / 'host/loom_host'
            shots = out / 'bluetooth'
            shots.mkdir(exist_ok=True)
            subprocess.run([sim, 'tests/scenarios/bluetooth.xy', shots], cwd=src, check=True)
            sim.replace(out / 'loom_host')
            print(f'Passed upstream Bluetooth scenario. Screenshots: {shots}')
        else:
            manifest.replace(out / 'firmware.json')
            (build / 'sizes.json').replace(out / 'sizes.json')
            (build / 'loom.bin').replace(out / (stem + '-app.bin'))
            for suffix in ('-res.bin', '.fwsc'):
                (build / f'loom-{args.release}{suffix}').replace(out / (stem + suffix))
            print(f'Upstream A2DP package: {out / (stem + ".fwsc")}')


if __name__ == '__main__':
    try:
        main()
    except subprocess.CalledProcessError as error:
        raise SystemExit(error.returncode)
