# SMC-PAD step grid — private preview

This build is for **LOOM-8 on the FM-1**, not the pad. It expects the existing
SMC-Pad Core LOOM playback profile: normal Bluetooth mode, preset 1, Loopy
off, transpose/octave zero, no scale or channel override. Connect **from the
FM-1**: GLO → Settings → Bluetooth → MIDI Device → **SMC-PAD**. Keep Clock on
Receive for the existing playback buttons. The grid does not need external clock.
Do not run a computer MIDI-thru route in parallel.

| PAD BANK | What the pads do |
| --- | --- |
| A · Blue | Existing white keys (channel 16). On a melodic instrument, play the note or chord that the next step should write. Keep channel 16 unassigned and Other Channels on Play Selected. |
| B · Amber | 1–8 select instrument tracks 1–8. 13/14 lock to the previous/next page; 15 locks the current page; 16 resumes following. |
| C · Magenta | On a kit, 1–11 select the sound to edit, without playing or recording it. The default kit starts kick, snare, closed hat, open hat. |
| D · Cyan | The 16 steps. A bright pad has a hit; dim is the bank's idle colour. Tap to add/remove. On a kit you see and edit only the selected sound; on a melodic track a lit step represents any note/chord there. |

The bottom-left pad is step 1. Read left to right, then one row up:

```
13 14 15 16
 9 10 11 12
 5  6  7  8
 1  2  3  4
```

**First beat:** select a kit (Amber 1 on a new project), select closed hat
(Magenta 3), then tap Cyan **3, 7, 11, 15**. Switch to Magenta 1 and return
to Cyan: you should see the kicks instead. Tapping a kick on a step with a hat
leaves the hat intact. You can also select the track/sound or edit the steps
on the FM-1; the pad reads from that same pattern. Ordinary LOOM undo applies.

While stopped, Follow shows the FM-1's selected bar. During playback it shows
the selected track's playhead (the selected drum's own cycle when applicable):
1–16, 17–32, etc., then back around. Set the length on the FM-1 first. On Steps with no keys held, turn KNOB 2 to get close,
then hold HOME and turn KNOB 2 for one step per click (1–256). A pad past
the last step is inactive and cannot extend a short pattern. The pad page lock
is independent of the FM-1 display. Returning to Cyan may take up to about a
second to repaint. Modal dialogs, held-step and chord editors don't accept grid edits.
There is no change to the saved pad maps, knob banks, sensitivity, project format
or transport buttons. This preview does **not** add remote REC.

## Feedback and isolation

Only notes on channel 1 from the connected **SMC-PAD** Bluetooth device link
are intercepted (B: 52–67, C: 68–83, D: 84–99). Unassigned pads in B/C are
reserved. USB, TRS, Bluetooth computer input, other named devices, knobs and
Blue's channel 16 keep their original routing. Leave Note Repeat off when editing.

This pad build consumes note messages for LEDs outside Loopy mode, **not generic
CCs**. The FM-1 sends notes 84–99, velocity 127 / 0, to the Bluetooth device
link alone. These pitches don't overlap any other saved bank. Track, sound,
scene, page and reconnect changes refresh all 16 lights; note edits send the
difference. A periodic repaint handles local bank switches and LED overrides.
The radio uses explicit statuses rather than BLE running-status compression for
compatibility with Core's decoder. No settings SysEx or flash writes are sent.

## Build and try safely

Source base: [upstream `b737e32`](https://github.com/charlesvestal/fm1-loom/commit/b737e32323f335f36832445c38fdbdfa1e849df3).
See [BUILDING.md](../BUILDING.md) for pinned dependencies, build/backup and
recovery instructions. The upstream web installer's default image is **not**
this private build. Before installing any preview, confirm the installed
version and **standard vs SD/m-card edition**, save projects, back up presets
and user samples (and the SD contents if applicable), and keep a matching
known-good upstream package for rollback. Never put an FM-1 package on the pad.

```
git submodule update --init --recursive
./build.sh --host
mkdir -p app/build/scenarios/smcgrid
app/build/host/loom_host tests/scenarios/smcgrid.xy app/build/scenarios/smcgrid
# Optional: test the actual FM-1 packet encoder against the existing pad decoder (Linux)
tests/host/smc_wire_test.sh /path/to/smc-pad-core
# Device package, standard edition:
./build.sh --release 0.37-smc2
```

Hardware acceptance (not yet performed): on a scratch pattern, check that a
panel edit lights Cyan, a Cyan tap changes the panel, changing from hats to kick
clears stale LEDs, a 20-step pattern wraps with pads 5–16 dim on page 2, and
Blue notes plus the three existing transport gestures still work after reconnect.
