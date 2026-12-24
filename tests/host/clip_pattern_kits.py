# SPDX-License-Identifier: MPL-2.0
"""Exercise pattern kit routing through the panel, project loader and USB frames."""
from pathlib import Path
import subprocess
import sys

host, out = sys.argv[1], Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)


def reply(tag, sound=0, *group, state=0):
    peaks = [10, 38, 113, 99, 73, 84, 66, 50, 30, 47, 25, 18, 20, 19, 9, 5] * 6
    frame = bytes([240, 125, 76, 67, 1, 65, 0, tag, state, sound, 0, 0, 0, 16, 3, *peaks, *group, 247])
    return 'sysex ' + frame.hex(' ')


enter = '''track 1
tap SEQ
spin ALGO 9
expect page Clips'''


def run(name, actions):
    script = out / (name + '.xy')
    # Current Sketchbook answers the hello once a reply opens the link, again after a reboot.
    lines, due = [], True
    for l in actions.split('\n'):
        lines.append(l)
        due |= l == 'reboot'
        if due and l.startswith('sysex f0 7d 4c 43 01 41 '):
            lines.append('sysex f0 7d 4c 43 01 52 f7')
            due = False
    actions = '\n'.join(lines)
    script.write_text(f'''wait 1200
bpm 120
sysex_log out:{name}.syx
{actions}
wait 300
sysex_log off
''')
    subprocess.run([host, script, out], check=True)
    return [f for f in (out / (name + '.syx')).read_bytes().split(b'\xf7') if f.startswith(b'\xf0\x7dLC\x01')]


# C1 is the singer. The passages have different recordings, take locks,
# trim and mode, but share one fader and pan. Reject a stale P1 response.
setup = f'''{enter}
{reply(1)}
expect knobnum1 1
turn PRESET 1
{reply(2, 42, 2, 3)}
tapkey w0
turn K4 1
tap EDIT
turn K2 -2
turn K3 -15
turn K4 -8
key w0 down
turn K1 1
key w0 up
wait 1500
expect ctake1 1
expect knobnum2 30
shot singer-p1.png
tap SEQ
turn K1 1
{reply(2, 42, 2, 3)}
{reply(3)}
expect knobnum1 2
expect knobnum4 0
tap EDIT
wait 1500
expect ctake1 0
expect knobnum3 85
expect knobnum4 56
shot singer-p2-empty.png
tap EDIT
expect title Comp
wait 1200
shot comp-empty.png
turn SELECT -1
expect title Trim'''

frames = run('passages', f'''{setup}
tap REC
{reply(4, state=1)}
wait 800
tap REC
{reply(4, 71)}
wait 500
expect knobnum2 32
tap SEQ
tapkey w0
tap PLAY
wait 200
tap PLAY
wait 300
turn K1 -1
{reply(5, 42, 2, 3)}
expect knobnum4 1
tap EDIT
wait 500
expect ctake1 1
expect knobnum2 30
expect knobnum3 85
expect knobnum4 56
tap SEQ
turn K1 1
{reply(6, 71)}
tap EDIT
wait 400
expect knobnum2 32
tap SEL
row Clear Clip C1
tap SEL
tap SEL
wait 1500
tap SEQ
turn K1 -1
{reply(7, 42, 2, 3)}
tap EDIT
expect ctake1 1
expect knobnum2 30
projsave 1 singer
reboot
wait 600
projload 1
wait 400
{enter}
expect knobnum1 1
tap EDIT
expect knobnum2 30
expect knobnum3 85
expect ctake1 1''')
assert [(f[5], f[8]) for f in frames if f[5] in (2, 3, 11, 12)] == [(2, 0), (3, 0)]
assert [(f[8], f[14], f[15], f[16]) for f in frames if f[5] == 4] == [(71, 85, 56, 4)]  # 4: sequenced voice at project tempo
assert [f[8] for f in frames if f[5] == 1][:4] == [0, 0, 42, 71]

# After a cold load, Arrange selects two different passages on the same
# singer. Scene changes must send the right recording, not just the right grid.
frames = run('arranged', f'''{setup}
turn PRESET 1
{reply(4, 71, 1, 1)}
tap SEQ
tapkey w0
tap HOME
track 1
spin ALGO 9
expect page Arrange
turn K4 -1
expect knobnum4 1
tapkey w1
wait 200
expect scene 2
turn K4 1
expect knobnum4 2
tapkey b0
turn PRESET -1
wait 200
expect scene 1
projsave 2 choir
reboot
wait 600
projload 2
wait 500
tap HOME
track 1
spin ALGO 9
expect page Arrange
expect knobnum4 1
tap PLAY
wait 200
tap PLAY
wait 400
turn PRESET 1
wait 300
expect scene 2
expect knobnum4 2
expect blight1 0
tap PLAY
wait 200
tap PLAY
wait 400
tapkey b0
wait 100
expect blight1 3
tap PLAY
wait 200
tap PLAY''')
hits = [f for f in frames if f[5] in (4, 19)]  # HIT vs LAUNCH with a take lock
# Flags: 1 take lock, 4 sequenced voice (follows project tempo).
assert [(f[5], f[8], f[16]) for f in hits] == [(19, 42, 5), (4, 71, 0)]
assert hits[0][7] == 1 and hits[0][13] < hits[1][13] == 127

# The dash is a per-scene choice. It must survive a cold load, reject
# assignment and REC, and never expose P1 starts or erase the take.
frames = run('silent', f'''{enter}
{reply(1)}
turn PRESET 1
{reply(2, 42, 1, 1)}
tapkey w0
tap EDIT
tap EDIT
expect title Comp
wait 1200
shot comp-one.png
tap SEQ
turn K1 -1
expect knobnum1 0
{reply(3)}
expect wlight1 0
tap REC
expect cliprec 0
turn PRESET 1
tapkey w1
projsave 3 silent
reboot
wait 500
projload 3
wait 500
{enter}
expect knobnum1 0
tap PLAY
wait 250
tap PLAY
wait 300
turn K1 1
expect knobnum1 1
expect wlight1 2
# Dim = P1 audio spans step 2; an accidental new start would be bright.
expect wlight2 1
tap PLAY
wait 250
tap PLAY''')
assert [f[5] for f in frames if f[5] in (2, 6, 7, 11, 12)] == [7]
assert [f[8] for f in frames if f[5] in (4, 19)] == [42]

# A legacy assignment (pat 32) stays on existing starts, not on an unused
# bank. An unrelated custom sample slice lane in the same pool must survive.
frames = run('legacy', f'''legacyclips
rawlane 0x60 0 0xFFFC 2 1 0 128
rawlane 0x70 32 0 57 0 0 0 0 127 88 44 1 16 3
{enter}
turn K1 2
expect knobnum1 1
tapkey w0
projsave 1 old
reboot
wait 500
projload 1
wait 500
expect cutlane 1 2
{enter}
expect knobnum4 1
tap EDIT
expect knobnum2 32
expect knobnum3 88
tap SEQ
turn K1 1
expect knobnum4 0
tap EDIT
expect knobnum3 88
tap SEQ
turn K1 -1
expect knobnum1 1
tap PLAY
wait 200
tap PLAY
turn K1 -1
expect knobnum1 0
tap PLAY
wait 200
tap PLAY
turn K1 -1
expect knobnum4 1
tapkey w0
tap PLAY
wait 200
tap PLAY''')
assert [f[8] for f in frames if f[5] == 4] == [57, 57]
print('ok independent recording banks, shared mix, reload and legacy playback')
