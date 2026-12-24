/* SPDX-License-Identifier: MPL-2.0 */
/* Leave LSMP and its directory alone. Whole sectors past the bank hold
 * [wire length, CRC32, relative v3 entry, cuts, checkpoints, ADPCM]. The
 * sector index from the tail's start doubles as the slot from User 32 down.
 * Only a saved project's reference publishes a record across power cycles.
 * No GC writes: unreferenced sectors are erased on their next allocation. */
#define SK_SECTOR 4096u
#define SK_PREFIX 8u
static const uint8_t *sk_flash(uint32_t v)
{
    uint32_t off;
    return smp_reg_of(v, &off) < 0 ? NULL : plat_data(off);
}
static uint32_t sk_tail(void)
{
    return (SMP_BANK_HDR + smp_user_bytes() + SK_SECTOR - 1u) & ~(SK_SECTOR - 1u);
}
static uint32_t sk_bit(int value)
{
    unsigned i = smp_slots() - 1 - value;
    return i < SMP_NUSER ? 1u << i : 0;
}
/* Include other tracks, drum keys and parameter locks, not just the current
 * selection or the pattern sounding at the instant the project is saved. */
static uint32_t sk_used(void)
{
    uint32_t m = 0;
    for (int t = 0; t < NTRK; t++) {
        const uint8_t *p = proj.trk[t].par;
        if (is_drum(t)) {
            for (int k = 0; k < NDRUM; k++)
                if (p[TP_DRUM(k, DP_MODEL)] == DM_SAMPLE) m |= sk_bit(p[TP_DRUM(k, DP_K1)]);
        } else if (tp_info_par(TP_E1, p)->kind == PK_SAMPLE) m |= sk_bit(p[TP_E1]);
    }
    for (int l = 0; l < NLANE; ++l) {
        const lane_t *ln = &pats.lane[l];
        if (ln->used && ln->trk < NTRK && ln->param < NTP && tp_info_par(ln->param, proj.trk[ln->trk].par)->kind == PK_SAMPLE)
            for (int k = 0; k < PAGE_STEPS; ++k) m |= sk_bit(ln->val[k]);
    }
    return m;
}
static uint32_t sk_pinned(void)
{
    uint32_t m = 0;
    for (int i = 0; i < NPROJ; i++) m |= sk_pins[i];
    return m;
}
static void sk_saved(int slot, int ok)
{
    /* If stream writing failed after the header, protect both generations. */
    if (ok) sk_pins[slot] = 0;
    if ((uint8_t)proj.name[8] == SK_TAG) sk_pins[slot] |= get32((const uint8_t *)proj.name + 4);
    smp_tracks &= sk_pinned();
}
static int sk_entry_ok(const uint8_t *e, uint32_t base, uint32_t len)
{
    uint32_t n = get32(e + 20), ck = SMP_ENT + ((2u * e[35] + 3u) & ~3u);
    uint32_t adp = ck + ((n + SMP_BLK - 1u) / SMP_BLK) * 4u;
    uint32_t rate = e[36] + 256u * e[37];
    return n && n <= SMP_NMAX && get32(e + 16) == ck && get32(e + 12) == adp &&
           adp + (n + 1u) / 2u == len && get32(e + 24) <= get32(e + 28) && get32(e + 28) <= n &&
           e[32] < 128 && !e[33] && e[34] <= SMP_BARS_MAX && e[35] != 1 && e[35] <= SMP_NCUT &&
           rate >= SMP_RATE_MIN && rate <= SMP_RATE_MAX && (base >= SMP_REG0_SIZE || base + adp <= SMP_REG0_SIZE);
}
static int sk_mount(uint32_t v)
{
    const uint8_t *h = sk_flash(v);
    uint32_t crc, len = get32(h), base = v + SK_PREFIX;
    uint8_t e[SMP_ENT];
    memcpy(e, h + SK_PREFIX, SMP_ENT);
    if (!sk_entry_ok(e, base, len) || smp_range_crc(base, len, &crc) || crc != get32(h + 4)) return 0;
    put32(e + 12, get32(e + 12) + base);
    put32(e + 16, get32(e + 16) + base);
    return smp_track((v - sk_tail()) / SK_SECTOR, e, base + len);
}
static void sk_restore_samples(void)
{
    uint32_t m = sk_pinned();
    if (!m || !sb_flash()) return;
    for (uint32_t v = sk_tail(); v < SMP_BANK_SIZE && m; v += SK_SECTOR, m >>= 1)
        if (m & 1u) sk_mount(v);
}
static int sk_write_sector(uint32_t v, const uint8_t *p, uint32_t used)
{
    if (v >= SMP_REG0_SIZE && used >= 0xf08 && p[0xf06] == 'A' && p[0xf07] == 'T') return SK_BAD;
    if (sb_erase(v) || sb_write(v, p, used) || memcmp(sk_flash(v), p, used)) return SK_STORAGE;
    return 0;
}
static int sk_sample_room(uint32_t *available)
{
    if (!sb_flash() || sk.len <= SMP_ENT || sk.len > SMP_BANK_SIZE) return SK_BAD;
    const uint8_t *h = sk_flash(0);
    if (smp_user_count()) {
        if (h[6] != smp_user_count() || h[4] != SMP_BANK_VER || get32(h + 16) != SMP_BANK_SIZE) return SK_VERSION;
    } else {
        for (uint32_t i = 0; i < SMP_BANK_HDR; ++i) if (h[i] != 255) return SK_BAD;
    }
    /* Edits may have removed the last reference to a temporary sound.
     * Keep even the target's current sample until its replacement verifies. */
    uint32_t busy = sk_used(), next = sk_tail();
    smp_tracks &= sk_pinned() | busy;
    uint32_t live = smp_tracks;
    /* First fit, otherwise report the largest contiguous wire payload.
     * A slot is needed only at the start; protect each live record's full extent. */
    *available = 0;
    for (uint32_t i = 0, v = next; v < SMP_BANK_SIZE; ++i, v += SK_SECTOR, live >>= 1, busy >>= 1) {
        if (i + smp_user_slots() >= SMP_NUSER || i + smp_user_count() >= SMP_NENT) break;
        if (live & 1u) next = v + SK_PREFIX + get32(sk_flash(v));
        if (v < next || (busy & 1u)) continue;
        uint32_t room = (live ? __builtin_ctz(live) * SK_SECTOR : SMP_BANK_SIZE - v) - SK_PREFIX;
        if (sk.len <= room) { sk.base = v; return 0; }
        if (room > *available) *available = room;
    }
    return SK_FULL;
}
static int sk_sample_page(const uint8_t *bytes, uint32_t n)
{
    uint32_t pos = sk.pos + SK_PREFIX;
    if (!sk.pos) {
        if (n < SMP_ENT || !sk_entry_ok(bytes, sk.base + SK_PREFIX, sk.len)) return SK_BAD;
        put32(SK_BUF, sk.len);
        put32(SK_BUF + 4, sk.crc);
    }
    while (n) {
        uint32_t used = pos % SK_SECTOR, k = SK_SECTOR - used;
        uint32_t v = sk.base + pos - used;
        if (k > n) k = n;
        memcpy(SK_BUF + used, bytes, k);
        pos += k;
        bytes += k;
        n -= k;
        used += k;
        if (used == SK_SECTOR || pos == sk.len + SK_PREFIX) {
            int rc = sk_write_sector(v, SK_BUF, used);
            if (rc) return rc;
        }
    }
    return 0;
}
static int sk_sample_commit(int t)
{
    if (is_drum(t)) return SK_TARGET;
    engine_panic();
    if (!sk_mount(sk.base)) return SK_BAD;
    trk_t *tr = &proj.trk[t];
    if (tp_info_par(TP_E1, tr->par)->kind != PK_SAMPLE) sound_reset(tr->par, EG_SAMPLE);
    tr->par[TP_E1] = (uint8_t)(smp_slots() - 1 - (sk.base - sk_tail()) / SK_SECTOR);
    memcpy(tr->name, smp_name(tr->par[TP_E1]), NAME_LEN);
    /* Detach only after verification. The normal SAVE / SAVE TO path pins
     * the audio and resumes autosave; no project write on transfer. */
    if (proj_slot < NPROJ) ui.pick_save = proj_slot;
    proj_slot = PROJ_NOSLOT;
    smp_tracks &= sk_pinned() | sk_used();
    engine_set_all(t);
    sketch_baseline(t);
    mark_dirty();
    return 0;
}
