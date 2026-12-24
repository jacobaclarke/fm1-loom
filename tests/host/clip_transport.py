# SPDX-License-Identifier: MPL-2.0
"""Negotiated CLIPS transport: real panel/SMC events and raw USB-MIDI frames."""
from pathlib import Path
import subprocess
import sys

host, out = sys.argv[1], Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
HIT, STOP, MIX, SEEK, PREVIEW, PAUSE, RESUME, CUT, RUN = 4, 5, 8, 20, 21, 22, 23, 24, 25


def reply(tag, take, lane=0):
    peaks = [10, 38, 113, 99, 73, 84, 66, 50, 30, 47, 25, 18, 20, 19, 9, 5] * 6
    return 'sysex ' + bytes([240, 125, 76, 67, 1, 65, lane, tag, 0, take, 0, 0, 0, 16, 3, *peaks, 1, 4, 247]).hex(' ')


ack = 'sysex f0 7d 4c 43 01 52 f7\n'
roll = ack + 'wait 100\ntap PLAY\n'


def cue_ms(f):
    """A cue is milliseconds (shifted seek) or 32nd-note age plus BPM x10 for Sketchbook to resolve."""
    if len(f) == 26:
        return f[23] + (f[24] << 7) + (f[25] << 14)
    age, bpm = f[23] + (f[24] << 7), f[25] + (f[26] << 7)
    return round(age * 75000 / bpm)


half = 'press HOME\nspin K3 -1\nrelease HOME\n'


def lead(f):
    assert f[5] in (HIT, 19) and len(f) in (19, 25) and max(f[1:]) < 128, f
    return f[-2] + 128 * f[-1]


# Every black key must address its own project data, including across the
# legacy four-lane boundaries. Exercise a simultaneous downbeat and sustained 32nds.
def eleven(dense=False):
    name = 'eleven-dense' if dense else 'eleven'
    commands = ['wait 1200', 'track 1', 'tap SEQ', 'spin ALGO 9', 'expect page Clips',
                f'sysex_log out:{name}.syx', 'sysex f0 7d 4c 43 01 52 f7', 'wait 100',
                'sysex f0 7d 4c 43 01 52 f7', 'wait 100']
    if dense:
        commands += ['bpm 220']
    for i in range(11):
        if i:
            commands.append(f'tapkey b{i}')
        commands += ['expect knobnum3 4', reply(2*i+1, 0, i), 'turn PRESET 1',
                     reply(2*i+2, 42+i, i), 'tapkey w0', 'expect knobnum3 4']
        if dense:
            commands += ['spin K3 -3', half] + [f'tapkey w{x}' for x in range(1, 16)]
    if dense:
        # Stop reading mid-run for longer than several full rounds fit in USB.
        commands += ['wait 1200', roll, 'wait 560',
                     'usb stall', 'wait 180', 'usb read', 'wait 3700', 'tap PLAY', 'wait 75', 'sysex_log off']
    else:
        # Gain on Mix is shared across groups, even with C11 selected. Apply it
        # to every launch, then change it while playing without retriggering.
        commands += ['wait 1000', 'tap GLO', 'spin K4 -20', 'tap GLO', 'tapkey b10',
                     'spin K4 -50', 'wait 100', 'tap PLAY', 'wait 120', 'spin K4 -50',
                     'wait 150', 'spin K4 100', 'wait 150', 'tap PLAY', 'wait 200', 'sysex_log off']
    script = out / (name + '.xy')
    script.write_text('\n'.join(commands) + '\n')
    subprocess.run([host, script, out], check=True)
    frames = [f for f in (out / (name + '.syx')).read_bytes().split(b'\xf7') if f.startswith(b'\xf0\x7dLC\x01')]
    fx = [len(f)+1 for f in frames if f[5] == 26]
    assert fx and set(fx) == {501}, fx  # one rack layout: eleven lanes plus the bus
    hits = [(f[6], f[8]) for f in frames if f[5] == HIT]
    if dense:
        # One packet per lane per 34 ms, including the still-pending horizon.
        # USB must get a complete round before lane 1 can take its next turn.
        assert [f[5] for f in frames if f[5] in (RUN, HIT, STOP)] == [RUN] + [HIT] * (11 * 139) + [STOP]
        assert hits == [(i, 42+i) for i in range(11)] * 139, len(hits)
        deadlines = [lead(f) for f in frames if f[5] == HIT]
        assert 200 <= min(deadlines) <= max(deadlines) <= 500
        assert min(deadlines[-110:]) >= 400
        return
    assert sorted(hits) == [(i, 42+i) for i in range(11)], hits
    launches = frames[next(j for j, f in enumerate(frames) if f[5] == HIT):]
    for i in range(11):
        levels = [f[14] for f in launches if f[6] == i and f[5] in (HIT, MIX)]
        full = 80 if i == 10 else 100
        assert levels == [full // 2, 0, full], (i, levels)


eleven()
eleven(dense=True)


def run(name, commands, *, peer=True):
    script = out / (name + '.xy')
    script.write_text(f'''wait 1200
bpm 120
track 1
tap SEQ
spin ALGO 9
expect page Clips
# The transport offsets below are measured on a sixteenth-note grid.
spin K3 -3
{reply(1, 0)}
turn PRESET 1
{reply(2, 42)}
{'sysex f0 7d 4c 43 01 52 f7' if peer else ''}
wait 1200
tapkey w0
sysex_log out:{name}.syx
{commands}
wait 75
sysex_log off
''')
    subprocess.run([host, script, out], check=True)
    frames = [f for f in (out / (name + '.syx')).read_bytes().split(b'\xf7') if f.startswith(b'\xf0\x7dLC\x01')]
    return [f for f in frames if f[5] in (HIT, STOP, MIX, SEEK, PREVIEW, PAUSE, RESUME, CUT, RUN, 18, 19)]


def check(name, commands, expected, offsets=(), **options):
    frames = run(name, commands, **options)
    actual = [f[5] for f in frames]
    assert actual == expected, (name, actual, expected)
    located = [f for f in frames if f[5] in (SEEK, PREVIEW)]
    for f in located:
        assert len(f) in (26, 27) and f[6] == 0 and f[8] == 42 and all(b < 128 for b in f[1:]), f
    ages = [cue_ms(f) for f in located]
    assert ages == list(offsets), (name, ages, offsets)
    return frames


freeze = 'press HOME\ntap SEL\nrelease HOME\n'

# A one-step pattern must roll across wraps without waiting for step 1.
one = 'spin K2 -20\nexpect knobnum2 1\n'
brief = 'wait 60\ntap PLAY'
events = check('roll-16', one + roll + brief, [RUN, HIT, HIT, STOP])
first, second = map(lead, events[1:3])
assert 250 <= first <= 300 and 105 <= second - first <= 125, (first, second)
for shift in (-100, 0, 100):
    timing = f'tap EDIT\nturn SELECT -1\nturn K1 {shift // 10}\n' if shift else ''
    frames = check(f'roll-32-{shift}', one + half + timing + roll + 'wait 2320\ntap PLAY',
                   [RUN] + [HIT] * 42 + [STOP])
    leads = [lead(f) - shift for f in frames[1:-1]]
    assert 200 <= min(leads) <= max(leads) <= 500, leads
    assert all(50 <= b-a <= 63 for a, b in zip(leads, leads[1:4])), leads
    assert min(leads[-10:]) >= 425, leads

# Same take can roll. Don't plan through changes in take, mix or chance.
locked = 'tap EDIT\nkey w0 down\nspin K1 2\nkey w0 up\ntap SEQ\n'
launch = check('roll-launch', locked + one + roll + brief, [RUN, 19, 19, STOP])
assert lead(launch[1]) < lead(launch[2]) and launch[1][7] == launch[2][7] == 2
check('roll-take', locked + 'tapkey w1\ntapkey w2\n' + roll + brief, [RUN, 19, STOP])
for knob in ('K2', 'K3', 'K4'):
    change = f'tapkey w1\ntapkey w2\nkey w1 down\nspin {knob} -50\nkey w1 up\n'
    check('roll-barrier-' + knob, change + roll + brief, [RUN, HIT, STOP])
check('roll-interior', 'tapkey w2\nkey w1 down\nspin K3 -50\nkey w1 up\n' + roll +
      'wait 360\ntap PLAY', [RUN, HIT, MIX, HIT, STOP])
check('roll-verse', one + 'spin K4 3\n' + roll + 'wait 1600\ntap PLAY', [RUN, HIT, STOP])
check('roll-restart', one + roll + brief + '\nwait 250\ntap PLAY\n' + brief, [RUN, HIT, HIT, STOP] * 2)
paused = check('roll-pause', one + roll + 'wait 60\n' + freeze + 'wait 800\n' + freeze + brief,
               [RUN, HIT, HIT, PAUSE, RESUME, HIT, STOP])
assert 360 <= lead(paused[-2]) <= 425  # third start, not the paused downbeat
muted = check('roll-mute', one + roll + 'wait 60\ntap GLO\ntapkey w0\nwait 760\ntap PLAY',
              [RUN, HIT, HIT, MIX, STOP])
assert muted[-2][14] == 0
check('roll-erase', one + roll + 'wait 60\ntapkey w0\nwait 500\ntap PLAY', [RUN, HIT, HIT, CUT, STOP])
retimed = run('roll-tempo', one + roll + 'wait 120\nbpm 60\nwait 870\ntap PLAY')
assert [f[5] for f in retimed] == [RUN, HIT, HIT, CUT] + [HIT] * 6 + [STOP], retimed
assert 225 <= lead(retimed[5]) - lead(retimed[4]) <= 250

# Arm C2 while C1 supplies the backing. The count-in itself is the lead:
# its last 220 ms already contain the cue, but must not contain a MARK.
mic = bytes([240, 125, 76, 67, 1, 65, 1, 4, 1, 0, 0, 0, 0, 16, 3, *bytes(96), 247])
count = f'''wait 100
tapkey b1
{reply(3, 0, 1)}
wait 100
press REC
tap PLAY
release REC
wait 300
sysex {mic.hex(' ')}
wait 1780
expect countin 1
'''
for mode in ('roll',):
    for after, expected in [(0, [12, RUN, HIT, 9, STOP]), (500, [12, RUN, HIT, 13, 3, STOP])]:
        name = f'{mode}-count-{after}'
        hit = check(name, ack + count + f'wait {after}\ntap PLAY', [RUN, HIT, STOP])[1]
        assert hit[6] == 0 and len(hit) == 19 and 250 <= lead(hit) <= 310, hit
        raw = (out / (name + '.syx')).read_bytes().split(b'\xf7')
        ops = [f[5] for f in raw if f.startswith(b'\xf0\x7dLC\x01') and f[5] in (12, RUN, HIT, 9, 13, 3, STOP)]
        assert ops == expected, (name, ops)

cue = '''press HOME
tapkey w4
expect knobnum1 5
release HOME
expect knobnum1 1
expect wlight5 3
wait 250
shot clip-cue.png
tap PLAY
expect playing 1
expect step 2 4
wait 50
tap PLAY
expect playing 0'''
check('cue', cue, [PREVIEW, STOP, RUN, SEEK, STOP], [500, 500])
check('roll-cue', ack + cue, [PREVIEW, STOP, RUN, SEEK, STOP], [500, 500])
check('instrument', '''spin ALGO -9
press HOME
tapkey w4
release HOME
tap PLAY
wait 40
expect step 1 4
tap PLAY''', [PREVIEW, STOP, RUN, SEEK, STOP], [500, 500])
check('jog', '''press HOME
turn K1 3
expect knobnum1 4
release HOME
expect knobnum1 1
press HOME
tap SEQ
release HOME
tap PLAY
wait 60
tap PLAY''', [PREVIEW, STOP] * 3 + [RUN, HIT, STOP], [125, 250, 375])
check('page', '''tap OCT+
tapkey w8
turn ALGO 1
turn ALGO -1
expect knobnum2 32
press SEQ
tap PLAY
release SEQ
wait 35
expect playing 1
tap PLAY''', [RUN, SEEK, STOP], [2000])
for control, pause in [('panel', 'press HOME\ntap SEL\nrelease HOME'),
                       ('pad', 'midi BLE-DEV BF 71 7F\nmidi BLE-DEV BF 71 00')]:
    # Sketchbook's roll adds the ~250 ms launch lead before step 1.
    check(control, f'''smcpeer SMC-PAD
wait 80
tap PLAY
wait 610
{pause}
wait 40
expect playing 0
expect step 2 3
wait 500
expect step 2 3
{pause}
wait 35
expect playing 1
wait 160
tap PLAY''', [RUN, HIT, PAUSE, RESUME, STOP])
# The mixer silences a running take in place and restores its edited level.
frames = check('clip-mix-live', '''tap PLAY
wait 400
tap GLO
expect page Clip_mix
tapkey w0
turn K4 -1
tapkey w0
wait 80
tap PLAY''', [RUN, HIT, MIX, MIX, MIX, STOP])
assert [(f[6], f[14]) for f in frames if f[5] == MIX] == [(0, 0), (0, 0), (0, 99)], frames
check('mute', '''press GLO
tapkey w8
release GLO
tap PLAY
wait 60
tap PLAY''', [RUN, STOP])
check('solo', '''press GLO
press HOME
tapkey b0
release HOME
release GLO
tap PLAY
wait 60
tap PLAY''', [RUN, STOP])
# HOME protects EDIT from a destructive trim change. A cue can also be
# auditioned even if a chance lock suppresses the scheduled launch.
check('trim', '''tap EDIT
expect knobnum1 1
press HOME
turn K1 1
release HOME
expect knobnum1 1
tap PLAY
wait 45
tap PLAY''', [PREVIEW, STOP, RUN, SEEK, STOP], [125, 125])
# A take and level on step 64, pan on step 66: both preview and seek
# must recover all three from a partial second page without a new start.
frames = check('seek-cross-page', '''press HOME
spin K2 64
release HOME
expect knobnum2 80
tap OCT+
tap OCT+
tap OCT+
tap EDIT
expect title Trim
key w15 down
spin K1 2
key w15 up
tap SEQ
key w15 down
spin K3 -15
key w15 up
tap OCT+
key w1 down
spin K4 10
key w1 up
press HOME
tapkey w2
release HOME
tap PLAY
wait 45
tap PLAY''', [PREVIEW, STOP, RUN, SEEK, STOP], [8250, 8250])
for f in (frames[0], frames[3]):
    assert f[7] == 2 and f[14:16] == bytes([85, 74]), f
check('chance', '''key w0 down
spin K2 -100
expect knobnum2 0
key w0 up
press HOME
tapkey w4
release HOME
tap PLAY
wait 50
tap PLAY''', [PREVIEW, STOP, RUN, STOP], [500])
check('clip-solo', '''press GLO
press HOME
tapkey w9
release HOME
release GLO
expect page Clips
tap PLAY
wait 60
tap PLAY''', [RUN, STOP])
frames = check('locks', '''tap EDIT
key w0 down
spin K1 2
key w0 up
tap SEQ
expect ctake1 0
key w0 down
spin K3 -15
spin K4 10
wait 250
shot clip-locks.png
key w0 up
tap SEQ
spin K2 20
spin K3 40
wait 300
shot clip-feel.png
tap PLAY
wait 460
tap PLAY''', [RUN, 19, CUT, STOP])  # past the ~250 ms roll lead
assert frames[1][7] == 2 and frames[1][14:16] == bytes([85, 74]), frames
# Move repeatedly in both directions with the same physical key held. The playback
# lock at step 4 must not have become a trigger or remained at step 5.
frames = check('move-take', '''tap EDIT
key w4 down
spin K1 2
key w4 up
wait 1100
key w4 down
tap OCT+
tap OCT+
tap OCT-
tap OCT-
tap OCT-
expect ctake4 2
wait 250
shot clip-move-take.png
key w4 up
wait 100
expect ctake4 2
expect ctake5 0
wait 1100
undo
wait 100
expect title Trim
expect ctake5 2
redo
wait 100
expect ctake4 2
tap SEQ
expect ctake4 0
tap PLAY
wait 700
tap PLAY''', [RUN, HIT, 18, STOP])
assert frames[2][7] == 2, frames

# A track's custom slice points share the lane pool, but are not CLIPS
# locks. Compare, move across the 64-step seam and clear a take in turn.
run('cuts-survive-clips', '''rawlane 0x60 0 0xFFFC 2 1 0 128
expect cutlane 1 2
press HOME
spin K2 64
release HOME
tap EDIT
tap EDIT
expect title Comp
turn K1 3
expect knobnum3 49
tapkey w1
tap SEL
wait 300
tap HOME
wait 1100
expect cutlane 1 2
expect lanes 5
expect bar 4
tap OCT+
expect bar 5
key w0 down
tap OCT-
expect bar 4
key w0 up
wait 100
expect ctake16 17
expect cutlane 1 2
expect lanes 4
expect title Trim
tap SEL
row Clear Clip C1
tap SEL
tap SEL
wait 1200
expect cutlane 1 2
expect lanes 2''')

# Cross both a display page and a lock-storage row, then wrap at PAT LEN.
# An occupied destination and an empty source must not create starts.
check('move-take-seams', '''expect knobnum2 16
press HOME
spin K2 64
release HOME
expect knobnum2 80
tap OCT+
tap OCT+
tap OCT+
expect bar 4
tap EDIT
expect title Trim
key w15 down
spin K1 2
tap OCT+
expect bar 5
expect ctake1 2
key w15 up
wait 100
expect ctake1 2
key w1 down
spin K1 3
key w1 up
key w0 down
tap OCT+
expect ctake1 2
key w0 up
wait 100
expect ctake1 2
expect ctake2 3
key w0 down
tap OCT-
expect bar 4
expect ctake16 2
key w0 up
wait 100
expect ctake16 2
tap OCT+
expect ctake1 0
key w15 down
tap OCT+
key w15 up
wait 100
expect bar 5
expect ctake16 0
key w15 down
spin K1 4
tap OCT+
expect bar 1
expect ctake1 4
key w15 up
tap SEQ
tap PLAY
wait 100
tap PLAY''', [RUN, 19, STOP])
# Manual CLIPS timing is per pattern, not a file trim.
timing = '''tap EDIT
turn SELECT -1
expect title Timing
turn K1 -3
turn K2 -2
expect knobnum1 -32
wait 1000'''
# Undo returns to the trim page. C1 and C2 keep independent values across a reboot.
check('timing-save', timing + '''
undo
turn SELECT -1
expect knobnum1 0
redo
turn SELECT -1
expect knobnum1 -32
tapkey b1
expect knobnum2 0
turn K2 6
tapkey b0
expect knobnum2 -32
projsave 1 micro
reboot
wait 400
projload 1
wait 400
track 1
tap SEQ
spin ALGO 9
tap EDIT
turn SELECT -1
expect knobnum2 -32
tapkey b1
expect knobnum1 6''', [])
# One coalesced re-cue at 9 half-steps (562.5 ms) + 30 ms. Click is temporary.
check('timing-live', timing + '''
peakreset
tap PLAY
wait 240
expect peak_db_min -35
turn K2 2
wait 580
shot timing.png
expect knobnum1 -30
tap EDIT
wait 180
peakreset
wait 620
expect peak_db_max -90
tap PLAY''', [RUN, HIT, SEEK, HIT, STOP], [280])
# With no start programmed, audition the selected take without writing any steps.
check('timing-no-start', '''tapkey w0
tap EDIT
turn SELECT -1
turn K1 -3
turn K2 -2
expect knobnum1 -32
wait 1000
tap PLAY
wait 240
tap PLAY
wait 200
tap SEQ
tap PLAY
wait 320
tap PLAY''', [RUN, HIT, STOP, RUN, STOP])
# Stop must cancel an outstanding delayed start. The next PLAY starts it once.
check('timing-late', '''tap EDIT
turn SELECT -1
turn K1 16
expect knobnum1 100
tap PLAY
wait 5
tap PLAY
wait 320
tap PLAY
wait 120
tap PLAY''', [RUN, HIT, STOP, RUN, HIT, STOP])
# More than one step fits inside the largest delay at 400 BPM.
check('timing-dense', '''bpm 400
spin K2 -20
expect knobnum2 1
press HOME
spin K3 -1
release HOME
tap EDIT
turn SELECT -1
turn K1 10
tap PLAY
wait 300
tap PLAY''', [RUN] + [HIT] * 17 + [STOP])  # 500 ms forecast window
check('timing-zero', '''tap EDIT
turn SELECT -1
turn K1 -3
turn K2 -2
expect knobnum1 -32
wait 1000
tap SEL
expect knobnum2 0
tap PLAY
wait 120
tap PLAY''', [RUN, HIT, STOP])
check('timing-unacked', timing + '''
tap PLAY
wait 120
tap PLAY''', [RUN, SEEK, STOP], [32], peer=False)
check('timing-min', timing + '''
turn K1 -10
expect knobnum1 -100
tap SEQ
tap PLAY
wait 120
tap PLAY''', [RUN, HIT, STOP])
# A stopped preview stays unshifted. PLAY from the same cue uses the lane delta.
check('timing-cue', timing + '''
tap SEQ
press HOME
tapkey w4
release HOME
tap PLAY
wait 150
tap PLAY''', [PREVIEW, STOP, RUN, SEEK, STOP], [500, 532])
print('ok CLIPS transport, cue ages, compatibility, mutes, solo, locks, moves and gate, timing')
