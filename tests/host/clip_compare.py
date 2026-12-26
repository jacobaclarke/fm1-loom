# SPDX-License-Identifier: MPL-2.0
"""Comp on CLIPS EDIT; check transport, take tags and separation from SEQ."""
from pathlib import Path
from PIL import Image
import subprocess
import sys

host = Path(sys.argv[1]).resolve()
out = Path(sys.argv[2]).resolve()
out.mkdir(parents=True, exist_ok=True)
HIT, MIX, PICK, LOCK, LAUNCH, SEEK, PREVIEW, RUN = 4, 8, 14, 18, 19, 20, 21, 25


def offset(frame):
    """Cue in ms: shifted seeks carry ms, others a 32nd-note age plus BPM x10."""
    if len(frame) == 26:
        return frame[23] + (frame[24] << 7) + (frame[25] << 14)
    return round((frame[23] + (frame[24] << 7)) * 75000 / (frame[25] + (frame[26] << 7)))


def reply(tag, take, count=0, *, slot=0, duration_cs=400):
    peaks = [10, 38, 113, 99, 73, 84, 66, 50, 30, 47, 25, 18, 20, 19, 9, 5] * 6
    family = [1, count] if count else []
    return 'sysex ' + bytes([240, 125, 76, 67, 1, 65, slot, tag, 0, take, 0, 0, 0,
                             duration_cs % 128, duration_cs // 128, *peaks, *family, 247]).hex(' ')


def run(name, body, setup="", *, count=4, length=32, sixteenths=True, duration_cs=400):
    script = out / f'{name}.xy'
    resize = f'press HOME\nturn K2 {length - 16}\nrelease HOME' if length != 16 else ''
    script.write_text(f'''wait 1200
bpm 120
{setup}
track 1
tap SEQ
spin ALGO 9
expect page Clips
{reply(1, 0)}
turn PRESET 1
{reply(2, 42, count, duration_cs=duration_cs)}
sysex f0 7d 4c 43 01 52 f7
wait 1200
{'spin K3 -3' if sixteenths else 'expect knobnum3 4'}
{resize}
expect knobnum2 {length}
tapkey w0
sysex_log out:{name}.syx
{body}
sysex_log off
''')
    subprocess.run([host, script, out], check=True)
    return [f for f in (out / f'{name}.syx').read_bytes().split(b'\xf7') if f.startswith(b'\xf0\x7dLC\x01')]


trim = '''tap EDIT
expect title Trim
expect pages 3'''
enter = f'''{trim}
tap EDIT
expect title Comp
expect listopen 0
expect knobnum1 1
expect knobnum2 1
expect knobnum3 1
expect knobnum4 1'''

# Overlapping notes audition on press. OCT+ accepts successive endpoints
# in either order without leaking a take, even if released before the keys.
frames = run('compare-controls', f'''{enter}
expect foot LOOP_1-16|Pick_take,_then_SEL
key w1 down
expect knobnum2 2
key w3 down
expect knobnum2 4
expect foot LOOP_1-16|SEL_confirm_take_4
key w3 up
key w1 up
expect knobnum2 4
expect knobnum3 1
press OCT+
tapkey w11
wait 190
shot comp-anchor.png
key w4 down
release OCT+
key w4 up
expect knobnum3 5
expect knobnum4 5
expect knobnum2 4
tap PLAY
wait 300
tap PLAY
wait 180
expect playing 0
tapkey w1
wait 150
shot comp-loop.png
expect foot LOOP_5-12|SEL_confirm_take_2
tap SEL
wait 1200
expect foot LOOP_5-12|Pick_take,_then_SEL
expect ctake4 1
expect ctake5 2
expect ctake12 2
expect ctake13 1
tap OCT-
key w3 down
key w2 down
key w3 up
key w2 up
expect knobnum2 3
tap SEL
wait 130
expect ctake5 2
expect ctake8 2
expect ctake12 2
expect foot FREE|Listen_only|OCT+_loop
shot comp-free.png
tap PLAY
wait 140
key w1 down
key w3 down
key w3 up
key w1 up
expect knobnum2 4
tap PLAY
wait 150
tap SEL
wait 150
tap HOME
expect ctake5 2
expect ctake8 0
expect ctake10 0
expect ctake13 17
expect lanes 3''')
assert [f[7] for f in frames if f[5] == LOCK] == [2, 4], frames
assert [(f[7], offset(f)) for f in frames if f[5] == PREVIEW] == [(4, 875), (3, 875)], frames

# While choosing endpoints near a page boundary, both keys refer to the
# page under the fingers. Releasing OCT+ after just one key cancels.
frames = run('compare-pinned', f'''{enter}
tap OCT-
turn K4 14
tap PLAY
press OCT+
tapkey w4
wait 350
expect bar 1
tapkey w11
release OCT+
wait 180
expect knobnum3 5
expect knobnum2 1
tap PLAY
wait 160
press OCT+
tapkey w2
release OCT+
expect knobnum3 5
expect knobnum2 1
tap HOME''')
assert not any(f[5] in (LOCK, PICK) for f in frames), frames

# K1 below BAR 1 selects note lengths. Move each against the end stop to
# measure its width, then resize without losing the left edge when possible.
frames = run('compare-short', f'''{enter}
tapkey w2
turn K1 -1
expect knobnum2 1
turn K3 40
expect knobnum3 25
turn K1 -1
expect knobnum3 25
turn K3 40
expect knobnum3 29
turn K1 -1
turn K3 40
expect knobnum3 31
turn K1 -1
turn K1 -1
turn K3 40
expect knobnum3 32
turn K1 1
expect knobnum3 31
turn K1 1
expect knobnum3 29
turn K1 1
expect knobnum3 25
turn K1 1
expect knobnum1 2
expect knobnum3 17
turn K1 -1
expect knobnum1 1
expect knobnum3 1
turn K1 -1
turn K3 4
wait 150
shot comp-half.png
turn K1 -1
expect knobnum3 5
tapkey w1
wait 150
shot comp-quarter.png
tap SEL
wait 1200
expect ctake4 1
expect ctake5 2
expect ctake8 2
expect ctake9 1
turn K1 -1
wait 150
shot comp-eighth.png
turn K1 -1
expect knobnum4 5
tapkey w2
wait 150
shot comp-sixteenth.png
tap PLAY
wait 320
tap PLAY
wait 170
press OCT+
tapkey w2
tapkey w11
release OCT+
expect knobnum1 1
expect knobnum3 3
turn K1 1
expect knobnum3 17
tap OCT-
turn K1 -1
expect knobnum3 1
tap HOME''')
assert [(f[7], offset(f)) for f in frames if f[5] == PREVIEW] == [(3, 500)], frames
seeks = [(f[7], offset(f)) for f in frames if f[5] == SEEK]
assert len(seeks) >= 3 and set(seeks) == {(3, 500)}, seeks

# Skip presets that cannot fit instead of labelling a truncated range 1/2.
run('compare-short-tail', f'''{enter}
turn K1 -1
expect knobnum1 2
turn K3 4
expect knobnum3 2
turn K1 -1
turn K3 1
expect knobnum3 3
turn K1 2
expect knobnum3 1
tap HOME''', length=3)

# Untouched 16-step pattern: one beat per step, four bars on one page.
frames = run('compare-default-grid', f'''expect knobnum3 4
{enter}
tapkey w0
tap SEL
turn K1 1
expect knobnum4 5
tapkey w1
tap SEL
turn K1 1
expect knobnum4 9
tapkey w2
tap SEL
wait 1400
expect ctake4 1
expect ctake5 2
expect ctake8 2
expect ctake9 3
expect ctake12 3
expect ctake13 1
shot clip-default-comp.png
tap HOME
tap SEQ
tap PLAY
wait 7440
tap PLAY''', count=3, length=16, sixteenths=False, duration_cs=800)
assert [(f[5], f[7]) for f in frames if f[5] in (HIT, PICK, SEEK, LAUNCH, LOCK)] == [
    (LAUNCH, 1), (LOCK, 2), (LOCK, 3), (SEEK, 0)], frames

# Four-bar song: saving bar 2 and 3 must not overwrite bar 1 or the
# default at 4. SEL alone must not flatten a comp. Compare the actual
# transport tags, not just the strip: a paused tap is for ONE step.
frames = run('compare-four-bars', f'''{enter}
tapkey w0
tap SEL
wait 1900
expect ctake1 1
expect ctake16 1
shot clip-comp-bar1.png
turn K1 1
expect knobnum1 2
expect knobnum3 17
expect knobnum4 17
expect foot LOOP_17-32|Pick_take,_then_SEL
tapkey w1
tap SEL
wait 1900
expect ctake1 2
expect ctake16 2
shot clip-comp-bar2.png
turn K1 1
expect knobnum1 3
expect knobnum2 1
expect knobnum3 33
tapkey w2
tap SEL
wait 1900
expect ctake1 3
expect ctake16 3
shot clip-comp-bar3.png
turn K1 1
expect knobnum1 4
expect knobnum2 1
expect ctake1 1
expect ctake16 1
tap SEL
turn K1 -3
tap OCT-
turn K4 2
turn K2 2
expect playing 0
expect knobnum2 3
expect knobnum4 3
expect ctake3 1
wait 150
shot clip-comp-audition.png
tap PLAY
wait 6500
tap HOME
wait 450
tap SEQ
tap PLAY
wait 7440
tap PLAY''', count=3, length=64)
assert [(f[5], f[7]) for f in frames if f[5] in (HIT, PICK, SEEK, LAUNCH, LOCK)] == [
    (SEEK, 3), (LOCK, 1), (LOCK, 2), (LOCK, 3), (SEEK, 1),
    (LAUNCH, 1), (LOCK, 2), (LOCK, 3), (SEEK, 0)], frames
assert [offset(f) for f in frames if f[5] == SEEK] == [250, 6000, 6000]

# Move a pair of endpoints together. A turn of TAKE moves the candidate
# vertically; CURSOR moves it horizontally without changing the loop.
frames = run('compare-slide', f'''{enter}
press OCT+
key w4 down
key w11 down
key w4 up
key w11 up
release OCT+
turn K3 2
expect knobnum3 7
expect knobnum4 7
turn K4 2
turn K2 1
turn K4 1
expect knobnum2 2
expect knobnum3 7
expect knobnum4 10
wait 170
shot clip-comp-cursor.png
tap SEL
wait 1100
expect ctake7 1
expect ctake9 1
expect ctake10 2
expect ctake11 1
expect ctake14 1
turn K4 15
expect knobnum4 14
tapkey w2
tap PLAY
wait 395
tap HOME''')
assert [(f[7], offset(f)) for f in frames if f[5] == SEEK] == [(3, 1625), (1, 750)]
assert [(f[5], f[7]) for f in frames if f[5] in (HIT, LOCK, PICK, LAUNCH)] == [(LOCK, 2)], frames

# No loop: a live take audition must yield at the next saved switch.
frames = run('compare-live-saved', f'''{enter}
turn K1 1
tapkey w1
tap SEL
wait 1150
turn K1 -1
tap OCT-
tap PLAY
wait 150
tapkey w2
wait 2050
expect knobnum2 2
tap HOME''')
assert [f[7] for f in frames if f[5] == LOCK] == [3, 2], frames

frames = run('compare-cancel', f'''{enter}
turn K1 1
expect knobnum1 2
expect bar 2
tap PLAY
wait 200
expect playing 1
expect wlight1 3
expect wlight3 1
tapkey w2
wait 150
expect wlight1 1
expect wlight3 3
shot clip-compare.png
wait 1760
expect playing 1
expect wlight1 1
expect wlight3 3
tap HOME
wait 60
expect playing 0
expect title Trim
expect knobnum1 1
tap PLAY
wait 90
tap PLAY
wait 60''')
assert [(f[5], f[7]) for f in frames if f[5] in (PICK, LOCK, LAUNCH)] == [(LOCK, 3)], frames
seeks = [(f[7], offset(f)) for f in frames if f[5] == SEEK]
assert seeks == [(1, 2000), (3, 2000)], seeks
assert sum(f[5] == RUN for f in frames) == 3, frames
assert [f[8] for f in frames if f[5] == HIT] == [42], frames

# Vertical moves replay one note at a fixed cursor. No transport, saved
# switch or default change until SEL. The one-sixteenth loop also auditions.
frames = run('compare-stack', f'''{enter}
turn K4 3
turn K2 2
expect knobnum4 4
expect knobnum2 3
wait 250
shot comp-note-3.png
turn K2 -1
wait 250
shot comp-note-2.png
tapkey w3
expect knobnum2 4
expect knobnum4 4
expect playing 0
expect ctake4 1
wait 250
shot comp-note-4.png
tap OCT+
tapkey w1
expect knobnum4 4
expect playing 0
expect ctake4 1
tap HOME
expect title Trim
expect ctake4 0''')
assert [(f[7], offset(f)) for f in frames if f[5] == PREVIEW] == [
    (1, 125), (1, 250), (1, 375), (2, 375), (3, 375), (2, 375), (4, 375), (2, 375)]
assert not any(f[5] in (PICK, HIT, LAUNCH, LOCK, RUN, SEEK) for f in frames), frames

# Pausing keeps the whole loop selected. Move the cursor to target a step.
# tkmiss also catches a local synth note sent by the fast keyboard tick
# and taken back by the UI before it ever reaches the clip USB trace.
frames = run('compare-cursor', f'''{enter}
tapkey w1
press OCT+
key w11 down
key w4 down
key w11 up
key w4 up
release OCT+
expect knobnum1 1
expect knobnum2 2
expect knobnum3 5
expect knobnum4 5
expect wlight2 3
expect playing 0
tapkey w2
wait 160
expect wlight3 3
tap PLAY
wait 300
tap PLAY
wait 120
expect playing 0
expect knobnum4 8
turn K4 -1
turn K4 1
tapkey w3
wait 120
expect playing 0
expect knobnum4 8
expect wlight4 3
expect tkmiss 0
turn K4 -2
wait 140
expect knobnum4 6
turn K4 4
wait 150
expect knobnum4 10
shot clip-compare-paused.png
tap PLAY
wait 470
tap PLAY
wait 130
tap HOME
wait 200
expect knobnum1 1
expect lanes 2''')
assert not any(f[5] in (PICK, HIT, LAUNCH, MIX) for f in frames), frames
assert [f[7] for f in frames if f[5] == LOCK] == [1], frames
assert [(f[7], offset(f)) for f in frames if f[5] == PREVIEW] == [
    (3, 750), (3, 875)] + [(4, ms) for ms in (875, 750, 625, 750, 875, 1000, 1125)]
# Resume on 10, audition 4 for that step only, then wrap to the saved take on 5.
assert [(f[7], offset(f)) for f in frames if f[5] == SEEK] == [(3, 500), (4, 1125), (1, 500)]
assert sum(f[5] == RUN for f in frames) == 3

# Loop 5–12 over an existing switch. Pause, scrub to 8, write only there, and
# hear the old take again on 9. Resume must still wrap to 5, not to 8.
frames = run('compare-point', f'''{trim}
key w4 down
spin K1 3
key w4 up
wait 600
tap EDIT
press OCT+
key w4 down
key w11 down
key w11 up
key w4 up
release OCT+
tap PLAY
wait 300
tap PLAY
wait 180
expect knobnum4 8
turn K4 -1
turn K4 1
tapkey w1
wait 160
expect wlight2 3
shot clip-compare-point.png
expect foot STEP_8|SEL_confirm_take_2
tap SEL
wait 1200
expect knobnum1 1
expect knobnum2 2
expect knobnum3 5
expect knobnum4 8
expect ctake7 3
expect ctake8 2
expect ctake9 3
expect ctake12 3
shot clip-compare-saved.png
tap PLAY
wait 750
tap PLAY
wait 120
tap HOME
wait 200
expect ctake5 3
expect ctake8 2
expect ctake9 3
undo
wait 50
expect title Trim
expect ctake5 3
expect ctake8 0
expect ctake9 0
redo
wait 50
expect ctake8 2
expect ctake9 3''')
assert [f[7] for f in frames if f[5] == SEEK] == [3, 2, 3], frames
assert [f[7] for f in frames if f[5] == LOCK] == [3], frames
assert not any(f[5] in (PICK, HIT) for f in frames), frames
assert [(f[7], offset(f)) for f in frames if f[5] == PREVIEW] == [(3, 750), (3, 875), (2, 875)]

# A scrub alone focuses one step; OCT- keeps the cursor, removes its
# bounds, and must not let SEL turn the cleared loop into a global edit.
frames = run('compare-clear', f'''{enter}
press OCT+
key w4 down
key w11 down
key w4 up
key w11 up
release OCT+
turn K4 3
wait 150
expect knobnum4 8
tapkey w2
tap SEL
wait 1200
expect ctake7 1
expect ctake8 3
expect ctake9 1
tap OCT-
expect playing 0
expect title Comp
expect knobnum4 8
wait 150
shot clip-compare-clear.png
turn K4 -5
expect knobnum4 3
tapkey w1
tap SEL
wait 1200
expect ctake2 1
expect ctake3 2
expect ctake4 1
expect ctake8 3
expect ctake9 1
expect playing 0
press OCT+
key w2 down
key w7 down
key w7 up
key w2 up
release OCT+
expect knobnum3 3
expect knobnum4 3
tapkey w3
tap SEL
wait 1200
expect ctake2 1
expect ctake3 4
expect ctake8 4
expect ctake9 1
tap HOME''')
assert not any(f[5] in (PICK, HIT, LAUNCH, LOCK, RUN, SEEK) for f in frames), frames
assert [(f[7], offset(f)) for f in frames if f[5] == PREVIEW] == [
    (1, 625), (1, 750), (1, 875), (3, 875), (1, 750), (1, 625), (1, 500), (1, 375), (1, 250), (2, 250)]

# Clear mid-pass: no seek, restart or global write, even when a white
# key switches the live voice. Pause outside the old bounds and resume.
frames = run('compare-unloop', f'''{enter}
press OCT+
key w2 down
key w4 down
key w4 up
key w2 up
release OCT+
tap PLAY
wait 60
tap OCT-
expect playing 1
tapkey w1
tap SEL
wait 650
expect playing 1
expect lanes 2
tap PLAY
wait 160
expect playing 0
expect wlight2 3
shot clip-compare-free.png
tap SEL
expect lanes 2
tap PLAY
wait 180
expect playing 1
tap HOME
wait 150
expect playing 0
expect title Trim
expect lanes 2''')
assert [f[7] for f in frames if f[5] == LOCK] == [2], frames
seeks = [offset(f) for f in frames if f[5] == SEEK]
assert len(seeks) == 2 and seeks[0] == 250 and seeks[1] > 625, seeks
assert sum(f[5] == RUN for f in frames) == 2, frames

# A live tap splices now. OCT+ with two whites changes only the loop, even
# if both keys also correspond to takes. The next wrap keeps the audition.
frames = run('compare-live', f'''{enter}
tapkey w1
press OCT+
key w0 down
wait 120
key w3 down
wait 180
key w3 up
key w0 up
release OCT+
wait 150
expect wlight2 3
expect knobnum1 1
expect knobnum2 2
expect knobnum3 1
tap PLAY
wait 35
tapkey w3
wait 30
tapkey w2
wait 20
press OCT+
key w1 down
key w2 down
key w1 up
key w2 up
release OCT+
wait 310
expect wlight3 3
expect knobnum1 1
expect knobnum2 3
expect knobnum3 2
tap PLAY
wait 120
tapkey w0
wait 220
expect wlight1 3
expect tkmiss 0
tap HOME''')
assert [(f[5], f[7]) for f in frames if f[5] in (PICK, HIT, LOCK, LAUNCH, SEEK, PREVIEW)] == [
    (SEEK, 2), (LOCK, 4), (LOCK, 3), (SEEK, 3), (SEEK, 3)], frames
assert [offset(f) for f in frames if f[5] == SEEK] == [0, 125, 125]

# CL_INFO for C2 changes the available takes without dropping the cue or
# the range. Resume both lanes at the same time, overriding C2 alone.
frames = run('compare-lane', f'''tapkey b1
{reply(3, 0, slot=1)}
turn PRESET 1
{reply(4, 43, 3, slot=1)}
wait 1100
spin K3 -3
tapkey w0
tapkey b0
{reply(5, 42, 4)}
wait 1100
{enter}
press OCT+
key w3 down
key w10 down
key w3 up
key w10 up
release OCT+
tap PLAY
wait 300
tap PLAY
wait 140
expect knobnum4 7
tapkey b1
{reply(6, 43, 3, slot=1)}
wait 220
expect title Comp
expect playing 0
expect knobnum1 1
expect knobnum3 4
expect knobnum4 7
expect wlight4 0
tapkey w1
expect tkmiss 0
tap PLAY
wait 90
shot clip-compare-lane.png
tap PLAY
wait 100
tap HOME''')
assert not any(f[5] in (PICK, LAUNCH) for f in frames), frames
assert not any(f[5] in (PREVIEW, LOCK) for f in frames), frames
assert [(f[6], f[7], offset(f)) for f in frames if f[5] == SEEK] == [
    (0, 1, 375), (1, 0, 375), (0, 0, 750), (1, 2, 750)], frames

# Saved splices must carry forward across cells, including the return
# after Use Here. Check the actual pixels as well as the USB take tags.
frames = run('compare-bars', f'''{trim}
key w4 down
spin K1 3
key w4 up
wait 600
tap EDIT
press OCT+
key w11 down
key w8 down
key w8 up
key w11 up
release OCT+
tapkey w1
tap SEL
wait 1200
expect wlight2 3
tap PLAY
wait 60
expect wlight2 3
tap PLAY
wait 140
tap HOME
wait 180
tap EDIT
wait 150
expect ctake1 1
expect ctake5 3
expect ctake8 3
expect ctake9 2
expect ctake12 2
expect ctake13 3
shot clip-compare-bars.png
tap PLAY
wait 700
expect wlight3 3
wait 980
tap PLAY
wait 150
expect wlight3 3
tap HOME''')
assert [f[7] for f in frames if f[5] == LOCK] == [3, 2, 3], frames
with Image.open(out / 'clip-compare-bars.png') as screen:
    for cell, active in enumerate([1] * 4 + [3] * 4 + [2] * 4 + [3] * 4):
        x, y = 15 + 30 * (cell % 8), 59 + 52 * (cell // 8)   # (upstream's Steps grid: 30 x 52 cells)
        bars = [screen.getpixel((x, y + i * 7)) for i in range(4)]
        assert len(set(bars)) == 2 and bars.count(bars[active - 1]) == 1, (cell, bars)

# Sixteen takes still fit, with a distinct highlighted bottom bar.
frames = run('compare-dense', f'''{enter}
tapkey w15
wait 120
expect wlight16 3
shot clip-compare-dense.png
large 1
wait 120
expect foot LOOP_1-16|SEL_confirm_take_16
shot clip-compare-dense-large.png''', count=16)
assert not any(f[5] in (PICK, HIT, LOCK, LAUNCH, SEEK, PREVIEW, RUN) for f in frames)
with Image.open(out / 'clip-compare-dense.png') as screen:
    bars = [screen.getpixel((15, 55 + 2 * i)) for i in range(15)] + [screen.getpixel((15, 86))]   # (upstream's grid)
    assert len(set(bars[:15])) == 1 and bars[-1] != bars[0], bars

frames = run('compare-use', f'''{enter}
expect knobnum2 1
tapkey w1
tap PLAY
wait 650
tap SEL
tap HOME
wait 60
expect playing 0
tap PLAY
wait 2180
tap PLAY
wait 1200
expect bar 1
expect title Trim
expect ctake1 2
key w2 down
wait 140
shot clip-compare-default.png
spin K2 1
key w2 up
tap SEQ
expect title Steps
expect ctake1 0
expect wlight1 2
wait 180
shot clip-compare-seq.png''')
assert not any(f[5] == PICK for f in frames), frames
assert [f[7] for f in frames if f[5] == LAUNCH] == [2], frames
assert [f[7] for f in frames if f[5] == SEEK] == [2], frames

# Def (17) must be drawn in the label area of step 17, not just sent to USB.
with Image.open(out / 'clip-compare-default.png') as screen:
    assert len(screen.crop((9, 60, 26, 75)).getcolors()) > 1
    assert len(screen.crop((38, 60, 55, 75)).getcolors()) == 1
# Back on Steps, step 1 keeps the chosen take's start label.
with Image.open(out / 'clip-compare-seq.png') as screen:
    assert len(screen.crop((9, 60, 26, 75)).getcolors()) > 1

# At eighth-note resolution two bars share a page. Selecting bar 2 must
# redraw the top row without losing the bottom row or flipping pages.
run('compare-range', f'''spin K3 1
{trim}
tap EDIT
press OCT+
key w0 down
key w15 down
key w0 up
key w15 up
release OCT+
wait 120
shot clip-compare-both.png
turn K1 1
expect knobnum1 2
expect knobnum3 17
expect bar 1
wait 120
shot clip-compare-one.png
tap PLAY
wait 180
tapkey w2
wait 130
shot clip-compare-range.png
tap HOME
wait 100
expect playing 0''')
with Image.open(out / 'clip-compare-both.png') as both, Image.open(out / 'clip-compare-one.png') as one:
    assert both.getpixel((72, 68)) != one.getpixel((72, 68))
    assert both.getpixel((72, 118)) == one.getpixel((72, 118))

# An existing take switch inside the range is overridden, then restored on
# the first untouched step.
run('compare-restore', f'''{trim}
key w4 down
spin K1 3
expect knobnum1 3
key w4 up
wait 600
tap EDIT
expect title Comp
tapkey w1
tap SEL
tap HOME
wait 1200
key w4 down
expect knobnum1 2
key w4 up
tap OCT+
wait 1100
key w0 down
expect knobnum1 3
key w0 up''')

# Bar four plus a return at step 65 need two lock rows. Never apply half
# of the change, and undo and redo the two rows as a single edit.
run('compare-space', f'''press HOME
turn K2 48
release HOME
expect knobnum2 80
expect lanes 2
lanefill 95
{trim}
tap EDIT
turn K1 3
expect knobnum1 4
expect knobnum3 49
tapkey w1
tap SEL
wait 100
expect lanes 95
tap HOME
lanefill 0
expect lanes 2
wait 950
tap EDIT
tapkey w1
tap SEL
wait 300
expect lanes 4
tap HOME
wait 1000
undo
wait 50
expect lanes 2
redo
wait 50
expect lanes 4''')

# SEQ always has just Steps and Feel. EDIT has bidirectional navigation,
# skips Comp when it cannot loop and keeps the page during an audition.
run('compare-pages', f'''tap SEL
expect listopen 1
tap HOME
expect title Steps
expect pages 2
tap SEQ
expect title Feel
shot clip-compare-feel.png
tap SEQ
expect title Steps
turn SELECT -1
expect title Feel
turn SELECT 1
expect title Steps
{enter}
tap EDIT
expect title Timing
tap EDIT
expect title Trim
turn SELECT -1
expect title Timing
turn SELECT -1
expect title Comp
turn SELECT -1
expect title Trim
turn SELECT 1
expect title Comp
expect knobnum3 1
tap PLAY
wait 140
expect pages 3
tap SEQ
wait 100
expect playing 0
expect lanes 2
expect knobnum2 32
tap PLAY
wait 140
expect pages 2
tap EDIT
expect pages 2
tap EDIT
expect title Timing
tap SEQ
expect playing 1
expect knobnum2 32
tap PLAY
wait 120
sysex f0 7d 4c 52 01 01 02 20 00 0d 00 0b 00 0f 00 06 f7
expect pages 2
tap EDIT
expect pages 2
tap EDIT
expect title Timing''')

# The former SEQ gestures must not change a saved take, move it, or place
# a take lock. The same chord places a normal start on SEQ and writes live on Trim.
# Play waits past Sketchbook's ~250 ms roll lead so the clip is already running.
frames = run('compare-gestures', f'''{trim}
key w5 down
spin K1 3
key w5 up
expect ctake6 3
tap SEQ
key w5 down
spin K1 -1
tap OCT+
key w5 up
expect ctake6 0
tap PLAY
wait 350
key b0 down
tapkey w3
key b0 up
wait 90
tap PLAY
wait 120
expect wlight4 2
{trim}
expect ctake6 3
expect ctake7 0
expect lanes 3
tap PLAY
wait 90
key b0 down
tapkey w1
key b0 up
wait 100
tap PLAY
wait 120
expect knobnum1 1''')
assert [(f[5], f[7]) for f in frames if f[5] in (PICK, LOCK, LAUNCH)] == [(LOCK, 2)], frames

# The same page owns take removal; cancel must leave the set intact.
frames = run('compare-remove', f'''sysex f0 7d 4c 43 01 52 f7
{trim}
tap SEL
row DEFAULT
row Remove Take 1
tap SEL
tap HOME
wait 150
expect title Trim
expect knobnum1 1
expect wlight4 2''')
assert not any(f[5] in (PICK, 30) for f in frames), frames  # CL_REMOVE_TAKE = 30

# At 120 BPM, cell 9 starts 1000 ms in and lasts 125 ms. Splice on
# key press and keep the new take across wraps. Restore on 10.
frames = run('compare-sixteenth', f'''{enter}
tap OCT+
turn K3 8
expect knobnum1 1
expect knobnum3 9
expect knobnum4 9
wait 1100
shot clip-compare-sixteenth.png
tap PLAY
wait 12
tapkey w2
wait 290
expect wlight3 3
turn K3 4
expect knobnum3 9
tap SEL
tap SEQ
wait 1100
expect playing 0
expect knobnum2 32
expect knobnum3 1
expect wlight9 1
expect wlight10 1
expect ctake9 0
expect ctake10 0
{trim}
expect ctake9 3
expect ctake10 17
wait 120
shot clip-compare-return.png
key w8 down
expect knobnum1 3
wait 750
key w8 up
undo
wait 50
expect lanes 2
redo
wait 50
expect lanes 3''')
seeks = [(f[7], offset(f)) for f in frames if f[5] == SEEK]
assert seeks == [(1, 1000)] + [(3, 1000)] * 7, seeks
assert [(f[5], f[7]) for f in frames if f[5] in (PICK, HIT, LOCK, LAUNCH)] == [(LOCK, 3)], frames

# Tap OCT+ for a full eighth on an eighth-note lane. Sliding by a sixteenth
# can put the loop off-grid; never silently widen a misaligned loop.
run('compare-align', f'''spin K3 1
{trim}
tap EDIT
tap OCT+
tapkey w0
turn K3 1
tap SEL
expect lanes 2
turn K3 -1
tap SEL
expect lanes 3
tap HOME
wait 1100
expect ctake1 1
expect ctake2 17
tap SEQ
expect knobnum3 2
expect wlight1 2
expect wlight2 1''')

# A sixteenth covers two 32nd-note steps, not a single clip step.
run('compare-double', f'''turn K3 -1
{trim}
tap EDIT
tap OCT+
turn K3 2
expect knobnum3 3
expect knobnum4 5
tapkey w1
tap SEL
tap HOME
wait 1100
expect ctake5 2
expect ctake6 0
expect ctake7 17''')

# BAR uses the song meter: the second bar in 3/4 starts on sixteenth 13.
frames = run('compare-meter', f'''{trim}
tap EDIT
turn K1 1
expect knobnum1 2
expect knobnum3 13
expect knobnum4 13
tap PLAY
wait 200
tap EDIT
wait 200
expect playing 0
expect lanes 2''', setup='''tap HOME
tap SEL
row TIME SIGNATURE
turn ALGO 1
tap HOME''')
assert [offset(f) for f in frames if f[5] == SEEK] == [1500], [offset(f) for f in frames if f[5] == SEEK]

# Single last step of a partial page: no phantom return past the end.
run('compare-tail', f'''press HOME
turn K2 -13
release HOME
{trim}
tap EDIT
turn K1 1
expect knobnum3 17
tap OCT+
turn K3 30
expect knobnum3 19
expect knobnum4 19
expect bar 2
tapkey w1
tap SEL
tap HOME
wait 1100
expect ctake3 2
expect ctake4 0
tap SEQ
expect wlight3 1
expect wlight4 0''')
