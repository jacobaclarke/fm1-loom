# SMC-PAD step grid and mixer — private preview

This build is for **LOOM-8 on the FM-1**, not the pad. It expects the existing
SMC-Pad Core LOOM playback profile: normal Bluetooth mode, preset 1, Loopy
off, transpose/octave zero, no scale or channel override. Connect **from the
FM-1**: GLO → Settings → Bluetooth → MIDI Device → **SMC-PAD**. Keep Clock on
Receive for the existing playback buttons. The grid does not need external clock.
Do not run a computer MIDI-thru route in parallel.

Alternatively, disconnect the direct pad link, leave BT MIDI on and connect both devices in Sketchbook’s Bluetooth MIDI screen. Keep Sketchbook in front. The relay uses the same panel actions and LED feedback. A direct pad connection takes priority. Use the direct link for Kids Mode or when the iPhone is connected over USB.

| PAD BANK | What the pads do |
| --- | --- |
| A · Blue | Existing white keys (channel 16). On a melodic instrument, play the note or chord that the next step should write. Keep channel 16 unassigned and Other Channels on Play Selected. |
| B · Amber | 1–8 select instrument tracks 1–8. On standard LOOM, 9–12 select clips C1–C4. 13/14 lock to the previous/next page; 15 locks the current page; 16 resumes following. |
| C · Magenta | Pads 1–11 act as FM-1 black keys 1–11. On a kit’s Steps page, tap to select and hear a drum; hold SEQ while tapping to select silently. On other pages they do what the panel black keys do (including mutes on Mix). Pads 12–16 are unused. The default kit starts kick, snare, closed hat, open hat. |
| D · Cyan | Mute and solo on Mix over direct Bluetooth. On Steps, a bright pad has a hit; dim is the bank's idle colour. Tap to add/remove. On a kit you see and edit only the selected sound; on a melodic track a lit step represents any note/chord there. |

On the FM-1, open **Steps → SEL → step entry**. With **VELOCITY** set to **Played**, tapping Cyan writes that pad’s strike, even if Blue supplied the chord. Hold a step and tap Magenta to add a drum at the strength you played. Choose **Fixed** to use **FIXED VEL** (1–127, initially 100) for step entry instead. Neither setting changes live recording.

With matching firmware and the normal palette, Cyan shows note starts in velocity-scaled white (soft notes dim, loud notes bright; kit steps use the displayed sound’s velocity), empty steps in dim cyan, and pads past the pattern end off. Violet pads show the continuation of a programmed note, including across bar lines and the pattern wrap. A new note start stays white even if another note overlaps it. Orange marks the playing step or the step you picked while stopped, including rests. The previous pad returns to white, violet or dim cyan. The marker is hidden if the step is outside the displayed page. The pad’s unshifted Play and Record act like the FM-1 buttons, Pause freezes playback and keeps the orange marker on the paused step, and Left/Right act like OCT−/OCT+ on all four banks in the LOOM preset.

The FM-1 broadcasts transport state to the pad on channel 16, CC 107: bit 0 is Play, bit 1 is Record (including count-in and step-record arm). Pad firmware must support this message to latch the button lamps.

**[Kids Mode](MANUAL.md#kids-mode)** uses this same profile. Hold **FX + ARP** on the FM-1 for three
seconds and release both to lock or unlock. Each bright Cyan pad matches one lit white key. Tap either
to clear that position on both devices. The FM-1’s **PRESETS** knob changes the sound for both players.
You can finish the same board on the FM-1 if the pad disconnects.

LOOM selects Cyan on connection and refreshes all 16 positions once a second. It sends notes 84–99
at velocity 127 for bright and 0 for dim, including a full update at the reward and the next board.
Other banks and transport controls can’t edit or play the project while locked. The pad’s own settings
are still local.

**Mix eight tracks.** Connect directly over Bluetooth and press **GLO** until you see **Mix**. LOOM selects Cyan automatically, including when you connect on Mix. Read the pad from the top:

| Left | | | Right |
| --- | --- | --- | --- |
| Solo 5 | Solo 6 | Solo 7 | Solo 8 |
| Mute 5 | Mute 6 | Mute 7 | Mute 8 |
| Solo 1 | Solo 2 | Solo 3 | Solo 4 |
| Mute 1 | Mute 2 | Mute 3 | Mute 4 |

Tap to toggle. Bright red is a mixer mute, bright green is a solo. You can solo several tracks together. Tapping mute ends the solo group and changes that mute. Your scene's note mutes stay separate. On the live SHRUB link, the mute rows double as meters. Cyan brightens with the signal, turns pale on strong peaks and amber near the top of the range. The lamps fall back gradually. A track excluded by solo goes nearly dark. These are activity cues, not calibrated clip indicators. Older RGB firmware pulses dim red; without RGB only active switches light up.

Knobs 1–8 set levels for tracks 1–8. Hold **HOME on the FM-1** while turning for pan. With the matching SHRUB pad firmware, one click moves the current value by one. This works across all four knob banks without changing their stored positions. Leaving Mix restores the normal knob and pad actions, not the previous mix. The Sketchbook relay doesn't activate the mixer.

With live lights, turning a pad knob shows a level bar filling from pad 1. With HOME held, it shows pan to the left or right of the center. After 800 ms the meters return. The pads still toggle mute and solo during a preview.

On an older pad, Cyan knobs 1 and 3 already send relative turns. For the other knobs, use the default channel 1 mappings (CC 16–47). The first position per knob and bank sets a reference without moving the fader. Subsequent changes move at most four units per message. At a stored endpoint the pad may not report further movement in that direction. Update both devices for true relative turns.

**Edit clips.** With standard Build 29 and Sketchbook 0.29 or later, tap **Amber 9–12** for C1–C4. On Cyan, a tap toggles a start on that clip only. White marks a start, violet its estimated span, and orange the playback or cue position. Hold **Pause** and tap Cyan to hear that position without changing a start. **Pause** freezes and resumes the take, too. Clip pages follow the FM-1, including on Clip trim. Use **Amber 13–16** to move, pin or follow the page.

**Find a note by ear on Cyan**

Without the pad, use [the FM-1 panel](MANUAL.md#find-a-step-by-ear) on Steps or Feel. Hold **HOME** and turn **KNOB 1** to seek, or hold **HOME** and tap a white key while stopped. Release **HOME** before pressing **PLAY**. Both surfaces share the same cue.

1. Press **Pause**. Turn **Knob 1** in either direction, one step per click. The orange marker moves without starting playback. If you turn quickly, you hear the step you land on, not a backlog of steps.
2. To jump straight to a step or hear it again, **hold Pause and tap its pad**. Release Pause before editing. A plain tap still adds or removes a note.
3. Tap **Pause** again to continue from where you paused. If you jogged or picked a step, **Pause** or **Play** starts playback at that step. Holding **Pause** to pick a step does not resume on release. If the pad page is locked, use **Amber 16** to follow the marker across bars.

Each landing plays the notes, chords and drum hits that start together there on unmuted internal tracks. Timing offsets are ignored for the preview. Rests and held tails add no new attack. The preview releases after 200 ms or when you move again. It doesn't write notes, send notes to external gear or change the pattern's timing.

During playback **Knob 1** still seeks without stopping. Seeking stops at the pattern edges and is unavailable while recording or armed, following external clock, or playing a song/change loop. **Knob 3** adjusts the project tempo by one BPM per click (40–220). Note Repeat retains its own knobs while held.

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

**Native gestures (Steps and Bar):** A quick tap toggles on release. Hold for
700 ms or more to inspect without toggling. Hold Cyan 1, press Cyan 4, then
release either first: the note on 1 spans steps 1–4, with no new hit on 4.
An empty starting step gets a note. Hold two steps and turn LENGTH instead to
edit both. The FM-1's held-step controls also work (for example, tap ARP while
holding a pad to edit tricks). On other pages Cyan keeps its immediate toggles.

The first press pins the grid page until the last release without changing the
panel's bar. Finish a gesture on the surface where you started it: panel white
keys and Cyan pads cannot form a mixed pair. A Bluetooth disconnect cancels
pending taps and lengths; it does not undo edits already made with knobs.

While stopped, Follow shows the FM-1's selected bar. During playback it shows
the selected track's playhead (the selected drum's own cycle when applicable):
1–16, 17–32, etc., then back around. Set the length on the FM-1 first. On Steps with no keys held, turn KNOB 2 to get close,
then hold HOME and turn KNOB 2 for one step per click (1–256). A pad past
the last step is inactive and cannot extend a short pattern. The pad page lock
is independent of the FM-1 display. Returning to Cyan may take up to about a
second to repaint. Modal dialogs and chord editors don't accept new grid presses.
Paused audition doesn't change the saved pad maps, knob banks, sensitivity or
project format.

## Startup and bank selection

After updating LOOM, connect the pad once in MIDI Devices. LOOM periodically looks for that Bluetooth address whenever BT MIDI is on and the link is free. Either unit can start first, and restarting the pad does not require reopening the picker. A manual disconnect pauses retries until you select a device, toggle BT MIDI, or restart LOOM. If replacement firmware changes the pad’s Bluetooth address, select SMC-PAD once again; LOOM does not guess by display name.

With the companion Core update, entering Steps/Bar (or connecting there) selects D · Cyan once. You can immediately switch to another bank; leaving the sequencer does not change banks. LOOM sends channel 16 CC 110 value 3 only to the named SMC-PAD device link. The pad accepts it over Bluetooth, not USB, and does not save the bank to flash.

## Live lighting on the direct Bluetooth link

Use the updated SHRUB firmware in normal Bluetooth mode, preset 1, Loopy off. Leave the FM-1 keyboard lights enabled to see Blue strikes there.

- **Blue:** A hit flashes at the played velocity and lights the matching white key. Hold a chord on either surface to see it on the other. These lights use the standard F3–G5 layout, not pitch detection. Blue still plays MIDI; it doesn't press FM-1 buttons.
- **Purple (Magenta):** Pads 1–11 flash as the selected kit's sounds fire, including sequenced hits. A flash never plays a second hit.
- **SEQ → Steps:** Hold a step and turn the FM-1 knobs. K1 shows velocity in white, K2 shows length in violet, K3 shows chance in turquoise (special conditions are pink). For nudge, switch to the second held-step page with SELECT and turn K1. Early hits are blue, late hits orange and centered hits gray. Release to return to velocity. The playhead distinguishes a rest, a hit, an accent and a sustained note; it briefly trails across empty steps during playback.
- **Brightness:** Hold SHIFT on the pad and turn knob 8. Each click changes the level by 10%. Release SHIFT to save just this setting. At zero, use the same gesture and turn clockwise to recover. Stopped and untouched for 30 seconds, the pad fades to one fifth of that level. Playing or touching the pad wakes it.

## Feedback and isolation

Only notes on channel 1 from the connected **SMC-PAD** Bluetooth device link
are intercepted (B: 52–67, C: 68–83, D: 84–99). Unassigned pads in B/C are
reserved. USB, TRS, Bluetooth computer input, other named devices, knobs outside Mix and
Blue's channel 16 keep their original routing. Leave Note Repeat off when editing.

LOOM sends the selected instrument to **Amber** on Bluetooth channel 16, CC 108,
after the native protocol identifier (CC 109 value 1). Values 1–8 select the
corresponding light even when the track has no pattern; 0 clears it for MOD,
FX and other non-instrument tracks. The selection follows both the panel and
pad, including on reconnect and the periodic refresh. This is a display update,
not a bank switch or a note: Amber pitches overlap Blue. **The pad needs a CC 108
receiver to show the highlight.** Earlier firmware ignores this message.

**Direct RGB on Cyan.** On the direct SMC-PAD Bluetooth link, LOOM sends channel 16 CC 99 = 3 before asking for Core RGB support (`F0 7D 01 42 F7`). A reply ending in `43 03 F7` selects live lights. CC 96 sets the view (off, Mix, hits, length, chance, nudge); CC 60–75 update individual cells, 97 the marker, 98/100 the level/pan preview, 102–105 the key mask and 76–77 the kit flashes. The pad handles animation locally. Without a reply LOOM uses the original feedback. After one second without a match it stays in legacy mode until reconnect. LOOM never sends this query to Sketchbook or over USB.

With the earlier `43 01 F7` reply, Steps/Bar or Mix sends the 16 colors using Pocket light command 06, then only changed colors. Panel, width and transport updates continue. The pad hides the layer on other banks, so switching back reveals the current steps. Leaving those RGB views sends 07 to release the lights. Kids Mode, Clips and the Sketchbook relay use their existing feedback. If a USB host already owns the pad lights, release them there and re-enter Steps to repaint the full grid.

**Legacy Cyan feedback.** LOOM sends channel 1 notes 84–99 to the Bluetooth device link alone:
velocity 126 for the playhead, 1–124 for increasingly bright starts, 127 for maximum white, 125 for a held step, and 0
for idle. CC 111 supplies the number of active pads. Track, sound, scene, page
and reconnect changes refresh all 16 lights; note edits send the difference.
A periodic repaint handles local bank switches and LED overrides.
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
mkdir -p app/build/scenarios/smcheld
app/build/host/loom_host tests/scenarios/smcheld.xy app/build/scenarios/smcheld
mkdir -p app/build/scenarios/smcscrub
app/build/host/loom_host tests/scenarios/smcscrub.xy app/build/scenarios/smcscrub
# Optional: test the actual FM-1 packet encoder against the existing pad decoder (Linux)
tests/host/smc_wire_test.sh /path/to/smc-pad-core
# Device package, standard edition:
./build.sh --release 0.37-smc3
```

Hardware acceptance (not yet performed): on a scratch pattern, check that a
panel edit lights Cyan, a Cyan tap changes the panel, changing from hats to kick
clears stale LEDs, a 20-step pattern wraps with pads 5–16 off on page 2, and
Blue notes plus the three existing transport gestures still work after reconnect. Try the 1–4 gesture on a melodic track, turn
LENGTH on two held pads, and disconnect mid-hold to check for stuck edits.
Pause and jog across a bar line in both directions. Check that a chord and drum
hit sound together, Pause + tap repeats them without editing, and Play starts
at the orange marker.
