# SPDX-License-Identifier: MPL-2.0
"""Exercise CLIPS → SEQ through the panel, sequencer, mixer and USB parser."""
from pathlib import Path
import subprocess
import sys

from PIL import Image

host, out = sys.argv[1], Path(sys.argv[2])
out.mkdir(exist_ok=True, parents=True)
RECORD, FINISH, CANCEL, LOOP, PUNCH, MARK = 2, 3, 9, 11, 12, 13


def reply(tag, state=0, take=0, *, lane=0, group=()):
    frame = bytes([240, 125, 76, 67, 1, 65, lane, tag, state, take, 0, 0, 0, 16, 3, *bytes(96), *group, 247])
    return 'sysex ' + frame.hex(' ')


loop_mode = 'press REC\nturn K4 1\nrelease REC'


def run(name, actions, expected, setup='', *, auto=True, sixteenths=True, handoff=False):
    script = out / (name + '.xy')
    script.write_text(f'''wait 1200
bpm 120
master 4096
{setup}
track 1
tap SEQ
spin ALGO 9
expect page Clips
{'spin K3 -3' if sixteenths else 'expect knobnum3 4'}
{reply(1)}
wait 400
{'' if auto else loop_mode}
sysex_log out:{name}.syx
{actions}
wait 100
expect rec 0
expect cliprec 0
sysex_log off
''')
    subprocess.run([host, script, out], check=True)
    actual = []
    for frame in (out / (name + '.syx')).read_bytes().split(b'\xf7'):
        if not frame.startswith(b'\xf0\x7dLC\x01') or frame[5] not in (RECORD, FINISH, CANCEL, LOOP, PUNCH, MARK):
            continue
        if handoff:
            actual.append(tuple(frame[5:9]))  # operation, lane, tag, assigned recording ID
        else:
            assert frame[6:8] == bytes([0, 2]), (name, frame)  # one capture, original lane and tag
            actual.append((MARK, frame[14]) if frame[5] == MARK else frame[5])
    assert actual == expected, (name, actual, expected)


start = 'press REC\ntap PLAY\nrelease REC'
ready = reply(2, 1)
no_count = 'press REC\nturn K2 -1\nrelease REC'
run('settings', '''listen
wait 1000
press REC
wait 550
where
said CLICK rec only, COUNT 1 bar, MODE auto
shot default-auto-settings.png
release REC
press REC
turn K3 1
release REC
press REC
turn K4 1
where
said COUNT 1 bar, MODE loop
turn K4 1
where
said COUNT 1 bar, MODE punch
turn K4 1
wait 180
where
said COUNT 1 bar, MODE replace
shot replace-settings.png
release REC
tapkey b1
press REC
wait 550
where
said COUNT 1 bar, MODE auto
release REC
expect playing 0''', [])

# One mark only, even past the original 16 steps. The lead-in is not a take.
run('auto', f'''listen
{start}
wait 700
expect playing 0
expect cliprec 0
{ready}
wait 600
expect playing 1
expect cliprec 1
expect countin 1
expect rec 0
shot count.png
wait 1100
peakreset
wait 610
expect peak_db_min -30
expect countin 0
expect cliprec 1
expect knobnum2 16
expect bar 1
shot bar1.png
wait 2380
expect cliprec 1
expect knobnum2 32
expect bar 2
shot bar2.png
tap REC
wait 200
expect playing 1
expect cliprec 0
{reply(2, take=42)}
wait 100
where
said PAT LEN 32
tap PLAY''', [PUNCH, (MARK, 1), FINISH])

# The regular grid stays on screen through count-in and follows the take.
# At the middle of each cell, distinguish recorded steps, cursor and empty cells.
with Image.open(out / 'count.png') as count_image, Image.open(out / 'bar2.png') as bar_image:
    cells = [(18 + 29 * i, 67) for i in range(8)]
    empty = count_image.getpixel(cells[0])
    assert all(count_image.getpixel(p) == empty for p in cells)
    row = [bar_image.getpixel(p) for p in cells]
    assert len(set(row)) == 3 and row == [row[0]] * 5 + [row[5], empty, empty]

# Handoffs finish under the old tag, wait for a real save and rearm at
# the top. A stale ready or save must not start the next count-in.
first_pass = [(PUNCH, 0, 2, 0), (MARK, 0, 2, 0), (FINISH, 0, 2, 0)]
voice = f'''tap REC
{ready}
wait 2520
tapkey b1
wait 220
expect playing 0
expect cliprec 0'''
run('voice-switch', f'''{voice}
shot switch-saving.png
{reply(2, take=55, lane=1)}
wait 200
expect clipslot 1
{reply(2, take=42)}
wait 160
expect clipslot 2
{reply(3, lane=1)}
{ready}
wait 400
expect playing 0
{reply(4, 1, lane=1)}
wait 640
expect countin 1
shot switch-count.png
wait 1800
expect countin 0
expect cliprec 1
tap PLAY
wait 100
{reply(4, take=43, lane=1)}
tapkey b0
wait 160
expect wlight1 2''', first_pass + [(op, 1, 4, 0) for op in (PUNCH, MARK, FINISH)], handoff=True)
# Retarget during the save, then cancel a retry during its lead-in. No
# capture or INFO on the intermediate lane, no second save on the source.
run('switch-retarget', f'''{voice}
tapkey b2
{reply(2, take=42)}
wait 150
expect clipslot 3
{reply(3, lane=2)}
wait 100
{reply(4, 1, lane=2)}
wait 400
expect countin 1
tap EDIT
tapkey w0
wait 160
{reply(5, 1, lane=2)}
wait 1800
expect countin 1
tap REC''', first_pass + [(op, 2, tag, 0) for tag in (4, 5) for op in (PUNCH, CANCEL)], handoff=True)
run('switch-failed', f'''{voice}
{reply(2, 3)}
wait 200
expect playing 0
expect clipslot 1''', first_pass, handoff=True)
run('switch-abort', f'''{voice}
tap REC
{reply(2, take=42)}
wait 200
expect playing 0
expect clipslot 1''', first_pass, handoff=True)
run('switch-disconnect', f'''{voice}
usb unplug
wait 100
usb plug
wait 200
{reply(2, take=42)}
expect playing 0''', first_pass, handoff=True)

# Count-in only: no empty take, full two bars again.
run('switch-count', f'''press REC
turn K2 1
release REC
tap REC
{ready}
wait 2600
expect countin 1
tapkey b10
wait 160
expect clipslot 11
{reply(3, lane=10)}
wait 120
{reply(4, 1, lane=10)}
wait 510
expect countin 2
wait 2200
expect countin 1
tap REC
wait 120
expect playing 0''', [(PUNCH, 0, 2, 0), (CANCEL, 0, 2, 0), (PUNCH, 10, 4, 0), (CANCEL, 10, 4, 0)], handoff=True)

# EDIT free capture has no MARK. A white key saves it and arms a fresh
# append, not PICK/Replace. A second try must respect the 16-take ceiling.
peaks = [21, 48, 98, 102, 70, 46, 12, 29, 102, 71, 30, 15] * 8
run('retry-take', f'''sysex f0 7d 4c 43 01 52 f7
tap EDIT
expect page Clip_trim
tap REC
{ready}
wait 700
expect playing 0
tapkey w1
wait 160
expect cliprec 0
{reply(2, take=42)}
wait 160
{reply(3, 1)}
wait 520
expect countin 1
wait 1900
expect cliprec 1
sysex {bytes([240, 125, 76, 67, 1, 74, 0, 3, *peaks, 247]).hex(' ')}
wait 160
shot retry-take.png
tapkey w2
wait 120
{reply(3, take=42, group=(1, 16))}
{reply(4, take=57, group=(16, 16))}
wait 200
expect playing 0
expect wlight1 2
expect wlight16 3''', [(RECORD, 0, 2, 0), (FINISH, 0, 2, 0)] +
    [(op, 0, 3, 42) for op in (PUNCH, MARK, FINISH)], handoff=True)

# COUNT off still restarts synchronized recording and preserves Loop mode.
run('retry-loop', f'''{no_count}
tap EDIT
{start}
{ready}
wait 550
tapkey w1
wait 100
{reply(2, take=52, group=(1, 1))}
wait 100
{reply(3, 1)}
wait 520
expect playing 1
expect countin 0
expect cliprec 1
tap PLAY''', [(op, 0, 2, 0) for op in (LOOP, MARK, FINISH)] +
    [(op, 0, 3, 52) for op in (LOOP, MARK, FINISH)], auto=False, handoff=True)

# A 34-second take reaches the pattern limit, but neither wraps nor splits.
run('long-auto', f'''{no_count}
{start}
{ready}
wait 8400
expect knobnum2 80
expect bar 5
wait 25600
expect cliprec 1
expect knobnum2 256
expect bar 16
expect wlight16 3
tap PLAY
{reply(2, take=42)}
wait 200
expect knobnum2 256''', [PUNCH, (MARK, 1), FINISH])

# Count only clicks before the downbeat. Tapping REC with COUNT set also rolls.
run('count-only', f'''press REC
turn K1 -1
release REC
peakreset
tap REC
{ready}
wait 1700
expect countin 1
expect peak_db_min -30
peakreset
wait 1100
expect countin 0
expect peak_db_max -80
tap PLAY''', [PUNCH, (MARK, 1), FINISH])

# Silence the click: only the programmed backing can produce this peak.
run('backing', f'''press REC
turn K2 -1
turn K1 -1
turn K1 -1
release REC
{start}
wait 400
expect playing 0
peakreset
{ready}
wait 1200
expect playing 1
expect rec 0
expect countin 0
expect peak_db_min -48
expect nsteps 2 1
tap PLAY''', [PUNCH, (MARK, 1), FINISH], 'step 2 1 1 60 110')

run('denied', f'''{start}
{reply(2, 3)}
wait 600
expect playing 0''', [PUNCH])
run('cancel', f'''{start}
{ready}
wait 600
expect countin 1
tap REC
wait 2400
expect playing 0
expect countin 0''', [PUNCH, CANCEL])
run('stop-count', f'''{start}
{ready}
wait 600
expect countin 1
tap PLAY
wait 2400
expect playing 0
expect countin 0''', [PUNCH, CANCEL])
run('free', f'''{no_count}
tap REC
{ready}
wait 200
expect playing 0
expect cliprec 1
wait 2400
expect knobnum2 32
expect bar 2
tap REC
{reply(2, take=42)}
wait 100
expect playing 0
expect knobnum2 32''', [RECORD, FINISH])
# From a late entry the first pass must cover both the offset and the audio.
# Even when the old 16-step pattern has already looped, start on its current page.
run('late-auto', f'''sysex f0 7d 4c 43 01 52 f7
wait 50
tap PLAY
wait 3250
tap REC
{ready}
wait 1100
expect cliprec 1
expect knobnum2 32
expect bar 2
tap PLAY
{reply(2, take=42)}
wait 200
expect knobnum2 32
undo
wait 50
expect knobnum2 16''', [PUNCH, (MARK, 1), FINISH])

# No project change for a failed save, and no growth over programmed starts.
run('failed-auto', f'''{no_count}
{start}
{ready}
wait 4700
expect knobnum2 48
expect bar 3
tap REC
{reply(2, 3)}
wait 150
expect knobnum2 16
expect bar 1
tap PLAY''', [PUNCH, (MARK, 1), FINISH])
run('programmed-auto', f'''tapkey w4
{start}
{ready}
wait 2700
expect knobnum2 16
expect bar 1
tap PLAY
{reply(2, take=42)}
wait 200
expect knobnum2 16
expect wlight5 2''', [PUNCH, (MARK, 1), FINISH])
run('rolling-auto', f'''tap PLAY
wait 400
tap REC
{ready}
wait 3400
expect rec 0
expect cliprec 1
tap REC
expect playing 1''', [PUNCH, (MARK, 1), FINISH])
# Four quarter-note keys make a two-second cycle. Recording must not
# retrigger on the intervening sixteenths or accept a mid-pass scale edit.
run('scaled-loop', f'''{no_count}
spin K2 -12
expect knobnum3 4
tap REC
{ready}
tap PLAY
wait 800
spin K3 -2
wait 1600
tap PLAY''', [LOOP, (MARK, 1), (MARK, 2), FINISH], auto=False, sixteenths=False)
run('scaled-auto', f'''{no_count}
spin K2 -12
expect knobnum3 4
{start}
{ready}
wait 2600
expect knobnum2 8
tap REC
{reply(2, take=42)}
wait 100
expect knobnum2 8
expect knobnum3 4
tap PLAY''', [PUNCH, (MARK, 1), FINISH], sixteenths=False)
run('rolling-loop', f'''tap PLAY
wait 1200
expect rec 0
tap REC
{ready}
wait 3800
tap PLAY''', [LOOP, (MARK, 1), (MARK, 2), FINISH], auto=False)
