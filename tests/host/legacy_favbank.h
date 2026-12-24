/* SPDX-License-Identifier: MPL-2.0 */
/* Reproduce banks written by the retired panel editor for the flash failure
 * and backup/restore tests. Only the legacy validator ships on the device. */
static int favbank_open(void)
{
    if (store_held) return 0;
    int n = plat_store_load(OBJ_FAV, io_buf, PLAT_STORE_MAX);
    if (n > 0) return favbank_valid(io_buf, n) ? n : 0;
    if (plat_store_size(OBJ_FAV) > 0) return 0;
    memcpy(io_buf, "LFB1", 4);
    memset(io_buf + 4, 0, FB_HEAD - 4);
    return FB_HEAD;
}

static int favbank_commit(unsigned n)
{
    if (app_backup_playing() || store_held) return 0;
    /* Don't consume the last writable sector on first use. */
    if (plat_store_size(OBJ_FAV) <= 0 && plat_store_room() == 1) return 0;
    return !loom_store_save(OBJ_FAV, io_buf, n);
}

static unsigned favbank_offset(int slot)
{
    unsigned at = FB_HEAD;
    for (int i = 0; i < slot; i++) at += favbank_len(io_buf + 4 + 2*i);
    return at;
}

typedef struct { uint8_t *p; unsigned left; } favbank_stream;
static int favbank_put(void *ctx, const uint8_t *p, uint32_t n)
{
    favbank_stream *s = ctx;
    if (n > s->left) return -1;
    memcpy(s->p, p, n);
    s->p += n;
    s->left -= n;
    return 0;
}
static int favbank_get(void *ctx)
{
    favbank_stream *s = ctx;
    if (!s->left) return -1;
    s->left--;
    return *s->p++;
}

int favbank_write(int slot, const uint8_t *record, unsigned len)
{
    if (!favbank_record(record, len) || favbank_len(record + 6) != len || app_backup_playing()) return 0;
    int n = favbank_open();
    if (!n || slot < -1 || slot >= FAVBANK_SLOTS) return 0;
    for (int i = 0; i < FAVBANK_SLOTS; i++) {
        uint8_t *entry = io_buf + 4 + 2*i;
        unsigned old = favbank_len(entry);
        if (slot < 0 ? old != 0 : slot != i) continue;
        /* Move later slots to the far end, compress directly into the gap.
         * On failure the scratch copy is discarded, flash untouched. */
        unsigned at = favbank_offset(i), room = PLAT_STORE_MAX - n + old;
        if (room < FB_OVERHEAD) return 0;
        for (unsigned j = n; j > at + old; j--) io_buf[j-1+room-old] = io_buf[j-1];
        n -= old;
        uint8_t *r = io_buf + at;
        memcpy(r, record, FB_PREFIX);
        favbank_stream stream = {r + FB_PREFIX, room - FB_OVERHEAD};
        lz_sink_t sink = {favbank_put, &stream};
        if (lz_compress(record + FB_PREFIX, len - FB_OVERHEAD, &sink)) return 0;
        unsigned packed = room - stream.left;
        put32(stream.p, hash_of(r, packed - 4));
        for (unsigned j = at; j < (unsigned)n; j++) io_buf[j+packed] = io_buf[j+room];
        entry[0] = (uint8_t)packed;
        entry[1] = (uint8_t)(packed >> 8);
        return favbank_commit(n + packed) ? i + 1 : 0;
    }
    return 0;
}

int favbank_save(const uint8_t *record, unsigned len) { return favbank_write(-1, record, len); }

static int favbank_find(int slot, uint8_t **r)
{
    if ((unsigned)slot >= FAVBANK_SLOTS) return 0;
    int n = favbank_open();
    if (!n || !favbank_len(io_buf + 4 + 2*slot)) return 0;
    *r = io_buf + favbank_offset(slot);
    return n;
}

int favbank_read(int slot, uint8_t *out, unsigned cap)
{
    uint8_t *r;
    if (!out || !favbank_find(slot, &r)) return 0;
    unsigned len = favbank_len(r + 6);
    if (cap < len) return 0;
    unsigned packed = favbank_len(io_buf + 4 + 2*slot);
    favbank_stream stream = {r + FB_PREFIX, packed - FB_OVERHEAD};
    lz_src_t source = {favbank_get, &stream};
    if (lz_decompress(&source, out + FB_PREFIX, len - FB_OVERHEAD) || stream.left) return 0;
    memcpy(out, r, FB_PREFIX);
    put32(out + len - 4, hash_of(out, len - 4));
    return (int)len;
}

int favbank_info(int slot, char name[17], int *kind)
{
    uint8_t *r;
    if (!favbank_find(slot, &r)) return 0;
    if (name) { memcpy(name, r + 8, 16); name[16] = 0; }
    if (kind) *kind = r[5];
    return 1;
}

int favbank_delete(int slot)
{
    uint8_t *r;
    int n = favbank_find(slot, &r);
    if (!n) return 0;
    unsigned len = favbank_len(io_buf + 4 + 2*slot);
    for (; r + len < io_buf + n; r++) *r = r[len];
    memset(io_buf + 4 + 2*slot, 0, 2);
    return favbank_commit(n - len);
}

int favbank_rename(int slot, const char *name)
{
    uint8_t *r;
    if (!name || !*name) return 0;
    unsigned k = 0;
    while (k <= 16 && name[k]) k++;
    if (k > 16) return 0;
    int n = favbank_find(slot, &r);
    if (!n) return 0;
    unsigned body = favbank_len(io_buf + 4 + 2*slot) - 4;
    memset(r + 8, 0, 16);
    memcpy(r + 8, name, k);
    put32(r + body, hash_of(r, body));
    return favbank_commit(n);
}
