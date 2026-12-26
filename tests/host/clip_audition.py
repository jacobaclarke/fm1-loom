# SPDX-License-Identifier: MPL-2.0
"""Drive the actual USB reply parser and check the complete audition/stop stream."""
from pathlib import Path
from PIL import Image
import subprocess
import sys

host, out = sys.argv[1], Path(sys.argv[2])
out.mkdir(exist_ok=True, parents=True)
HIT, STOP, PICK, SWITCH = 4, 5, 14, 17


def reply(tag, take, *group):
    # A four-second recording, six transient peaks. Group info is optional.
    peaks = [10, 38, 113, 99, 73, 84, 66, 50, 30, 47, 25, 18, 20, 19, 9, 5] * 6
    frame = bytes([240, 125, 76, 67, 1, 65, 0, tag, 0, take, 0, 0, 0, 16, 3, *peaks, *group, 247])
    return 'sysex ' + frame.hex(' ')


def run(name, commands, want, *, mode=0, group=(), empty=False):
    script = out / (name + '.xy')
    script.write_text(f'''wait 1200
bpm 120
track 1
tap SEQ
spin ALGO 9
expect page Clips
# Use sixteenths for the timed audition fixtures.
spin K3 -3
{reply(1, 0)}
# Refresh INFO on an empty slot without browsing to a recording.
{'turn ALGO -1' if empty else 'turn PRESET 1'}
{'turn ALGO 1' if empty else ''}
{reply(2, 0 if empty else 42, *group)}
spin K4 {mode}
wait 1200
tap EDIT
expect page Clip_Trim
sysex_log out:{name}.syx
{commands}
wait 200
sysex_log off
''')
    subprocess.run([host, script, out], check=True)
    frames = [f for f in (out / (name + '.syx')).read_bytes().split(b'\xf7') if f.startswith(b'\xf0\x7dLC\x01')]
    actual = [f[5] for f in frames if f[5] in (HIT, STOP, PICK, SWITCH)]
    assert actual == want, (name, actual, want)
    return [f for f in frames if f[5] in (HIT, SWITCH)]


# Clear a populated clip without changing pages or receiving an empty INFO reply.
run('clear-waveform', '''shot clip-waveform-before.png
tap SEL
row Clear Clip C1
tap SEL
tap SEL
wait 2400
expect page Clip_Trim
shot clip-waveform-cleared.png''', [])
for name, populated in [('before', True), ('cleared', False)]:
    with Image.open(out / f'clip-waveform-{name}.png') as screen:
        colors = screen.convert('RGB').crop((40, 63, 200, 106)).getcolors()
        assert (len(colors) > 1) == populated, (name, colors)


def live_peaks(tag, peaks, lane=0):
    return 'sysex ' + bytes([240, 125, 76, 67, 1, 74, lane, tag, *peaks, 247]).hex(' ')


live_ready = reply(3, 0).split()
live_ready[9] = '01'
first = [40, 92, 65, 107, 36, 19, 58, 87, 34, 16, 77, 30]
second = first + [108, 90, 115, 37, 71, 55, 11, 100, 67, 56, 26, 83, 55, 44, 24, 9]
run('live-waveform', f'''sysex f0 7d 4c 43 01 52 f7
 tap REC
 wait 200
 {' '.join(live_ready)}
 wait 250
 expect cliprec 1
 shot live-waveform-empty.png
 {live_peaks(2, [127] * 70)}
 {live_peaks(3, [127] * 70, lane=1)}
 wait 250
 shot live-waveform-stale.png
 {live_peaks(3, first)}
 wait 250
 shot live-waveform-start.png
 {live_peaks(3, second)}
 wait 250
 shot live-waveform-growing.png
 tap SEQ
 expect page Clips
 tap EDIT
 expect page Clip_Trim
 expect cliprec 1
 wait 250
 shot live-waveform-returned.png
 {live_peaks(3, [127] * 4)}
 wait 250
 shot live-waveform-short.png
 tap REC
 {reply(3, 55)}
 wait 250
 expect cliprec 0
 shot live-waveform-saved.png''', [], empty=True)

def waveform(name):
    with Image.open(out / f'live-waveform-{name}.png') as screen:
        return screen.convert('RGB').crop((24, 63, 216, 106)).tobytes()

assert waveform('empty') == waveform('stale')
assert waveform('growing') == waveform('returned') == waveform('short')
assert len({waveform(phase) for phase in ('empty', 'start', 'growing', 'saved')}) == 4
requests = (out / 'live-waveform.syx').read_bytes().split(b'\xf7')
assert [frame[16] & 8 for frame in requests if frame.startswith(b'\xf0\x7dLC\x01\x02')] == [8]


def capture_stream(name):
    return [(f[5], f[7], f[8], f[14]) for f in (out / (name + '.syx')).read_bytes().split(b'\xf7')
            if f.startswith(b'\xf0\x7dLC\x01') and f[5] in (2, 3, 11, 12, 13)]


# SELECT opens the current control list, never the synth underneath or an audition.
run('select', '''tap SEL
expect listopen 1
row START
row END
row LEVEL
turn ALGO -1
wait 200
shot clip-list-edit.png
row PAN
tap HOME
expect listopen 0
expect knobnum3 99
tap SEQ
tap SEL
expect listopen 1
row PATTERN
row PAT LEN
row SCALE
turn ALGO 1
wait 200
shot clip-list-steps.png
row MODE
turn ALGO 1
tap HOME
expect knobnum3 2
expect knobnum4 1
tap SEQ
tap SEL
row PATTERN
row SWING %
row GATE %
row USB FX
tap HOME
key w3 down
tap SEL
row CHANCE
row LEVEL
row PAN
tap HOME
key w3 up
wait 120
expect wlight4 0''', [])

hits = run('replay', '''expect wlight1 3
spin K1 2
wait 40
spin K1 4
spin K2 -5
wait 150
expect knobnum1 7
expect knobnum2 27
shot clip-edit.png
tapkey w0
tapkey w0
tap SEL
expect listopen 1
tap HOME
expect listopen 0''', [HIT, STOP, HIT, STOP, HIT, STOP])
assert all(f[6] == 0 and f[8] == 42 and f[12:14] == bytes([24, 107]) for f in hits)
# Continuous motion must be audible before the knob stops. In each 120 ms
# window play the most recent position, not a backlog of intermediate edits.
sweep = run('sweep', 'spin K1 2\nwait 75\nspin K1 2\nwait 75\nspin K1 2\nwait 75\nspin K1 2',
            [HIT, STOP, HIT])
assert [f[12] for f in sweep] == [16, 32]
run('ready', 'spin K2 -10\nspin K1 -1\ntapkey w1', [])  # END, clamped START, unlit key
for name, action in [('page', 'tap SEQ'), ('lane', 'tapkey b1'), ('leave', 'turn ALGO 1'), ('browse', 'turn PRESET 1'),
                     ('record', 'tap REC'), ('transport', 'tap PLAY'), ('disconnect', 'usb unplug\nwait 10\nusb plug'),
                     ('panic', 'press SEL\ntap PLAY\nrelease SEL')]:
    run(name, 'spin K1 8\n' + action, [])
run('stop', 'tapkey w0\nspin K1 8\ntap SEL\nexpect listopen 1', [HIT, STOP])
run('manual', 'spin K1 8\ntapkey w0', [HIT])
run('retrim', 'tapkey w0\nspin K1 8\nwait 150\ntap SEL', [HIT, STOP, HIT, STOP])
run('rolling', 'tap PLAY\nspin K1 8\nwait 250\ntap PLAY', [STOP])  # transport stop ends the rolled clip
run('capture', 'tap REC\nspin K1 8\ntapkey w0\ntap SEL', [])
loop = run('loop', 'spin K1 8\nwait 4300\ntap SEL\ntap SEL\ntapkey w0\ntap SEQ', [HIT, STOP, HIT, STOP], mode=1)
assert all(f[16] == 1 for f in loop)
# Selecting a numbered take overrides the pending replay. During playback it must splice, not restart.
hits = run('group', f'''expect title Trim
spin K1 2
expect wlight2 2
tapkey w1
{reply(3, 43, 2, 2)}
tap PLAY
tapkey w0
{reply(4, 42, 1, 2)}''', [PICK, HIT, STOP, PICK, SWITCH], group=(1, 2))
assert [(f[8], f[12]) for f in hits] == [(43, 8), (42, 8)]

# The Trim menu changes the default without turning START or END.
run('trim-default', f'''tap SEL
row DEFAULT
expect rowval DEFAULT 1
turn ALGO 1
{reply(3, 43, 2, 2)}
wait 120
expect rowval DEFAULT 2
tap HOME
expect title Trim
expect knobnum1 1
expect wlight2 3''', [PICK, HIT], group=(1, 2))

# An acknowledged peer gets exact step positions and the recording's tempo.
# Changing the transport tempo after capture must not change the trim grid.
ready = reply(3, 0).split()
ready[9] = '01'
armed = ' '.join(ready)
exact = run('grid-trim', f'''sysex f0 7d 4c 43 01 52 f7
press REC
turn K4 -1
release REC
tap REC
{armed}
bpm 90
tap REC
{reply(3, 43)}
expect knobnum1 1
expect knobnum2 32
spin K1 2
spin K2 -4
expect knobnum1 3
expect knobnum2 28
wait 150
shot clip-grid-trim.png''', [HIT], empty=True)
assert len(exact[0]) == 23
assert [exact[0][j] + 128 * exact[0][j + 1] for j in (17, 19, 21)] == [1200, 2, 28]
# A single remaining step cannot be trimmed away from either edge.
# Returning END to the tail keeps the sentinel through the next START turn.
edges = run('trim-edges', '''sysex f0 7d 4c 43 01 52 f7
spin K2 -40
spin K1 8
expect knobnum1 1
expect knobnum2 1
spin K2 40
spin K1 40
spin K2 -8
expect knobnum1 32
expect knobnum2 32
wait 150''', [HIT])
assert [edges[0][j] + 128 * edges[0][j + 1] for j in (17, 19, 21)] == [1200, 31, 2047]

# Auto on an assigned lane enters on the next step. Subsequent marks are
# measured from that phase, not from step one. First trigger is at step 3.
cycle_peer = 'sysex f0 7d 4c 43 01 52 f7'
run('auto-append', f'''{cycle_peer}
tap SEQ
spin K2 -8
spin K3 1
tapkey w2
tap PLAY
wait 750
tap REC
{armed}
wait 1500
expect cliprec 1
expect knobnum2 8
shot clip-auto-pass.png
wait 1000
tap REC
expect playing 1
{reply(3, 42, 1, 3)}
{reply(4, 44, 3, 3)}
wait 120
expect knobnum2 8
tap PLAY
tap EDIT
wait 150
expect wlight1 2
expect wlight3 3''', [HIT, PICK, STOP], group=(1, 2))
assert capture_stream('auto-append') == [(12, 3, 42, 125), (13, 3, 42, 1), (13, 3, 42, 2), (3, 3, 42, 100)]
marks = [f for f in (out / 'auto-append.syx').read_bytes().split(b'\xf7') if len(f) > 5 and f[5] == 13]
# The first mark carries the measured entry (step 3, in half steps). Sketchbook keeps that phase for later passes.
assert len(marks[0]) == 23 and [marks[0][j] + 128 * marks[0][j + 1] for j in (17, 19, 21)] == [1200, 4, 32], marks
assert all(len(f) == 17 for f in marks[1:]), marks
run('auto-full', f'''{cycle_peer}
tap SEQ
tap REC
expect cliprec 0''', [], group=(1, 16))
assert not capture_stream('auto-full')
# Before the hello is answered, Auto still sends the one current aligned append.
run('auto-unacked', f'''tap SEQ
tap REC
{armed}
wait 80
tap PLAY
wait 320
tap REC''', [])
assert capture_stream('auto-unacked')[0] == (12, 3, 42, 125)
# Replace ignores the old set's capacity and starts at step 1 when stopped.
# Only the successful new ID clears the old starts, locks and trim. A shorter
# take must also shrink the cycle. The following REC uses Auto on that ID.
# These timing and free-capture checks start immediately, without a lead-in.
replace = 'press REC\nturn K2 -1\nturn K4 1\nturn K4 1\nturn K4 1\nrelease REC'
hits = run('replace', f'''{cycle_peer}
spin K2 -3
tap SEQ
spin K2 32
tapkey w4
tap EDIT
key w4 down
spin K1 1
key w4 up
tap SEQ
{replace}
tap REC
{armed}
wait 800
expect knobnum2 16
tap REC
{reply(3, 55)}
wait 180
expect knobnum2 16
tap PLAY
wait 850
tap PLAY
wait 180
tap EDIT
expect knobnum1 1
expect knobnum2 32
tap REC''', [HIT, STOP], group=(1, 16))
assert hits[0][8] == 55
assert capture_stream('replace') == [(2, 3, 42, 100), (3, 3, 42, 100), (12, 4, 55, 125)]
assert b'\xf0\x7dLC\x01\x12' not in (out / 'replace.syx').read_bytes()

# With the backing, Replace uses a single non-appending arm even past the
# old end. A failed save (status 3) must restore the old cycle and group.
failed = reply(3, 0).split()
failed[9] = '03'
hits = run('replace-error', f'''{cycle_peer}
tap SEQ
tapkey w2
{replace}
press REC
tap PLAY
release REC
{armed}
wait 2550
expect knobnum2 32
tap PLAY
{' '.join(failed)}
wait 180
expect knobnum2 16
tap PLAY
wait 600
tap PLAY
wait 180
tap EDIT
expect wlight2 2
tap REC''', [STOP, HIT, STOP], group=(1, 2))  # transport stop ends the take first
assert hits[0][8] == 42
assert capture_stream('replace-error') == [(12, 3, 42, 0), (13, 3, 42, 1), (3, 3, 42, 100), (12, 4, 42, 125)]

# Cancelling before the mic is ready also consumes the one-shot choice.
run('replace-cancel', f'''{cycle_peer}
{replace}
tap REC
tap REC
{reply(4, 42, 1, 2)}
wait 180
expect wlight2 2
tap REC''', [], group=(1, 2))
assert capture_stream('replace-cancel') == [(2, 3, 42, 100), (12, 5, 42, 125)]

# Each append selects the last take silently. The next arm uses its ID.
armed_again = armed.split()
armed_again[8] = '05'
run('append-take', f'''press REC
turn K2 -1
turn K4 1
release REC
tap REC
{armed}
tap PLAY
wait 160
tap REC
{reply(3, 42, 1, 3)}
{reply(4, 44, 3, 3)}
tap PLAY
wait 200
expect wlight1 2
expect wlight3 3
tap REC
{' '.join(armed_again)}
tap PLAY
wait 160
tap REC
{reply(5, 44, 3, 4)}
{reply(6, 45, 4, 4)}
tap PLAY
wait 200
expect title Trim
expect wlight4 3
shot clip-trim-takes.png''', [PICK, STOP, PICK, STOP], group=(1, 2))
assert [(op, tag, take) for op, tag, take, _ in capture_stream('append-take')] == [
    (11, 3, 42), (13, 3, 42), (3, 3, 42), (11, 5, 44), (13, 5, 44), (3, 5, 44),
]

picks = [f for f in (out / 'append-take.syx').read_bytes().split(b'\xf7') if len(f) > 5 and f[5] == PICK]
assert [(f[8], f[14]) for f in picks] == [(42, 3), (44, 4)]

# A take lock anywhere in the pattern protects the default as well as the lock.
run('append-comp', f'''key w5 down
spin K1 2
key w5 up
expect ctake6 2
press REC
turn K2 -1
turn K4 1
release REC
tap REC
{armed}
tap PLAY
wait 160
tap REC
{reply(3, 42, 1, 3)}
tap PLAY
wait 200
expect ctake6 2
expect wlight1 3
expect wlight3 2''', [STOP], group=(1, 2))

# Even if the phone prefers the longest pass, select the last saved one.
run('new-set', f'''press REC
turn K2 -1
turn K4 1
release REC
tap REC
{armed}
tap PLAY
wait 2200
tap REC
{reply(3, 42, 1, 2)}
{reply(4, 43, 2, 2)}
tap PLAY
wait 200
expect wlight2 3''', [PICK, STOP], empty=True)

# Keep the waveform until a lock gesture, even on a lit key. A long hold
# must not pick a take; the page name alone can't distinguish these views.
run('trim-hold', '''wait 500
shot trim-start.png
key w1 down
wait 900
shot trim-hold.png
key w1 up
key w1 down
spin K2 1
wait 100
shot trim-k2.png
tap SEL
tap HOME
wait 100
shot trim-sel.png
key w1 up
key w1 down
spin K1 1
key w1 up
expect ctake2 1
key w1 down
tap OCT+
wait 150
expect ctake2 0
expect ctake3 1
shot trim-move.png
key w1 up
wait 150
shot trim-return.png''', [], group=(1, 2))


def trim_area(name):
    with Image.open(out / f'{name}.png') as screen:
        return screen.convert('RGB').crop((24, 63, 216, 106)).tobytes()


wave = trim_area('trim-start')
for phase in ('hold', 'k2', 'sel', 'return'):
    assert trim_area('trim-' + phase) == wave, phase
assert trim_area('trim-move') != wave

# A four-second take at 120 BPM fills eight quarter-note steps at SCALE 4.
# K1 reveals the held step on Trim. SEQ only shows its span.
hits = run('scale-held', '''tap SEQ
spin K3 3
expect knobnum3 4
tapkey w0
wait 1100
expect wlight8 1
expect wlight9 0
tap EDIT
tap PLAY
wait 550
key w5 down
wait 110
expect ctake6 0
shot clip-held.png
spin K1 2
expect knobnum1 2
wait 400
shot clip-held-take.png
key w5 up
wait 100
expect ctake6 2
shot clip-released.png
tap SEQ
expect ctake6 0
expect wlight6 1
wait 1600
tap PLAY''', [HIT, STOP], group=(1, 2))
assert hits[0][14] == 100  # SEQ knob 3 did not change the mix
# The two-pixel white selection frame is independent of both the take
# number and the playhead. Check the left edge, away from the bar marks.
assert trim_area('clip-held') == trim_area('clip-released')
for name, held in [('held-take', True), ('released', False)]:
    with Image.open(out / f'clip-{name}.png') as screen:
        rgb = screen.convert('RGB')
        assert all((min(rgb.getpixel((x, 65))) > 180) == held for x in (151, 152)), name  # (the held step's outline; upstream's grid gaps)
        if held:
            assert len(rgb.crop((155, 49, 167, 59)).getcolors()) > 1, name  # step number stays visible
locks = [f for f in (out / 'scale-held.syx').read_bytes().split(b'\xf7') if f.startswith(b'\xf0\x7dLC\x01\x12')]
assert [f[7] for f in locks] == [2]  # once at step 6, not on every underlying clock

# An odd number of half steps must wrap between two sixteenth-note edges.
run('half-cycle', '''tap SEQ
spin K2 -9
spin K3 -1
tapkey w0
tap PLAY
wait 1000
tap PLAY''', [HIT, HIT, HIT, STOP])

# Run across a partial last page. The held lock editor must not jump at wrap.
run('follow', '''tap SEQ
spin K2 8
tapkey w0
tap OCT+
tap EDIT
key w4 down
spin K1 1
key w4 up
tap OCT-
wait 1000
tap PLAY
wait 2250
expect bar 2
shot clip-page-2.png
key w4 down
wait 850
expect bar 2
expect knobnum1 1
spin K1 1
expect knobnum1 2
key w4 up
wait 80
expect bar 1
tap PLAY
tap SEQ
tap OCT+
wait 1200
expect bar 2''', [HIT, HIT, STOP], group=(1, 2))
