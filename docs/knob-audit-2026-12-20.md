# LOOM-8 knob audit · December 20, 2026

The most important rule for LOOM is that a turn, reset, lock, or clear should affect the object the screen identifies. A page can usefully combine targets if it shows the boundary before the first turn. Today some boundaries are invisible and several actions reach a different object entirely.

This is a review of the local working tree based on be67b6b, including uncommitted changes. It covers all 39 page IDs in app/pages.c, their track variants, the four page knobs, and modifiers and external page controls that change their meaning. Hardware feel, installed firmware, and every preset's sound were outside the simulator check. No firmware changes proposed here require rewriting existing projects.

## Fix unintended edits first

Each observation below was reproduced in the host simulator. Short scripts are at the end. K1 through K4 are the four knobs from left to right.

| Priority | What a player does | What actually changes | Recommended behavior |
|---|---|---|---|
| 1 | Select T2, open GLO → FX I, hold SEL and turn K4 under Return | T2's Insert 1 mix automation disappears. A one-step lane went from one entry to zero. | Reject clear when this target has no pattern lane. Never resolve a return as an instrument insert. Test both FX buses and all four knobs. |
| 1 | Select MOD, hold REC while stopped and turn K3 | T1's pattern quantization went from 0 to 7. | Leave Quant unavailable on MOD. Resolve a real recording destination before showing or writing a percentage. |
| 1 | From MOD, open GLO → Mix and turn K4 | Selection still reads MOD internally, but T1 level went from 80 to 81. | Enter Mix on an actual strip, visibly selecting the last instrument, or leave controls disabled until a strip is picked. |
| 1 | Set the scene's T1 pattern to a dash, hold REC and turn K3, then restore P1 | P1 came back with Quant 7. There was no assigned pattern during the turn. | Centralize the no-pattern check. Apply it to Feel, Euclid, Arrange amount, locks, and record settings as well as Steps. Keep pattern selection available. |
| 1 | Hold an empty white step on WEAVE → Steps and turn K2 once | The strip reports Step Len 1. Pattern length changes from 16 to 32. | While held, reserve K2 for that step. Show a dash until a track is assigned or create an event explicitly. Never fall through to pattern length. |
| 1 | Arm step record, hold REC on Filter and change cutoff | Panel K1 writes a lock of 31 at step 4 and leaves cutoff at 30. MIDI page CC 113 at 64 changes base cutoff to 64 and creates zero locks. | Route page CCs through the active editor. Preserve absolute versus relative input, but resolve the same destination. Keep direct parameter CCs separate. |
| 2 | On Knit turn SELECT three clicks from ENV, then repeat inside a held-step ENV lock | Ordinary editing reaches Mod env 1. The lock shows Kit filter on a synth, with cutoff, resonance, env and keytrack. | Iterate the engine's actual ENV page list, as EDIT already does. Filter unsupported locks explicitly. Check Acid separately. |

### Why these happen

- In app/ui.c, knob_clear uses sel_trk with tp_page_param. The ordinary FX turn uses slot_page. Both slots can use the same parameter number on different owners. Clearing resolves the number correctly and the owner incorrectly.
- In app/pages.c, sel_trk substitutes index zero for MOD, which has no ordinary track storage. rec_knob and Mix accept that fallback. Similarly, tpat resolves the playback index even when the scene has no assignment. An index safe to read is not evidence of a valid write destination.
- page_knobs checks whether a WEAVE step is held. steps_knob additionally requires a nonempty track mask. cursor_locks is checked by the panel handler but missing from knob_target, which app/midicc.c uses for direct writes. The lock page iterator in ui.c uses consecutive enum values for ENV despite grp_pages skipping pages by engine.

## Page-by-page review

Each row reads left to right. “Pattern” means the active pattern on one track, which other scenes can reuse. “Sound” means one key in a drum kit. “Track” applies across that track's patterns. “Shared” affects multiple tracks or a common processor. A dash means unavailable.

### HOME and SEQ

| Page | What the knobs control | Recommendation |
|---|---|---|
| Arrange | Project tempo · project groove type · active pattern groove amount · scene assignment for selected track. MOD leaves K3 empty and uses K4 for its scene assignment. | Label the middle pair Groove type and Pat amt. Show T2 P1 under Amount. Keep the shortcut to Feel. |
| Song | Slot cursor · slot scene · slot bars · whole-song end action | Keep. Separate At end visually. On the append row scene and bars are inactive. |
| Steps | Scene pattern assignment or cue · current pattern length · speed scale · direction | While playing, K1 can say 1→2 while K2–4 still edit P1. Show “Editing P1” beside “Next P2”. Do the same on Arrange. |
| Steps on WEAVE | Scene's WEAVE pattern · pattern length or held event length · — · — | Fix the empty-event fallthrough above. Give the held state priority over scene edits. |
| Feel | Pattern groove amount · gate · rotate · lock ramp | On a kit, Rotate moves the selected sound. The other three are pattern settings. Label K3 with the sound. In SEL, the third row is Quant instead of Rotate. Name it Rec quant. |
| Euclid | Pulses · length · offset · velocity for one pattern, per sound on a kit | Good single target. Show sound and pattern together. Skip this page on auxiliary tracks where the handler rejects all four. |
| Lanes on MOD | Scene MOD pattern · lane length · lane scale · tapped step value or live target during recording | K2–3 also seed new lanes. Existing other lanes retain their timing. Show lane name and distinguish step number from live write. With no assignment only K1 works. With steps held only K4 edits them. |

### EDIT and ENV

| Page or variant | What the knobs control | Recommendation |
|---|---|---|
| Engine | Four engine parameters for a track, or the chosen drum model's first four for one sound | Keep dynamic labels. Pin the sound name when the black keys change it. |
| Sub variants | Engine extras, including Loop, Levels, Voices, Exciter and MIDI Engine 2. Kit Engine 2 is the same sound's next four parameters. | Keep the engine-specific order. Preserve it in lock editing. |
| Slices | Selected slice · start · fine start · view zoom | Separate selection and zoom from the two edits. A zoom turn should never be taken as an audio change. |
| Osc 2 | Knit interval · fine · wave · shape | Consistent track scope. Keep. |
| Mod / Ops / Morph / Grain | Engine-specific track parameters on Knit, Rayon, Tartan and Tulle | Use “Osc mod” on Knit to distinguish this from MOD lanes. Hide unused controls. |
| Notes | Mode · porta · bend · octave. MIDI puts volume in K4. | Keep octave in the same place across engines if changing the MIDI layout is acceptable. Otherwise show “MIDI vol” explicitly. |
| Output | Group · — · low cut · volume. MIDI has octave only on K1. | K1 assigns this track to a bus. Label it Bus. Distinguish instrument volume from Mix level. |
| Sound on kits | Model · random · pan · volume, all for one sound | Keep. Make this the reference for sound pan and volume. |
| Sends under kit EDIT | Sound FX I · sound FX II · — · — | Rename Sound sends. This and FX → Sends currently share a title but differ on K3–4. |
| COND Engine / Routing / Follow | Key · scale · link · snap. Routing uses black keys. Follow K1 chooses a source track. | Show “Follows T…” and “Routes to…” to distinguish input from recipients. Leave Routing knobless. |
| THROW and WEAVE Engine | K1 latch for the selected performance system | Label Throw latch and Weave latch. Distinguish WEAVE latch from ARP's per-track Weave. |
| FX auxiliary Engine / second page | Shared slot and return, then low cut · high cut · feed to FX II on FX I only | Keep these definitions aligned with GLO's FX lists. Normal navigation away from a Mix FX strip can return to the last instrument. Show that change. |
| Amp env / Envelope | Synth ADSR or engine-specific envelope. Kit attack · hold · decay · delay for one sound | Keep sound name visible. MIDI ENV redirects to Engine with a notice. |
| Filter | Synth cutoff · resonance · envelope · keytrack. Kit sound replaces K4 with drive. | Keep. Use Sound filter on kits. |
| Filter env | Synth ADSR or sound attack · decay · amount · —. Acid omits this page. | Make clear the kit amount is also Filter K3. |
| Kit filter | Whole-kit low cut · compression · drive · high cut | Keep separate. Preserve the existing all-sounds cue. Exclude from synth locks. |
| Mod env 1 and Mod env 2 | Track attack · decay · release · amount. Target, sustain and loop live in SEL. | Keep both identical. Show destination near Amount. Fix lock navigation. |

### FX, LFO and ARP

| Page | What the knobs control | Recommendation |
|---|---|---|
| Insert 1 and Insert 2 | Three effect parameters and wet mix on the instrument or whole kit | Keep the layout. Show the owner when an auxiliary selection uses the last instrument. |
| Sends under FX | Synth sends I/II · pan · level. On kits K1–2 send one sound, K3–4 pan and level the entire kit. | First label each pair, e.g. “Snare” and “Kit”. For a later layout change, make both kit Sends pages identical with only K1–2. Keep kit pan and level on Mix. Avoid silently changing K3–4 to sound controls. |
| Throws | K1 shared latch, keys fire group effects | Add “Shared” because the preceding FX pages are instrument edits. |
| LFO and LFO 2 | Track LFO type and parameters, then its extra parameters. The second page depends on type. | Rename Track LFO and More. “LFO 2” suggests an independent oscillator. Show the destination, especially for kits. |
| Players / Players 2 | Track player and first three settings, then additional settings by player type | Keep related pages adjacent. Weave currently intervenes before Players 2. |
| Hold / Players 3 | Arp hold and notes/chords, or Random octaves down/up | Keep descriptive names. Label the Random variant Octaves. |
| Weave under ARP | Source track · source pattern · rule · always or on WEAVE, stored on the destination track | Show “T2 takes T1 P3”. When From is off, K2 shows a dash but still changes the stored pattern. Disable it or display the remembered value. |

### GLO and settings

| Page | What the knobs control | Recommendation |
|---|---|---|
| Mix | Selected strip sends I/II · pan · level. Kits have only pan and level. FX strips have only K4 return. | Name the strip in the title. Suppress FX I/II captions on inactive kit knobs. Fix MOD entry. Keep Mix as the central place for whole-track balance. |
| FX I and FX II | Three shared effect parameters · shared return | Keep Return distinct from Mix and Send. Show “Shared FX I” even when auditioning a particular instrument. Fix SEL clear before any relabeling. |
| Master EQ | Low · mid · high · drive | Consistent master scope. Keep. |
| Master FX | Three effect controls · master wet mix | Keep. Match reset and automation behavior to this owner. |
| Master filter | Drum bus · melodic bus · whole mix · resonance | Keep the useful comparison. Pair the two buses and mark the mix explicitly. |
| Master out | Drum bus · melodic bus · compressor · pump | Keep the bus pair. Master level is in SEL. Rename to Buses / dynamics or expose Level prominently in the list. |
| Shared LFO | Shape · rate · amount · target. Pump uses source · depth · release after shape. Routing keys select tracks and kit sounds. | Title it Shared LFO and show a recipient count. Insert 1 reaches a whole kit even with one sound chosen. |
| Setup | Lights · clock · notes out · theme, exposed through settings lists | Distinguish current-project settings from new-project defaults. Changing New Quant does not change an open pattern. |
| Voices / Debug | Card voice monitor has no knob edits. Debug K1 selects cores on supported builds. | Keep monitor read-only and diagnostics separate. |

## Where holding a button changes the answer

**Held steps are the next design priority after unintended edits.** On a synth chord the strip displays the first note but Pitch transposes the whole chord. With several steps held the first supplies the display and turns apply relative changes across the selection. Show a range or “mixed” for differing values, plus the affected count. Label chord pitch Transpose.

On a kit, imagine a kick and hat on step 1 and only a kick on step 5. If the hat is selected, Velocity and Pitch can edit the hat on step 1 but fall back to step-wide data where the hat is absent. Chance skips a nonempty step without the selected sound. Length and second-page Nudge edit the step. The asymmetry follows kit_velocity, kit_pitch and step_knob in app/ui.c. This is a source finding. Test it with mixed selections before changing behavior.

I would make sound-specific turns skip missing sounds consistently, with “Hat · 1 of 2” visible. Keep step length and nudge step-wide, labeled Step len and Step time. Preserve the ability to edit an empty step intentionally. Tricks use two kind/value pairs. Locks should show the actual sound and destination even when the first held step selects a different sound automatically.

**Other modifiers**

- REC settings mix project Click, Count and Mode with pattern Quant. Keep the fast gesture. Label Quant with T/P and disable it without a valid pattern. When stopped and step-armed on eligible sound pages, REC instead edits cursor locks. During playback the same gesture can record motion. Always show Settings, Lock or Write while held.
- On Steps and Feel, holding a drum key changes K2 to the sound's cycle length. HOME + K1 seeks on eligible instrument pages in this pair. HOME + K2 allows fine pattern length on Steps. HOME + SELECT changes tempo and HOME + PRESETS changes scene. Keep the explicit Seek feedback as the model for other overrides.
- HOME + knob resets many sound and master parameters, but unsupported controls can ignore it or fall through to an ordinary turn, including shared LFO. Arrange uses HOME for fine tempo. Reserve unsupported resets and advertise deliberate exceptions. SEL + turn clears a lane across the pattern unless editing held locks. Show the exact target and extent before clearing.
- SELECT usually changes page, ALGORITHM usually changes track and PRESETS acts on the page. On Lanes, ALGORITHM traverses lanes. With a list open SELECT navigates, ALGORITHM changes values and PRESETS can select. The four physical knobs are normally ignored in lists. List rows can delegate to a different page's knob. In Kids mode only PRESETS changes the preview sound. Keep these modes distinct.
- MOD takeover, Learn, screen-reader announcements, MIDI page CCs 113–116 and the visible strip need the same target. Absolute page CCs use value mapping for recognized parameters and deltas otherwise. A first absolute value can therefore do nothing on a special control. Explain that behavior and test page changes with stationary hardware controls.

## Implementation order

1. Fix the reproduced writes with small guards and tests. Assert the intended destination changed and snapshot neighboring tracks, other patterns, the base sound and automation lanes to catch collateral edits.
2. Share a compact destination lookup among display, panel edits, resets, clear, Learn, MIDI and speech. It should return the owner, parameter or action, and valid operations for the current mode. Represent an unavailable target explicitly. Reuse the existing dynamic page lists for locks. Keep special value handling such as center detents, tempo precision and slice zoom.
3. Add one persistent owner label on single-target pages. Use local labels on mixed pages such as “Snare I / Snare II / Kit pan / Kit lvl”. Verify on the 240-pixel screen, large type and speech. Preserve familiar positions where labels suffice. Review a kit Sends layout change separately.
4. Test a kit with two overlapping sounds, a chord, a synth, MIDI, COND, THROW, both returns, WEAVE, MOD and a scene with no assignment. Repeat while stopped, cued, running, armed, recording and holding several steps. Verify undo and save/reload. Check on the physical instrument before release.

## Verification and reproduction

I built a standard host simulator and repeated the checks from an isolated source snapshot while the local checkout was changing. Of 16 existing scenarios, 10 passed unchanged (cursorlock, editpages, finepatlen, modknobs, modtiming, modview, nopat, recknob, scenesknob, weavetrack). Six failed unchanged. In temporary copies, drumlen, kitpages, kitsends and weavepage passed with an explicit T1 kit. pageknobs passed with a T2 Knit engine after project creation and a T1 kit before it. modtrack passed with a T1 kit and explicit slot 1 load after reboot. This demonstrates fixture sensitivity. It does not establish that startup or automatic restore matches older expectations. No existing tests were edited.

The following are independent simulator scripts. Run each with a fresh output directory using `app/build/host/loom_host SCRIPT OUTDIR` from the firmware root. They assert the observed behavior, including bugs. Reverse the unintended-write expectations for regression tests. The ENV example requires comparing the two captured screens.

### Shared return clear

```text
wait 300
track 2
lock 2 1 1 cmix 50
expect lane 2 1 cmix 1
tap GLO
turn SELECT 1
expect page FX_I
press SEL
turn K4 1
release SEL
expect lane 2 1 cmix 0
```

### MOD and recording quantization

```text
wait 300
tap SEQ
spin ALGO 11
expect trk 14
expect page Lanes
expect patquant 0
press REC
turn K3 7
release REC
expect patquant 7
```

### MOD and Mix

```text
wait 300
tap SEQ
spin ALGO 11
expect trk 14
tap GLO
expect page Mix
expect trk 14
param 1 level 80
turn K4 1
expect par1.level 81
```

### No assigned pattern

```text
wait 300
tap HOME
expect page Arrange
turn K4 -1
expect spat1.1 256
press REC
turn K3 7
release REC
turn K4 1
expect patquant 7
```

### Empty WEAVE event

```text
wait 300
tap SEQ
spin ALGO 10
expect trk 13
expect knobnum2 16
key w0 down
expect knobnum2 1
turn K2 1
key w0 up
expect knobnum2 32
```

### Panel cursor lock

```text
wait 300
spin ALGO 1
notes 2 1 3 4 100 60
param 2 cut 30
tap ENV
turn SELECT 1
tap REC
press REC
turn K1 1
release REC
expect par2.cut 30
expect lock 2 1 4 cut 31
```

### MIDI cursor comparison

```text
wait 300
spin ALGO 1
notes 2 1 3 4 100 60
param 2 cut 30
tap ENV
turn SELECT 1
tap REC
press REC
midi BF 71 40
wait 40
release REC
expect par2.cut 64
expect lane 2 1 cut 0
```

### ENV page order

```text
wait 300
track 2
knob 2 engine knit
tap SEQ
key w0 down
tap ENV
turn SELECT 3
wait 80
shot held.png
key w0 up
tap ENV
turn SELECT 3
wait 80
shot normal.png
```

### Kit sends and Mix

```text
wait 300
knob 1 engine kit
tapkey b1
tap FX
turn SELECT 2
expect knobs d2.send1 d2.send2 pan level
param 1 level 80
turn K4 1
expect par1.level 81
tap GLO
expect knobs - - pan level
```
