# Pattern favorites: upgrade checks

On a test instrument with a verified backup, confirm that Steps and MOD have no SAVE FAVORITE or LOAD FAVORITE entries. Compare the library in backups made before and after upgrading, including any legacy MOD entries. Confirm that Sketchbook can still send a phrase to a compatible track without replacing the track’s sound. Edit a MOD lane, save the project and check the lane after reopening.

## Historical checklist for firmware with local favorites

Use the following only to test old firmware or prepare fixtures before upgrading.

Run on a spare FM-1 or with a verified backup of your own projects. Use the same edition before and after the test. This is a checklist, not a claim that the checks have passed.

1. **Prepare two projects.** In A, program a bass phrase with a chord, an off-grid note and a cutoff lock. Make a kit groove with kick and snare on the same step and two hats of different velocities. Make a MOD filter rise with its own length and step rate. In B, choose a different bass patch and kit; set a distinctive mixer level and MIDI channel. Save both projects.
2. **Save three favorites from A.** Write down the three slot numbers. Change the source sequences, save the project, then power-cycle. Look for the same slot numbers from B, not just from A.
3. **Recall the bass phrase in B.** Start with two scenes that share B’s original phrase. Recall into one scene. Check the chord and nudge, and verify the cutoff lock was not copied, then switch scenes: the other scene must still play the original. Check that the sound, mixer and MIDI channel did not change. A source lock on an unsupported knob must not prevent note recall or change that knob.
4. **Recall the kit groove.** Confirm kick and snare still coincide, the hats keep their accents, and the destination kit supplies the sounds. Check that drum favorites do not appear as loadable melodic phrases.
5. **Recall the filter rise onto a different parameter.** Use an occupied send lane in a MOD pattern shared by two scenes. Cancel replacement first: nothing should change. Repeat and accept. Check the new target’s range, curve, length and rate, the untouched neighboring lane, and the original scene.
6. **Check library and playback behavior.** Cancel an overwrite, verify the original beat, then confirm an overwrite with a different beat. Delete another slot. Restart and check both changes. Try recall with no free pattern; confirm an explanation and no changes. During playback, check the documented behavior for save and recall and listen for hanging notes, discontinuities or disruption to an unrelated track.
7. **Check backups on disposable data.** Back up the library and projects, delete a favorite, restore, and verify its slot number and musical contents. Restore a pre-favorites backup: the project should change, the library should not. Repeat for standard and SD builds; record version, edition, capacity, and results separately.

Do interrupted-write and full-storage fault injection in the simulator first. Do not interrupt power to a device holding the only copy of a project.
