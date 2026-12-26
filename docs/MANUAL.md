# LOOM-8 manual

LOOM-8 turns your M-VAVE FM-1 into a pocket groovebox with eight tracks.

A track can play a synth, a sample, a chopped-up break, a drum kit, or another instrument over MIDI. You write short patterns, then make them move: give a step a trick, let the conductor take the band through some chords, weave two patterns together, and throw effects over the top. When you have a few scenes you like, put them in order and you have a song.

To see it played first, watch the [LOOM-8 video](https://www.youtube.com/watch?v=d84QXnfulRE).

- [Quick start](#quick-start)
- [The basics](#the-basics)
- [Kids Mode](#kids-mode)
- [Steps](#steps)
- [Recording](#recording)
- [Sounds](#sounds)
- [The synth engines](#the-synth-engines)
- [Drums](#drums)
- [Samples](#samples)
- [Effects](#effects)
- [Players](#players)
- [The conductor](#the-conductor)
- [Weave](#weave)
- [Throws](#throws)
- [Scenes and the song](#scenes-and-the-song)
- [The CLIPS audio kit](#the-clips-audio-kit)
- [The MOD track](#the-mod-track)
- [Mix and master](#mix-and-master)
- [Saving](#saving)
- [Export a song](#export-a-song)
- [Connect other gear](#connect-other-gear)
- [LOOM-8 SD](#loom-8-sd)
- [Cheat sheet](#cheat-sheet)
- [Troubleshooting](#troubleshooting)
- [Screen reader](#screen-reader)
- [Credits](#credits)

## Quick start

This takes about ten minutes and starts from an empty project.

<!-- panel -->

The manual and the FM-1's screen name the keys as on a piano, whatever color yours are. The white keys are the 16 in the bottom row, and the black keys are the 11 in the top row. The manual counts both from the left, so white key 1 is the first key in the bottom row. On the Steps page, the white keys are the steps of the bar.

### 1. Write a beat

On a fresh project, turn **ALGORITHM** to T3, the Loom drum kit. If you’re not already on Steps, press **SEQ**.

Press black key 1 to choose the kick, then white keys 1, 5, 9 and 13. Press black key 2 for the snare, then white keys 5 and 13. Press black key 3 for the hat, then every other white key. Press **PLAY**.

```steps
#       1... 5... 9... 13..
kick    x... x... x... x...
snare   .... x... .... x...
hat     x.x. x.x. x.x. x.x.
```

### 2. Add a bass line

Turn **ALGORITHM** back one click to T2. Press **EDIT**, hold **EDIT** and turn **ALGORITHM** to knit. Choose a bass sound with **PRESETS**, then press **SEQ**. Hold **SEQ** and play a low note. While you hold **SEQ**, the keys play notes, and LOOM-8 remembers the last one. Let go, and press white keys 1, 4, 7 and 11 to write that note. Then hold **SEQ**, play another note, let go and press white key 14.

```steps
#     1... 5... 9... 13..
T2    C . . C . . C . . . C . . A . .
```

Press **EDIT** and turn **KNOB 1** to change the sound while it plays.

### 3. Give a step a trick

Press **SEQ** to go back to the steps. Hold white key 7 and press **ARP**. Turn **KNOB 1** to ratchet and **KNOB 2** to 3, then let go. Step 7 now plays three quick notes.

Next, hold white key 1, press **ARP** and turn **KNOB 1** to cycle step. Step 1 now plays only every other time around.

```steps
#              1... 5... 9... 13..
T2 first time  . . . C . . xxx . . . C . . A . .
T2 next time   C . . C . . xxx . . . C . . A . .
```

### 4. Write one chord

Turn **ALGORITHM** to T4. Press **EDIT** and turn **PRESETS** until you find a pad you like, then press **SEQ**. Hold **SEQ** and play C, E and G together, which are white keys 5, 7 and 9. Let go and press white key 1. To make the chord last the whole bar, hold white key 1 and press white key 16.

### 5. Let the conductor move it

Turn **ALGORITHM** past T8 to COND. This is the conductor, which tells the other tracks what chord to play. Each of its steps lasts a beat, so its 16 steps are four bars.

Write a chord at the start of each bar. Hold **SEQ** and play the three keys, let go, then press the step.

| Step | Chord | White keys |
| --- | --- | --- |
| 1 | C | 5, 7, 9 |
| 5 | A minor | 3, 5, 7 |
| 9 | F | 1, 3, 5 |
| 13 | G | 2, 4, 6 |

Press **PLAY** twice to start again from the top. The bass and the pad follow the chords, though you only wrote one bar for each of them.

```notes
            C         | Am        | F         | G
T4 plays    C4 E4 G4  | A3 C4 E4  | F3 A3 C4  | G3 B3 D4
```

### 6. Throw an effect

Press **FX** and turn **SELECT** three clicks to Throws. Hold white key 2 to stutter the drums, or white key 5 for a drum build. Let go and the beat comes back. The right half of the keyboard does the same to the other tracks.

### 7. Make a second scene

Press **HOME** for the Arrange page. White key 1 is the scene you've been playing. Press white key 2 to copy it to a new scene, which starts at the next bar.

Now change something in it. Press black key 3 to take out the drums, for example. Press white keys 1 and 2 to go back and forth between the two scenes.

<img src="img/screen-arrange.png" width="240" alt="The Arrange page with scene 2 playing: each track's pattern and playhead, and knobs for tempo, groove, groove amount and the track's pattern" title="Two scenes on Arrange">

### 8. Save it

Press **SAVE**. That's a song started.

From here, try [chance and cycles](#chance-and-cycles) to keep a loop from repeating exactly, [Euclid](#euclid) for rhythms you wouldn't have played, or [weaving](#weave) two patterns into a third. To find out what a button does, hold it for a second.

## The basics

### Tracks, patterns and scenes

LOOM-8 has eight tracks, T1 to T8. Each one has a sound and eight patterns, P1 to P8. Turn **ALGORITHM** on almost any page to choose the track you're working on.

A scene says which pattern each track plays, which tracks are silent, and what key you're in. There are 32 scenes, and a song plays them in the order you choose.

```flow
Build up   steps > pattern > scene > song
```

After T8 come COND, C (the [CLIPS audio kit](#the-clips-audio-kit) on standard LOOM-8), THROW, WEAVE and MOD. COND is [the conductor](#the-conductor), THROW records [throws](#throws), WEAVE brings in [weaves](#weave), and MOD [moves knobs](#the-mod-track) over many bars.

### The buttons

Each button opens a group of pages, and you turn **SELECT** to go through them. The dots on the right of the screen show which page you're on.

| Button | Pages |
| --- | --- |
| **SEQ** | The pattern's steps, then Feel and Euclid |
| **EDIT** | The sound: the engine's knobs, then how the notes play and the output |
| **ENV** | The envelopes and the filter |
| **LFO** | The track's LFO |
| **FX** | The track's two effects, its sends and the throws |
| **ARP** | The arp and other players, then Weave |
| **HOME** | Arrange, then Song. Press again for Reference when Sketchbook has a song loaded over USB |
| **GLO** | The mixer, the send effects and the master |

Each button opens the page you last used under it. Press it again for its first page. **HOME** always opens Arrange.

**KNOB 1** to **KNOB 4** change the four values along the bottom of the screen. **PRESETS** steps through whatever the page is about, such as sounds, effects or patterns. **OCT−** and **OCT+** move the keys an octave, except on Steps, where they show the next bar.

Hold **HOME** and turn a knob to put it back to its default. This works for sounds, effects and the mix. On a **SEL** list, hold **HOME** and turn **ALGORITHM** to do the same for the row you're on.

Hold any button except **HOME** for a second to see a card that explains it. To turn these cards off, press **GLO**, then **SEL**.
Open **Settings → Screen → Help cards** and turn **ALGORITHM** left to **off**. Turn it right to bring the cards back.
Button shortcuts, the hints at the bottom of the screen and confirmation prompts still work with the cards off.

### The screen

<img src="img/screen-beat-playing.png" width="240" alt="Steps on T1 while a beat plays: the header, the sound a key press writes, sixteen cells, the line naming the track, pattern and scene, four knobs and two lines of hints" title="Steps, with a beat playing">

The top line names the track and the page, then the scene and the tempo. It says "unsaved" when you have changes to save. The line above the knobs tells you where you are, such as "T3 knit › P2 › S1". The two lines at the bottom always say what the controls do on this page.

Every track has its own color, and pages for the whole project share one more. What's playing right now is bright, and white outlines show what you're touching. Red means recording, or a value that's locked to a step.

Messages cover the top line for a moment. If a message ends in a question, press **SEL** for yes or **HOME** for no.

### The SEL list

Press **SEL** on any page for a list of everything else you can do there. Turn **SELECT** to choose a row.

- Rows with ↵ do something. Press **SEL** to do it. If the row shows a value, turn **ALGORITHM** to choose it first.
- Rows with ◂▸ are settings with other values. Turn **ALGORITHM** to change one, and press **HOME** when you're done.
- Rows with a small switch are on or off. Press **SEL** to switch, or turn **ALGORITHM**.
- Rows with → open another list. Press **SEL** to go in and **HOME** to come back.

If a row is dim, you can't use it right now, and it says why. The list opens on the row you used last.

### Undo

Hold **HOME** and press **REC** to undo your last change. Hold **HOME** and press **PLAY** to redo it. There is one step of undo.

### Stop the sound

Hold **SEL** and press **PLAY** to silence every note at once. The song keeps running, and echoes fade by themselves.

## Kids Mode

This optional game requires firmware built with `LOOM_KIDS=1`. Standard builds leave the game off and do not intercept its button chord.

Hold **FX + ARP** together on the FM-1 for **three seconds**, then release both. Start from a normal page
with no other keys held and no list or prompt open. Playback and recording stop. To unlock, repeat the same
hold and release both buttons. A single long hold can’t toggle twice. The lock survives a normal power cycle.
Save any work you want to keep before handing the FM-1 over. Entering the game doesn’t save your project.

Tap the lit white keys in any order. The [SMC-PAD](SMC-PAD.md) mirrors the same row on Cyan. For example,
the sixth white key and pad 6 are one target. Tap either to play a note and clear both lights. The screen
shows how many targets are left. Connecting or disconnecting the pad doesn’t change the round.

Clear the last target to light every key and pad and hear a singing bowl. The next board appears after a
short glow. Boards grow from three to eight targets. There’s no timer or penalty.

Turn **PRESETS** to hear and select a sound for both players: piano, upright piano, strings, flute, brass
or singing bowl. The screen shows the selection. Turning the knob doesn’t clear a target or change the
project. The game starts on piano each time you enter or restart. If a sample is unavailable,
you’ll hear a soft tone instead.

Unlit keys, normal shortcuts, editing knobs and MIDI controls don’t operate LOOM while locked.
**MASTER** still controls the volume. Start low. The lock doesn’t disable power, firmware recovery or
the pad’s own local controls. If the display says **STILL LOCKED**, release both buttons and try the hold
again. LOOM only changes the lock when it can save the setting.

## Steps

Press **SEQ** to write a track's patterns. The 16 cells are one page, and the white keys are those cells. With playback stopped, press **OCT+** and **OCT−** to move through a longer pattern.

During playback the page follows the selected track, including when it wraps to step 1. A drum with its own length, a clip, a WEAVE pattern and a MOD lane each follow their own playhead. Hold a step to keep editing its page. The page also stays put briefly while you turn a knob.

### Write notes

Hold **SEQ** and play the note or chord you want. Let go, and press white keys to write it on those steps. Press a step again to clear it. The line above the cells shows what a press will write. If you write past the end of the pattern, the pattern grows to fit.

- **Press SEL → step entry** to set velocity for this project's grid taps, red-cursor step recording and held-step entry. Turn **SELECT** to pick a row and **ALGORITHM** to change it. Live recording and notes already written stay as they are.
  - **VELOCITY → Played** (default) uses your MIDI key or pad strike. A chord takes its first note's velocity. Drum hits can have different velocities on the same step. A white-key tap recalls the remembered chord's velocity. Without strike data, a new step uses 100.
  - **VELOCITY → Fixed** uses **FIXED VEL** (1–127, initially 100). You can adjust this number while in Played without switching modes.

On a drum track, press a black key to choose the sound, then press white keys.

To play along without writing anything, tap **SEQ**. The keys now play the track while the steps stay on screen, and **SEQ** blinks. Tap it again to go back to writing steps.

**Try it, then write it.** While the song is stopped, free play shows the red cursor, placed after the last step written. Play a chord on the keys or a MIDI keyboard, as many times as you like. Nothing is written. When one is right, tap **REC**. The last chord you played (held or let go) replaces the cursor step at the Step Entry velocity, and the cursor moves on. Free play stays on, so you can try the next chord. On a drum track the sounds you last played together are written. To rest on a step, hold **REC** and tap **OCT+**. Hold **REC** and tap **OCT−** to go back; the next chord replaces that step. **OCT** alone still moves the keyboard. **REC** says NOTHING PLAYED until you have played a chord since free play started or the track changed. To record each note as you play it, turn free play off and tap **REC**, as in Step by step below. Starting the song hides the cursor, and **REC** records live as usual.

### Edit a step

Hold a step's white key, and the four knobs change that step.

| Knob | What it sets |
| --- | --- |
| **KNOB 1** | Velocity |
| **KNOB 2** | Length, in steps |
| **KNOB 3** | [Chance](#chance-and-cycles) |
| **KNOB 4** | Pitch. A chord moves together |

Turn **SELECT** while you hold the step for NUDGE, which plays it up to half a step early or late.

You can do more while you hold a step:

- Press a later white key to stretch the note to that step. A line under the cells shows how far it reaches.
- Press **OCT−** or **OCT+** to move the step left or right.
- Press a black key on a drum track to add another sound, or take it off.
- Tap **SEQ** to replace its notes. Play the new chord, then tap **SEQ** again.
- Press **SEL** to see its notes, remove one, clear the step, or copy it. To paste, hold another step, press **SEL** and choose PASTE STEP.

To edit several steps at once, hold the first one, press the others, and turn a knob.

Each sound on a drum step has its own velocity, chance, pitch and tricks. Choose the sound with its black key before you hold the step, or turn **PRESETS** while you hold it.

### Find a step by ear

Press **SEQ** and choose a track. On **Steps** or **Feel**, hold **HOME** and tap **SEL** to pause in place. Repeat to resume. A plain **PLAY** while running still stops. On C1–C11 these gestures work on **Trim** too. Use Sketchbook 0.29 and standard firmware Build 29 or later for the clip audio.

1. Hold **HOME** and turn **KNOB 1**. Each click moves one step. During playback the music keeps going. To listen one step at a time, stop with **PLAY** first.
2. While stopped, hold **HOME** and tap any white key to hear that step on the displayed bar. Tap it again to repeat it. The bright key marks where you landed.
3. Release **HOME** before editing or pressing **PLAY**. Hold the step to edit it as usual, or press **PLAY** to start there. To clear the cue without playing, hold **HOME** and tap **SEQ**. **HOME** + **PLAY** is still redo.

You hear the notes, chords and drums that start together on unmuted internal tracks. With Sketchbook connected you also hear up to 180 ms from the matching position in each unmuted clip. The preview ignores timing offsets and lasts up to 200 ms. Rests and held notes don't retrigger. A fast turn plays the step you land on. Previewing doesn't write notes, change their timing or send notes to external instruments.

Seeking stops at the pattern edges. It's unavailable while recording or armed, following an external clock, or playing a song or change loop. With **HOME** released, **KNOB 1** selects the pattern on instrument Steps and sets groove on instrument Feel. On C1–C11, it selects the same pattern on Steps and Feel and moves the trim start on EDIT.

### Copy and change a pattern

With no step held, the knobs change the whole pattern.

| Knob | What it sets |
| --- | --- |
| **KNOB 1** PATTERN | Which of the track's eight patterns plays. While you're playing, the change waits for the next bar. Below 1 is "-", and the track is silent in this scene |
| **KNOB 2** PAT LEN | The length, up to 256 steps. Hold **HOME** to change it one step per click, even above 64. This also works on MOD's Lanes page. |
| **KNOB 3** SCALE | How long a step lasts, in sixteenths. At 4, a step is a beat, and at 1/2 it's a 32nd. Hold **HOME** to adjust in single sixteenths |
| **KNOB 4** PLAY DIR | Forward, reverse, ping-pong or random |

Here is a four-step pattern in each direction:

```steps
#          1 . . . 5 . . . 9 . . .
forward    1 2 3 4 1 2 3 4 1 2 3 4
reverse    4 3 2 1 4 3 2 1 4 3 2 1
ping-pong  1 2 3 4 3 2 1 2 3 4 3 2
random     3 1 4 4 2 1 3 2 4 1 1 3
```

Press **SEL** for what you can do to the pattern.

- COPY TO EMPTY is the quickest way to make a variation. It copies the pattern to the track's first empty one and switches to it.
- COPY PATTERN and PASTE take it to another pattern or track. A kit's steps only paste onto a kit.
- DOUBLE PATTERN repeats the pattern, so you can change the second half.
- ROTATE slides every step left or right, and SHIFT NOTES moves every note up or down. Turn **ALGORITHM** to choose how far, then press **SEL**.
- CLEAR removes the notes, the locks, or both. On a drum track, the row below it clears only the sound you've chosen.
- LOOP BAR plays only the bar you're looking at, over and over, while you edit it. The other tracks play on. **OCT−** and **OCT+** take the loop to another bar. Choose LOOP BAR again to hear the whole pattern: it comes back in step with the other tracks.
- Further down, you can copy, paste, clear, duplicate or delete the bar you're looking at.

To move the whole pattern an octave, hold **SEQ** and press **OCT−** or **OCT+**.

All the patterns in a project share room for 320 bars. If it runs out, the screen says NO ROOM.

### Chance and cycles

Hold a step and turn **KNOB 3** to decide how often it plays. First come the percentages, from 1 to 99. Keep turning for the cycles, such as 1:2, which plays the first of every two times around.

Here is the same step with five different settings, over eight times around the pattern:

```steps
#      1 2 3 4 5 6 7 8
1:2    x . x . x . x .
2:2    . x . x . x . x
1:4    x . . . x . . .
3:4    . . x . . . x .
50 %   x x . x . . x .
```

A cycle counts times around the pattern, not bars. On a four-bar pattern, 1:4 plays once every 16 bars.

### Fills

Turn **KNOB 3** past the cycles for three settings that listen for a scene change. Use them to write a fill that plays only when it's needed.

| Setting | When the step plays |
| --- | --- |
| FILL | In the bar before the scene changes |
| LAST | The last time around the pattern before the scene changes |
| NOT FILL | In every bar except the one before the scene changes |

In this example the kick's steps are set to NOT FILL and the snare roll's steps to FILL. Each cell is a beat, and the scene changes after bar 4.

```steps
#      1 . . .  | 2 . . .  | 3 . . .  | 4 . . .
kick   x x x x  | x x x x  | x x x x  | . . . .
snare  . x . x  | . x . x  | . x . x  | xx xx xxx xxx
```

FILL and LAST also come in 75, 50 and 25 percent versions, so the fill isn't the same each time. A change is the song moving on to a different scene, or a scene you've cued on Arrange.

### Tricks

A trick is something a step does when it plays. Hold the step, press **ARP**, and choose one with **KNOB 1**. Set its value with **KNOB 2**. **KNOB 3** and **KNOB 4** give the step a second trick.

```steps
#        1 2 3 4 5 6 7 8
plain    x . . . . . . .
pulse 4  x x x x x . . .
hold 4   x - - - - . . .
ratchet  xxx . . . . . . .
```

| Trick | What the step does |
| --- | --- |
| pulse | Plays again on the next steps |
| hold | Keeps sounding over the next steps |
| ratchet | Plays several quick notes inside the step |
| velocity | Plays at a set velocity |
| ramp up, ramp down | Plays the next note of the scale each time around |
| random | Plays a different note of the scale each time around |
| glide | Slides into the note from the one before |
| bend | Bends the pitch up, down or around |
| tonality | Follows the conductor in its own way, or ignores it |
| jump | Moves the playhead to another step |
| cycle lock | Uses the step's locks only every few times around |
| cycle trick | Plays the step's other trick only every few times around |
| cycle step | Plays the step only every few times around |
| flam | Plays a soft hit just before the main one |

Pulse and hold cover the steps that follow, and the pattern carries on in time after them. On a drum track they only cover the same sound, so the hats keep going under a pulsed kick. The ramps, random, glide and tonality change notes, so they do nothing on a drum track.

Try jump set to "fwd or back" on one step to make a pattern wander. Or put ramp up on step 1, and a short loop turns into a melody:

```steps
#          1 . . . 5 . . . 9 . . .
T2 pass 1  C . . G . . G . . . G .
T2 pass 2  D . . G . . G . . . G .
T2 pass 3  E . . G . . G . . . G .
```

A trick can have its own chance. While you hold the step with its tricks open, turn **SELECT** to Chances. On a synth track, one more page lets the step play through an arp or another [player](#players) of its own.

### Reusing patterns

Use Sketchbook to save a melodic phrase or drum sequence and send it to another project. The receiving track keeps its sound. The Steps and MOD menus no longer offer local Favorites. Existing library entries, including MOD movements, stay in device backups; the update does not erase them or change the MOD lanes in your projects.

### Locks

A lock gives a step its own value for a knob. Use one to open the filter on a single note, or to send one snare to the reverb.

Hold a step, press **EDIT**, **ENV**, **LFO** or **FX**, and turn a knob. The locked value shows in red. It lasts until the next step that plays.

```steps
#       1 . . . 5 . . . 9 . . . 13 . . .
T2      C . . C . . C . . . C . . A . .
cutoff  20 . . 20 . . 85 . . . 20 . . 60 . .
```

To clear a lock, hold the step, hold **SEL** and turn the knob. Without a step held, this clears the knob's locks in the whole pattern. To record locks, hold **REC** and turn a knob while the pattern plays.

### Feel

Turn **SELECT** once on Steps for Feel.

- GROOVE sets how much of the project's groove this track gets. You choose the groove on [Arrange](#tempo-and-groove).
- GATE sets how long notes are when you haven't given them a length. It starts at half a step.
- ROTATE slides the pattern around. On a drum track it slides only the sound you've chosen.
- RAMP turns the steps' locks into smooth movement from one to the next.

### Euclid

Euclid spreads a number of hits as evenly as it can over a number of steps. It's a quick way to find rhythms. Turn **SELECT** twice on Steps to open it, set **KNOB 1** (PULSES) to how many hits you want and **KNOB 2** (LENGTH) to how many steps they're spread over.

Here the hat plays 5 pulses over 8 steps against a plain kick. Euclid's hits are drawn as outlines, here and on the FM-1.

```steps
#      1... 5... 9... 13..
kick   x... x... x... x...
hat    o.o. oo.o o.o. oo.o
```

<img src="img/screen-euclid.png" width="240" alt="The Euclid page with the hat chosen: 5 of 8, with pulses on steps 1, 3, 5, 6 and 8" title="Euclid">

Set LENGTH to 7, and the hat no longer fits the bar. It starts in a different place each time, and lines up with the kick again after seven bars.

```steps
#      1... 5... 9... 13.. | 1... 5... 9... 13..
kick   x... x... x... x... | x... x... x... x...
hat    o.oo .ooo .oo. ooo. | oo.o oo.o o.oo o.oo
```

**KNOB 3** (OFFSET) starts the rhythm later, and **KNOB 4** (VELOCITY) sets how hard it plays. At "pattern", LENGTH follows the pattern. Turn PULSES to 0 to switch Euclid off.

Every drum sound has its own Euclid, so you can give the hat 5 over 8 and the shaker 7 over 16. Press a black key to choose the sound. On a synth track, Euclid plays the last note you played on this page.

Your own steps keep playing alongside, and they win where both land on the same step. Euclid never changes what you wrote.

### Give a drum its own length

On a drum track, hold a sound's black key and turn **KNOB 2**. Here the kick goes around in 16 steps and the hat in 12, so the two drift apart and meet again every three bars.

```steps
#      1... 5... 9... 13.. | 1... 5... 9... 13..
kick   x... x... x... x... | x... x... x... x...
hat    x... .x.. x... x... | .x.. x... x... .x..
```

Turn it all the way up to PAT to follow the pattern's length again. A sound can't be longer than its pattern.

## Recording

### Live

Hold **REC** and press **PLAY**. The pattern starts from step 1, and what you play is written onto its steps. Press **PLAY** to stop.

If the pattern is already playing, tap **REC** to start recording and tap it again to stop. To record only for a moment, hold **REC** while you play.

While you record, the knobs you turn on a sound page are recorded too, as locks on the steps.

### Step by step

With the song stopped, tap **REC** on Steps. A red cursor shows where the next note goes. Play a note or chord to write it. On a melodic track, keep it held and tap **OCT+** to tie it through the next step without writing another attack. Tap again for each extra step. Release the last key to move to the next entry.

With no key held, press **OCT+** to skip a step or **OCT−** to go back. Hold **REC** while you press them to clear a step as well. Tap **REC** to finish.

To tie a melodic note or chord, hold the keys and tap **OCT+** once per extra step. This extends the original note without retriggering it or erasing later steps.

To write a lock at the red step-record cursor, tap **REC** while stopped to enter step record. On a track’s sound page, hold **REC** and turn the knob. The value is written on the cursor step without adding a note, advancing the cursor, or changing the knob’s normal value. On Steps, holding **REC** still shows the recording settings. Jogging while stopped without entering step record does not enable cursor locks.

### The record settings

A new project starts at **120 BPM**, with **CLICK = rec only** (silent on ordinary playback), **QUANT = 100%** and notes half a step long on every pattern. Opening a saved project restores its own settings.

On an instrument track, hold **REC** while stopped to change how recording works. During playback, holding **REC** on that track records instead. For audio, see [Sing with the backing tracks](#sing-with-the-backing-tracks).

| Knob | What it sets |
| --- | --- |
| CLICK | The metronome: off, count only, only while recording, or on. Count only clicks through the count-in and stops when recording starts. If COUNT is off, choosing it sets COUNT to 1 bar |
| COUNT | One or two bars to count you in, or "first note", which waits for you to play. With a pickup, the last count bar stops where the pickup begins |
| QUANT | How far your notes are pulled onto the steps |
| MODE | Auto, overdub, replace or extend |

On auto, an empty pattern grows by a bar at a time as you play, and a pattern with notes keeps its length. Overdub always keeps the length and adds notes. Replace clears the steps you record over, and extend always lets the pattern grow.

## Sounds

### Choose a sound

Press **EDIT** to see a track's sound, and turn **PRESETS** to go through the presets. The message tells you what each one is for, such as "BASS 3/11".

What makes the sound is called an engine, and every track can use any of them. To change it, hold **EDIT** and turn **ALGORITHM**. You can also press **SEL** and use the ENGINE row.

LOOM-8 has nine synth engines (knit, rayon, jacquard, bellows, tartan, cane, lace, voile and acid), three that play samples (sample, slice and tulle), a drum kit, and midi for playing other instruments. 176 presets come with it.

The **SEL** list on the sound pages has the rest:

- PRESET steps through the presets of every engine, so it can change the engine too.
- SAVE AS PRESET keeps your sound in one of 64 places, U1 to U64. The first 16 have a shortcut: hold **SAVE** and press a white key. Your presets come after the factory ones when you turn **PRESETS**.
- COPY SOUND and PASTE SOUND put the same sound on another track.
- RANDOMIZE SOUND changes the main knobs, the filter and the amp envelope at random.
- RESET SOUND goes back to the engine's plain sound.
- FOLLOWS CONDUCTOR sets [how the track follows the chords](#how-a-track-follows).

<img src="img/screen-engine-knit.png" width="240" alt="Knit's page: the wave, drawn, and the knobs wave, detune, voices and width" title="Knit"> <img src="img/screen-engine-rayon.png" width="240" alt="Rayon's page: one operator circling another, and the knobs bright, ratio, edge and tine" title="Rayon"> <img src="img/screen-engine-lace.png" width="240" alt="Lace's page: the thing that rings and what strikes it, and the knobs material, bright, damp and position" title="Lace">

The picture on each engine's page moves with the knobs, and with the sound while it plays.

### How notes play

After the engine's own pages, every synth has two more under **EDIT**.

Notes sets how the keys behave. In poly, notes overlap. In mono there's one at a time. Legato lets a joined note continue without a new attack, and retrig starts every note from zero. The other knobs are portamento, the pitch bend range and the octave.

Output has the track's volume and a low cut, which thins out a pad or a stab so it leaves room for the bass. GROUP puts the track with the drums or the melodic tracks. That decides which [throws](#throws) and which [master filter](#the-master) it goes through.

LOOM-8 plays up to 16 synth notes at once. Simple sounds can play eight on one track, and heavy ones fewer. When you go past the limit, the quietest or oldest note gives way.

### Envelopes and the filter

Press **ENV** and turn **SELECT** to go through the pages.

| Page | What it does |
| --- | --- |
| Amp Env | Attack, decay, sustain and release of the volume |
| Filter | Cutoff, resonance, how far the envelope moves the cutoff, and key tracking. Turn **PRESETS** to choose the type |
| Filter Env | The filter's own attack, decay, sustain and release |
| Mod Env 1, Mod Env 2 | Two more envelopes, each for any knob you like |

The filter types are lp24, ladder, lp12, hp12, bp12 and off.

To use a mod envelope, press **SEL**, choose MOD ENV 1 under "knobs", and set TARGET to the knob you want it to move. Then turn AMOUNT to the right to push that knob up on each note, or to the left to pull it down. Use one to sweep a wavetable on every note, or to start a pluck with a blip in pitch. SUSTAIN and LOOP are in the same list.

### The LFO

Press **LFO** and turn **KNOB 1** to choose a type. Its last knobs are on the second page.

| Type | What it's for |
| --- | --- |
| wave | A steady wave on any knob. Its shapes are square, sine, ramp, saw and random |
| wobble | Vibrato and tremolo |
| drift | Slow, random movement |
| pump | Ducks the track each time another one plays |

Turn the rate to the left for speeds in time with the song, and to the right for a speed in Hz. Choose what moves with TARGET. It turns through every knob the LFO can reach: pitch, volume and pan, then the engine, the filter, the envelope and the two inserts. To see them all in a list, press **SEL**, go to TARGET and press **SEL** again.

Turn START on the second page to choose whether the LFO starts again on each note or runs free.

On both LFO pages the shape stays still. The gold ball in the middle moves up and down at the LFO's rate. For random and drift, the line shows an example and the ball follows the actual values. Pump shows the recent ducking instead.

<img src="img/screen-lfo.png" width="240" alt="LFO: a gold ball shows the current value of a wave LFO at 1/4 moving the filter cutoff" title="The LFO page">

To duck a bass under the kick, set the type to pump and SOURCE to kicks. It then listens only to the kick drum. If you choose a whole track as the source, every sound on it counts.

When an LFO or an envelope moves a knob, a small tick on that knob's bar shows where it is now.

## The synth engines

### Knit

Knit is the everyday synth, good for basses, brass, strings, stabs and pads. It stacks up to seven copies of one wave, with a second oscillator beside them.

| Page | Knobs |
| --- | --- |
| Engine | WAVE goes from a saw through a square to a thin pulse. DETUNE spreads the copies in pitch, VOICES sets how many there are, and WIDTH spreads them left and right |
| Osc 2 | INTERVAL and FINE tune the second oscillator. WAVE and SHAPE set its sound. At "same", it copies the first one |
| Mod | SYNC, SWEEP and CROSS let the two oscillators affect each other, for sync leads and metallic tones. SUB chooses the sub's wave |
| Levels | The volume of osc 2, the sub and some noise. ANALOG adds drift and a little dirt |

Osc 2 and the sub are silent until you turn them up on Levels. For a classic two-oscillator sound, turn up osc 2, leave its interval at 0 and add a little detune.

### Rayon

Rayon is an FM synth for electric pianos, bells, mallets and hard basses.

| Page | Knobs |
| --- | --- |
| Engine | BRIGHT sets how much FM you hear, and RATIO sets its character, from soft to bell-like. EDGE makes it harsher. TINE adds the click at the start of a struck note |
| Sub | FM DECAY sets how fast the brightness falls, FM HOLD how much stays, and KEYSCALE makes high notes softer |
| Ops | OPS adds a second pair of operators. On "stack" they make the sound denser, for growls and metal. On "layer" they play beside the first pair. The other knobs set their ratio, depth and feedback |

### Jacquard

Jacquard plays wavetables. TABLE chooses one of nine, SCAN moves through it, BEND reshapes the wave, and RIPPLE wobbles it, slowly or very fast. Put an LFO or a mod envelope on SCAN to keep the sound moving.

You can add wavetables of your own from Serum, Vital or a single-cycle WAV. On [the samples page](https://charlesvestal.github.io/fm1-loom/samples/), press Add wavetables, then Send. They follow the nine as U1 to U16.

### Bellows

Bellows is an organ. STOPS chooses one of eight registrations, PEDAL adds the low pipes, ROTOR sets how much the speaker swirls, and RATE sets how fast it turns.

### Tartan

Tartan plays a four-note chord from every key, so one finger gives you stabs and pads. It's the engine from Chordism.

| Page | Knobs |
| --- | --- |
| Engine | CHORD chooses the chord. SPREAD moves the notes apart or together, ROTATE swaps which voice plays which note, and DETUNE loosens the tuning |
| Voices | WAVES sets the waves of the four voices, and SHAPE changes them. WIDTH spreads them left and right, and FM adds bells and metal |
| Morph | MORPH and AMOUNT set how loud each voice is. PAN places them, and SWAY keeps them moving |

The last two chords in the list follow the conductor. With "in key", each key plays the chord that belongs there in the scale. With "cond", every key plays the conductor's chord of the moment, starting from the note you press.

A tartan track plays two chords at a time.

### Cane

Cane models instruments from their parts. MODEL chooses pluck, bow, reed, flute, bell or drum. DAMP makes any of them darker. The other two knobs depend on the model.

| Model | TIMBRE | COLOR |
| --- | --- | --- |
| pluck | How long the string rings | How full the pluck is |
| bow | How hard the bow presses | Where it crosses the string |
| reed | How steady the breath is | The tone of the body |
| flute | From breathy to clean | How hard it's blown |
| bell | How long it rings | How far apart the overtones are |
| drum | How long it rings | From tone to rattle |

Cane can play five notes at once.

### Lace

Lace is a resonator. Something strikes, blows or bows an object, and the object rings. Use it for mallets, bells, singing bowls, plucked strings, glass and gongs.

| Page | Knobs |
| --- | --- |
| Engine | MATERIAL is what rings: bar, marimba, church, glass, plate, string, wood, gong or bowl. BRIGHT sets its overtones, DAMP how fast it dies away, and POSITION where it's struck |
| Exciter | EXCITER chooses a mallet, noise or a bow, and HARDNESS how hard it is. STRETCH makes the overtones more glassy or metallic, and SPREAD widens them |

Lace rings during the release, so give its amp envelope a long one. It can play five notes at once.

### Voile

Voile sings. MODEL chooses the kind of voice, BREATH adds air, and the other two knobs depend on the model.

| Model | TIMBRE | COLOR |
| --- | --- | --- |
| vosim | The first formant | The second formant |
| vowel | The vowel | Moves the formants |
| choir | The vowel, from a to u | The singer, from bass to soprano |
| whisper | How sharp the peaks are | How far apart they are |

### Acid

Acid is a TB-303. It has its own filter and envelope, so its pages carry the 303's knobs. CUTOFF, RESO and ENV MOD are under **ENV**. On the Sub page, DRIVE and TYPE distort it. It plays one note at a time, and two acid tracks can play at once.

The movement comes from the steps. A step with a velocity of 112 or more plays with an accent. A note that's long enough to reach the next one slides into it.

```steps
#       1 . . . 5 . . . 9 . . . 13 . . .
T2      C . C . Eb - C . C . Bb . C - G .
accent  . . x . . . . . x . . . . . x .
slide   . . . . . . x . . . . . . . x .
```

To make a note slide, hold its step and turn **KNOB 2** until it reaches the next note. The glide trick on the next step does the same.

### MIDI tracks

Choose the midi engine to play another instrument with a track. It makes no sound on the FM-1. Its notes go out over USB and Bluetooth on the track's channel, which you set with MIDI CHANNEL on the **SEL** list.

Its eight knobs, on two pages, each send a MIDI CC. They start as cutoff, resonance, attack, release, mod wheel, decay, reverb and chorus. You can change each CC number on the **SEL** list, and you can lock and record the knobs like any others.

The LFO works too. Wave and drift move a CC or the pitch bend, which you choose with TARGET. Wobble sends vibrato, and pump turns the volume down. Set BEND on the Notes page to the same range as the other instrument.

A MIDI track has no envelope, filter or effects. To mute it, use Arrange, because the mixer only mutes sound.

## Drums

A kit has eleven sounds, and you play them with the black keys. A new project has one on T1, and you can use up to three kits in a project.

```keys
black   kick | snare | hat | open | clap | ltom | htom | conga | shaker | string | fm
```

The sounds are in the same places in every factory kit, so a pattern still makes sense when you change the kit.

### Shape a sound

Press **EDIT**, then press the sound's black key. The knobs change that sound. The white keys are its steps, so you can shape a sound and write its part on the same page. To play the kit with the white keys instead, hold **EDIT**. To pick a sound without playing it, hold **SEQ** and press its black key.

| Button | Page | What it's for |
| --- | --- | --- |
| **EDIT** | Engine | The sound's own knobs, such as pitch, length and punch. Some sounds have a second page |
| | Sound | MODEL, a little RANDOM on every hit, pan and volume |
| | Sends | How much goes to FX I and FX II |
| **ENV** | Amp Env | Attack, hold, decay and delay. Delay plays the sound late, for a lazy snare |
| | Filter | The sound's own filter. Turn **PRESETS** to switch it on |
| | Filter Env | Sweeps that filter on every hit |
| | Kit Filter | Low cut, compression, drive and high cut for the whole kit |

On **EDIT**'s **SEL** list, PLAY MODE decides what happens when you let go or play another sound. Give two sounds the same choke group and each one cuts the other off, as the two hats do. COPY SOUND and PASTE SOUND copy one drum to another key.

### Change a kit

Press **EDIT** and turn **PRESETS** to go through the kits, the factory ones first and then your own. The message tells you which one it is, such as "KIT 2/11 Nylon".

You can also press **SEL** and turn **ALGORITHM** on the KIT row. If a pattern is playing, you hear each kit as you go. Press **SEL** to keep one, or **HOME** to go back to yours.

| Kit | What it's like |
| --- | --- |
| Loom | The one a project starts with |
| Nylon | Electronic, made with the x models |
| Elastane | Rubbery and bouncing |
| Wire | Hard, short and metallic |
| Burlap | Rough and quick |
| Sequin | Shiny, with a long boom |
| Frayed | Crushed and folded |
| Denim | 909 samples with rubbery toms |
| Linen | Short and dry |
| Velvet | Deep and round |
| Twill | The 909 |

SAVE KIT keeps your own kit in one of eight places, K1 to K8, and any project can load it. RANDOMIZE KIT gives all eleven drums new knob settings, and each drum keeps its model.

### Drum models

Every key can use any of these 30 models. Choose one with MODEL on the Sound page. The knobs after the dot are on a second page.

| Model | Knobs |
| --- | --- |
| kick | pitch, length, punch, tone |
| snare | pitch, length, wires, punch |
| hat | pitch, length, metal, focus |
| clap | tone, length, spread, tail |
| shaker | color, length, swell, return |
| tambourine | tone, length, jingle, hiss |
| string | pitch, length, bright, pluck |
| conga | pitch, length, slide, drive |
| tom | pitch, length, sweep, rate |
| fm | pitch, length, mod, feedback |
| sample | sample, pitch, start, reverse |
| x kick | pitch, length, tone, sweep · click, harm, drive |
| x snare | pitch, length, tone, snap · wire, body, drive |
| x hat | pitch, length, tone, res · noise, metal, drive |
| x clap | tone, length, drive |
| x tom | pitch, length, tone, sweep · noise, fm, drive |
| x rim | pitch, length, tone, sweep · noise, drive |
| x fm | pitch, length, ratio, mod decay · click, index, drive |
| x noise | tone, length, drive |
| clang | pitch, length, color, metal · model, sweep, feedback, fold |
| sophie | pitch, length, color, metal · model, feedback, sweep, crush |
| 909 kick | pitch, decay, attack, sweep · depth, drive, shape |
| 909 snare | pitch, decay, snappy, tone · drive, shape |
| 909 tom | pitch, decay, attack, size · drive, shape |
| 909 rim | pitch, drive, shape |
| 909 clap | tone, tail, drive, shape |
| 909 hat, 909 open | pitch, decay, drive, shape |
| 909 ride, 909 crash | pitch, decay, drive, shape |

The x models are electronic drums from MACHINEDRUM, a drum machine that runs in the browser. Sophie and clang are metallic FM drums, and clang is the rougher of the two. The 909 models copy the circuits of the TR-909. If a 909 hat or cymbal shows NO SAMPLES, its sounds aren't on your FM-1 yet. Install LOOM-8 again from [its install page](https://charlesvestal.github.io/fm1-loom/install/) to add them.

## Samples

LOOM-8 comes with 13 sounds, including a piano, strings, a flute and a vinyl loop, and has room for 32 of yours. On LOOM-8 SD, samples come from a card instead. For that version, see [LOOM-8 SD](#loom-8-sd).

### Load your own

1. Connect the FM-1 to your computer by USB, with LOOM-8 running.
2. Open [the samples page](https://charlesvestal.github.io/fm1-loom/samples/) in Chrome or Edge and press Connect.
3. Drop your files on the page. It takes WAV, AIFF, MP3, FLAC, M4A and OGG.
4. Set each sample's root note, so it plays in tune. If it's a loop, set how many bars it has, and it will follow the tempo.
5. Press Send.

Your samples are named user 1, user 2 and so on. Turn the sample knob to find them on a drum key with the sample model, or on a track with the sample, slice or tulle engine.

To build a kit from your own sounds, use Make a kit on the same page. Give each key a sound, name the kit, and save it to K1 to K8.

### How much fits

Space depends on the sample's quality. This is the total for all your samples, in seconds.

| Quality | Keeps sound up to | With LOOM-8's sounds | Without them |
| --- | --- | --- | --- |
| 32 kHz | 16 kHz | 5.3 | 11.9 |
| 22 kHz | 11 kHz | 7.8 | 17.3 |
| 16 kHz | 8 kHz | 10.7 | 23.9 |
| 11 kHz | 5.5 kHz | 15.5 | 34.6 |

On auto, the page picks the best quality at which everything fits. To make room, press Leave out LOOM-8's sounds. The kits and presets that use them are then silent until you add them again.

### The breaks

LOOM-8 has four breaks for the slice engine: classic, heat, choke and ecstasy. They aren't on the FM-1 to begin with. Press Add the breaks on the samples page, then Send. The breaks and LOOM-8's own sounds nearly fill the space between them, so there's no room for yours unless you leave one set out.

### The sample engine

The sample engine plays a sample at the pitch of the key. START and LENGTH choose the part you hear. MODE plays it once, in a loop, in reverse, or back and forth.

When it loops, turn **SELECT** for the Loop page, where you set where the loop starts and how long it is. The joins are smoothed, so it won't click.

### The slice engine

The slice engine cuts a loop into pieces and puts one on each key, so you can play a break in a new order. This is where the slices are when a factory break is cut into eight:

```keys
white   1 | 3 | 5 | 7 | 8
black   2 | 4 | 6
```

Write them on every other step, and the break plays as it was recorded. Then move, repeat and leave out slices to make it yours.

```steps
#            1 . . . 5 . . . 9 . . . 13 . . .
T3 original  1 . 2 . 3 . 4 . 5 . 6 . 7 . 8 .
T3 cut up    1 . 2 . 3 . 4 3 1 . 1 . 3 . 4 4
```

Classic, heat and ecstasy are one bar long. Choke is two bars, so its eight slices go on every fourth step instead.

SLICES sets how many pieces you get: 4, 8, 16, 32 or custom. PITCH tunes the break, and LENGTH shortens each slice. A slice plays to its end even if you let go early. To stop it with the key, set PLAY MODE to gated on the **SEL** list.

When you choose this engine, the track stops following the conductor, because a new chord would move every slice.

#### Cut it yourself

Turn SLICES to custom, then turn **SELECT** once for the Slices page.

<img src="img/screen-slices.png" width="240" alt="The Slices page: the waveform of a break with slice 5 of 7 highlighted, and knobs for the slice, its start, fine and zoom" title="Slices">

- Press a key to hear its slice and choose it.
- Turn **KNOB 2** to move where it starts, and **KNOB 3** to move it in tiny steps. **KNOB 4** zooms in.
- Hold the slice's key and press **OCT+** to split it in two, or **OCT−** to join it to the one before.

Add or remove slices before you write the pattern, because the ones after it get new numbers. Your cuts belong to the track and are saved with the project.

You can also set the cuts on the samples page. Press Edit slices on a sample, and every track that uses it starts from those.

### Tulle

Tulle plays a sample as a cloud of short grains. Use it for pads, drones and frozen moments. It works best with a long sound that changes, such as a voice or a field recording.

| Page | Knobs |
| --- | --- |
| Engine | POSITION chooses where in the sample the grains come from, SPRAY scatters them, and SCAN moves slowly through the sample. At 0, the sound is frozen |
| Sub | SIZE and DENSITY set how long the grains are and how many there are. PITCH detunes them, and WIDTH spreads them left and right |
| Grain | SHAPE goes from a soft swell to a pluck. REVERSE plays some of them backwards |

Tulle can play five notes at once.

### From the command line

The firmware's source has a tool that does the same as the page. `load` replaces all your samples with the files you give it, so save the ones you have first.

```sh
pip install mido python-rtmidi numpy
python3 tools/loom_samples.py backup my.bin
python3 tools/loom_samples.py load bank:my.bin kick.wav "vox=ah_A3.wav" "amen=amen.wav@1"
python3 tools/loom_samples.py info
```

Put a name and `=` in front of a file to name it, `:57` after it to set the root note, `@1` for a one-bar loop, and `%32k` for the quality.

## Effects

Every effect in LOOM-8 comes from one list, and you can use it in four places.

```flow
A track     engine > filter > Insert 1 > Insert 2 > the mix
Its sends   FX I and FX II > the mix
The mix     Master EQ > Master FX > compressor > pump > Master Filter > limiter
```

| Place | How to get there | What it's for |
| --- | --- | --- |
| Insert 1 and Insert 2 | Press **FX**, then turn **SELECT** once for the second | One track's own effects |
| Sends | Press **FX** and turn **SELECT** twice | How much of the track goes to FX I and FX II |
| FX I and FX II | Press **GLO** until you see Mix, then turn **SELECT** to FX I or FX II | Two effects that all the tracks share |
| Master FX | Press **GLO** until you see Mix, then turn **SELECT** four times | One effect on everything |

Turn **PRESETS** to choose an effect. **KNOB 1** to **KNOB 3** shape it, and **KNOB 4** sets how much you hear. On a track, the mix starts at 100 %, so turn it down on a delay or a reverb, or use the sends. A new project has a delay on FX I and a reverb on FX II.

Some effects have more settings than knobs. Press **SEL** and look under "more knobs". On FX I and FX II, the list also has a high-pass and a low-pass, and FX I can feed FX II, so the echoes get reverb.

### The list of effects

| Effect | What it does | Knobs | More in **SEL** |
| --- | --- | --- | --- |
| drive | Warm saturation | amount, tone | |
| rat | A distortion pedal | distort, filter, level | |
| fold | Folds the wave over itself | amount, bias | |
| crush | Lowers the bits and the sample rate | amount, bits/rate | |
| ring | Ring modulation that follows the note | depth, ratio | |
| tilt | Darker one way, brighter the other | pivot, tilt | |
| tape | Saturation and a slow wobble | amount, tone | |
| sampler | The grain of an old sampler | amount, tone | |
| lofi | Worn and rough | rate, bits, smooth | width |
| tremolo | Moves the volume, or pans it | rate, depth, pan | |
| gate | Chops a held sound into a rhythm | pattern, rate, length | vary, smooth, swing |
| phaser | Sweeping notches | freq, depth, rate | feedback, style, sync |
| univibe | A slow, uneven swirl | rate, depth, vibrato | |
| chorus | Thickens the sound | rate, depth, feedback | width |
| juno | The Juno's chorus, I, II or both | mode, tone | |
| autowah | A filter that follows your playing | sense, reso, decay | |
| delay | Echoes in time with the song | time, repeats, tone | fine, width, wobble, smear |
| rumble | Techno bass made from the kick's reverb | decay, tone | |
| reverb | Thirteen kinds of space | size, decay, tone | type, damp |

### Gate

Put the gate on a pad, hold a chord, and you have a rhythm. **KNOB 1** chooses one of 24 patterns. These are a few of them:

```steps
#        1... 5... 9... 13..
chord    x.xx .x.x x.xx .xx.
3-3-2    x..x ..x. x..x ..x.
gallop   x.xx x.xx x.xx x.xx
build    x... x.x. xxx. xxxx
skip     x.x. x... x.x. x...
```

Turn the mix down to let some of the sound through between the hits. SMOOTH in the **SEL** list softens the edges.

### Delay

TIME goes from 1/32 to 1/4D, with triplets and dotted values. At the top, REPEATS says "hold", and the echoes never fade. For a long, blurry tail, turn REPEATS up and add a little WOBBLE and SMEAR.

### Reverb

Set TYPE in the **SEL** list. Lush S is small, smooth and light on memory. Lush is the big version, shimmer adds an octave above, and plate is bright and dense. The nine PSX types are the reverbs of the first PlayStation, with its soft, grainy sound.

### Rumble

Rumble listens to the kick and turns its reverb into a bass line that breathes between the hits. Put it on a kit, and it hears only the kicks. Or write a kick on its own track and use rumble there.

### When memory runs out

Delays, reverbs, choruses, lofi and rumble share one pool of memory. When there isn't enough left for an effect, it shows "no memory" in the list, and **PRESETS** skips it. Turn off an effect you don't need, choose a smaller reverb or a shorter delay, and it comes back.

## Players

A player changes what a track does with the notes you hold or write. Press **ARP** and turn **KNOB 1** to choose arp, strum, hold or random. The other pages are further along **SELECT**. Weave is always the second page, so turn past it.

Players work on a synth track's steps as well as its keys. Give a step a chord and a long length, and the arp plays it.

On Players the keyboard shows the notes the track is holding, after the conductor and the player. A step or a chord change lights those pitches even with your hands off the keys, on the screen and on the FM-1's keys. Held keys stay marked. A remembered Strum shape stays as dots; the bright keys are what is sounding now. The line above the keyboard names that sounding set, and a leftover count when not every pitch fits. **OCT−** and **OCT+** move the window; a note outside it shows as an arrow at the right of that line. A MIDI track shows the notes it sent. With lookahead on, that MIDI line can move a block before the USB note leaves.

### Arp

This is what each pattern does with C, E and G:

```steps
#        1 2 3 4 5 6 7 8 9 10 11 12
up       C E G C E G C E G C E G
down     G E C G E C G E C G E C
bounce   C E G E C E G E C E G E
bounce+  C E G G E C C E G G E C
converge C G E C G E C G E C G E
diverge  E G C E G C E G C E G C
```

Converge works from the outside in and diverge from the middle out, which shows best with four or more notes. There are two more. "played" keeps the order you pressed the keys, and "random" has none. RATE sets the speed, and RANGE repeats the notes over up to four octaves.

On the third page, GATE sets how short the notes are, and STYLE changes the order within the pattern:

```steps
#         1 2 3 4 5 6 7 8 9 10 11 12
off       C E G C E G C E G C E G
pedal     C E C G C E C G C E C G
double    C C E E G G C C E E G G
thirds    C G E C G E C G E C G E
hi pedal  G C G E G C G E G C G E
```

On the fourth page, hold keeps the arp going when you let go. Set KEYS to "chords" there, and one key arpeggiates a whole chord.

**KNOB 3** (HITS) on the same page gives the arp a rhythm. It spreads that many notes as evenly as it can over the number of steps on **KNOB 4** (STEPS), as [Euclid](#euclid) does. A rest doesn't skip a note of the chord: the order waits, and goes on at the next hit. Here are C, E and G going up, with STEPS at 8:

```steps
#          1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16
hits off   C E G C E G C E G C  E  G  C  E  G  C
3 hits     C . . E . . G . C .  .  E  .  .  G  .
5 hits     C . E . G C . E G .  C  .  E  G  .  C
```

The rhythm starts with the first key you hold, or with the step that plays the chord. Turn HITS down to "off", and the arp plays every step.

### Strum

Strum plays a chord from one key. In C major, the white keys give you the chords of the key:

```notes
         C         | D         | E         | F         | G         | A         | B
1 key    C4 E4 G4  | D4 F4 A4  | E4 G4 B4  | F3 A3 C4  | G3 B3 D4  | A3 C4 E4  | B3 D4 F4
```

ROLL spreads the notes out, and PATTERN sets which way they go. To choose the chord, turn **KNOB 4**. The first shapes (triad, 7th, 9th, sus2 and sus4) stay in the key. The rest, such as maj, m7 and dim, are the same on every key. At "held", it uses the last chord you held on the keys, up to eight notes. The knob names that remembered shape when it can, the same name as the heading: Cdim7 reads "dim7", not a note count. The heading still lists the pitches that sounded. A single-voice sound may play fewer of them. At "cond", the last one, every key plays the conductor's chord of the moment, starting from the key you press. A step with one note plays the chord too.

### Hold

Hold keeps your notes sounding until you play new ones.

### Random

Random makes up a phrase and repeats it. The steps you've written say when it can play. With no steps, it can play on all of them.

- DENSITY is the chance that a step sounds.
- NEW NOTE and NEW BEAT are the chances that the notes or the rhythm change when the phrase comes around. At 0 %, it repeats exactly.
- LENGTH is how many steps the phrase has. It doesn't have to match the pattern.
- LATE, VEL and GATE loosen the timing, the velocity and the note length.
- OCT DOWN and OCT UP set how far it can wander.

To choose its notes, go to Steps, hold a step and press **SEQ**. The keys then switch notes on and off for this pattern. If you choose none, it uses all twelve.

## The conductor

The conductor holds the song's key and the chord of the moment, and the other tracks move to fit. You can write one bass line and one chord, and hear them follow a whole progression.

Turn **ALGORITHM** past T8 to COND and press **EDIT**. Set the key with **KNOB 1** and the scale with **KNOB 2**. Play a chord on the keys, and every track that follows moves to it. The headline names that chord, with the key beside it, unless it is the key's own triad: C minor in C major reads "Cm" and "in C major". The key's own triad shows as the key and scale alone.

### Write a progression

Press **SEQ**. Write chords here as you would on any track: hold **SEQ**, play the chord, let go, and press a step. Each step lasts a beat, so a chord on steps 1, 5, 9 and 13 gives you a chord a bar.

```steps
#     1 . . . 5 . . . 9 . . . 13 . . .
COND  C . . . Am . . . F . . . G . . .
```

You can record the chords too. Turn **KNOB 3** (SCALE) to 16, and each step lasts a whole bar, which is good for slow changes.

### How a track follows

Each track follows in its own way. Set it with FOLLOWS CONDUCTOR on the track's **SEL** list under **EDIT**. This is one bar of C, E and G under the progression above:

```notes
            C         | Am         | F          | G
no          C4 E4 G4  | C4 E4 G4   | C4 E4 G4   | C4 E4 G4
diatonic    C4 E4 G4  | A3 C4 E4   | F3 A3 C4   | G3 B3 D4
transpose   C4 E4 G4  | A3 C#4 E4  | F3 A3 C4   | G3 B3 D4
harmony     C4 E4 G4  | C4 E4 A4   | C4 F4      | B3 D4 G4
degree      C4 E4 G4  | A3 E4 C5   | C4 F4 A4   | G3 D4 B4
```

| Mode | How the notes move | Good for |
| --- | --- | --- |
| no | They don't | Drones, sound effects |
| diatonic | Together, by steps of the scale, so they stay in key | Bass lines and chords. New tracks start here |
| transpose | Together, by the same distance, even out of the key. Here the A minor turns major | Riffs that must keep their exact shape |
| harmony | Each to the nearest note of the chord, so they move as little as possible | Pads and held chords |
| degree | The first note of the scale plays the chord's first note, the second its second, and so on around the chord, in the nearest octave | Melodies and arps that should always land on the chord |

In harmony, two notes can land on the same one, as the E and G do on F. Drum tracks never follow.

Two settings help with the details. SNAP, on **KNOB 4** of the conductor's page, moves notes outside the scale into it before diatonic moves them. On a single step, the [tonality trick](#tricks) can ignore the conductor, or follow it in another way.

To stop a track following, or start it again, turn **SELECT** to Routing on the conductor and press its black key. A track you switch back on starts with diatonic.

The key and scale belong to the scene, so a new scene can change key.

### Let a track lead

The chords can also come from a track. On COND, press **EDIT**, turn **SELECT** to Follow, and press the track's black key. Whatever that track plays sets the chord for the others. A bass line works too, because a single note sets the chord built on it.

The leading track plays what you wrote. While it leads, the conductor's own steps wait. Press its key again to stop.

### Play chords on a tartan or strum track

[Tartan](#tartan) and the [strum](#strum) player build chords in the conductor's key, so one finger always plays a chord that fits. Set strum's **KNOB 4** to "cond" and it plays the conductor's own chords, sevenths and all.

## Weave

Weave plays a track's pattern crossed with another track's pattern. Nothing you wrote changes, and you can switch it on and off while the song plays.

Go to the track, press **ARP** and turn **SELECT** once. Press a black key to choose the other track, and a white key to choose which of its patterns. Then turn **KNOB 3** (KEEP) to choose the rule. Only the track you're on changes.

### The four rules

Here T2 is a bass line and T3 is an arpeggio. T2 weaves with T3. The color shows which track each step comes from, as on the FM-1, and the letter is the note you hear.

```steps
#       1 . . . 5 . . . 9 . . . 13 . . .
T2      C . . C . . G . C . . C . . Bb .
T3      . E . G . B . G . E . G . B . G
---
steps   C E* . G* . B* G G* C E* . G* . B* Bb G*
rhythm  E . . G . . B . G . . E . . G .
pitch   . C* . C* . G* . C* . C* . Bb* . C* . C*
```

| Rule | What T2 plays |
| --- | --- |
| bars | Its own bar, then the other track's bar, and so on |
| steps | Its own steps on the odd numbers, and the other track's on the even ones |
| rhythm | Its own rhythm, with the other track's notes |
| pitch | The other track's rhythm, with its own notes |

<img src="img/screen-weave.png" width="240" alt="The Weave page: T2's pattern, T3's pattern and the result, with each step in the color of the track it comes from" title="Weave, set to steps">

With bars, T2 plays its own bar as written and then T3's, over and over.

Drums work too. Here T1 plays a clave, and T2 weaves with it by pitch. T2 takes the clave's rhythm and plays its own notes on it:

```steps
#           1 . . . 5 . . . 9 . . . 13 . . .
T2          C . . C . . G . C . . C . . Bb .
T1          x . . x . . x . . . x . x . . .
---
T2 plays    C* . . C* . . G* . . . C* . C* . . .
```

The clave has five hits and T2 has six notes, so the next bar starts on the Bb that's left over. The two keep shifting against each other.

### Play it by hand

A weave plays as soon as you set it up. To bring it in yourself, turn **KNOB 4** (PLAYS) to "on WEAVE". Then turn **ALGORITHM** to the WEAVE track and hold the track's white key, 1 to 8. White key 9 is the conductor, and 10 is the throws.

The WEAVE track has steps too, so the song can do it for you. Hold **REC** while you weave, or press **SEQ** and write it.

### Keep it

Press **SEL** on the Weave page and choose KEEP AS PATTERN. It writes what you hear into the track's first empty pattern, and you can edit it from there.

If some of a track's steps don't play, look at the line above the knobs. It says "woven" when a weave is on.

## Throws

A throw is an effect you hold for a moment, such as a stutter or a drum build. When you let go, the beat comes back where it would have been.

Press **FX** on any track and turn **SELECT** to Throws. The next time you press **FX**, it opens Throws again. The lower octave works on the drums and the upper one on the melodic tracks. These are the keys of each octave:

```keys
white   mute | stutter | repeat | echo | build | floor | jumble
black   warble | pan | octave | chop | ring
```

| Throw | What it does |
| --- | --- |
| mute | Silence |
| stutter | A fast loop |
| repeat | A slower loop |
| echo | A loop that fades |
| build | A fill that builds up |
| floor | Four on the floor |
| jumble | Shuffles the pattern |
| warble | Thins the drums, or adds vibrato to notes |
| pan | Moves the sound left and right |
| octave | Drums an octave up, notes an octave down |
| chop | Short notes |
| ring | Long notes |

The top key, white key 16, makes every throw work on the drums and the melodic tracks together. Hold it while you throw, or tap it to keep it on until you tap it again. While it's on, BOTH lights up on the screen, and the key blinks if you tapped it.

Turn **KNOB 1** (LATCH) on, and one press starts a throw and the next stops it. The other three knobs are the [master filters](#the-master), so you can sweep them while you throw: **KNOB 2** for the drums, **KNOB 3** for the melodic tracks and **KNOB 4** for the whole mix.

To make throws part of the song, hold **REC** while you play them. They're written on the THROW track, which has patterns and steps like any other. On that track, **EDIT** opens this same page.

You can move a track between the two groups with GROUP on its Output page. Slice tracks start with the drums.

## Scenes and the song

### Scenes

Press **HOME** for Arrange. Each row is a track with its pattern, and the white keys are scenes.

- Press a scene's key to play it. While you're playing, it starts at the next bar. Press the key again to jump straight away.
- Press an empty key to copy the scene you're in. This is how you make a new one.
- Hold a key for a second to clear its scene.
- Press **OCT+** for scenes 17 to 32.

When **ALGORITHM** selects a clip (C1–C11), the black keys mute [clips](#clips) in this scene. Otherwise, press black keys 1 to 8 to mute tracks in this scene. Keys 9, 10 and 11 mute the conductor, the throws and the MOD track. To mute one sound of a kit, hold the kit's black key and press white keys 1 to 11. While you hold it, each white key blinks off as its sound plays. Mutes here belong to the scene and stop the notes. The mixer has [mutes of its own](#mutes-and-solo), which stay put when the scene changes.

**KNOB 4** sets the pattern of the track you've chosen. Below 1 it shows "-", and the track doesn't play in this scene.

Scenes change at the next bar. To make them wait longer, press **SEL** and set SWITCH SCENES AT:

| Setting | The scene changes |
|---|---|
| **next bar** | At the next bar |
| 2 bars | At the start of every second bar, counted from when you pressed PLAY |
| 4 bars | At the start of every fourth bar. Press a scene's key in bar 3, and it starts at bar 5 |
| T1 end | When T1's pattern ends. It listens only to T1, so put your longest pattern there |

While a song plays, a scene you press always starts at the next bar.

#### Pickups and endings

On **Arrange**, hold **HOME** and turn **KNOB 3** (**LEAD IN**) to keep just the end of the first written bar. The dial moves in sixteenths and shows note values. For a one-beat pickup in 4/4, choose `1/4`. At sixteenth-note scale, enter the pickup on beat 4 (the 13th white key, labeled step 1). **Off** plays from beat 1.

Hold **HOME** and turn **KNOB 4** (**END TRIM**) to choose the ending:

- **Match** follows the pickup. With a quarter-note pickup, the last bar ends after beat 3, ready for the next verse.
- **Off** plays the whole last bar. Use this on a copy of the scene for the final verse.
- A **note value** cuts that much off the end, independently of the pickup.

**SEQ** numbers the steps from the pickup on every pass, including repeated Song slots. A 16-step pattern in 4/4 with a quarter-note pickup and **Match** has two pages. Use **OCT+** and **OCT−** to switch between them.

- **Page 1:** The first 12 keys are inactive. Keys 13–16 play steps 1–4.
- **Page 2:** Keys 1–12 play steps 5–16. The last four keys are inactive. The loop returns to page 1.

The pattern still has 16 steps. A scene without a pickup shows the same notes on one page in their original positions.

With **REC + PLAY** and **COUNT** set to one bar, count 1, 2, 3 and come in on beat 4. Two bars adds a full bar before those three beats. The click accents the next downbeat (step 5), not the pickup. Use **Overdub** to keep the loop at 16 steps. **Auto** on an empty pattern or **Extend** lets you keep recording past the downbeat once you play a note.

With **two or more bars**, count the opening bar in the written length. Two written bars in 4/4 with a quarter-note pickup play for four beats with Match, or five beats with End Trim off. Outside Song, a scene with either cut repeats with the longest sounding pattern. In Song, the cuts apply once per slot, not once per bar.

### Tempo and groove

On Arrange, **KNOB 1** sets the tempo. Hold **HOME** while you turn it for tenths. From any other page, hold **HOME** and turn **SELECT**.

**KNOB 2** chooses a groove for the whole project: swing, lilt, weave, stretch, drunk, jitter, accent, lazy, push pull, sway or swell. **KNOB 3** sets how much the chosen track gets, so the hats can swing while the kick stays straight.

### The song

Press **HOME** twice for the Song page. Press white keys to add scenes in order.

- Turn **KNOB 3** (LENGTH) to set 1–64 bars, or turn it below 1 bar to set the length in sixteenth-note increments. Fractions are note values: `1/2` is eight sixteenths (half a bar in 4/4). For a two-beat drum pickup in 4/4, set the first slot to `1/2`, then give the next slot the scene you want on the downbeat. This does not shorten any patterns: a different pattern starts from step 1, and an unchanged pattern carries on. See [Time signatures](#time-signatures) for other meters.
- On a slot, turn **KNOB 4** (MODE) right to **longest**. The slot now lasts one loop of the scene’s longest active pattern at its own scale. Instrument notes (including Euclidean hits) and C1–C11 starts count. Scene mutes exclude both instruments and clips. Mix mutes and solos don't change the arrangement. Empty scenes last one bar. Length is rounded up to a sixteenth when needed. Shorter patterns keep looping; changing a pattern’s length updates the slot the next time it plays. Turn left to go back to **fixed**, then use **KNOB 3** to adjust the length.
- Select the end tile with **KNOB 1**, then turn **KNOB 4** (AT END) to choose whether the whole song loops or stops.

```flow
Song   S1, 8 bars > S2, 8 bars > S3, 16 bars > S2, 8 bars > S4, 4 bars
```

<img src="img/screen-song.png" width="240" alt="The Song page with three slots: S1, S2 and S1, four bars each, and a loop at the end" title="Song">

**KNOB 1** moves through the slots, and **KNOB 2** changes a slot's scene. Press **PLAY** on this page to play the song from the slot you've chosen. On any other page, **PLAY** plays the scene.

On the **SEL** list, you can insert, duplicate and delete slots, or play the song from the top.

### Practice with a reference song

On standard FM-1 firmware, connect the iPhone by USB and open **More → Reference** in Sketchbook 0.29 or later. Choose an audio file, check the first beat of the bars you want and keep Sketchbook open. Use 4/4, set **CLOCK** to **receive** and listen through the FM-1. Don't use **iPhone speaker** for this.

Press **HOME** through Arrange and Song to **Reference**. The bar numbers, playhead and brackets show the recording, not another instrument track. The phone plays the audio and sends clock as the tempo changes.

- Turn **ALGORITHM** to move by bars. Moving outside the brackets switches the loop off.
- Turn **KNOB 1** and **KNOB 2** to set the first and last bars. Turn **KNOB 3** right for Loop, left for off. A loop from 17 to 20 plays all four bars.
- Press **SEL** to retry from the first marked bar, even when stopped. While Reference is loaded, plain **PLAY** starts or stops the phone and sequencer from any page.

Choose **Unload reference** on the phone to return to normal playback. Disconnecting USB also closes the page. This doesn't change your song slots.

### Work on a change

Choose the slot you're changing to, then hold **SEQ** and press **PLAY**. LOOM-8 loops the last four bars before the change and the first two after it, so you can work on your [fills](#fills) and hear them in place. Press **PLAY** to stop. LOOP LEAD-IN on the **SEL** list makes the first part two or eight bars.

### Risers and cuts

A slot can end with a riser or a cut, to lead into the next one. Choose the slot, press **SEL** and set ENDING.

- **riser** is rising noise that builds up to the next slot. Set LENGTH to 1, 2 or 4 bars. RISER TAIL decides whether it stops on the beat or fades out into the next slot. If FX II is a reverb, the riser washes into it.
- **cut** is a short silence, so the next slot hits harder. Set LENGTH to 1 beat, 2 beats or 1 bar. T1 to T8 stop and the echoes and reverb ring on. You can still play the keys.

### Time signatures

Press **SEL** on Arrange and set TIME SIGNATURE. You can use 3/4, 4/4, 5/4, 6/4, 7/4, 6/8, 7/8 and 12/8.

One-bar patterns stay one bar long, so in 3/4 they have 12 steps instead of 16. The steps past the end aren't deleted, and come back if you go back to 4/4.

## The CLIPS audio kit

Update both standard LOOM-8 and Sketchbook for all eleven lanes. Turn **ALGORITHM** one click past COND to **C**. One more click takes you to THROW.

On any CLIPS page, press a black key **1–11** to select **C1–C11** without changing pages. The selected key lights up and the corner badge shows the lane number. The selection stays with you across pages and when you leave and return to CLIPS. On the SMC-PAD, use Amber 9–12 to jump to C1–C4. Once in CLIPS, use Magenta 1–11 for all eleven lanes. Amber 13–16 still control paging and follow.

Use **EDIT** to choose what plays and **SEQ** to place starts. Tap **EDIT** for **Trim → Comp → Timing**. **Comp** is available even with no takes or while waiting for the phone. Stop playback, use the internal clock and close Reference to open it. Tap **SEQ** to return to **Steps**, then tap it again to switch between **Steps** and **Feel**. Turn **SELECT** to move either way within the current section. To seek without changing the trim, hold **HOME** and turn **KNOB 1**. On **Comp**, use **KNOB 4 (CURSOR)** instead.

Each clip has its own starts, sequence length and scale. New clip patterns start at **SCALE 4** (one beat per step in 4/4). The default 16 steps cover four bars. Saved patterns keep their timing. In new projects each clip starts on **P1**. Scenes that select the same pattern share its edits. Each pattern has its own recording, default take, trim, timing offset, playback mode and take locks. Level, pan, effects, mute and solo stay with the clip.

**Example: record a choir.** Use C1–C4 for soprano, alto, tenor and bass. On C1 choose P1 with **SEQ → KNOB 1** and record verse one. Switch to P2. **EDIT** shows an empty bank until you record verse two or choose a recording with **PRESET**. A fresh recording starts at take 1. Go back to P1 to hear verse one with its original edits. In Arrange, assign each singer the passage to sing.

**Older projects.** Saved **Local** banks stay private to their scenes. In these projects only, turn **KNOB 1** left past **–** to return to **Local**. Existing numbered patterns keep their assignments. **PRESET** also lets you deliberately reuse a recording set. If two patterns refer to the same set, appending adds takes to that set on the phone. Use **Replace** to start a separate set in just the current pattern. Keep a backup before saving for use with older firmware, which can’t read the new assignments.

1. Open Sketchbook on an awake iPhone and connect it with a USB data cable. Listen through headphones on the FM-1. Press **SEQ** and turn **ALGORITHM** one click past COND.
2. Press **REC**, allow microphone access on the iPhone and wait for **Recording**. Press **REC** again to finish. Recording stops after 60 seconds. Or turn **PRESET** to assign an existing take. A new assignment resets only the current pattern’s trim. It keeps the programmed starts.
3. Press **EDIT**. The four knobs set start, end, level and pan. With step trim, **START** and **END** show one-based steps and move one sixteenth per click at the take’s recording tempo, not the current project tempo. An ending at the last step keeps any partial tail. Older and imported takes use the current tempo on the first trim edit. Exact step playback requires Sketchbook 0.24 or later. With playback stopped, turn **START** to hear the cut as you turn. LOOM groups quick changes and plays the latest cut about every 120 ms. With one take, tap **white key 1** to replay it. With several, tap a lit white key to choose and hear that take. Turn knobs **1** and **2** directly to trim. Press **SEL** for clip actions or to stop a preview when the transport is stopped. While the sequence runs, changing START waits for the next start rather than interrupting the performance. Trim is nondestructive: you can use the same recording in two slots with different edits. The time is the full take length.
4. Press **SEQ**. Choose a clip with a **black key**. **KNOB 1** selects its pattern and **KNOB 4** sets playback mode. **KNOB 2** sets **PAT LEN** from 1 to 256 steps. Above 64 it moves in groups of 16. Hold **HOME** for single steps. **KNOB 3** sets **SCALE**, just like on an instrument: **1** is a sixteenth note, **1/2** is a 32nd, and **4** is a quarter note. Hold **HOME** for finer choices. SCALE changes the spacing of starts and locks and the length of a recording pass. It doesn't stretch the audio or change the trim grid. For level, use **EDIT → KNOB 3**.
5. Tap a white key to add or remove a start. Hold it to outline that step in white and keep the page in view as the playhead moves. When stopped, **OCT−** and **OCT+** move by 16 steps. During playback the grid and white keys follow the selected clip's own 16-step pages, even on a short last page. Adding a start past the end extends just this clip, to that step on a partial page or to the end of a new page. Shortening the sequence hides later starts without deleting them.
6. Press **PLAY**. Each clip repeats on its own cycle. For example, set C1 to 12 steps and C2 to 23, with a start on step 1 of each. C1 retriggers after 12 steps, C2 after 23. Changing **PAT LEN** never stretches the recording. With **once** or **reverse**, each start plays the trimmed region from the beginning or end. **loop** repeats the audio until another start, a scene change or transport stop. Save the project as usual.

### Align a clip to the click

With an updated Sketchbook connected by USB, **PLAY** in a CLIPS scene allows 300 ms before the first beat on the internal clock. The phone gets the upcoming start before the local metronome and synth play. An existing recording count-in supplies the lead instead of adding another delay. A note can start on the first sample of your take. Try **Timing** at zero before compensating by hand. Check the first beat and the next trip around the loop.

Choose **C1–C11** with a black key. From Steps, press **EDIT** for Trim, then turn **SELECT** one click left for **Timing**. Press **PLAY**. The beat lights follow the meter and the click sounds while Timing is open. If the selected clip has no starts, you can still hear it on step 1 of its cycle here. This doesn’t write a step.

- If the take sounds **late**, turn **K1 left** for 10 ms earlier per click. Turn **K2** for 1 ms steps. Right moves it later. The range is 100 ms either way. **SEL** resets this clip to zero. K3 and K4 still set level and pan.
- Pause briefly after turning. A sustained take can jump to the new position while the backing keeps playing. Listen again at the next start for short, gated or swung sounds. Press **EDIT** to return to Trim or **SEQ** for Steps. The usual click setting takes over.
- Save the project to keep the offset. It applies to every take in this pattern, not to the original recording. It’s independent of Sketchbook’s automatic calibration. For scheduled starts the offset moves the playback time, not the beginning of the audio. Older phones, live position changes, external clock, Song, range playback, swing, gate and chance still use the previous method: advancing can skip part of the attack. Stopped previews are unchanged. Use a USB-connected Sketchbook with transport support.

### Cue, mix and shape a clip

Use standard **Build 29** or later and **Sketchbook 0.29** or later. **REC** records audio and **EDIT** trims it. On current firmware, press **SEL** for the controls on the page you’re viewing. Hold a white step on **SEQ** and press **SEL** for that step’s **CHANCE**, **LEVEL** and **PAN**. Turn **SELECT** to move through the list and **ALGORITHM** to change a value. Press **SEL** again to close it.

- **Pause or resume:** Hold **HOME** and tap **SEL**. To pick a new position, hold **HOME** and turn **KNOB 1**, or tap a white key while stopped. This doesn't move the trim. Release **HOME** and press **PLAY** to start all tracks there. **HOME + SEQ** clears the cue. **SEQ + PLAY** starts at the first step on the displayed page. Each clip remembers its page when you switch lanes.
- **Quick mute or unmute:** Hold **GLO** and tap white keys **9–16** for **C1–C8** (9 = C1, 10 = C2, and so on). Use Clip mix for C9–C11. For solo, hold **GLO**, add **HOME**, then tap the white key. Repeat to remove that solo. A plain mute gesture while soloing clears the solos. Mute settings belong to the project; solos are temporary.
- **Mix all eleven clips:** Tap **GLO** from CLIPS or turn **SELECT** one click right from Mix. **Clip mix** is the second GLO page. Tap a white key **1–11** to mute or unmute that clip, or hold **HOME** and tap it to solo. **M** means muted and **S** means solo. Press a black key **1–11** or turn **ALGORITHM** to select a clip. **KNOBS 1–4** adjust FX I send, FX II send, pan and level. Press **SEQ**, **EDIT** or **FX** to work on the selected clip. Tap **GLO** again for the regular Mix. The horizontal line shows the level setting even in silence. With updated Sketchbook connected over USB, the moving color shows playback after each clip’s inserts. The thin peak mark holds for a second.
- **Adjust both shared effects from Clip mix:** Select **F1** or **F2** with white keys **12** or **13**, or turn **ALGORITHM** past clip 11. The last two bars show the effect amounts, not live volume. Turn **PRESET** to choose an effect and **KNOB 4** to set its mix. A black key takes you back to a clip.
- **Add effects to all clips:** From **Clip mix**, turn **SELECT** right to **Clip FX I** or **Clip FX II**. Use **PRESET** or the **SEL** list to choose an effect. Turn **KNOBS 1–3** to shape it and **KNOB 4** to blend it in. The combined clip audio passes through I, then II. These effects leave the instruments, mic monitor and saved takes alone.
- **Switch patterns:** On **Steps** or **Feel**, **KNOB 1** selects the same pattern. **P1–P8** are shared across scenes for that clip only. Switching doesn’t copy or erase anything. If you edit C2’s P3, every scene using C2’s P3 changes, but C1’s P3 doesn’t. Turn left past **P1** to select **–** (silent in this scene). Select a numbered pattern before recording or editing starts.
- **Arrange clips:** Turn **ALGORITHM** past COND to step through **C1–C11**, then THROW. **White keys** still select, cue or create scenes. **Black keys 1–11** mute or unmute the corresponding clip in this scene without changing the selection. **M** and an unlit black key mean muted. **KNOB 4** assigns **P1–P8** or **–** (silent) to the selected clip. **KNOB 3** also selects a clip. **PRESET** moves between existing scenes. Press **SEQ** to edit the selected pattern.
- **Shape the rhythm:** On Feel, use **KNOB 2** to delay alternate steps by up to 50% of a step. **KNOB 3** cuts each start after 1–100% of a step. Turn left to **full** to let the recording play out.
- **Set a step lock:** On **SEQ**, hold a white step and use knobs **2–4** for **CHANCE**, **LEVEL** or **PAN**. Turn left to **off** to remove a lock. Chance applies to starts; a level or pan change can also be placed inside a playing take. The next start uses the clip’s defaults unless it has its own locks.
- **Add reverb to one clip.** Open Sketchbook **0.48+** over USB and update the FM-1. On CLIPS, choose **C1–C11** with the black keys. Press **FX** for **Insert 1**, then **SEL**. Turn **SELECT** to **reverb** and press **SEL** to apply it. Adjust size, decay, tone and mix. Press **SEL** again and scroll to **More knobs** to change **TYPE** or **DAMP** with **ALGO**. Tap **white key 1** to listen. This changes playback, not the original take.
- **Build a chain.** Turn **SELECT** through **Insert 1–4** and **Sends**. **PRESET** tries effects immediately. In the **SEL** list, **HOME** cancels the choice. Changing effects keeps the mix unless it was zero. Hold **HOME** and turn a knob to reset it. Choose **off** to clear a slot or set mix to zero to bypass it. Hold **SEL** and turn **SELECT** to move the effect with its settings. **FX** always returns to Insert 1.
- **Sends.** From Insert 1 turn **SELECT** one click left. **FX I** adds delay and **FX II** adds reverb. **SEL** opens **TIME** and **SPACE**. Try **FX II 25** and **SPACE Hall**. The other two knobs set pan and level. The phone runs all four inserts before these sends. The project saves a separate chain for each clip, shared across takes and scenes.
- For a vocal try **Pitch correct → Compressor → Bell EQ → Doubler**, then add a little Hall. Pitch correction tunes a solo line to the nearest chromatic note (TUNE 64 = A440), not a key or chord. Pitch and formant processing add about 20 ms each. Leave headroom when stacking effects.
- **45 insert choices:**
  - Dirt: drive, rat, fold, crush, ring.
  - Color: tilt, tape, sampler, lo-fi.
  - Movement: tremolo, gate, phaser, Univibe, chorus, Juno, auto-wah.
  - Space: delay, reverb and rumble. Its low tail takes a moment to come in after the hit.
  - Dynamics: compressor, sample-peak limiter, noise gate, de-esser.
  - EQ: Bell EQ (parametric), high pass, low pass, bass boost.
  - Voice: pitch correct, harmony (fixed interval, ±1 octave), doubler, formant. In Harmony, **INTVL** 64 is unison. Each five knob units equals a semitone. Try 99 for a fifth above.
  - Ambience: shimmer, reverse verb, ping pong. **FDBK** adjusts how much signal feeds back for another repeat.
  - Motion: flanger, vibrato, rotary, widen.
  - Time: granular, stutter, tape stop, reverse, freeze. Reverse uses short windows, not the entire take. To recapture Freeze, turn its mix down to zero, then back up during playback.
  - Saturation: tube, amp cab.
- **Compatibility:** Use Sketchbook 0.48+ with the new FX pages. Versions 0.46–0.47 play the original 43 inserts and the two sends but not delay or reverb as inserts or the extra knobs. Version 0.45 drops four-slot messages. Update both ends before saving a project with the new controls.
- **Add master effects:** On Feel turn **KNOB 4** right for **USB FX**. This sends the entire stereo USB return, not one lane, through LOOM’s master effects. It defaults to dry and bypasses effects during USB capture, loopback and iPhone speaker playback. Switching back to dry clears master effect tails.

### Sing with the backing tracks

Connect the iPhone by USB, open **Clips** in Sketchbook (0.21 or later) and plug headphones into the **FM-1**. The phone records its own mic and shows the live input waveform. By default you hear the sequencer and other playing clips, not your mic. For headphone monitoring, set **USB AUDIO** to **follows volume**, not **iPhone speaker**.

Turn on **Clips → Vocal monitor** and allow microphone access. Start with a low **Monitor level**. This changes what you hear, not the saved take. Sketchbook 0.27–0.29 monitors during count-in and recording. From 0.30, you can also sing before pressing **REC**.

In Sketchbook 0.36 or later, watch **iPhone mic** as you sing. The meter measures input before the monitor slider. If it stays at **No signal**, check for a muted mic and reconnect USB. If it moves but you can’t hear your voice, check iPhone playback volume, **MASTER** and the headphone connection.

1. Choose a clip on **SEQ**. Hold **REC** to see the settings, even during playback. Turn **1** for **CLICK**, **2** for **COUNT** (off, **1 bar** by default, or 2 bars), or **4** for **MODE** (auto, loop, punch or replace). Knob 3 is unused. Audio isn’t quantized. All eleven clips share one **COUNT** setting per project, separate from note recording. **CLICK** is shared with note recording.
2. For a continuous vocal, leave **MODE** on **auto**, the default at power-on. From stopped, hold **REC** and tap **PLAY**. LOOM waits for the mic, then counts you in before starting the backing. With COUNT set, tapping **REC** alone also starts this sequence. With COUNT off, tap **REC** alone on an empty clip to record freely without starting the transport.
3. Follow the playhead on the usual **Steps** grid. To join a backing already playing, tap **REC**. Auto starts on the next clip step after the mic is ready. Tap **REC** again to save and keep playing, or **PLAY** to save and stop. Tap **REC** during the count-in to cancel.

**Switch voices or retry without stopping first.** While recording, tap another **black key (1–11)** to move to that clip. On **EDIT → Trim**, tap any **white key** for a fresh take on the same clip. During recording the white keys append rather than selecting or overwriting a numbered take. After recording, they select the default as usual.

LOOM stops the backing, saves the current pass, then waits for the mic and starts from the top with your **COUNT** setting (off, 1 or 2 bars). During the count-in, switching cancels only the lead-in. Tap **REC** or **PLAY** while saving to cancel the restart. A failed save or a full destination stops the handoff. For SATB, record the first voice on C1, then tap black keys 2, 3 and 4 in turn. With starts on step 1, the earlier voices play along from the downbeat.

On an empty clip with no starts, **Auto** keeps one take and grows **PAT LEN** as you play. For example, at **SCALE 1** in 4/4, recording past step 16 extends the pattern to 32 steps instead of returning to step 1. Each extension rounds up to a bar, up to 256 steps. Saving adds a start where you came in (step 1 for a free take on **SEQ**). If the clip already has starts, Auto leaves them and the pattern length alone.

**Start over on the same clip.** Hold **REC**, turn knob **4** to **replace**, then release **REC**. Tap **REC** to start a single take. Tap **REC** again to save. To start at step 1, record from stopped. The new pattern can be shorter or longer than the old one, even if the old set already has 16 takes.

After Sketchbook saves, only the selected pattern uses the new recording. Its trim resets. In the active pattern, the new take sets **PAT LEN** in whole bars and one start replaces the old starts and step locks. Other clips keep their patterns. The old recordings stay on the phone. If you cancel before recording starts or the save fails, the clip stays as it was. **Replace** applies once, then **MODE** returns to **auto**. Switching clips before recording also cancels **replace**.

**Add a short take during playback.** With updated firmware and Sketchbook 0.33 or later, select **Auto** on a clip that already has audio. Tap **REC** as the part approaches. Recording starts on the next clip step once the mic is ready. Tap **REC** again to save without stopping playback. The new take keeps the full **PAT LEN** and its position relative to the last start. For a start at step 3 and an entry at step 5, the new take begins with two silent steps. If you sing across the start, the part after it plays at the beginning of the cycle. Keep recording to make another take on each return to your entry step.

The last saved take becomes the default unless this pattern has take locks. If you’ve already comped a section, recording leaves both the default and the locks alone. On **EDIT → Trim**, tap a white key to choose another default. **START** still trims audio; you don’t need to move it to line up the takes. Older versions without alignment wait for step 1 instead.

The one-minute recording limit includes the wait and count-in. The saved synchronized take omits the lead-in.

### Record and compare passes

Record passes on **Steps** or **Trim**, then choose a default on **Trim** or compare sections on **Comp**. On an empty clip, use **Auto** with **COUNT** off for a free take while stopped.

1. Choose a clip with black keys **1–11**. Set **PAT LEN** to the phrase length. For two bars in 4/4, use 32 steps at **SCALE 1** or 8 steps at **SCALE 4**.
2. Hold **REC** and turn **KNOB 4 (MODE)** to **Loop** or **Punch**, then release **REC**. The mode stays selected between recordings. Use the same gesture to return to **Auto**. Black keys 5 and 6 select C5 and C6.
3. Press **REC**. Allow the mic if asked. If stopped, wait for **press PLAY** and start the transport. With the mic ready, **Loop** starts on the clip’s next step 1. **Punch** starts on the next clip step, even halfway through a phrase. Each return to that same step starts a new take. The previous sound on this clip drops out at the first pass. The other clips keep their starts.
4. Press **REC** again to finish without stopping the backing, or stop playback. Before the first take, **REC** cancels. A scene change ends a running take set. One recording holds up to 16 passes or 60 seconds **including the wait**. The mic rolls while armed, but the saved takes omit the lead-in. The last saved pass becomes the default, even if it’s short, unless the pattern has take locks. If there are no active starts, LOOM places one at your entry step. It leaves an existing pattern alone.
5. Open **EDIT → Trim**. The numbered strip highlights the default take. Tap a lit white key or open **SEL → DEFAULT** and turn **ALGORITHM** to hear and select a pass. While playing, the new take follows the old one’s position if it can. Otherwise it starts at the beginning. Jump to another clip with black keys **1–11** and pick its take the same way. **SEQ** still uses the white keys for starts.

With Sketchbook **0.25** or later and matching firmware, record again in **Loop** or **Punch** on **SEQ** or **EDIT** to append to the assigned clip’s set. Previous takes keep their numbers. The trim and any take locks stay in place. A set holds at most 16 takes; recording ends at the next cycle boundary once it fills. For a fresh take outside the set, choose **Replace** or select an empty clip.

On **Trim**, picking another numbered take in the same set keeps the trim and changes the default for this pattern in every scene that uses it. To compare passes without changing the default, use **Comp**. **PRESET** browses the phone’s recordings, including earlier sets. Assigning another recording with PRESET resets the trim. The phone keeps the alternatives.

### Reduce background noise

With Sketchbook connected over USB, open **EDIT → Trim**, press **SEL** and select **DENOISE**. Turn **ALGORITHM** while listening. The default is **35**. Turn toward **100** to reduce more room noise, or down to **0** to bypass the filter. If soft notes disappear, back it down.

Save the project to keep the setting for that clip. It affects playback of every take in the clip, including take locks. It doesn’t change the original recordings or live mic monitor.

### Compare takes in EDIT

Stop playback, use the internal clock and close Reference. From **Steps**, tap **EDIT** twice: **Trim → Comp**. To compare performances, connect Sketchbook over USB and choose a pattern with a programmed start and at least two takes. If you have fewer, turn **SELECT** back to **Trim** to record another.

Comp starts with **one bar** selected. Turn **KNOB 1 (BAR)** while stopped or paused to select another whole bar. Each turn drops any unsaved preview and shows the takes already used there.

**Loop less than a bar.** Turn **KNOB 1** left past **BAR 1**. The label changes to **LEN**: **1/2 → 1/4 → 1/8 → 1/16**. These are note lengths. For example, in 4/4, **1/4** loops one beat. Turn **KNOB 3 (MOVE)** to slide the loop without resizing it. Turn **KNOB 1** right to grow the loop, then return to the bar containing its start. For a custom length, hold **OCT+** and tap two white keys.

**Use a different take on each bar.** At **SCALE 4** in 4/4, bars 1–4 start on steps **1**, **5**, **9** and **13**. For a four-bar recording with three takes:

1. Set **BAR** to **1**. Tap white key **1**, then **SEL**.
2. Turn **BAR** to **2**. Tap white key **2**, then **SEL**.
3. Turn **BAR** to **3**. Tap white key **3**, then **SEL**. Leave bar 4 alone to keep its previous take.
4. Return to **BAR 1**, tap **OCT−** to clear the loop, then press **PLAY** to hear the whole comp.

**Audition a take.** Press a white key or turn **KNOB 2 (TAKE)**. Even if two keys overlap, the last one you press wins. During playback the new take comes in at the same point in the phrase if it reaches that far. On a loop or step, **Pick take, then SEL** changes to **SEL confirm take 2** if you pick take 2. Press **SEL** to apply it. **TAKE APPLIED** confirms the edit. Press **PLAY** to pause without changing what **SEL** will apply. Check the bottom line:

- **LOOP 5–12** — **SEL** applies your choice to every highlighted step. To draw this loop on page 1, hold **OCT+**, tap white keys **5** and **12** in either order, then release **OCT+**. You can also press the two keys together. While holding **OCT+**, white keys mark positions, not takes. Turn **KNOB 3 (MOVE)** while stopped to slide both ends by a sixteenth. Tap **OCT+** alone to loop the current step.
- **STEP 8** — **SEL** changes only step 8. While stopped or paused, turn **KNOB 4 (CURSOR)** to scrub to a step, then turn **TAKE** or press white keys to hear that same moment from each pass. **PLAY** resumes the previous loop or free playback. An unapplied step choice lasts for that step only.
- **FREE** — **SEL** writes nothing, even when paused. Tap **OCT−** to clear the loop without restarting playback or erasing edits. Auditions yield to the next saved switch or clip start. Turn **CURSOR** while stopped to target one step, or select a new loop with **BAR** or **OCT+**.

While stopped, choosing a take previews the selected clip at the cursor in **STEP**, **FREE** or a single-step loop. Longer loops stay silent until **PLAY**. **MOVE** counts sixteenths; the footer and **CURSOR** count clip steps. On a 1/32 pattern each endpoint includes the full sixteenth containing it. If you see **Align to clip steps**, draw a range with whole steps or turn **CURSOR** to target just one.

Each step stacks the available takes with take 1 at the top. The longer, lit bar shows the saved take or the current preview. The solid cell marks the playhead or cursor. While stopped, press a black key **1–11** to switch to another assigned clip at the same position. A shorter clip limits the range and cursor to its end. **HOME** leaves Comp without applying the pending choice.

Comp doesn't change the clip default. Scenes sharing a pattern share its edits. Use arrangement **Undo** to revert an applied choice.

### Remove a take or clear a clip

Stop playback, select the clip, open **EDIT → Trim**, then tap **SEL**.

- **Remove Take N** removes the selected take from this clip’s set. With matching Sketchbook and USB connected, the remaining takes close the gap. Locks for the removed take return to the clip’s default; higher-numbered locks follow their takes. The last take can’t be removed this way.
- **Clear Clip** shows the selected lane (for example, **Clear Clip C11**). It unassigns the sound and clears numbered take locks only in the current pattern. It keeps the programmed starts so you can assign a different recording to the same pattern.

Press **SEL** again to confirm or **HOME** to cancel. Neither action deletes saved recordings or changes another clip’s assignment. Use arrangement **Undo** to restore the previous assignment and locks.

### Combine parts of different takes

For example, place one start at step 1. Open **EDIT → Trim** and choose take 2. To use take 3 for steps 5–8 only, lock take 3 at step 5 and take 2 at step 9. The voice continues from the same point in each take. You don’t need starts at 5 or 9.

- **Play it in.** During playback on **Trim**, hold the selected clip’s black key and tap the white key for the take. For example, on C11 hold black key 11 and tap white key 3 to switch to take 3 and save it on the current step. Release the black key to stop writing. The take keeps playing without changing the default.
- **Edit the exact step.** On **Trim**, hold a white step and turn **knob 1** to set **TAKE**. Choose **off** to clear just the lock. A short tap without turning the knob selects a default take instead. A lock on a start chooses its opening take. Between starts, a lock changes only an already playing voice. If that take is missing or too short at the switch point, the current take continues. The next ordinary start uses the default.
- **Move a transition.** On **Trim**, hold the white key with the numbered take lock and tap **OCT−** to move it earlier or **OCT+** to move it later, one step at a time. Keep holding the same key for more moves. The grid follows across pages and wraps at the pattern ends. A step that already has a take lock blocks the move. Starts, other locks and the recorded audio stay put.
- **Read the grid.** On **Trim**, holding a white key keeps the waveform visible. Turn **knob 1** or tap **OCT−** or **OCT+** while holding it to see the grid. Release the key to return to the waveform. **T1**, **T2**, etc. mark take changes and **Def** returns to the default. **SEQ** plays the same edits without showing take numbers. A vertical mark shows a start. The bar shows its estimated span using trim, tempo and playback mode, and fades behind the playhead. A span can cross a page or wrap around a short pattern. Loop playback fills the cycle. The display uses the default take’s duration, not the phone’s audio clock.

Save the project to keep your edits. Locks belong to the clip pattern. Copying a scene keeps its links to numbered patterns and copies any legacy Local locks. Undo restores the previous state. They refer to take numbers within the assigned recording set. Changing the set can change what those numbers play. Shortening **PAT LEN** hides later locks without deleting them. No audio is cut or overwritten.

### Play a verse

**Sing a verse over a repeating part.** Set a clap to **once** with starts on steps 5 and 13. On another sound, record a vocal while the backing plays. Trim the lead-in with **EDIT**. Stop playback. Press **SEQ**, set knob 4 to **verse**, and place one start where you want the vocal to enter. Press **PLAY**. The clap repeats as usual. The vocal plays through repeats and scene changes that keep the same numbered pattern. Later starts are ignored until you change patterns or stop and play again.

**Check iPhone** means recording hasn’t started yet. Check microphone permission or press **REC** to cancel. After 30 seconds LOOM cancels the request. For **No reply: open app**, open Sketchbook in front and check the USB cable. LOOM retries the connection, not the recording. Press **REC** again when ready. Open **Clips** in Sketchbook to see the live level, elapsed time, waveform and assigned sounds. With Sketchbook 0.43 and firmware that supports live waveforms, press **EDIT** on the FM-1 during the take to see the waveform grow. Press **REC** to finish and return to the saved waveform and trim controls.

The iPhone keeps the takes. LOOM saves their IDs, durations, edits and starts, not the waveforms or audio.

LOOM stores C1–C4, C5–C8 and C9–C11 in separate groups. Each group shares mix settings. Each pattern uses one record for starts and settings and one for recordings and trim, allocated as needed. Starts after step 64 use one extra record per pair of clips per pattern (for example, C9/C10). Each lock type uses one record per clip per 64-step section of a pattern. Clearing the last lock of that type there frees the record. **LANES FULL** means there is no free record.

You can arrange offline, but you need the same phone and library to hear the clips. The stereo return isn't included in LOOM's USB recording, desktop stem export or project backup. To share an original take, open **Clips → Recordings on this iPhone** in Sketchbook and tap the share button next to the recording.

Existing four-lane projects keep C1–C4. Avoid saving on older firmware: it can discard C5–C11, take locks or starts after step 64.

## The MOD track

The MOD track moves knobs slowly, over many bars. Use it to open a filter through a whole section or bring up a reverb before a drop. Each knob it moves is called a lane, and a pattern can have eight.

Each lane loops at its own length and scale. For example, you can repeat a five-step cutoff sweep in eighth notes while resonance moves over 16 quarter notes. Turn **ALGORITHM** to pick the lane, then set its timing:

- **KNOB 2** sets the length from 1 to 256 steps. It moves a step at a time up to 64, then a bar at a time. Hold **HOME** for one step per click at any length.
- **KNOB 3** sets the scale from one to 16 sixteenths per step. Hold **HOME** to move one sixteenth per click.

A new lane starts with the last length and scale you set in that pattern. You can also set them before adding the first lane. When you open an older project, each lane starts with its pattern's original timing.

### Open a filter over 32 bars

1. Turn **ALGORITHM** to MOD and press **SEQ**.
2. Turn **KNOB 1** to 1, so this scene plays MOD pattern 1.
3. Turn **KNOB 3** to 16, which makes each step last a bar. Turn **KNOB 2** to 32.
4. Press **SEL**. Under "new lane", set TRACK to T2, PAGE to Filter and KNOB to cutoff. Then choose ADD LANE.
5. Press white key 1 to put a value on the first bar, and turn **KNOB 4** down.
6. Press **OCT+** for the second half, press white key 16, and turn **KNOB 4** up.

Press **PLAY**, and the filter opens from bar 1 to bar 32.

<img src="img/screen-mod.png" width="240" alt="The Lanes page: a lane for T2's cutoff rising across the pattern, with its values as dots" title="A lane on the MOD track">

A quicker way to add a lane is LEARN, on the **SEL** list. Choose it, then turn the knob you want to move on any page. The knob needs to be one that sets an amount, so engines, models and effect types can't be lanes.

On the Lanes page, the white keys are the selected lane's steps, and **OCT−** and **OCT+** show its other bars. A step's key is lit when the lane has a value there. Tap a step to put the knob's current value on it, and tap it again to take it off. Hold a step and turn **KNOB 4** to set its value, which reads in the knob's own units, as on its page. With no step held, **KNOB 4** sets the step you tapped last. That step is outlined, and the knob reads STEP and its number. Here **KNOB 4** only ever sets the lane's values. It never moves the knob itself, which you play on its own page. To take the values off steps, hold them and press **SEL**.

### Shapes

Turn **PRESETS** to choose how the lane moves from one value to the next.

| Shape | How it moves |
| --- | --- |
| step | Jumps to each value <!-- curve: step --> |
| ramp | Moves evenly <!-- curve: ramp --> |
| slow start | Starts slowly, then speeds up <!-- curve: slow start --> |
| slow end | Starts fast, then slows down <!-- curve: slow end --> |
| smooth | Eases in and out. New lanes start with this <!-- curve: smooth --> |

### How it fits with the rest

When a scene or a song slot starts a different MOD pattern, all its lanes start together at step 1. When it has the same MOD pattern as the one playing, each lane carries on where it is, so a sweep can run across scenes. When the MOD track lets go of a knob, the knob glides back to its own value, or to the pattern's lock on it. That happens with a scene set to none ("-"), with the mute (black key 11 on Arrange), with a pattern that has no lane on that knob, and when you remove the lane. If the next pattern has a lane on the same knob, the lane carries on from where it is instead. When the mute ends, the lanes pick up from where the pattern is. When you stop, every knob goes back to its own value, as the locks do. The MOD track has no MIDI channel. It sends no CCs, and a lane's moves aren't sent out as the knob's CC.

You can still turn a knob while a lane moves it. Your hand wins until the lane reaches its next value.

To record a lane, hold **REC** on the Lanes page while the song plays, and turn **KNOB 4**. To change a lane's knob, clear it or remove it, press **SEL** and look under the lane's name.

A project has room for 96 lanes, shared between the MOD track and the knobs you've locked or recorded on steps.

## Mix and master

Press **GLO** for the mixer. If you see another page, press **GLO** again.

<img src="img/screen-mix.png" width="240" alt="The mixer: a meter for each track, and knobs for the two sends, pan and level" title="Mix">

Turn **ALGORITHM** to choose a track. The knobs set its sends to FX I and FX II, its pan and its level. On a drum track, each sound has its own sends, on the Sends page under **FX**.

With an [SMC-PAD connected directly over Bluetooth](SMC-PAD.md), Mix selects Cyan automatically. Use knobs 1–8 for track levels, or hold **HOME** while turning for pan. From the bottom, the rows mute tracks 1–4, solo 1–4, mute 5–8 and solo 5–8. Tap again to clear a switch.

### Mutes and solo

- Press a black key to mute a track's sound. Its echoes ring out.
- Hold **HOME** and press a black key to hear only that track. Keep holding to add more. Press any track's key by itself to end the solo.
- Hold **SEL** and press a black key to hear only the track's reverb and echoes.
- Hold a kit's black key and press white keys 1 to 11 to mute its sounds. Each key blinks off as its sound plays.

These mutes belong to the project, so they stay as they are when the scene changes.

Hold **GLO** to do all this from any other page. You can turn a knob with one hand and mute with the other. **GLO + white 9–16** mutes or unmutes **C1–C8** unless you're holding a kit key.

**Clip master:** On **GLO → Mix** (page 1), tap the **last black key (11)**. Turn **KNOB 4** to scale all eleven clips together, from silent to their original levels. **HOME + KNOB 4** restores 100%. This is saved with the project and leaves individual levels, step locks and instrument tracks alone. Select a track or FX key to return to its controls.

### The master

Turn **SELECT** past Mix for these pages:

| Page | Knobs |
| --- | --- |
| Clip mix (standard LOOM-8) | [Clip levels](#the-clips-audio-kit), sends and pan, then the two shared clip FX amounts |
| Clip FX I / II (standard LOOM-8) | Three effect controls and mix for all clips together |
| FX I, FX II | [The two shared effects](#effects) |
| Master EQ | Low, mid, high and drive. Drive makes the mix louder and denser |
| Master FX | One effect on the whole mix |
| Master Filter | A DJ filter for the drums, one for the other tracks, one for the mix, and their resonance |
| Master Out | The level of the drums, the level of the other tracks, the compressor and the pump |
| LFO | [An LFO shared by several tracks](#the-shared-lfo) |

Turn a master filter to the left to take away the highs, or to the right to take away the lows. In the middle it's off.

### Pump

Pump ducks the music each time the kick plays, and lets it swell back. Turn **KNOB 4** on Master Out. The drums stay at full level when a kit drives it.

On the **SEL** list, PUMP SOURCE chooses what drives it, and RELEASE how quickly the music comes back. It still works if the kick is muted, so you can pump to a kick nobody hears.

There are three ways to duck:

- The master pump ducks everything but the drums.
- The shared LFO, set to pump, ducks the tracks you choose.
- A track's own [LFO](#the-lfo), set to pump, ducks only that track.

### The shared LFO

The last page moves one knob on several tracks at once, such as the cutoff of the bass and two pads. Choose the shape, rate, amount and target with the four knobs, then press black keys 1 to 8 to choose the tracks. On a kit, press a white key to move just one sound. White key 12 goes back to all of them.

Its rate goes down to one sweep in 16 bars, and it starts over each time you press **PLAY**.

## Saving

LOOM-8 saves by itself a few seconds after you stop. It waits until it's quiet, because saving would interrupt the sound. To save right away, press **SAVE**.

### Projects

You have three projects. To see them, press **GLO**, press **SEL** and choose PROJECTS. Choose one to load it, or choose an empty one to start something new there. Stop the music first.

At power-on LOOM-8 opens the project you saved or loaded last.

To delete a project, choose it in PROJECTS, press **REC**, then press **SEL** to confirm or **HOME** to keep it. You can't undo this. If you delete the project you have open, LOOM-8 opens the one you used last, or starts a new one if there are no others.

To save a copy in another place, choose SAVE TO. You can also hold **SAVE** on Steps, Arrange or Mix and press white key 1, 2 or 3.

NEW PROJECT and empty slots start at 120 BPM with the Loom kit on T1 and Knit's sub on T2. T3 to T8 get a random pad, lead, keys, effect and pluck, bell or voice. RANDOMIZE T2 TO T8 keeps your patterns and mix but replaces the sounds. A project saves every knob as you left it, not the preset it came from. Hold **REC** and turn **2** to change **COUNT** for the current project.

To save only when you say so, turn AUTOSAVE off in [the settings](#settings), under PLAYING.

### Sketchbook

**LOOM Sketchbook (standard FM-1 only).** Connect your iPhone with a USB data cable and open Sketchbook. Stop playback and recording, close menus, then hold **HOME** and tap **SAVE**. Wait for **SKETCH SAVED**. This copies the whole working project, including unsaved edits, without using another slot. Normal autosave still applies to the open slot. Samples stay on the instrument.

To send a sample from Sketchbook, stop playback and recording, release the keys and select a melodic track. Tap **Send to Active Track** on the phone. **TEMP SAMPLE** means the track is ready to play. No slot or confirmation is needed, even with all three slots full. You can switch tracks, sequence the sample and unplug the phone. **11kHz** means the phone sent a lower-rate copy. Pitch and duration stay the same, with less treble. If a full-rate send won't fit, update Sketchbook as well: the FM-1 reports space but no longer converts samples. Loops and sliced samples need enough room for the original.

Loading the sound takes the working project out of autosave. Press **SAVE** to keep the whole project, including any other edits. Until then, switching projects or turning off LOOM-8 discards the working copy. The original recording stays on the phone. Any audio that no working or saved project uses becomes available for reuse. Sending a replacement needs room for both sounds. Keep the original on your phone: the audio sits outside the regular bank, isn’t part of a project or bank backup, and can be lost when the bank is rewritten.

To recall a sketch, save any edits you want to keep first. Choose **… → Send to LOOM** on the phone, then press **SEL** on LOOM to replace the working project or **HOME** to cancel. The recalled project has no slot. Use **SAVE TO** to keep it on the instrument.

### Presets and kits

To keep a sound, hold **SAVE** on any of the track's sound pages and press a white key, 1 to 16. For places 17 to 64, use SAVE AS PRESET on the **SEL** list. Every project can use your presets and kits.

You can load packs and share your own on [the presets page](https://charlesvestal.github.io/fm1-loom/presets/). Connect the FM-1 by USB, open a pack, drag the sounds to the places you want, and press Send to the FM-1. The page also opens Juno-106 and Prophet-5 patch banks and turns them into knit sounds.

### Back up to a computer

Save first, then connect the FM-1 by USB and open [the backup page](https://charlesvestal.github.io/fm1-loom/backup/) in Chrome or Edge. A backup has your three projects, presets, kits and samples.

Restoring replaces all of them. LOOM-8 asks on its screen before it starts. Press **SEL** for yes or **HOME** for no.

You can also save one project by itself: choose it next to Save. To restore only one, open its file or a whole backup, then pick the project and the slot it goes to. Everything else on the FM-1 stays as it is. A project's file doesn't hold its samples, but the page names the ones it plays. On LOOM-8 SD, this works for projects 1 to 3.

From a terminal, use `python3 base/tools/fm1_backup.py backup FILE --magic LM8B` for projects and presets, and `python3 tools/loom_samples.py backup FILE` for samples. Put `restore` in place of `backup` to send them back.

**Sharing with upstream LOOM-8.** The backup page saves a `.loom8` that upstream LOOM-8 can restore as well as this firmware. If the project uses anything upstream lacks, such as CLIPS, AUTO song slots, pickups, extra scales or the pattern library, it also saves a second file, `.loom8clips`, and says what upstream gets instead. Your browser may ask once to allow the two downloads. Keep the two files together. To restore here with everything, choose both files at once; the `.loom8` alone restores upstream's nearest equivalent. If the `.loom8` was changed since (for example re-saved on upstream), the page refuses its old `.loom8clips` and offers the `.loom8` by itself. Upstream's own backups and older LOOM-8 backups restore here directly. If the page can't make an upstream file (an incomplete backup, LOOM-8 SD), it saves LOOM-8's own format, as before, and says why. The export page reads the `.loom8` alone, so it renders upstream's nearest equivalent. From a terminal, `python3 tools/export_upstream.py mine.loom8 shared.loom8` and `python3 tools/import_upstream.py shared.loom8 back.loom8` do the same. See [docs/upstream-interchange.md](upstream-interchange.md).

## Export a song

The export page turns a project into audio on your computer, faster than it plays. Open [the export page](https://charlesvestal.github.io/fm1-loom/export/), press Read from the FM-1, or open a backup. Choose the song or a scene, and then what you want:

- Export gives you a stereo WAV.
- Export stems gives you the stereo mix and a file for each track, with the notes as a MIDI file. The tracks have their own effects, but not the send or master effects.
- Export MIDI gives you only the notes, as you wrote them. Tricks, players, weaves, throws and the conductor aren't in it.

Export starts from the last save, so save first.

## Connect other gear

### Bluetooth MIDI

With Bluetooth MIDI enabled and LOOM-8 running, the FM-1 shows up as a Bluetooth MIDI device named "FM-1" and four characters, such as "FM-1 5132".

- On a Mac, open Audio MIDI Setup, choose Window > Show MIDI Studio, click the Bluetooth button and connect to it.
- On an iPhone or iPad, connect from the music app you use. Look for Bluetooth MIDI in its settings.

Use **GLO → SEL → SETTINGS → BLUETOOTH** to set up Bluetooth MIDI. The standard firmware has no Bluetooth audio output, because its RAM goes to the Sketchbook link. The [Bluetooth audio edition](../BUILDING.md#bluetooth-audio-edition) (`loom-bta`) swaps the Sketchbook link for headphone and speaker output and keeps everything else; either edition installs over the other and your projects stay.

- **BT AUDIO** (Bluetooth audio edition) turns Bluetooth audio on or off, independently of BT MIDI. It persists across restarts, and the last device reconnects at power-on.
- **AUDIO DEVICE** (Bluetooth audio edition) shows the device playing. Press **SEL** to open the list: put the headphones in pairing mode, choose the device and press **SEL**. **LOOK AGAIN** searches again; **FORGET** removes a pairing. While streaming, the speaker and headphone jack are silent; use the jack for live playing, since Bluetooth adds latency.

- **BT MIDI** turns Bluetooth MIDI on or off. Turn **ALGORITHM** or press **SEL**. Switching it off ends Bluetooth MIDI connections and stops the FM-1 advertising. It is on by default, and your setting persists across projects and restarts.
- **MIDI DEVICE** shows the connected controller. Press **SEL** to choose one. If BT MIDI is off, turn it on first.

To connect a MIDI keyboard or controller, switch it on, then press **SEL** on MIDI DEVICE. LOOM-8 looks for Bluetooth MIDI devices while the list is open, and the list's first line says so. The devices it finds are marked "found". Turn **SELECT** to one and press **SEL** to connect. Its notes and CCs play LOOM-8 just as a computer's would, and what LOOM-8 sends goes to it too. To disconnect it, press **SEL** on MIDI DEVICE again, then on DISCONNECT. LOOM-8 has one Bluetooth MIDI link at a time, so while a computer or phone is connected to the FM-1, LOOM-8 can't connect to a device.

In the device list, press **SAVE** or **SEL** to connect the device you've chosen, and press **HOME** to go back to BLUETOOTH.

For the iPhone Sketchbook companion on compatible standard LOOM-8 firmware, tap **Bluetooth MIDI** in Sketchbook, select **FM-1 XXXX**, and wait for **LOOM-8 · Bluetooth MIDI**. Use USB for firmware installation or a saved-slot archive. Disconnect the SMC-PAD or another Bluetooth MIDI controller before pairing the phone.

### MIDI over USB and the jack

Connect the FM-1 to a computer by USB, and it appears as a MIDI device. The TRS jack is an input, so you can plug in a keyboard, a controller or a clock. LOOM-8 sends MIDI over USB and Bluetooth only.

Each track has its own MIDI channel. T1 to T8 start on channels 1 to 8, and you can change them with MIDI CHANNEL on the **SEL** list under **EDIT**. Notes on that channel play the track, and the track's own notes go out on it. Channels 12 to 16 play whichever track you've chosen.

A kit's eleven sounds are notes 36 to 46, starting at C2 on LOOM-8's screen. If your drum machine starts somewhere else, change FIRST NOTE on the kit's **SEL** list.

To choose scenes, send Program Change 0 to 31 on channel 11.

### Clock

By default, LOOM-8 follows a clock when one comes in, with its start and stop, and plays at its own tempo when there isn't one. Change this with CLOCK in [the settings](#settings), under MIDI.

- On receive, LOOM-8 follows an incoming clock.
- On send, LOOM-8 is the clock for everything else.
- On internal, it keeps its own tempo and sends no clock.

If your DAW starts in the middle of its song, LOOM-8 starts there too. On the Song page, it goes to the right slot and bar.

LOOM-8 keeps its own steady beat in time with the incoming clock, so steps don't wobble when the clock arrives unevenly. After a sudden tempo change, it takes about half a second to catch up.

Use SYNC, under MIDI in [the settings](#settings), to play ahead of the clock or behind it. A plus value plays earlier. On auto, LOOM-8 plays 75 ms early when the clock comes over Bluetooth, which arrives about that late, and on time otherwise.

### A MIDI controller's knobs

Four CCs turn the four knobs of whatever page you're on: 113, 114, 115 and 116, on any channel. Map a controller to those, and it follows you around LOOM-8.

You can also reach each track's main knobs directly on its channel. For the list, see [MIDI CCs](#midi-ccs). If your controller has endless knobs that send relative values, set CC IN to relative in the settings.

While you record, the CCs you send are recorded onto the track's steps.

### Play audio over USB

The FM-1 plays stereo audio from a connected phone or computer through its speaker or headphones.
If your host offers a USB output volume control, it adjusts only the sound coming from that host.
**MASTER** on the FM-1 still controls the overall listening level. Host playback volume does not affect the
FM-1 synth or the FM-1's USB recording feed.

### Record over USB

On your computer, the FM-1 is also an audio input with ten channels. Channels 1 and 2 are the mix, and 3 to 10 are tracks 1 to 8, each with its own effects but without the sends and the master.

Choose the level with USB AUDIO in the settings:

- With follows volume, the recording gets louder and quieter with **MASTER**.
- With full level, the recording is always at full level.
- With stereo, you record only the mix, at full level. Use it when a busy song needs all of the FM-1's power.
- With iPhone speaker, USB reconnects with stereo master capture and MIDI, but no playback to the FM-1. Open Sketchbook → Settings and help → iPhone Speaker → Start Listening. Switch back before playing CLIPS through the FM-1.

- With phone capture, channels 1 and 2 record only the stereo playback arriving over USB, not the FM-1 synth. Channels 3–10 are silent. You still hear the song and the synth through the FM-1, and **MASTER** changes what you hear without changing the capture level. With Sketchbook 0.40 or later and standard FM-1 Build 41 or later, leave **USB AUDIO** on its usual setting unless it’s **iPhone speaker**. That setting turns off USB playback, so switch out of it first. Queue a song and tap **More → Reference → Record iPhone audio**. Sketchbook switches to phone capture for the take only. Press Play in Control Center without leaving Reference. Tap **Stop and analyze** to practice by bar. Stop, discard, USB disconnect or one second without a renewal ends the override. On earlier versions that support phone capture, switch the setting on and back yourself. Some apps pause or mute playback during recording. If you use a different recorder, turn off input monitoring to avoid feedback. Phone capture alone does not sync the sequencer. Reference sends MIDI clock during playback.

On Windows, set your speakers or headphones to 44100 Hz in the Sound settings, because most DAWs need both devices at the same rate.

## LOOM-8 SD

LOOM-8 SD is a second version that plays samples from a memory card, so they can be as long as you like. It needs an m-card, which is a card slot you add to the FM-1, or a USB drive. Without either, use the standard LOOM-8.

| | LOOM-8 | LOOM-8 SD |
| --- | --- | --- |
| Projects | 3 | 16 |
| Your samples | 32 short ones, in mono | As many as the card holds, any length, in stereo |
| Samples in one project | 32 | 32 files from the card |
| Multisampled instruments | | Yes, with the multi engine |
| USB keyboards and controllers | Yes | Yes |
| USB drives | | Yes |
| Your own wavetables | 16 | |

### Install it

Installing LOOM-8 SD over the standard version erases your projects and presets, so [back up](#back-up-to-a-computer) first. You can restore the backup afterwards on LOOM-8 SD's own backup page.

1. Use a card or drive formatted as FAT32. Those of 64 GB and more usually come as exFAT, which LOOM-8 SD can't read.
2. Put the card in the m-card. If you're using a USB drive, plug it into your computer.
3. Open [the install page](https://charlesvestal.github.io/fm1-loom/install/card/). At the end, it copies LOOM-8's sounds to the card or the drive.
4. Switch the FM-1 off and on.

### Add samples

Put the card or the drive in your computer, open [the card samples page](https://charlesvestal.github.io/fm1-loom/samples/card/) and press Choose the card's top folder. Drop your files or folders on the page. It packs long sounds so that more of them can play at once. Connect over USB works without taking the card out, but it's slow.

You can also copy WAV files to the card's `samples` folder yourself. Files at 88.2 or 96 kHz won't load. A long one shows "preparing" the first time, while LOOM-8 packs it.

When you open a project that slices long samples, the top of the screen shows PREPARING SAMPLES for a few seconds. You can press **PLAY** right away, but the first slices may start late until the message clears.

To choose a sample, press **SEL**, choose the sample row and press **SEL** again for the card's folders. LOOM-8 plays each file as you stop on it, and loads it when you press **SEL**. To change when you hear them, set AUDITION in [the settings](#settings), under PLAYING.

Loops from the card play at their own speed. They don't follow the tempo.

### Record a sample

The Sampler records what a computer or a phone plays over USB, and LOOM-8 loads the recording into the sound you came from. It runs from the m-card, not from a USB drive. The installer puts it there. If LOOM-8 says NO SAMPLER, open [the card samples page](https://charlesvestal.github.io/fm1-loom/samples/card/) and press Add the Sampler.

1. Choose a track with the sample or slice engine, or a kit sound that plays a sample. Press **SEL** and choose RECORD SAMPLE. The screen goes dark for a moment and the Sampler opens.
2. Connect the computer or phone by USB and choose FM-1 Sampler as its sound output.
3. Press **REC** to start and again to stop.
4. Set the start and end with the knobs. Press **SEL** to normalize a quiet recording.
5. Press **SAVE**, type a name on the piano keys or keep the one it suggests, and press **SAVE** again.

You're back in LOOM-8 with the new sample loaded. To leave without a sample, press **HOME** in the Sampler. Either way the project is as you left it: if it had unsaved changes, they're still there and still unsaved.

### Play a multisampled instrument

The multi engine plays instruments sampled note by note, such as a grand piano. On the card samples page, press Add an SFZ folder or Add an SF2 file and choose the instruments you want. If the samples are in a different folder from the SFZ files, choose the folder that holds both.

Then set a track's engine to multi, press **SEL**, and choose the inst row. VEL at 0 plays at the velocity of your keys. TUNE moves it up to 50 cents, and MOD works as a mod wheel if the instrument uses one. A project can have eight instruments.

### How many notes can play

A multi track can play ten notes at once. Short sounds play from memory, but long ones come from the card, which can keep up with about seven in stereo or fourteen in mono. Delays and reverbs use some of the same memory.

To see what's holding you back, press **GLO** and turn **SELECT** to the last page, Voices. It shows how many notes are playing and why any were cut off.

### Use a USB drive instead of the m-card

The FM-1 doesn't power its USB port, so you need a powered OTG cable or hub.

1. Press **GLO**, press **SEL** and choose SETTINGS.
2. Set USB PORT to host and CARD to USB drive.
3. Plug the drive into the FM-1.

While USB PORT is on host, a computer can't see the FM-1. Set it back to standard before you take the drive out or connect a computer.

### Use a USB keyboard or controller

This works in both versions. Set USB PORT to host (in LOOM-8 SD, also set CARD to m-card), and plug the keyboard in through a powered OTG cable or hub. It plays LOOM-8, and LOOM-8's notes go to it. The port runs one device at a time, and audio devices don't work.

### Back up the card

The backup page saves projects 1 to 3, your presets and your kits. Projects 4 to 16 and your samples are only on the card, so copy its `FM1` and `samples` folders to your computer as well.

## Cheat sheet

### How do I…

| How do I… | Do this |
| --- | --- |
| choose a track | Turn **ALGORITHM**. <!-- hint: turn ALGORITHM --> |
| change the tempo | Hold **HOME** and turn **SELECT**. <!-- hint: hold HOME; turn SELECT --> |
| undo | Hold **HOME** and press **REC**. To redo, hold **HOME** and press **PLAY**. <!-- hint: hold HOME; press REC, PLAY --> |
| stop every sound | Hold **SEL** and press **PLAY**. <!-- hint: hold SEL; press PLAY --> |
| write a beat | Press **SEQ**. Press a black key for the sound, then white keys for the steps. <!-- hint: press SEQ; black 1; white 1,5,9,13 --> |
| write a note or a chord | On Steps, hold **SEQ** and play it. Let go and press a step. <!-- hint: hold SEQ; white 3,5,7 --> |
| play along with the steps | On Steps, tap **SEQ**. Tap it again to go back. <!-- hint: press SEQ --> |
| make a note longer | Hold its step and press a later one. <!-- hint: white 1,5 --> |
| change a step's note | Hold the step and turn **KNOB 4**. <!-- hint: turn KNOB 4; white 5 --> |
| move a step | Hold it and press **OCT−** or **OCT+**. <!-- hint: press OCT−, OCT+; white 5 --> |
| see the next bar | On Steps, press **OCT+**. <!-- hint: press OCT+ --> |
| give a step a chance | Hold it and turn **KNOB 3**. <!-- hint: turn KNOB 3; white 5 --> |
| add a trick | Hold the step, press **ARP** and turn **KNOB 1**. <!-- hint: press ARP; turn KNOB 1, KNOB 2; white 5 --> |
| lock a knob on a step | Hold the step, press **EDIT**, **ENV**, **LFO** or **FX**, and turn the knob. <!-- hint: press EDIT; turn KNOB 1; white 5 --> |
| clear a knob's locks | Hold **SEL** and turn the knob. <!-- hint: hold SEL; turn KNOB 1 --> |
| make a variation | On Steps, press **SEL** and choose COPY TO EMPTY. <!-- hint: press SEQ, SEL --> |
| record live | Hold **REC** and press **PLAY**. <!-- hint: hold REC; press PLAY --> |
| record a knob | While it plays, hold **REC** and turn the knob. <!-- hint: hold REC; turn KNOB 1 --> |
| turn the click on or off | Stop, hold **REC** and turn **KNOB 1**. <!-- hint: hold REC; turn KNOB 1 --> |
| change the sound | Press **EDIT** and turn **PRESETS**. <!-- hint: press EDIT; turn PRESETS --> |
| change the engine | Hold **EDIT** and turn **ALGORITHM**. <!-- hint: hold EDIT; turn ALGORITHM --> |
| put a knob back to its default | Hold **HOME** and turn it. <!-- hint: hold HOME; turn KNOB 1 --> |
| load my own samples | Open [the samples page](https://charlesvestal.github.io/fm1-loom/samples/) with the FM-1 connected by USB. |
| add an effect | Press **FX** and turn **PRESETS**. <!-- hint: press FX; turn PRESETS --> |
| turn on the arp | Press **ARP** and turn **KNOB 1**. <!-- hint: press ARP; turn KNOB 1 --> |
| play a throw | Press **FX**, turn **SELECT** to Throws and hold a key. <!-- hint: press FX; turn SELECT; white 1-7; black 1-5 --> |
| play a chord progression | Turn **ALGORITHM** to COND, press **SEQ** and write chords on the steps. <!-- hint: turn ALGORITHM; press SEQ; white 1,5,9,13 --> |
| weave two patterns | Press **ARP**, turn **SELECT** once, then choose a track with a black key and its pattern with a white key. <!-- hint: press ARP; turn SELECT; black 3; white 1 --> |
| make a new scene | Press **HOME** and press an empty white key. <!-- hint: press HOME; white 2 --> |
| mute a track in this scene | Press **HOME** and press its black key. <!-- hint: press HOME; black 1 --> |
| mute a track from anywhere | Hold **GLO** and press its black key. <!-- hint: hold GLO; black 1 --> |
| solo a track | Hold **GLO** and **HOME**, and press its black key. <!-- hint: hold GLO, HOME; black 1 --> |
| make the mix pump | Press **GLO**, turn **SELECT** to Master Out and turn **KNOB 4**. <!-- hint: press GLO; turn SELECT, KNOB 4 --> |
| filter the whole mix | Press **GLO**, turn **SELECT** to Master Filter and turn **KNOB 3**. <!-- hint: press GLO; turn SELECT, KNOB 3 --> |
| save | Press **SAVE**. <!-- hint: press SAVE --> |
| keep a sound | On a sound page, hold **SAVE** and press a white key. <!-- hint: hold SAVE; white 1 --> |
| load a project | Press **GLO**, press **SEL** and choose PROJECTS. <!-- hint: press GLO, SEL --> |
| delete a project | Press **GLO**, press **SEL**, choose PROJECTS, then a project, and press **REC**. <!-- hint: press GLO, SEL --> |
| connect headphones | Plug wired headphones into the FM-1’s headphone jack. Bluetooth is for MIDI only on standard firmware. |

### Every page

Turn **SELECT** to go from one page to the next, in this order.

| Button | Page | Knobs |
| --- | --- | --- |
| **HOME** | Arrange | tempo, groove, groove amount, the track's pattern |
| | Song | slot, scene, bars, at end |
| **SEQ** | Steps | pattern, length, scale, direction |
| | Feel | groove, gate, rotate, ramp |
| | Euclid | pulses, length, offset, velocity |
| **SEQ**, step held | Step | velocity, length, chance, pitch |
| | Nudge | nudge |
| **ARP**, step held | Tricks | trick 1, its value, trick 2, its value |
| | Chances | a chance for each trick |
| | Players | a player for this step (synth tracks) |
| **EDIT** | Engine | the engine's own, on one to four pages |
| | Notes | mode, portamento, bend, octave |
| | Output | group, low cut, volume |
| **EDIT**, kit | Engine | the sound's own, on one or two pages |
| | Sound | model, random, pan, volume |
| | Sends | to FX I, to FX II |
| **EDIT**, COND | Engine | key, scale, hear, snap |
| | Routing | black keys choose which tracks follow |
| | Follow | the track the chords come from |
| **EDIT**, THROW | Throws | latch, drum filter, melodic filter, mix filter |
| **ENV** | Amp Env | attack, decay, sustain, release |
| | Filter | cutoff, resonance, envelope, key tracking |
| | Filter Env | attack, decay, sustain, release |
| | Mod Env 1, Mod Env 2 | attack, decay, release, amount |
| **ENV**, acid | Envelope | attack, decay, accent decay, length |
| | Filter | cutoff, resonance, env mod, low cut |
| | Mod Env 1, Mod Env 2 | attack, decay, release, amount |
| **ENV**, kit | Amp Env | attack, hold, decay, delay |
| | Filter | cutoff, resonance, envelope, drive |
| | Filter Env | attack, decay, envelope |
| | Kit Filter | low cut, compression, drive, high cut |
| **LFO** | LFO, LFO 2 | type, then the type's own |
| **FX** | Insert 1, Insert 2 | the effect's three, mix |
| | Sends | to FX I, to FX II, pan, level |
| | Throws | latch, drum filter, melodic filter, mix filter |
| **ARP** | Players | player, then its own |
| | Weave | from, pattern, keep, plays |
| | Players 2 and up | the rest of the player's knobs |
| **GLO** | Mix | to FX I, to FX II, pan, level |
| | FX I, FX II | the effect's three, return |
| | Master EQ | low, mid, high, drive |
| | Master FX | the effect's three, mix |
| | Master Filter | drums, melodic, mix, resonance |
| | Master Out | drums, melodic, compressor, pump |
| | LFO | shape, rate, amount, target |
| | Voices (LOOM-8 SD) | none |

"Hear", on the conductor, makes another track play the chords you play on the conductor's keys, so you hear them.

### Trick values

Turn **KNOB 2** or **KNOB 4** to set a trick's value.

| Trick | Values | Starts at |
| --- | --- | --- |
| pulse, hold | 1 to 9 more steps, random | 4 |
| ratchet | 1 to 9 hits, random | 2 |
| velocity | 4, 8, 16, 32, 64, 100, 112, 127, 0, random | 64 |
| ramp up, ramp down, random | 2 to 6 notes over one octave, 2 to 5 over three, random | 5 in one octave |
| glide | 10 to 80 %, off, random | 40 % |
| bend | down-up, up-down, bump down, bump up, spring out, spring in, fade down, fade up, random 1, random 2 | down-up |
| tonality | ignore, transpose, oct up, 5th up, 3rd up, semi up, semi down, snap 33, 66 or 100 % | 5th up |
| jump | to any beat of the pattern, forward, back, fwd or back, stay, align, random | to step 13 |
| cycle lock, cycle trick, cycle step | on every 1st to 9th time, random, then "not" on that time, then only the 1st of so many | every 2nd |
| flam | 1 to 9, from close to far, random | 4 |

### Settings

Press **GLO**, press **SEL** and choose SETTINGS. These belong to the FM-1, so they stay the same whichever project you load. The value in bold is the one LOOM-8 starts with.

| Setting | Values | What it does |
| --- | --- | --- |
| USB PORT | **standard**, host | Host lets you plug in a USB keyboard. In LOOM-8 SD, a USB drive too |
| CARD | **m-card**, USB drive | Where your samples are. LOOM-8 SD only |
| BT MIDI | **on**, off | Bluetooth MIDI |
| MIDI DEVICE | | Connect a Bluetooth MIDI keyboard or controller |
| USB AUDIO | **follows volume**, full level, stereo, iPhone speaker, phone capture | USB recording source/level or input-only stereo monitoring |
| CLOCK | internal, send, **receive** | Who keeps time |
| NOTES OUT | **on**, off | Sends the tracks' notes |
| SYNC | **auto**, -20 to +150 ms | How far ahead of the incoming clock LOOM-8 plays |
| CC OUT | **on**, off | Sends a CC when you turn a knob |
| PROGRAM CHANGE OUT | on, **off** | Sends a program change with each scene |
| CC IN | **absolute**, relative | What your controller's knobs send |
| OTHER CHANNELS | **play selected**, ignore | What channels without a track do |
| LIGHTS | off, **on**, keys | Which keys and buttons glow |
| THEME | tape deck, blueprint, **b/w** | The screen's colors |
| LARGE TYPE | on, **off** | Bigger text |
| HELP CARDS | **on**, off | Show a reminder when you hold a button |
| SHOW MODULATION | **on**, off | Shows what LFOs and envelopes do to the knobs |
| AUTOSAVE | **on**, off | Saves by itself when you stop |
| LOOP THROWS | **back in time**, where it left | Where a track goes after a stutter, a repeat or an echo |
| AUDITION | off, **when stopped**, on | Plays a sample as you browse |

### MIDI CCs

These work on the track's own channel. A value of 64 or more mutes.

| CC | Synth track | Kit |
| --- | --- | --- |
| 7 | Level | Level |
| 10 | Pan | Pan |
| 91, 93 | Sends to FX I, FX II | Every sound's sends, together |
| 9 | Mute | Mute |
| 74, 71 | Cutoff, resonance | The kit filter's high cut, low cut |
| 73, 75, 72 | Attack, decay, release | |
| 5 | Portamento | |
| 1, 76 | LFO amount, rate | |
| 64 | Sustain pedal | |
| 94, 95 | Mix of Insert 1, Insert 2 | Mix of Insert 1, Insert 2 |
| 16 to 26 | | Mutes sound 1 to 11 |
| 80 to 90 | | Pan of sound 1 to 11 |
| 102 to 112 | | Level of sound 1 to 11 |

A MIDI track listens only to CC 9. FX I is on channel 9, FX II on channel 10 and the master on channel 11.

| CC | FX I and FX II | Master |
| --- | --- | --- |
| 7 | Return | Level |
| 16, 17, 18 | The effect's knobs | EQ low, mid, high |
| 19 | Return | Drive |
| 20 | | Master FX: which effect |
| 21, 22, 29 | | Master FX: its knobs |
| 23 | | Master FX: mix |
| 24, 25 | | Level of the drums, of the melodic tracks |
| 26, 27, 28 | | Compressor, pump, pump release |
| 30, 31 | | Master Filter: drums, melodic |
| 74 | Low-pass | Master Filter: the mix |
| 75 | High-pass | |
| 71 | | Master Filter: resonance |
| 93 | Send to FX II (FX I only) | |

CC 113 to 116, on any channel, turn **KNOB 1** to **KNOB 4** of the page on the screen.

LOOM-8 sends the same CCs when you turn a knob by hand. It doesn't send locks or recorded knobs, except on MIDI tracks.

## Troubleshooting

### Something isn't playing

- Press **GLO** and check the mixer. A track can be muted there, or left out of a solo.
- Press **HOME**. The track can also be muted in this scene, or have no pattern ("-").
- If some steps are missing, look above the knobs for "woven". A [weave](#weave) is on.
- If a break or a sample is silent, it may not be on your FM-1. The screen says what to add.
- Only three kits can play at once. The screen says which track is silent.
- If you hear nothing at all, check the volume and the headphone jack.
- If an effect says "memory full", see [When memory runs out](#when-memory-runs-out).

### LOOM-8 crashed

A red CRASH screen appears, and LOOM-8 restarts after a few seconds. If it keeps happening, take a photo of the screen and [open an issue](https://github.com/charlesvestal/fm1-loom/issues). Say what you were doing.

After two failed starts in a row, the FM-1 starts in SAFE MODE, without sound. Connect it by USB and install LOOM-8 again from [the install page](https://charlesvestal.github.io/fm1-loom/install/), or put M-VAVE's own firmware back from there. Press **PLAY** to try LOOM-8 again.

### Update mode

Hold **REC** while you switch the FM-1 on. If you chose to install m-bootloader with the web installer, the installer can now reach the FM-1. Hold **PLAY** instead for m-bootloader's recovery menu.

### Recover an FM-1 that won't start

Without m-bootloader, update mode shows a blank screen, and the web installer can't see the FM-1. On a Mac, you can still put M-VAVE's firmware back with your USB cable. M-VAVE's own M-FLASHER can do it too.

Open Terminal, paste this line and press Return:

```
bash -c "$(curl -fsSL https://raw.githubusercontent.com/hugelton/felucca-bsp/main/tools/fm1_rescue.sh)"
```

1. If a window offers to install the command line developer tools, click Install. When it's done, paste the line again.
2. If it asks for a password, type your Mac's password and press Return. Nothing shows while you type.
3. When it says it's waiting, plug in the FM-1 and hold **REC** while you switch it on. The script saves a copy of the FM-1's memory in a folder called `fm1-rescue` in your home folder.
4. Type **yes** and press Return. Leave everything plugged in until it says it's restarting the FM-1.

The FM-1 starts with its original firmware, and you can install LOOM-8 again. The script never touches the bootloader, and it's safe to run more than once. If it fails, copy everything in the window into [an issue](https://github.com/charlesvestal/fm1-loom/issues).

If the FM-1 never shows up, Felucca's [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter), a small board wired to the USB lines, can still reach it.

### Is this the same as Loom FM-1?

No. Loom FM-1 is a different firmware by another author. On The Firmware Hub, this one is called LOOM-8.

## Screen reader

LOOM-8 can speak. Connect the FM-1 by USB and open [the screen reader](https://charlesvestal.github.io/fm1-reader/) in Chrome or Edge. It says each page, knob, step, scene and message as it changes, and reads the whole screen when you ask.

## Credits

LOOM-8's way of working owes a great deal to teenage engineering's OP-XY. LOOM-8 is not affiliated with teenage
engineering. It is built on fm1-base and felucca-bsp, from Felucca by Leo Kuroshita (Hügelton Instruments), and it
borrows Polly's menus and X0X's sequencer discipline. The idea for the export page came from Bloomy, gfcalvi's
fork of LOOM-8. The fix that keeps the conductor's chord across the bar lines of a song comes from
[HeiaH-Shroom](https://github.com/HeiaH/HeiaH-Shroom), Lucien Kreiser's fork of LOOM-8.

Cane and voile are Mutable Instruments Braids by Émilie Gillet (MIT). Acid is X0X's 303, from Open303 by Robin Schmidt (MIT), with jc303's Devilfish ranges by midilab and dm-Rat's RAT drive by Dave Mollen (GPL-3.0). That makes LOOM-8 GPL-3.0 as a whole. The plate reverb is after 9W9 by athousanddetails, and its PlayStation modes are PSXVerb's. Lush and lush S follow Jon Dattorro's plate design, which Mutable Instruments' Clouds and Rings also use.

The x drum models come from Omodaka9375's MACHINEDRUM. Sophie is Matt Estela's, and clang is digisophie, which is Sophie as made for the Digitakt. The 909 models are from 9W9 by athousanddetails. Tartan is the engine from Chordism.

The factory breaks are free loops by u/FCTRYBEATS. The 909 kick, snare and clap are renders of 9W9 by
athousanddetails, and the hat is ER-99's, by Matthew Cieplak. The recorded instruments come from the Versilian
Studios Chamber Orchestra 2 Community Edition (CC0).

Bluetooth runs on Optimist's own stack by Henri David (MPL-2.0), with Android's SBC encoder (Apache-2.0), micro-ecc
by Kenneth MacKay (BSD-2-Clause), and the radio's set-up after JieLi's AC79 SDK (Apache-2.0).

LOOM-8 SD reads USB drives with code that follows [MDJ](https://mdj.mlcmgmt.workers.dev) by Midlife Crisis
Management (MPL-2.0).
