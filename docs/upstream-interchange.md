# Exchanging LOOM-8 projects with upstream `68b855f`

Keep your original backup. **Do not open a private store directly with upstream**, even if the settings say 40. Older private builds used that number for different pattern layouts: upstream can read the tempo but lose the notes. Use the exporter below instead. It works offline and does not install firmware or write to the instrument.

## Upstream → fork

Stop playback, save, then make a standard `.loom8` backup with upstream. Restore that file normally in the fork. Load the desired slot explicitly if the fork starts a fresh project. Saving it writes the private format. Simulator users can also use `storesave` and `storeload` with the entire store. The fork accepts upstream v2 and previous private v3 backups, including stores that still contain a mix of old slot formats.

## Fork → upstream

Stop playback and save all changes. Export a complete standard FM-1 backup, including the sample bank if needed. On a little-endian computer with Python 3, a C11 compiler (`CC`, default `cc`), zlib development files and the fork's pinned `base/` dependency, run from this directory's parent:

```sh
python3 tools/export_upstream.py private.loom8 public.loom8
```

Restore **public.loom8** with upstream. For a simulator project use `python3 tools/export_upstream.py private.bin public.bin` with the `storesave` file, then `storeload public.bin`, `reboot`, and `projload 2` (substitute the saved slot). Files are recognized by contents. A store is not a backup: it does not include the sample bank. The exporter never overwrites an existing destination. A restore replaces saved state on the target; back it up first.

The exporter checks every slot and fails the entire conversion if any cannot transfer. It writes the same three slots, kits and user presets, recomputes project and backup checksums, and carries a supplied `LSMP` sample section through unchanged. It neither creates missing samples nor renders audio. Both instruments need matching samples. Device/editor preferences such as boot behavior, entry velocity, CLIPS defaults and template settings do not transfer. Different firmware can sound different even with identical saved notes.

- The factory sample bank and factory presets are upstream's (17 sample rows, user samples at 17..48), so public projects load unchanged and export unchanged.
- Private saves of format 168, and untagged private v40 saves with MOD lane timings, were written while the fork had an 18th factory row (Steinway B at 17, user samples at 18..49). On load, and in the exporter, their user-sample references move down by one, and Steinway B becomes the factory piano (row 5). Tracks, drum keys, step locks and MOD pages follow the same mapping; sample data is never touched. In an untagged v40 save, a track's own reference to user sample 32 was out of range before the mapping and falls back to its default. User presets and kits are stored in upstream's presets format and are not remapped: a private one that picked a user sample, or Steinway B, plays the next sample up; pick it again.
- Every MOD pattern must have one common timing across all its lanes. The exporter uses the actual lane timing, not the default for newly added lanes. It preserves continuation pages and trick conditions.
- Private-only track/MOD scales, CLIPS rows, scene pickups/trims, AUTO or fractional song slots, and a populated private library have no safe equivalent. Conversion stops rather than muting, flattening or throwing them away. Keep such projects in the fork.
- Use complete standard backups, not SD images or partial restores. Unsupported versions, unknown sections, invalid checksums, inconsistent streams and projects exceeding the target capacity are refused. For pre-39 projects, load and resave in the fork first. The tool expects valid firmware-generated projects; it is not a repair tool.

## Wire formats

The settings object (`LOM8`, little-endian format at byte 4) and the pattern stream's **uncompressed** length distinguish these layouts. The packed stream version remains 2. The common prefix is 71,940 bytes.

| Settings format | Raw bytes | After the common prefix |
| --- | ---: | --- |
| 39 | 71,940 | Nothing |
| 40 upstream | 71,948 | Trick conditions |
| 40 private, lanes only | 72,132 | MOD lane timings |
| 40 private, combined | 72,140 | MOD lane timings, then trick conditions |
| 168 (`0xA8`) private | 72,140 | Same combined data, now tagged; Steinway B at factory row 17 |
| 169 (`0xA9`) private | 72,140 | Same combined data; upstream's factory rows |

The new private `LM8B` backup is version 4: the 24 upstream objects plus object 26, as in private v3. The exporter writes a real upstream v2 image with 24 objects, not a relabeled v4. The private Sketchbook transfer envelope still uses its existing wire identifier 40; it is neither a slot nor a v2 backup. The device validates the compressed length/layout before applying a sketch and uses 169 for new saves. A sketch's sample references are read with upstream's factory rows.

## Repeatable cross-build test

Use separate source trees for the fork and upstream `68b855f`, each with its own pinned dependencies. Build each host with `./build.sh --host`. From the fork:

```sh
python3 -B tests/host/upstream_interchange.py /absolute/path/to/upstream/app/build/host/loom_host
```

The test starts fresh simulator processes for the two directions and both containers. It checks notes on multiple pages, MOD, song structure, continuation records, conditional trick playback, legacy imports, refusal cases and a full upstream project dump before and after the round trip (excluding the save counter). No device or network is needed.
