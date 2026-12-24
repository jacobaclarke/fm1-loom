# Pattern favorite storage

The panel no longer creates or recalls favorites. Sketchbook still uses the sequence bank, and backups preserve legacy MOD records without interpreting them as playable sequences. Removing the menus does not erase object 26.

The standard build pools 20 sectors at `[0x97000, 0xAB000)`. The SD build pools
10 at `[0xB7000, 0xC1000)`. Both use 4,096-byte sectors with 3,840 bytes of
payload. The standard build also scans its original 42 sectors during migration.
Those extra sectors now hold resources. The SD build uses the space between the
app and its resources for sample caching. Neither region is free for favorites.

Object 26 shares the project and user preset pool. Object 25 keeps its existing
settings pair at `0xFC000`. No project slot or SD file is required. The first
save needs two writable sectors, one for the library and one left spare.
Subsequent mutations need a fresh sector. Library writes skip other objects'
last fallback copies. Pool space can run out before the directory fills.
Deleting the last item commits an empty directory so interrupted deletion
cannot expose a previous copy. That directory still occupies one sector.

The bank begins with `LFB1` and 16 little-endian 16-bit lengths in stable slot
order. Zero means vacant. The records share the remaining 3,804 bytes. Each
keeps its 24-byte LFAV header including the original length, then the LZ-packed
payload and an FNV-1a check over the stored bytes. Read verifies that check and
reconstructs the original LFAV record. The store separately checks the entire
object with CRC-32, commits the header last, and verifies the new copy.
Writes need stopped transport. Calls use the existing 3,840-byte project buffer
and the compressor reuses 4,096 bytes of display canvas between frames.
The caller provides a separate record buffer of up to 4,096 bytes.

The host codec fixtures measured 132 bytes for the chord, 3,779 for the whole-kit beat
and 162 for MOD before compression. Density and repetition affect size.

LM8B v3 appends object 26 after the two preset objects. Restoring v1 or v2
keeps installed favorites. An explicitly empty v3 library clears them. The
low-space restore fetches the library again before replacing it. As before,
a disconnected low-space restore can leave other projects partially restored.
Back up before switching firmware editions or downgrading. Older firmware
does not recognize object 26 and can reclaim its sector.

Run `sh tests/host/favbank_test.sh` for both maps with simulated NOR and
`node tests/host/backup_web.mjs` for web/CLI compatibility. On hardware,
back up first, save all three kinds, reboot, open a different project, and
verify each recall. Restore a legacy backup and confirm all favorites remain.
Then restore a v3 backup and compare names and musical data.
