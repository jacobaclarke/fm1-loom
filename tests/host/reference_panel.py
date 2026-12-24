# SPDX-License-Identifier: MPL-2.0
"""Drive the Reference page via USB MIDI and check its entire outgoing LR stream."""
from pathlib import Path
import subprocess
import sys

host, out = sys.argv[1], Path(sys.argv[2])
out.mkdir(exist_ok=True, parents=True)
wire = b'\xf0\x7dLR\x01'


def incoming(op, *payload):
    return 'sysex ' + (wire + bytes([op, *payload, 0xf7])).hex(' ')


def status(flags=2, total=32, bar=13, start=11, end=15, step=6):
    pairs = [v for n in (total, bar, start, end) for v in (n & 127, n >> 7)]
    return incoming(1, flags, *pairs, step)


def run(name, commands, expected):
    script = out / (name + '.xy')
    script.write_text(f'''wait 1200
track 1
tap HOME
expect page Arrange
expect pages 2
sysex_log out:{name}.syx
{commands}
sysex_log off
''')
    subprocess.run([host, script, out], check=True)
    # Ignore unrelated CLIPS probes etc., not extra commands or repeated acks.
    stream = (out / (name + '.syx')).read_bytes()
    frames = [f + b'\xf7' for f in stream.split(b'\xf7') if f.startswith(wire[:4])]
    want = [wire + bytes([op, value, 0xf7]) for op, value in expected]
    assert frames == want, (name, frames, want)


run('reference', f'''
ble connect
ble link
ble_{status()}
ble disconnect
{incoming(1, 1)}
{status().replace('52 01', '52 02')}
{status(total=1025)}
{status(flags=4)}
{status(bar=0)}
{status(bar=33)}
{status(start=0)}
{status(start=16)}
{status(end=33)}
{status(step=16)}
expect pages 2
tap HOME
expect page Song
tap HOME
expect page Arrange
{status()}
wait 40
expect pages 3
tap HOME
expect page Song
tap HOME
expect page Reference
{status()}
spin ALGO 3
spin ALGO -2
spin K1 -4
spin K2 5
spin K3 -1
spin K3 1
spin K4 1
expect trk 1
tap SEL
tap PLAY
expect playing 0
midi FC
midi F2 46 01
midi FB
midi F8
{status(flags=3)}
wait 60
expect playing 1
shot reference.png
tap HOME
expect page Arrange
turn SELECT -1
expect page Reference
turn SELECT -1
expect page Song
tap SEQ
expect page Steps
{status(flags=3)}
tap PLAY
expect playing 1
midi FC
{status()}
wait 50
expect playing 0
tap HOME
tap HOME
tap HOME
expect page Reference
{incoming(0)}
wait 40
expect page Song
expect pages 2
tap HOME
expect page Arrange
tap PLAY
wait 30
expect playing 1
tap PLAY
wait 30
expect playing 0
''', [(9, 64), (4, 67), (4, 62), (5, 60), (6, 69), (8, 0), (8, 1), (3, 64), (2, 64), (2, 64)])

run('reference_expiry', f'''
{status(flags=3)}
tap HOME
tap HOME
midi FB
midi F8
wait 50
expect playing 1
{status(flags=3)}
wait 750
{status(flags=3)}
wait 750
expect playing 1
{status(flags=3, step=16)}
expect page Reference
wait 310
expect playing 0
expect page Song
expect pages 2
{status()}
tap HOME
expect page Reference
# Continue arrives before the next heartbeat's playing bit.
midi FB
midi F8
wait 40
expect playing 1
usb unplug
wait 60
expect playing 0
expect page Song
expect pages 2
usb plug
wait 60
{status(flags=3)}
tap HOME
expect page Reference
midi FB
wait 40
expect playing 1
{incoming(0)}
wait 40
expect playing 0
expect page Song
expect pages 2
''', [(9, 64)] * 3)

run('reference_large', f'''
tap GLO
tap SEL
listgo LARGE_TYPE
turn ALGO 1
wait 100
tap SEQ
tap HOME
expect page Arrange
{status(0, 1024, 1024, 1024, 1024, 15)}
tap HOME
tap HOME
expect page Reference
listen
wait 80
where
said START 1024, END 1024, LOOP off
shot reference_large.png
spin ALGO -72
spin K2 80
# No optimistic seek: the phone's position remains authoritative.
where
said Bar 1024 of 1024
{status(2, 1, 1, 1, 1, 0)}
wait 80
where
said Bar 1 of 1
shot reference_single.png
''', [(9, 64), (4, 0), (6, 127)])
print('Reference: navigation, USB frames, transport watchdog and layouts passed')
