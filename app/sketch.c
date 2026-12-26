/* SPDX-License-Identifier: MPL-2.0 */
/* Standard FM-1, USB and Bluetooth MIDI. Same framing and packing as the sample tool. The receiver
 * pulls one chunk at a time. Sample transfers stage audio outside the permanent bank. */
enum { SK_OFFER = 72, SK_GET, SK_DATA, SK_DONE, SK_CANCEL, SK_PULL, SK_POLL, SK_HELLO, SK_CONTEXT = 82, SK_OPEN_SLOT };
enum { SK_PROJECT = 1, SK_PRESET, SK_SEQUENCE, SK_SAMPLE, SK_AUTO, SK_RESERVED, SK_SOUND, SK_TRACK_LEGACY, SK_PRESET_NOW, SK_TRACK, SK_KIT };
enum { SK_IDLE, SK_ASK, SK_CAPTURE, SK_ACCEPT, SK_SEND, SK_RECEIVE };
enum { SK_BUSY = 1, SK_DECLINED, SK_BAD, SK_TIMEOUT, SK_STORAGE, SK_VERSION, SK_TARGET, SK_FULL };
#define SK_CHUNK 196u
#define SK_BLE_CHUNK 56u
#define SK_MAX (4u + STREAM_CAP + PLAT_STORE_MAX)
/* These are the fields the phone reads without decoding the project's LZ streams. */
_Static_assert(SET_HDR == 67 && offsetof(settings_t, tempo_x10) == 20 && SK_MAX == 26848,
               "update SketchCore/Library.swift for the new sketch layout");
static struct {
    uint32_t id, len, crc, pos, link_session, ms, state, kind, session, base, sum;
    int track, ble, to_slot, from_slot;
    uint32_t incoming_len, incoming_crc;
} sk;
#ifdef APP_BLE_SYSEX_MAX
static uint32_t sk_ble_phone;
_Static_assert(APP_BLE_SYSEX_MAX >= 10u + SK_BLE_CHUNK + (SK_BLE_CHUNK + 6u) / 7u,
               "one Bluetooth SysEx frame must hold a full Sketchbook chunk");
#endif
static uint32_t sk_link(int ble)
{
#ifdef APP_BLE_SYSEX_MAX
    if (ble) return plat_ble_sysex_session();
#else
    (void)ble;
#endif
    return phone_link();
}
static void sk_reply(int ble)
{
#ifdef APP_BLE_SYSEX_MAX
    if (ble) {
        rp.b[rp.n++] = 0xF7;
        (void)plat_ble_sysex_send(rp.b, rp.n);
        return;
    }
#else
    (void)ble;
#endif
    rp_end();
}

/* Borrow the canvas between frames, just like lz_head. Keep the last frame on
 * screen until done or timed out. The first 4K are the compressor's scratch.
 * During validation the last sizeof(settings_t) holds tentative settings. */
#define SK_BUF ((uint8_t *)(void *)cv_px)
#define SK_HEAD ((1u << LZ_HBITS) * sizeof(uint16_t))
_Static_assert(SK_MAX <= sizeof cv_px && PLAT_STORE_MAX + 4u <= SK_HEAD &&
               SK_HEAD + STREAM_CAP <= sizeof cv_px &&
               4u + STREAM_CAP + sizeof(settings_t) <= sizeof cv_px, "sketch fits canvas");

#include "sketch_samples.c"

static int sk_pack(void *ctx, const uint8_t *p, uint32_t n)
{
    uint32_t *len = ctx;
    if (n > STREAM_CAP - *len) return -1;
    memcpy(SK_BUF + SK_HEAD + *len, p, n);
    *len += n;
    return 0;
}
static int sk_snapshot(void)
{
    uint32_t plen = 0;
    lz_sink_t sink = {sk_pack, &plen};
    int n = settings_pack();
    if (n < 0 || lz_compress((const uint8_t *)&pats, RAW_LEN, &sink)) return -1;
    /* project_save's live transport values, without changing the project or count. */
    uint32_t tempo = (uint32_t)(seq_tempo(&seq) * 10.0f + 0.5f);
    io_buf[offsetof(settings_t, tempo_x10)] = (uint8_t)tempo;
    io_buf[offsetof(settings_t, tempo_x10) + 1u] = (uint8_t)(tempo >> 8);
    /* Sketchbook's private wire envelope is pinned to 40, not a flash slot. */
    io_buf[offsetof(settings_t, format)] = 40;
    io_buf[offsetof(settings_t, rsv) + RSV_SCENES] |= SK_ROWS17;   /* (project_samples.h) */
    io_buf[offsetof(settings_t, scene)] = seq.scene;
    io_buf[offsetof(settings_t, metronome)] = seq.metronome;
    put32(SK_BUF, plen);
    for (uint32_t i = 0; i < plen; i++) SK_BUF[4u + i] = SK_BUF[SK_HEAD + i];
    memcpy(SK_BUF + 4u + plen, io_buf, (uint32_t)n);
    sk.len = 4u + plen + (uint32_t)n;
    return 0;
}
static int sk_apply(void)
{
    uint32_t plen = get32(SK_BUF);
    if (plen > STREAM_CAP || sk.len < 4u + plen + SET_HDR + 4u)
        return -1;
    uint32_t n = sk.len - 4u - plen;
    if (n > PLAT_STORE_MAX) return -1;
    memcpy(io_buf, SK_BUF + 4u + plen, n);
    if (get32(io_buf + 4) != 40u || get32(io_buf + SET_HDR) != n - SET_HDR - 4u) return -1;
    settings_t *s = (settings_t *)(void *)(SK_BUF + sizeof cv_px - sizeof(settings_t));
    memcpy(s, io_buf, SET_HDR);
    set_in_t in = {io_buf + SET_HDR + 4u, n - SET_HDR - 4u};
    lz_src_t src = {set_get, &in};
    if (lz_decompress(&src, (uint8_t *)s->trk, SET_TRK) || in.left || !settings_valid(s)) return -1;
    set_in_t patterns = {SK_BUF + 4, plen};
    /* The phone transfers the compressed stream without the slot's raw-length header. */
    static const uint32_t sizes[] = {RAW_LEN, RAW_40_LANES, RAW_40_TRICKS};
    uint32_t len;
    for (unsigned i = 0; ; ++i) {
        if (i == sizeof sizes / sizeof sizes[0]) return -1;
        in = patterns;
        len = sizes[i];
        if (!lz_decompress(&src, NULL, len) && !in.left) break;
    }

    /* Only now replace anything. Replay the same validated bytes, no more I/O. */
    int rows17 = s->rsv[RSV_SCENES] & SK_ROWS17;   /* untagged and of private length: Steinway-era numbering */
    s->rsv[RSV_SCENES] &= (uint8_t)~SK_ROWS17;
    engine_transport(0);
    engine_panic();
    project_device_get();
    s->format = PROJ_FORMAT;  /* never write the wire version to a slot */
    memcpy(&proj, s, sizeof proj);
    project_device_put();
    in = patterns;
    (void)lz_decompress(&src, (uint8_t *)&pats, len);
    if (!rows17 && len != RAW_40_TRICKS)
        project_samples(&proj, &pats, 1);
    sample_settle(&proj);
    pattern_extensions(len);
    load_format = PROJ_FORMAT;
    packed_len = plen;
    patterns_clamp();
    proj_slot = PROJ_NOSLOT;
    after_load();
    ui.dirty = 1;
    return 0;
}
/* Fingerprint the editable preset, not the engine's live copy (step locks,
 * motion and modulation) or the track's mix and sequencer. No audio-thread work. */
static uint32_t sk_sound_crc(int t)
{
    user_preset_t up;
    current_preset(t, &up);
    return smp_crc32((const uint8_t *)&up, sizeof up);
}
static void sketch_baseline(int t)
{
    if (t < NTRK) rolling.sound[t] = sk_sound_crc(t);
}
static void sketch_baselines(void)
{
    for (int t = 0; t < NTRK; ++t) sketch_baseline(t);
}
/* SK_SEQUENCE: a track's pattern as stored. Sketchbook turns it into its portable sequence record
 * and back (seq/favorite.c, built into the app, not the firmware):
 * "LPI1" | drum | track | step count LE16 | lane count | pool CRC LE32 | TPAT_SET settings |
 * steps (index, step_t), ascending | the pattern's lanes (param LE16, quarter, PAGE_STEPS values) |
 * hit[NHIT] | tcond[NTCOND]. Sent back, it is Sketchbook's plan against the pool whose CRC it repeats
 * (hits and trick conditions already merged): it lands whole in a free pattern, or not at all. */
enum { PI_HEAD = 21, PI_STEP = 1 + sizeof(step_t), PI_LANE = 3 + PAGE_STEPS,
       PI_TAIL = NHIT * sizeof(hit_t) + NTCOND };
_Static_assert(TPAT_SET == 8 && PI_HEAD + NSTEP * PI_STEP + NLANE * PI_LANE + PI_TAIL <= SK_MAX, "pattern image");
static uint32_t pi_pool(void)
{
    return smp_crc32_more(smp_crc32((const uint8_t *)pats.hit, sizeof pats.hit), pats.tcond, NTCOND);
}
static int pi_mine(const lane_t *l, int t, int p) { return l->used && l->trk == t && l->pat == p; }
static uint32_t pi_put(int t, int p)
{
    const tpat_t *tp = &pats.pat[t][p];
    uint8_t *w = SK_BUF + PI_HEAD;
    unsigned ns = 0, nl = 0;
    for (int i = 0; i < NSTEP; i++) {
        const step_t *s = pat_st(&pats, tp, i);
        if (!memcmp(s, &STEP_NONE, sizeof *s)) continue;
        *w = (uint8_t)i;
        memcpy(w + 1, s, sizeof *s);
        w += PI_STEP; ns++;
    }
    for (int k = 0; k < NLANE; k++) {
        const lane_t *l = &pats.lane[k];
        if (!pi_mine(l, t, p)) continue;
        w[0] = (uint8_t)l->param; w[1] = (uint8_t)(l->param >> 8); w[2] = (uint8_t)lane_page(l);
        memcpy(w + 3, l->val, PAGE_STEPS);
        w += PI_LANE; nl++;
    }
    memcpy(w, pats.hit, sizeof pats.hit);
    memcpy(w + sizeof pats.hit, pats.tcond, NTCOND);
    memcpy(SK_BUF, "LPI1", 4);
    SK_BUF[4] = (uint8_t)is_drum(t); SK_BUF[5] = (uint8_t)t;
    SK_BUF[6] = (uint8_t)ns; SK_BUF[7] = (uint8_t)(ns >> 8); SK_BUF[8] = (uint8_t)nl;
    put32(SK_BUF + 9, pi_pool());
    memcpy(SK_BUF + 13, tp, TPAT_SET);
    return (uint32_t)(w + PI_TAIL - SK_BUF);
}
/* Never overwrite another scene's pattern. */
static int pi_referenced(int t, int p)
{
    for (int s = 0; s < NSCENE; s++)
        if (s != cur_scene() && pats.scene[s].used && pats.scene[s].pat[t] == p) return 1;
    return 0;
}
static int pi_apply(int t)
{
    const uint8_t *r = SK_BUF, *v = r + PI_HEAD;
    unsigned ns = r[6] | (unsigned)r[7] << 8, nl = r[8];
    if (memcmp(r, "LPI1", 4) || ns > NSTEP || nl > NLANE ||
        sk.len != PI_HEAD + ns * PI_STEP + nl * PI_LANE + PI_TAIL) return SK_BAD;
    if (r[4] != is_drum(t) || get32(r + 9) != pi_pool()) return SK_TARGET;
    int last = -1, pages = 0;
    for (unsigned i = 0; i < ns; i++, v += PI_STEP) {
        if (*v <= last) return SK_BAD;
        pages += last < 0 || *v / PAGE_STEPS != last / PAGE_STEPS;
        last = *v;
    }
    for (unsigned i = 0; i < nl; i++) if (v[i * PI_LANE + 2] >= NQUART) return SK_BAD;
    if (pages > pat_pages_free(&pats) || (int)nl > NLANE - lane_count(pats.lane)) return SK_FULL;
    tpat_t empty;
    pattern_init(&empty);
    for (int p = 0; p < NPATT; p++) {
        if (p == cur_pat(t) || p == pats.scene[cur_scene()].pat[t] || pi_referenced(t, p)) continue;
        tpat_t *dst = &pats.pat[t][p], before = *dst;
        int k = 0;
        while (k < NLANE && !pi_mine(&pats.lane[k], t, p)) k++;
        if (k < NLANE || memcmp(dst, &empty, sizeof empty)) { *dst = before; continue; }
        memcpy(dst, r + 13, TPAT_SET);
        v = r + PI_HEAD;
        for (unsigned i = 0; i < ns; i++, v += PI_STEP) memcpy(pat_stw(&pats, dst, *v), v + 1, sizeof(step_t));
        for (unsigned i = 0; i < nl; i++, v += PI_LANE)
            memcpy(pats.lane[lane_alloc(pats.lane, t, p, v[0] | v[1] << 8, v[2] * PAGE_STEPS)].val, v + 3, PAGE_STEPS);
        memcpy(pats.hit, v, sizeof pats.hit);
        memcpy(pats.tcond, v + sizeof pats.hit, NTCOND);
        undo_arr();
        pattern_pick(t, p);
        return 0;
    }
    return SK_FULL;
}
static int sk_playing(void) { return playing() || seq.req_start || seq.req_cont; }
static int sk_automatic(void) { return sk.kind == SK_AUTO || sk.kind == SK_SOUND; }
static int sk_audio(void) { return sk.kind == SK_TRACK; }
static int sk_export(void)
{
    int t = sk.track;
    if (sk.kind == SK_SAMPLE) {
        if (!smp_user_count() || !sb_flash()) return SK_TARGET;
        if (sk_flash(0)[4] != SMP_BANK_VER) return SK_VERSION;
        sk.len = SMP_BANK_HDR + smp_user_bytes();
        return smp_range_crc(0, sk.len, &sk.crc) ? SK_BAD : 0;
    }
    if (sk.kind == SK_PROJECT || sk.kind == SK_AUTO) {
        if (sk_snapshot() || seq.crop_dirty) return SK_BAD;
    } else if (is_aux(t)) return SK_TARGET;
    else if (sk.kind == SK_KIT) {
        if (!is_drum(t)) return SK_TARGET;
        _Static_assert(KIT_LEN == 343 && PRESETS_FORMAT == 21, "update SketchCore kit preview");
        put32(SK_BUF, PRESETS_FORMAT);
        kit_pack(proj.trk[t].par, proj.trk[t].name, SK_BUF + 4);
        sk.len = 4u + KIT_LEN;
    } else if (sk.kind == SK_PRESET || sk.kind == SK_SOUND) {
        if (is_drum(t)) return SK_TARGET;
        _Static_assert(sizeof(user_preset_t) == 93 && PRESETS_FORMAT == 21, "update SketchCore preset");
        put32(SK_BUF, PRESETS_FORMAT);
        current_preset(t, (user_preset_t *)(void *)(SK_BUF + 4));
        sk.len = 4u + sizeof(user_preset_t);
    } else sk.len = pi_put(t, cur_pat(t));
    sk.crc = smp_crc32(SK_BUF, sk.len);
    return 0;
}
static int sk_import(void)
{
    if (sk.sum != sk.crc) return SK_BAD;
    if (sk.kind == SK_PROJECT) {
        /* SEL, a verified outgoing copy and a still-empty destination are all
         * required. Don't overwrite even an unrecognized future slot format. */
        if (sk.to_slot >= 0 && (rolling.pending || proj_slot != sk.from_slot ||
            plat_store_size(OBJ_SLOT(sk.to_slot, 0)) > 4)) return SK_TARGET;
        if (sk_apply()) return SK_BAD;
        return sk.to_slot >= 0 && save_project(sk.to_slot) ? SK_STORAGE : 0;
    }
    int t = sk.track;
    if (is_aux(t) || t != sel_trk() || sk.session != rolling.session) return SK_TARGET;
    if (sk_audio()) return sk_sample_commit(t);
    if (sk.kind == SK_PRESET || sk.kind == SK_PRESET_NOW) {
        user_preset_t up;
        if (sk.len != 4u + sizeof up || get32(SK_BUF) != PRESETS_FORMAT ||
            user_preset_from(&up, SK_BUF + 4, PRESETS_FORMAT) || !up.name[0]) return SK_BAD;
        if (is_drum(t) || up.engine == EG_DRUMLINE) return SK_TARGET;
        if (sk.kind == SK_PRESET_NOW && (up.engine != proj.trk[t].par[TP_ENGINE] || sk.base != sk_sound_crc(t)))
            return SK_TARGET;
        preset_apply_u(t, &up);
        return 0;
    }
    uint32_t f = plat_lock();
    int rc = sk_playing() ? SK_TARGET : pi_apply(t);
    plat_unlock(f);
    if (!rc) mark_dirty();
    return rc;
}
static void sk_head(uint32_t cmd, uint32_t id)
{
    rp_start(cmd);
    rp_num(id, 3);
}
static void sk_reply_byte(uint32_t cmd, uint32_t id, uint32_t value, int ble)
{
    sk_head(cmd, id);
    rp_byte(value);
    sk_reply(ble);
}
static void sk_cancel(uint32_t id, uint32_t reason, int ble) { sk_reply_byte(SK_CANCEL, id, reason, ble); }
static void sk_yes(void) { sk.state = SK_ACCEPT; }
static int sketch_live(void) { return sk.state == SK_SEND && sk_automatic(); }
static void sk_finish(uint32_t error)
{
    if (sk.state == SK_ASK && ui.ask_yes == sk_yes) ask_end(0);
    if (error) {
        if (sk.link_session == sk_link(sk.ble)) sk_cancel(sk.id, error, sk.ble);
        if (sk.kind == SK_AUTO) rolling.pending = 1;
        else if (sk.kind != SK_SOUND) say_no("SKETCH", error == SK_TIMEOUT ? "Check link and app" : "Not transferred");
    }
    sk.state = SK_IDLE;
}
static int sk_blocked(int live)
{
    return kids_mode || store_held || sb_open || seq.rec || seq.rec_wait || clips_recording() ||
           (!live && sk_playing());
}
static void sk_begin(uint32_t id, uint32_t kind, uint32_t state, int ble)
{
    sk.ble = ble;
    sk.link_session = sk_link(ble);
    sk.id = id;
    sk.kind = kind;
    sk.track = clips_page() || arrange_clips() ? AUX_CLIPS : sel_trk();
    sk.to_slot = -1;
    sk.session = rolling.session;
    sk.ms = plat_ms();
    sk.state = state;
}
static int sk_capture_blocked(int live) { return sk.state || ui.ask || lst.open || (!live && ui.keys) || sk_blocked(live); }
static void sketch_capture(void)
{
    if (sk_capture_blocked(0)) {
        say_no("SKETCH", "Stop and close menus");
        return;
    }
    int ble = 0;
    if (!sk_link(0)) {
#ifdef APP_BLE_SYSEX_MAX
        ble = sk_ble_phone && sk_ble_phone == sk_link(1);
#endif
        if (!ble) {
            say_no("SKETCH", "Connect Sketchbook");
            return;
        }
    }
    sk_begin((plat_ms() & 0xFFFFFu) | 0x100000u, SK_PROJECT, SK_CAPTURE, ble);
    say("SKETCH", "Sending to phone");
}
static void sk_get(void)
{
    sk_head(SK_GET, sk.id);
    rp_num(sk.pos, 3);
    sk_reply(sk.ble);
}
static int sk_interrupted(void) { return sk_blocked(sk_automatic()) || sk.session != rolling.session; }
/* Start only AFTER the frame containing the request has finished drawing. */
static void sketch_start(void)
{
    if (sk.state != SK_CAPTURE && sk.state != SK_ACCEPT) return;
    if (sk_interrupted() || sk.link_session != sk_link(sk.ble)) {
        sk_finish(SK_BUSY);
        return;
    }
    lcd_sync();
    sk.ms = plat_ms();
    sk.pos = sk.sum = 0;
    if (sk.state == SK_ACCEPT) {
        sk.state = SK_RECEIVE;
        sk_get();
    } else {
        if (sk.kind == SK_SOUND) {
            sk.base = rolling.sound[sk.track];
            if (is_drum(sk.track) || sk.base == sk_sound_crc(sk.track)) { sk_finish(0); return; }
        }
        int rc = sk_export();
        if (rc) { sk_finish(rc); return; }
        sk.state = SK_SEND;
        sk_head(SK_OFFER, sk.id);
        rp_byte(sk.kind);
        rp_num(sk.len, 3);
        rp_num(sk.crc, 5);
        if (sk_automatic()) rp_num(sk.session, 3);
        if (sk.kind == SK_SOUND) {
            rp_byte(sk.track + 1);
            rp_byte(project_exists(proj_slot) ? proj_slot + 1 : 0);
        } else if (sk.kind == SK_AUTO) rolling.pending = 0; /* edits and failed delivery re-arm */
        sk_reply(sk.ble);
    }
}
static int sketch_busy(void)
{
    if (!sk.state) return 0;
    if (sk.state == SK_ASK && (!ui.ask || ui.ask_yes != sk_yes)) sk_finish(SK_DECLINED);
    else if (sk.link_session != sk_link(sk.ble) ||
             plat_ms() - sk.ms > (sk.state == SK_ASK ? 20000u : 4000u)) sk_finish(SK_TIMEOUT);
    else if (sk_interrupted()) sk_finish(SK_BUSY);
    return (sk.state == SK_SEND && !sk_automatic() && sk.kind != SK_SAMPLE) || sk.state == SK_RECEIVE;
}
static int sk_available(void)
{
    return !sk_capture_blocked(0) && !ui.btn;
}
/* Live Follow carries the project generation, selected track and engine it displayed. */
static int sk_current(const uint8_t *p) { return rp_arg(p, 3) == (rolling.session & 0x1FFFFFu); }
static int sk_target(const uint8_t *p, int kit)
{
    int t = sel_trk();
    return !clips_page() && !arrange_clips() && !is_aux(t) && is_drum(t) == kit && sk_current(p) &&
           p[3] == t && p[4] == proj.trk[t].par[TP_ENGINE];
}
static int sk_offer(uint32_t id, const uint8_t *p, uint32_t n, int ble)
{
    int instant = n == 19 && p[0] == SK_PRESET_NOW;
    /* Kind 8 promised a durable save. Reject it rather than acknowledge
     * an audition to an older phone as though it had saved the project. */
    int audio = (n == 9 || n == 14) && p[0] == SK_TRACK;
    if (!instant && !audio && (n != 9 || !p[0] || p[0] > SK_SEQUENCE)) return SK_VERSION;
    uint32_t kind = p[0], len = rp_arg(p + 1, 3);
    if ((clips_page() || arrange_clips()) && kind != SK_PROJECT) return SK_TARGET;
    if (id >= 0x100000u || p[8] > 15 || !len || (!audio && len > SK_MAX) ||
        (kind == SK_PROJECT && len < SET_HDR + 8u)) return SK_BAD;
    sk.len = len;
    if (audio) {
        int t = sel_trk();
        if (is_aux(t) || is_drum(t) || (n == 14 && !sk_target(p + 9, 0))) return SK_TARGET;
        uint32_t available;
        int rc = sk_sample_room(&available);
        if (rc == SK_FULL) {
            /* Old phones see FULL. A new one can retry with a smaller record,
             * bound to this offer and track. No reservation: recheck on OFFER. */
            sk_head(SK_CANCEL, id);
            rp_byte(SK_FULL);
            rp_num(available, 3);
            for (int i = 1; i < 9; ++i) rp_byte(p[i]); /* refused length + CRC */
            rp_num(rolling.session, 3);
            rp_byte(t);
            rp_byte(proj.trk[t].par[TP_ENGINE]);
            sk_reply(ble);
            return 0;
        }
        if (rc) return rc;
    }
    if ((kind == SK_PRESET || kind == SK_SEQUENCE) && (is_aux(sel_trk()) || (kind == SK_PRESET && is_drum(sel_trk())))) return SK_TARGET;
    if (instant && (!sk_target(p + 9, 0) || len != 4u + sizeof(user_preset_t) || p[18] > 15)) return SK_TARGET;
    sk_begin(id, kind, instant || audio ? SK_ACCEPT : SK_ASK, ble);
    sk.crc = rp_arg(p + 4, 5);
    if (instant) sk.base = rp_arg(p + 14, 5);
    else if (!audio) ask(kind == SK_PROJECT ? "REPLACE WITH SKETCH?" : kind == SK_PRESET ? "REPLACE TRACK SOUND?" :
               "USE NEW PATTERN?", sk_yes);
    return 0;
}
static int sk_project_menu(void) { return lst.open && !lst.bt && lst.sub == SM_PROJECTS; }
/* Never stop playback or replace a project before its backup is acknowledged. */
static int sk_slot_block(void)
{
    if (sk_playing() || seq.rec || seq.rec_wait) return 1;
    if (sk_blocked(1) || ui.ask || ui.btn || ui.keys || (lst.open && !sk_project_menu())) return 3;
    return 0;
}
/* 0 new, 1..3 open, 4..6 unload the active slot, 7..9 receive into an
 * empty slot, 10 attach a phone ID. Check again after durable receipt. */
enum { SK_UNLOAD = 4, SK_INSTALL = 7, SK_NAME = 10 };
static int sk_switch_error(int dest)
{
    if (sk_slot_block()) return SK_BUSY;
    if (dest == SK_NAME) return song_id(proj.name) ? SK_TARGET : 0;
    if (dest >= SK_INSTALL) {
        if (plat_store_size(OBJ_SLOT(dest - SK_INSTALL, 0)) > 4) return SK_TARGET;
        if (proj_slot >= NPROJ && (sk_used() & smp_tracks)) return SK_BUSY;
    } else if (dest >= SK_UNLOAD) {
        if (proj_slot != dest - SK_UNLOAD || !project_exists(proj_slot) || sk_pins[proj_slot] ||
            (sk_used() & smp_tracks)) return SK_TARGET;
    } else if (dest && (dest - 1 == proj_slot || !project_exists(dest - 1))) return SK_TARGET;
    return 0;
}
static void sk_open_slot(uint32_t id, const uint8_t *p, uint32_t n, int ble)
{
    if (!id || id >= 0x100000u || n < 4) return;
    int dest = p[3];
    if (dest > SK_NAME || n != (dest == SK_NAME ? 8u : dest >= SK_INSTALL ? 12u : 4u)) return;
    int rc = sk.state ? SK_BUSY : sk_switch_error(dest);
    if (rc || !sk_current(p)) {
        sk_cancel(id, rc ? rc : SK_TARGET, ble);
        return;
    }
    if (dest == SK_NAME) {
        sk.base = rp_arg(p + 4, 4);
        if (!sk.base) return;
    } else if (dest >= SK_INSTALL) {
        sk.incoming_len = rp_arg(p + 4, 3);
        if (sk.incoming_len < SET_HDR + 8u || sk.incoming_len > SK_MAX || p[11] > 15) return;
        sk.incoming_crc = rp_arg(p + 7, 5);
    }
    sk_begin(id, SK_AUTO, SK_CAPTURE, ble);
    sk.to_slot = dest;
    sk.from_slot = proj_slot;
}
static void sk_switch_after_backup(void)
{
    int dest = sk.to_slot, rc = sk_switch_error(dest);
    if (rc || rolling.pending || proj_slot != sk.from_slot) { sk_finish(rc ? rc : SK_BUSY); return; }
    if (dest == SK_NAME) {
        put32((uint8_t *)proj.name, SONG_TAG | sk.base);
        ui.dirty = 1;
    }
    if (dest >= SK_UNLOAD && dest < SK_INSTALL) {
        /* Retire the header first. A failed cleanup can't leave a valid
         * header pointing at a partially deleted pattern stream. */
        if (save_buf(OBJ_SLOT(proj_slot, 0), 0)) { sk_finish(SK_STORAGE); return; }
        for (int k = 1; k < PROJ_NOBJ; k++) (void)save_buf(OBJ_SLOT(proj_slot, k), 0);
        new_proj(NPROJ);
    } else {
        if (proj_slot < NPROJ && ui.dirty && dest != SK_INSTALL + proj_slot && save_project(proj_slot)) {
            sk_finish(SK_STORAGE); return;
        }
        if (!dest) do_new_proj();
        else if (dest < SK_UNLOAD && load_proj_slot(dest - 1)) { sk_finish(SK_BAD); return; }
    }
    lst.open = 0;
    sk_reply_byte(SK_DONE, sk.id, dest, sk.ble);
    if (dest >= SK_INSTALL && dest < SK_NAME) {
        sk_begin(sk.id, SK_PROJECT, SK_ASK, sk.ble);
        sk.to_slot = dest - SK_INSTALL;
        sk.len = sk.incoming_len;
        sk.crc = sk.incoming_crc;
        char q[32];
        s_num_s(s_cat(q, "SAVE TO PROJECT "), sk.to_slot + 1, "?");
        ask(q, sk_yes);
    } else sk_finish(0);
}
static int sketch_frame(const uint8_t *p, uint32_t n, int ble)
{
    if (n < 7 || p[0] != SB_HDR0 || p[1] != SB_HDR1 || p[2] != SB_HDR2 ||
        ((p[3] < SK_OFFER || p[3] > SK_HELLO) && p[3] != SK_CONTEXT && p[3] != SK_OPEN_SLOT))
        return 0;
    uint32_t cmd = p[3], id = rp_arg(p + 4, 3);
    p += 7;
    n -= 7;
#ifdef APP_BLE_SYSEX_MAX
    if (ble) {
        uint32_t session = plat_ble_sysex_session();
        if (!session) return 1;
        if (cmd == SK_HELLO && id && !n) {
            sk_ble_phone = session;
            sk_reply_byte(SK_HELLO, id, 1, 1); /* Bluetooth transfer protocol version */
        }
        if (sk_ble_phone != session) return 1;
    }
#endif
    if (cmd == SK_HELLO) return 1;
    if (cmd == SK_CONTEXT) {
        if (id && (!n || (n == 1 && p[0] >= 1 && p[0] <= 4))) {
            /* Read-only: no snapshot, transfer reservation or work on the audio core. */
            int slots = n && p[0] >= 2, mask = 0;
            if (slots) {
                _Static_assert(NPROJ == 3, "Sketchbook expects three standard slots");
                // The first header check may use io_buf. Don't borrow it during a transfer.
                if (sk.state || store_held || sb_open) return 1;
                for (int s = 0; s < NPROJ; s++)
                    if (project_exists(s)) mask |= 1 << s;
            }
            int pg = ui.page, t = clips_page() || arrange_clips() ? AUX_CLIPS : mod_sel() ? AUX_MOD : sel_trk();
            int group = pg == P_SETUP || pg == P_VOICES || pg == P_STATUS ? 9 : page_group(pg);
            sk_head(SK_CONTEXT, id);
            int projects = slots && sk_project_menu();
            rp_byte(projects ? 0 : group);
            rp_byte(t);
            rp_byte(t < NTRK ? proj.trk[t].par[TP_ENGINE] : 127);
            rp_text(projects ? "Projects" : page_name_of(pg, t), 24);
            if (n) rp_num(rolling.session, 3);
            if (slots) {
                rp_byte(proj_slot < NPROJ ? proj_slot + 1 : 0);
                rp_byte(mask);
                rp_byte(sk_slot_block());
                if (p[0] >= 3) rp_byte(1); /* Supports OPEN_SLOT destination 0. */
                if (p[0] == 4) {
                    rp_num(song_id(proj.name), 4);
                    for (int s = 0; s < NPROJ; s++) rp_num(slot_song[s], 4);
                    rp_byte(proj_slot < NPROJ && sk_pins[proj_slot] != 0);
                }
            }
            sk_reply(ble);
        }
        return 1;
    }
    (void)sketch_busy();
    if (cmd == SK_OPEN_SLOT) { sk_open_slot(id, p, n, ble); return 1; }
    if (cmd == SK_POLL) {
        /* Only a foreground subscriber gets snapshots. No timer, compression,
         * USB traffic or change to local autosave without a request. */
        if (!id || sk_capture_blocked(1)) return 1;
        uint32_t offer = (plat_ms() & 0xFFFFFu) | 0x100000u;
        if (!n && rolling.played && (rolling.pending || rolling.listener != id)) {
            rolling.listener = id;
            sk_begin(offer, SK_AUTO, SK_CAPTURE, ble);
        } else if (n == 1 && *p == SK_SOUND) {
            static uint8_t next;
            for (int i = 0; i < NTRK; ++i) {
                int t = next++ % NTRK;
                if (is_drum(t) || rolling.sound[t] == sk_sound_crc(t)) continue;
                sk_begin(offer, SK_SOUND, SK_CAPTURE, ble);
                sk.track = t;
                break;
            }
        }
        return 1;
    }
    if (cmd == SK_PULL || cmd == SK_OFFER) {
        int rc = 0;
        if (!sk_available()) rc = SK_BUSY;
        else if (cmd == SK_OFFER) rc = sk_offer(id, p, n, ble);
        else if (id >= 0x100000u || !n || !p[0] || (p[0] > SK_SAMPLE && p[0] != SK_KIT) ||
                 (n != 1 && !(n == 6 && (p[0] == SK_PRESET || p[0] == SK_KIT)))) rc = SK_VERSION;
        else if (n == 6 && !sk_target(p + 1, p[0] == SK_KIT)) rc = SK_TARGET;
        else sk_begin(id, p[0], SK_CAPTURE, ble);
        if (rc) sk_cancel(id, rc, ble);
        return 1;
    }
    if (!sk.state || ble != sk.ble || id != sk.id) return 1;
    if (cmd == SK_CANCEL) { sk_finish(SK_DECLINED); return 1; }
    if (sk.state != SK_SEND && sk.state != SK_RECEIVE) return 1;
    uint32_t k = sk.len - sk.pos;
    uint32_t chunk = sk.ble ? SK_BLE_CHUNK : SK_CHUNK;
    if (k > chunk) k = chunk;
    sk.ms = plat_ms();
    if (cmd == SK_DONE && sk.state == SK_SEND && !k && n == 5 && p[4] <= 15 && rp_arg(p, 5) == sk.crc) {
        if (sk.to_slot >= 0) { sk_switch_after_backup(); return 1; }
        /* Advance only after durable receipt. Never overwrite the baseline of a
         * different preset selected while the phone was receiving this one. */
        if (sk.kind == SK_SOUND && rolling.sound[sk.track] == sk.base)
            rolling.sound[sk.track] = smp_crc32(SK_BUF + 4, sizeof(user_preset_t));
        sk_finish(0);
        if (!sk_automatic() && sk.kind != SK_SAMPLE && sk.kind != SK_KIT) say("SKETCH SAVED", "On phone");
    } else if (!k || n < 3 || rp_arg(p, 3) != sk.pos) sk_finish(SK_BAD);
    else if (cmd == SK_GET && sk.state == SK_SEND && n == 3) {
        sk_head(SK_DATA, id);
        rp_num(sk.pos, 3);
        if (sk.kind == SK_SAMPLE) {
            for (uint32_t i = 0; i < k; ++i) sb_buf[i] = *sk_flash(sk.pos + i);
            rp_pack(sb_buf, k);
        } else rp_pack(SK_BUF + sk.pos, k);
        sk.pos += k;
        sk_reply(sk.ble);
    } else if (cmd == SK_DATA && sk.state == SK_RECEIVE && n == 3u + k + (k + 6u) / 7u) {
        uint8_t *dst = sk_audio() ? sb_buf : SK_BUF + sk.pos;
        rp_unpack(p + 3, n - 3u, dst, k);
        sk.sum = smp_crc32_more(sk.sum, dst, k);
        int rc = sk_audio() ? sk_sample_page(dst, k) : 0;
        sk.pos += k;
        if (rc) sk_finish(rc);
        else if (sk.pos < sk.len) sk_get();
        else if ((rc = sk_import())) sk_finish(rc);
        else {
            sk_head(SK_DONE, id);
            rp_num(sk.crc, 5);
            sk_reply(sk.ble);
            sk_finish(0);
            if (sk.kind == SK_PROJECT && sk.to_slot >= 0) say_b(S_SAVED);
            else if (sk.kind == SK_PROJECT) say("SKETCH LOADED", "Use SAVE TO");
            else if (sk_audio()) say(get32(sk_flash(sk.base) + SK_PREFIX + 36) == 11025 ?
                                     "TEMP SAMPLE 11kHz" : "TEMP SAMPLE", "SAVE to keep");
            else say(sk.kind == SK_SEQUENCE ? "PATTERN LOADED" : "PRESET LOADED", "Selected track");
        }
    } else sk_finish(SK_BAD);
    return 1;
}
