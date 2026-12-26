# Exchanging LOOM-8 projects with upstream LOOM-8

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
- Private saves of format 168, and untagged private v40 saves with MOD lane timings, were written while the fork had an 18th factory row (Steinway B at 17, user samples at 18..49). On load, and in the exporter, their user-sample references move down by one, and Steinway B becomes the factory piano (row 5). Tracks, drum keys, step locks and MOD pages follow the same mapping; sample data is never touched. User sample 32 (row 49) is kept through the mapping. User presets and kits are stored in upstream's presets format and are not remapped: a private one that picked a user sample, or Steinway B, plays the next sample up; pick it again.
- Every MOD pattern must have one common timing across all its lanes. The exporter uses the actual lane timing, not the default for newly added lanes. It preserves continuation pages and trick conditions.
- Fork-only content has no upstream equivalent: track/MOD scales beyond 1/16, CLIPS rows, scene pickups/trims, AUTO or fractional song slots, MOD patterns whose lanes use different timings, a populated pattern library, and fork preferences (CLIPS count-in, new-project template, help cards, step entry). By default the exporter writes upstream's nearest equivalent into `public.loom8` (nearest shared scale, AUTO as the scene's longest pattern in whole bars, fractional slots as one bar, pickups and trims cleared, CLIPS rows removed, the first lane's MOD timing, no library) and lists each change. It also writes the **companion** `public.loom8clips`: the fork's original backup image, without its sample bank, tagged with the SHA-256 of the upstream image. Upstream never sees the companion. Pass `--strict` to refuse such projects instead.
- `python3 tools/import_upstream.py public.loom8 back.loom8` rebuilds the fork's original from the pair, using the sample bank in `public.loom8`. The companion's digest covers the backup image, not the sample bank: the rebuild takes whatever bank `public.loom8` carries now, so samples replaced on upstream play in the rebuilt projects too. It refuses a companion whose upstream file was changed (for example re-saved on upstream); `--upstream-only` takes the upstream file as it is. Without a companion it copies the upstream file, which the fork restores directly. Simulator stores work the same way (`public.binclips`).
- The device (`backup` over USB with `fm1_backup.py`) still writes the fork's own `LM8B` v4 with object 26, which upstream rejects. The **backup page** exports instead: a whole-device backup downloads as the upstream `.loom8` (v2, samples included) and, only when something was flattened, the `.loom8clips` companion. Its exporter is `app/web/backup/upstream.js`, a JavaScript port of this exporter, `tools/upstream_slot.c` (including `app/lz.c`'s compressor) and the importer that produces the same bytes. Before offering the pair, the page rebuilds the original from it and compares. If it can't export (an incomplete or LOOM-8 SD backup, damage, an unknown format) or the check fails, it downloads the private v4 backup unchanged and says why. A one-project file stays private. On restore the page takes one file as it is (upstream v2, private v3/v4), or a `.loom8` with its `.loom8clips`, which it joins as `import_upstream.py` does. A companion alone, or one whose upstream file changed, is refused; the message offers the `.loom8` by itself. `tools/make_pages.py` inlines both scripts and hooks them into fm1-base's page (`UPSTREAM_HOOKS`; a missing anchor fails the build).
- A standard FM-1 bank installed by a fork build with Steinway B may still hold its factory entry. No factory row plays it, on either firmware. Upstream takes a bank of at most 45 entries, so a bank with all 32 user slots, all 13 factory entries **and** Steinway B (46) would be refused there; reinstall the factory set from the samples page before backing up.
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

The new private `LM8B` backup is version 4: the 24 upstream objects plus object 26, as in private v3. The exporter writes a real upstream v2 image with 24 objects, not a relabeled v4. The private Sketchbook transfer envelope still uses its existing wire identifier 40; it is neither a slot nor a v2 backup. The device validates the compressed length/layout before applying a sketch and uses 169 for new saves. Bit 7 of `rsv[8]` (`SK_ROWS17`) says an envelope's sample rows are numbered as today; an envelope of private length without it is from a Steinway B build and is moved as above.

The Sketchbook app's backup reader accepts settings formats 40 and 168 only, so it counts 169 project slots as unsupported until updated. When it normalizes a 169 slot to the envelope's 40 it must also set `rsv[8]` bit 7; a 168 slot must be left without it.

## Repeatable cross-build test

`tests/run_tests.sh` runs `tests/host/upstream_interchange.py`. With no argument it builds upstream's simulator offline from the `upstream` remote (`tests/host/upstream_build.sh`: detached worktrees of `upstream/main` and its pinned base/bsp in a temporary folder, removed afterwards). It prints `SKIP` if those commits are not fetched. Pass an upstream `app/build/host/loom_host` to use your own.

The test starts fresh simulator processes for both directions and both containers. It checks notes on multiple pages, MOD, song structure, continuation records, conditional trick playback, legacy imports, refusal cases and a full upstream project dump before and after the round trip (excluding the save counter). For each kind of fork-only content it checks that upstream restores the exported file, that the companion rebuilds the fork's original byte for byte, and that a stale companion is refused. No device or network is needed.

`tests/host/upstream_web.mjs` (in `tests/run_tests.sh` when Node is available) checks the page's exporter against this one. It needs the fork's simulator (`./build.sh --host`) and `CC`, not upstream's. `tests/host/upstream_web_fixtures.py` makes the same sources as the cross-build test (the multi-object score, each fork-only feature with a sample section, the library, the `store_v40_*`, `store_v168_steinway` and `store_v39` fixtures, a previous private v40 in a v3 backup, an upstream v2, and refusal cases). For each, the upstream file, the companion and the list of losses must match byte for byte or entry for entry, and the pair must rebuild the original. It also checks that the page's hard-coded struct layout matches `tests/host/upstream_layout.c` compiled from the firmware headers, and exercises the page's save and restore hooks.
