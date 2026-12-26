/* SPDX-License-Identifier: MPL-2.0 */
/* Phone audio kit. Included by pages.c; main loop only. See ios/Sources/SketchCore/Clips.swift.
 * A kit row holds four 11-byte sound records. Each scene row holds four 64-bit
 * start masks then four cycle lengths and four scales. Starts after step 64 live in two optional
 * rows per scene, one per pair of clips, allocated only on the first late hit.
 * Banks use the same layout. Separate sparse rows hold parameter locks. */
enum { CL_INFO = 1, CL_RECORD, CL_FINISH, CL_HIT, CL_STOP, CL_PREV, CL_NEXT, CL_MIX, CL_CANCEL, CL_PREPARE,
       CL_LOOP, CL_PUNCH, CL_MARK, CL_PICK, CL_GROUPS = 16, CL_SWITCH, CL_LOCK, CL_LAUNCH,
       CL_SEEK, CL_PREVIEW, CL_PAUSE, CL_RESUME, CL_LANE_STOP, CL_TRANSPORT, CL_FX, CL_TEMPO = 29, CL_REMOVE_TAKE };
enum { CL_RETIME = -1 };  /* local only: reposition a playing take with CL_SEEK */
enum { CL_VERSE = 3, CL_LIVE_PEAKS = 74, CL_REQUEST_LIVE_PEAKS = 8 };
/* Panel order, independent of the playback modes and the USB opcodes. */
enum { REC_AUTO, REC_LOOP, REC_PUNCH, REC_REPLACE, NCLIP_REC };
static const char *const clip_modes[NCLIP_REC] = {"auto", "loop", "punch", "replace"};
/* GROUPS 123 asks for the current protocol; only ACK 82 enables CLIPS. Firmware and
 * Sketchbook ship together, so there are no per-feature fallbacks. */
enum { CL_HELLO = 123, CL_CURRENT_ACK = 82 };
enum { CL_ALL = (1u << CLIP_LANES) - 1, CL_MASTER = 1u << CLIP_LANES, CL_FX_BYTES = 2 + 41 * (CLIP_LANES + 1) };
static __attribute__((noinline)) int clip_ms(int halves, int bpm) { return (halves * 75000 + bpm / 2) / bpm; }
enum { CL_OFF, CL_READY, CL_MISSING, CL_ERROR, CL_WAIT, CL_CAPTURING, CL_SAVING, CL_NO_REPLY };
typedef struct { uint8_t id[4], start, end, level, pan, mode, duration[2]; } clip_sound_t;
_Static_assert(sizeof(clip_sound_t) == 11, "CLIPS wire and project fields");
/* 100 ms plus half-step swing can span six 1/32 steps at 400 BPM. */
/* Queue residence is far below 32 s (paused clocks are rebased on resume). */
typedef struct { uint16_t due[8], tick[8]; uint8_t step[8], head, count; } clip_queue_t;
static struct {
    /* Keep frequently accessed recorder fields at short offsets on AC79. */
    uint8_t slot, page, tag, op, state, sounding, stop, running;
    uint8_t mode, replace, pass, phase, scene, count, take, pick, arg, finishing, focus, queued; /* pick 0: silently select last */
    uint32_t link, sent, clock, retry, prepare_at, grid_probe;
    uint8_t caps; /* nonzero: current Sketchbook */
    uint16_t lead; /* milliseconds to the audible edge; zero outside a forecast */
    uint16_t planned; /* queued through origin[] inclusive; no intervening controls */
    uint16_t refill, invalidate, plan_bpm; /* next round, changed lanes, forecast tempo */
    uint16_t fx_bpm; /* zero: snapshot needs sending */
    uint8_t rack; /* pages: four inserts, then Sends */
    uint16_t rec_bpm, tempo_sent;
    uint8_t paused, epoch, timeline, feel, edit;
    uint32_t freeze, retime_at;
    uint16_t anchored, muted, gain_pending, scene_mutes, mix_mutes;
    uint8_t bus, attenuation; /* Mix selection and live clip master, not USB playback gain */
    uint8_t retime;          /* eligible voices; one pending knob audition (slot + 1) */
    uint16_t age_h;                    /* cue age in 32nd notes, relative to the latest start */
    uint8_t audition;
    uint16_t prepare, verses;   /* one bit per Verse already cued in this play pass */
    uint8_t live_count;
    uint8_t target, visible;            /* request destination; last visible scene */
    uint8_t held_slot, held_scene, replay;
    uint8_t handoff;                   /* next recording slot + 1; source owns FINISH until saved */
    uint8_t launch;                    /* REC+PLAY: waiting for mic, then for first clock */
    uint32_t auto_tick;                /* transport origin of a synchronized first take */
    uint16_t cycle_h, entry_h;          /* aligned Auto: whole cycle and entry from the last start */
    uint8_t append;                    /* aligned Auto arm argument, latched until FINISH */
    uint16_t auto_len;                 /* provisional cycle, zero unless recording a fresh pattern */
    uint8_t auto_step;                 /* current step relative to the original entry */
    /* Keep large, indexed arrays after the short-offset control fields. */
    uint8_t pages[CLIP_LANES], base[CLIP_LANES], active[CLIP_LANES];
    uint8_t level[CLIP_LANES], pan[CLIP_LANES];           /* zero = use kit, otherwise value + 1 */
    uint32_t origin[CLIP_LANES];       /* original sequencer edge, not delayed USB dispatch */
    uint32_t gate[CLIP_LANES];
    uint8_t peaks[96], live_peaks[96];
    clip_queue_t delayed[CLIP_LANES];
    uint8_t peak[CLIP_LANES]; /* post-insert USB meters: half dB above -48 */
    uint32_t peak_ms;
} clips;                               /* REC_AUTO at power-on */
/* A stopped cursor can target a single step with or without loop bounds.
 * Otherwise SEL targets the loop, or nothing during free listening. */
static struct {
    uint16_t from, to;                 /* sixteenths, exclusive end; not clip steps */
    int16_t cue;                       /* half-sixteenths, including odd 1/32 steps; -1 if unset */
    int16_t anchor;                    /* first grid step tapped while holding OCT+, or -1 */
    uint8_t loop, step;                /* transport bounds and explicit cursor focus */
    uint8_t division;                  /* K1: 0 for bar navigation, 1..4 for 1/2..1/16 */
    uint8_t scene, slot, take;          /* take 0 follows the saved comp until a tap */
    uint8_t once, restore;              /* unsaved cursor audition, never an override for the next step */
} clip_cmp;
/* Timing follows Trim and optional Comp and owns seq.clip_click. */
enum { CL_TRIM, CL_COMP };
/* Leaving EDIT clears the subpage in clips_poll, before transport or drawing. */
static int clip_comparing(void) { return clips.edit == CL_COMP; }
static int clip_trimming(void) { return ui.page == P_CLIP_EDIT && !seq.clip_click && !clip_comparing(); }
enum { CL_TAKE_DEFAULT = 17 };         /* explicit return to the kit default at the end of a comp */
static int clip_compare_running(void) { return playing() || seq.req_start; }
static void clip_compare_leave(void)
{
    if (clips.edit != CL_COMP) return;
    if (clip_compare_running() || clip_cmp.cue >= 0) seq_stop(&seq);
    seq.clip_range = 0;
    clips.edit = CL_TRIM;
}
static void ask(const char *, void (*)(void));
static void mark_dirty(void);
static void undo_arr(void);
static void swap_bytes(void *, void *, size_t);
static void undo_arr_window(uint32_t);
static int len_turn(int n, int e, int clicks);
static int scale_turn(int sc, int e, int clicks, int mod);
static int clip_held(void);
static int clip_feel(const uint8_t *row, int i, int gate);
static int scrub_cursor(void);
static void scrub_clear(void);
static int smc_clip_pinned(void);
static int clips_page(void) { return ui.page == P_CLIPS || ui.page == P_CLIP_EDIT || ui.page == P_CLIP_FX; }
static int arrange_clips(void) { return ui.page == P_ARRANGE && proj.trk_sel == AUX_CLIPS; }
static int clip_passes(void) { return clips.mode || clips.append; }
static int clip_armed(void) { return clips.op == CL_LOOP || clips.op == CL_PUNCH; }
static int clips_recording(void) { return clips.op == CL_RECORD || clip_armed() || clips.op == CL_FINISH; }
static int clip_show_takes(void) { return clip_comparing() || (clip_trimming() && !clips_recording() && clips.count > 1); }
static int clip_grid_visible(void)
{
    if (!clip_trimming()) return ui.page == P_CLIPS || clip_comparing();
    int key = clip_held();
    return key >= 0 && ui.kmode[key] == KM_CLIP_LOCK;
}
enum { CL_MIC = 1, CL_CLOCK };
static int clip_count_in(void)
{
    int n = (proj.rsv[0] >> 2) & 3;
    return n ? n - 1 : 1;            /* new and legacy projects: one bar until explicitly set */
}
static void clip_disarm(void)
{
    /* A cancelled count must not roll into the backing after the mic is gone. */
    if (clips.launch == CL_CLOCK && seq.count_in) engine_transport(0);
    clips.launch = 0;
    seq.clip_rec = 0;
}
static __attribute__((noinline)) int clip_addr(int pattern, int i) { return pattern | (clip_group(i) << 7); }
static __attribute__((noinline)) uint8_t *clip_lookup(int pattern, int create)
{
    if ((pattern & 127) == CLIP_OFF) {
        if (create) say_bb(S_NO_PATTERN, S_CLIP_CHOOSE);
        return 0;
    }
    int k = lfind(LANE_CLIPS, pattern & 127, pattern >> 7, 0);
    if (k < 0 && create) {
        k = lane_alloc(pats.lane, LANE_CLIPS, pattern & 127, pattern >> 7, 0);
        if (k < 0) {
            say_bb(S_LANES_FULL, S_NO_SPACE_FOR_CLIPS);
            return 0;
        }
        memset(pats.lane[k].val, 0, PAGE_STEPS);
    }
    return k < 0 ? 0 : pats.lane[k].val;
}
/* Share group addressing across transport, drawing and Comp reads. */
static __attribute__((noinline)) const uint8_t *clip_read(int pattern, int i)
{
    return clip_lookup(clip_addr(pattern, i), 0);
}
/* Panel edits use the selected group. Transport and copy use explicit addresses. */
static __attribute__((noinline)) uint8_t *clip_row(int pattern, int create) { return clip_lookup(clip_addr(pattern, clips.slot), create); }
static void clip_free(int pattern)
{
    lclear(lfind(LANE_CLIPS, pattern & 127, pattern >> 7, 0));
}
/* Keep original scene and kit indices. The two extra rows follow the kit. */
enum { CL_CHANCE = 1, CL_LEVEL, CL_PAN };
static __attribute__((noinline)) int clip_pattern(int scene, int i)
{
    return clip_base(scene, clip_bank(&pats.song, clip_read(scene, i), i));
}
static __attribute__((noinline)) const uint8_t *clip_data(const uint8_t *row, int i)
{
    int bank = clip_bank(&pats.song, row, i);
    return bank < 0 ? row : clip_read(clip_base(0, bank), i);
}
static int clip_index(int scene, int part)
{
    if (part >= 3) return scene | ((part - 2) << 7);
    return part ? clip_more(scene, part - 1) : scene;
}
static int clip_control_index(int base, int i, int step, int param)
{
    return clip_addr(clip_index(base, 3 + (clip_col(i) + param * 4) * NQUART + step / PAGE_STEPS), i);
}
static int clip_lock_index(int scene, int slot, int step)
{
    return clip_control_index(clip_pattern(scene, slot), slot, step, 0);
}
static int clip_value(int n, int param)
{
    return n <= (!param ? CL_TAKE_DEFAULT : param == CL_CHANCE ? 101 : 128) ? n : 0;
}
static __attribute__((noinline)) int clip_param(int scene, int i, int step, int param)
{
    const uint8_t *p = clip_lookup(clip_control_index(clip_pattern(scene, i), i, step, param), 0);
    return p ? clip_value(p[LV(step)], param) : 0;
}
/* Seek from the cursor back through the triggering step, inclusive. Resolve
 * each sparse 64-step row once per span, even across a partial-page wrap. */
static int clip_recent(int base, int i, int param, int step, int len, int back)
{
    for (;;) {
        int offset = LV(step), span = offset < back ? offset : back;
        const uint8_t *p = clip_lookup(clip_control_index(base, i, step, param), 0);
        if (p) for (int k = offset; k >= offset - span; k--) {
            int n = clip_value(p[k], param);
            if (n) return n;
        }
        if (span == back) return 0;
        back -= span + 1;
        step -= span + 1;
        if (step < 0) step = len - 1;
    }
}
static int clip_lock(int scene, int slot, int step)
{
    return clip_param(scene, slot, step, 0);
}
static __attribute__((noinline)) int clip_scene_row(const lane_t *l, int scene)
{
    if (!lane_is_clips(l)) return 0;
    return l->pat == scene || l->pat == clip_more(scene, 0) || l->pat == clip_more(scene, 1);
}
static void clip_drop(int scene)
{
    for (int k = 0; k < NLANE; k++) if (clip_scene_row(pats.lane + k, scene)) lclear(k);
    if (scene == cur_scene()) {
        /* A paste can replace the Local recording without changing scenes. */
        clips.visible = NSCENE;
        memset(clips.base, NSCENE, sizeof clips.base);
    }
}
static int clip_copy(int dst, int src)
{
    /* Count only occupied rows, including the other groups. Local kits copy with the scene;
     * numbered banks stay references and the mix stays with the performer. */
    if (src == dst) return 1;
    int need = 0;
    for (int k = 0; k < NLANE; k++) {
        lane_t *l = pats.lane + k;
        if (l->used && !clip_scene_row(l, dst)) need += 1 + clip_scene_row(l, src);
    }
    if (need > NLANE) {
        say_bb(S_LANES_FULL, S_NO_SPACE_FOR_CLIPS);
        return 0;
    }
    clip_drop(dst);
    for (int k = 0; k < NLANE; k++) {
        lane_t *l = pats.lane + k;
        if (!clip_scene_row(l, src)) continue;
        int pat = l->pat == src ? dst : clip_more(dst, l->pat - clip_more(src, 0));
        uint8_t *to = clip_lookup(pat | (l->param << 7), 1);
        if (!to) return 0;
        memcpy(to, l->val, PAGE_STEPS);
    }
    return 1;
}
/* CLIPS undo lives on the phone. Sketchbook mirrors each lane's CLIPS row
 * (by lane index) from CR_ROW frames, copies its mirror at an undo point
 * (CR_SAVE) and sends that copy back at an undo or redo (CR_SWAP). The
 * FM-1 keeps one hash per lane. Unlinked, an undo leaves CLIPS rows alone. */
enum { CL_ROWS = 31, CR_ROW = 0, CR_SAVE, CR_SWAP, CR_BACK, CR_DONE, CR_NONE };
enum { CR_EMPTY = 1, CR_FRAME = 8 + 3 + 74 + 1 };
static int clip_tx(uint8_t *b, unsigned n);
#ifdef PLAT_HOST
void host_phone_rows(const uint8_t *b, unsigned n);
#endif
static int clip_rows_tx(uint8_t *b, unsigned n)
{
    if (!clip_tx(b, n)) return 0;
#ifdef PLAT_HOST
    host_phone_rows(b, n);
#endif
    return 1;
}
static uint16_t clip_hash[NLANE];           /* 0: the phone's copy is unknown */
static uint8_t clip_undo_gen, clip_undo_ok, clip_undo_wait, clip_undo_more;
static unsigned clip_lane_key(const lane_t *l) { return l->pat | (l->param << 7); }
static unsigned clip_row_hash(const lane_t *l)
{
    if (!lane_is_clips(l)) return CR_EMPTY;
    unsigned h = clip_lane_key(l);
    for (int i = 0; i < PAGE_STEPS; i++) h = h * 31 + l->val[i];
    h &= 0xffff;
    return h < 2 ? h + 2 : h;
}
/* 7-bit SysEx: a byte of high bits, then up to seven low bytes. */
static unsigned clip_pack(uint8_t *out, const uint8_t *in, unsigned n)
{
    unsigned w = 0;
    for (unsigned i = 0; i < n; i += 7) {
        uint8_t *hi = out + w++;
        *hi = 0;
        for (unsigned j = 0; j < 7 && i + j < n; j++) {
            *hi |= (uint8_t)(in[i + j] >> 7 << j);
            out[w++] = in[i + j] & 127;
        }
    }
    return w;
}
static int clip_unpack(uint8_t *out, const uint8_t *in, unsigned n)
{
    unsigned r = 0;
    for (unsigned i = 0; i < n; i += 7) {
        uint8_t hi = in[r++];
        for (unsigned j = 0; j < 7 && i + j < n; j++) out[i + j] = (uint8_t)(in[r++] | (hi >> j & 1) << 7);
    }
    return (int)r;
}
/* Send every changed lane. 0: the ring filled first, try again later. */
static int clip_mirror(unsigned keep)
{
    for (int i = 0; i < NLANE; i++) {
        const lane_t *l = pats.lane + i;
        unsigned h = clip_row_hash(l);
        if (h == clip_hash[i]) continue;
        if (plat_sysex_room() < CR_FRAME + keep) return 0;
        uint8_t b[CR_FRAME] = {0xf0, 0x7d, 0x4c, 0x43, 1, CL_ROWS, CR_ROW, (uint8_t)i};
        unsigned n = 9;
        if (h != CR_EMPTY) {
            unsigned k = clip_lane_key(l);
            b[8] = k & 127; b[9] = (uint8_t)(k >> 7 & 127); b[10] = (uint8_t)(k >> 14);
            n = 12 + clip_pack(b + 11, l->val, PAGE_STEPS);
        }
        if (!clip_rows_tx(b, n)) return 0;
        clip_hash[i] = (uint16_t)h;
    }
    return 1;
}
static void clip_snapshot(int swap)
{
    uint8_t b[9] = {0xf0, 0x7d, 0x4c, 0x43, 1, CL_ROWS, swap ? CR_SWAP : CR_SAVE};
    if (!swap) clip_undo_gen = (clip_undo_gen + 1) & 127;
    b[7] = clip_undo_gen;
    if (clip_undo_wait) {
        /* Another undo or redo before the last came back: the phone answers
         * in order. An undo point now would copy half-restored rows. */
        if (swap && clip_undo_ok && clip_rows_tx(b, sizeof b)) clip_undo_more++;
        else clip_undo_ok = 0;
        return;
    }
    int ok = clips.caps && (swap ? clip_undo_ok : 1) && clip_mirror(0) && clip_rows_tx(b, sizeof b);
    clip_undo_ok = (uint8_t)ok;
    clip_undo_wait = (uint8_t)(swap && ok);
}
static void clip_prepare(unsigned mask, uint32_t delay);
static void clip_rows_reply(const uint8_t *p, uint32_t n)
{
    if (n < 7 || p[6] != clip_undo_gen || !clip_undo_wait) return;
    if (p[5] == CR_BACK) {
        /* The phone's mirror is now its copy: empty but for the rows that follow. */
        for (int k = 0; k < NLANE; k++) {
            if (lane_is_clips(pats.lane + k)) lclear(k);
            clip_hash[k] = CR_EMPTY;
        }
        clip_undo_wait = 2;
    } else if (p[5] == CR_ROW && clip_undo_wait == 2 && n == 7 + 1 + 3 + 74 && p[7] < NLANE) {
        int k = p[7];
        clip_hash[k] = 0;                        /* (the phone's row there, until this lands on it) */
        if (pats.lane[k].used) for (k = 0; k < NLANE && pats.lane[k].used; k++) {}
        if (k == NLANE) return;
        lane_t *l = pats.lane + k;
        unsigned key = p[8] | p[9] << 7 | p[10] << 14;
        l->used = 1;
        l->trk = LANE_CLIPS;
        l->pat = key & 127;
        l->param = key >> 7;
        l->gen++;
        lane_epoch++;
        clip_unpack(l->val, p + 11, PAGE_STEPS);
        if (k == p[7]) clip_hash[k] = (uint16_t)clip_row_hash(l);   /* (a moved row is sent again) */
    } else if (p[5] == CR_DONE || p[5] == CR_NONE) {
        if (clip_undo_wait == 2) {
            clips.invalidate = CL_ALL;
            clip_prepare(CL_ALL, 0);
            app_redraw();
        }
        clip_undo_ok &= p[5] == CR_DONE;
        clip_undo_wait = clip_undo_more ? 1 : 0;   /* (the next swap's rows follow) */
        if (clip_undo_more) clip_undo_more--;
    }
}
static int clip_id(const clip_sound_t *s)
{
    return s->id[0] | s->id[1] << 7 | s->id[2] << 14 | s->id[3] << 21;
}
/* Parameter 65 is part of the same scene copy/drop and undo unit as the
 * starts and locks. Legacy shared assignments are read-only until edited. */
static int clip_kit_row(int base) { return base | (CLIP_KIT << 7); }
static __attribute__((noinline)) int clip_base_now(int i) { return clip_pattern(cur_scene(), i); }
static __attribute__((noinline)) const uint8_t *clip_kit(int base, int i)
{
    const uint8_t *row = clip_read(base, i);
    return clip_read(row && row[52 + clip_col(i)] ? CLIP_SHARED : clip_kit_row(base), i);
}
static __attribute__((noinline)) void clip_unlink(int base)
{
    uint8_t *row = clip_row(base, 0);
    if (row) row[52 + clip_col(clips.slot)] = 0;
}
static clip_sound_t clip_sound_at(int base, int i)
{
    const uint8_t *kit = clip_kit(base, i), *mix = clip_read(CLIP_SHARED, i);
    i = clip_col(i);
    clip_sound_t s;
    if (kit) {
        memcpy(&s, kit + i * sizeof s, sizeof s);
        unsigned j = 0;
        while (j < sizeof s && kit[i * sizeof s + j] < 128) j++;
        if (j != sizeof s || s.start >= s.end || s.mode > CL_VERSE) kit = 0;
    }
    if (!kit) s = (clip_sound_t){.end = 127};
    if (mix) mix += i * sizeof s;
    int valid = mix && mix[5] && mix[6] < 128 && mix[7] < 128;
    s.level = valid ? mix[6] : 100;
    s.pan = valid ? mix[7] : 64;
    return s;
}
static __attribute__((noinline)) clip_sound_t clip_sound(int i) { return clip_sound_at(clip_base_now(i), i); }
/* The previously unused kit tail stores four 5-byte trim grids. Keep the
 * original fractions for older peers and the waveform. Tempo is BPM × 10;
 * start/end are sixteenth-note boundaries measured from the take's start. */
enum { CL_TAIL = 2047, CL_GRID_ACK = 66, CL_GRID_PROBE = 127 };
typedef struct { int bpm, start, end; } clip_cut_t;
_Static_assert(4 * (sizeof(clip_sound_t) + 5) == PAGE_STEPS, "clip trim kit row");
static int clip_bpm(void) { return clampi((int)(seq_tempo(&seq) * 10.f + .5f), 200, 4000); }
static int clip_cs(const clip_sound_t *s) { return s->duration[0] + 128 * s->duration[1]; }
static clip_cut_t clip_cut_at(int base, int i)
{
    const uint8_t *kit = clip_kit(base, i);
    i = clip_col(i);
    if (kit) {
        const uint8_t *p = kit + 4 * sizeof(clip_sound_t) + 5 * i;
        int bpm = p[0] | p[1] << 8, start = p[2] | (p[3] & 7) << 8;
        int end = p[3] >> 3 | p[4] << 5;
        if (bpm >= 200 && bpm <= 4000 && start < end && end <= CL_TAIL)
            return (clip_cut_t){bpm, start, end};
    }
    return (clip_cut_t){0};
}
static __attribute__((noinline)) clip_cut_t clip_cut(int i) { return clip_cut_at(clip_base_now(i), i); }
static int clip_last(const clip_sound_t *s, int bpm)
{
    /* The phone's preview length is rounded to the nearest centisecond. */
    return clampi(((2 * clip_cs(s) - 1) * bpm + 29999) / 30000, 1, CL_TAIL - 1);
}
/* Both the readout and a turn use the same bounded step interval. */
static int clip_trim_grid(const clip_sound_t *s, clip_cut_t *cut)
{
    if (!cut->bpm) {
        enum { SCALE = 127 * 15000 };
        cut->bpm = clip_bpm();
        unsigned length = (unsigned)clip_cs(s) * cut->bpm;
        cut->start = (int)((s->start * length + SCALE / 2) / SCALE);
        cut->end = s->end == 127 ? CL_TAIL : (int)((s->end * length + SCALE / 2) / SCALE);
    }
    int last = clip_last(s, cut->bpm);
    cut->end = clampi(cut->end, 1, last);
    cut->start = clampi(cut->start, 0, cut->end - 1);
    return last;
}
static void clip_cut_fraction(clip_sound_t *s, clip_cut_t cut)
{
    unsigned len = (unsigned)clip_cs(s) * cut.bpm;
    if (!len) return;
    s->start = (uint8_t)clampi((int)((cut.start * (127u * 15000) + len / 2) / len), 0, 126);
    s->end = (uint8_t)(cut.end == CL_TAIL ? 127 :
        clampi((int)((cut.end * (127u * 15000) + len / 2) / len), s->start + 1, 127));
}
static float clip_trim_ms(const clip_sound_t *s, clip_cut_t cut, float ms)
{
    if (!cut.bpm) return ms * (s->end - s->start) / 127.f;
    float first = cut.start * 150000.f / cut.bpm;
    float last = cut.end == CL_TAIL ? ms : cut.end * 150000.f / cut.bpm;
    if (last > ms) last = ms;
    return last > first ? last - first : 0.f;
}
static int clip_replayable(void)
{
    if (clips.state != CL_READY || clips.focus) return 0;
    clip_sound_t s = clip_sound(clips.slot);
    return clip_id(&s) != 0;
}
/* One interpretation for the status line, numbered strip and key lights. */
static int clip_number(int lock) { return lock && lock != CL_TAKE_DEFAULT ? lock : clips.take; }
static int clip_selected(void);
static int clip_alternate(void) { return clip_comparing() ? 0 : clips.active[clips.slot]; }
static void clip_status(char *label)
{
    static const char status[][24] UI_LABELS = {"Open Sketchbook / USB", "REC new or PRESET take", "Take not found", "Check mic / USB audio",
                                         "Waiting for iPhone", "Recording", "Saving take", "No reply: open app"};
    static const char small[][10] UI_LABELS = {"Open app", "REC new", "No take", "Mic / USB", "Waiting", "Recording", "Saving", "No reply"};
    int compact = LARGE && ui.page == P_CLIPS;
    if (clips.handoff) {
        if (clips.handoff != clips.slot + 1) s_num(label, "Saving > C", clips.handoff);
        else s_cat(label, clips.op == CL_INFO ? "Checking clip" : "Saving > new take");
        return;
    }
    if (clip_show_takes() && clips.count) {
        int comp = clip_comparing();
        char *e = s_num(label, comp ? "Take " : "Default ", clip_selected());
        int other = clip_alternate();
        if (other) s_num(e, "   Now ", other);
        return;
    }
    clip_sound_t s = clip_sound(clips.slot);
    char *end = 0;
    if (clips.state == CL_WAIT && (clip_armed() || clips.op == CL_RECORD))
        s_cat(label, compact ? "See phone" : "Check iPhone");
    else if (clips.state == CL_CAPTURING && clip_trimming() && (clips.pass || clips.op == CL_RECORD)) {
        int base = clips.replace ? 0 : clips.count ? clips.count : !!clip_id(&s);
        s_num(label, "Recording take ", base + (clips.pass ? clips.pass : 1));
    } else if (clip_passes() && clip_armed()) {
        const char *mode = clips.op == CL_LOOP ? "Loop" : clips.append ? "Auto" : "Punch";
        if (clips.pass) s_cat(label, "Recording");
        else s_cat2(label, mode, playing() ? " armed" : compact ? " PLAY" : ": press PLAY");
    } else if (clip_id(&s) && (clips.state == CL_READY || !clips.state)) {
        end = s_cat(label, clips.state ? "USB   " : compact ? "Off  " : "Offline   ");
    } else s_cat(label, compact ? small[clips.state] : status[clips.state]);
    if (end) {
        unsigned cs = clip_cs(&s);
        s_num_s(s_cat(num_s(cs / 100u, end), "."), cs / 10u % 10u, " s");
    }
}
static void clip_prepare(unsigned mask, uint32_t delay)
{
    clips.prepare |= mask;
    /* Once START schedules a preview, keep its deadline through a continuous
     * turn. Each window plays the latest cut, not every detent. */
    if (!clips.replay || !delay) clips.prepare_at = plat_ms() + delay;
}
/* A changed step or lock may lie inside the already committed window. */
static __attribute__((noinline)) void clip_pattern_dirty(void)
{
    clips.invalidate |= 1u << clips.slot;
    mark_dirty();
}
static int clip_save(int base, const clip_sound_t *s, clip_cut_t cut)
{
    undo_arr();
    uint8_t *kit = clip_row(clip_kit_row(base), 1);
    if (!kit) return 0;
    clip_unlink(base);
    uint8_t *dst = kit + clip_col(clips.slot) * sizeof *s;
    if (memcmp(dst, s->id, 4)) {
        clips.active[clips.slot] = 0;
        clips.anchored &= ~(1u << clips.slot);
    }
    uint8_t *grid = kit + 4 * sizeof *s + 5 * clip_col(clips.slot);
    uint8_t packed[] = {(uint8_t)cut.bpm, (uint8_t)(cut.bpm >> 8), (uint8_t)cut.start,
                        (uint8_t)((cut.start >> 8) | (cut.end << 3)), (uint8_t)(cut.end >> 5)};
    if (memcmp(dst, s, 6) || dst[8] != s->mode || memcmp(grid, packed, sizeof packed))
        clip_prepare(1u << clips.slot, 120);
    memcpy(dst, s, sizeof *s);
    memcpy(grid, packed, sizeof packed);
    clip_pattern_dirty();
    return 1;
}
static __attribute__((noinline)) int clip_growing(int i)
{
    return clips.pass && clips.auto_len && i == clips.slot && cur_scene() == clips.scene;
}
static __attribute__((noinline)) int clip_len(const uint8_t *row, int i)
{
    return clip_growing(i) ? clips.auto_len : clip_row_len(clip_data(row, i), i);
}
/* Low nibble = last 16-step page, high nibble = unused steps in that page.
 * Old values 0..3 still mean exactly 16/32/48/64. Every byte decodes to 1..256. */
static void clip_len_set(uint8_t *row, int i, int n)
{
    row[32 + clip_col(i)] = (uint8_t)(((n - 1) >> 4) | ((-n & 15) << 4));
}
/* Preserve timing across the first/last start or a length edit. Store only
 * overrides (scale ID + 1) so clearing a default pattern frees its row. */
static void clip_scale_set(uint8_t *row, int i, int scale)
{
    row[36 + clip_col(i)] = (uint8_t)(scale == clip_implicit_scale(row, i) ? 0 : scale + 1);
}
static int clip_scale(const uint8_t *row, int i)
{
    return clip_row_scale(clip_data(row, i), i);
}
/* Clock units per clip step, shared by the panel, recording and playback. */
static __attribute__((noinline)) int clip_step_h(const uint8_t *row, int i)
{
    return scale_halves(clip_scale(row, i));
}
static __attribute__((noinline)) void clip_release_empty(int index, const uint8_t *row)
{
    for (int j = 0; j < PAGE_STEPS; j++) if (row[j]) return;
    clip_free(index);
}
static __attribute__((noinline)) void clip_release_row(int pattern, int i, const uint8_t *row)
{
    clip_release_empty(clip_addr(pattern, i), row);
}
/* Each continuation has 32 bytes per clip, indexed by absolute step / 8.
 * The first 8 bytes of each half are unused (steps 1..64 are in the base row). */
static int clip_part(int i, int step) { return step < 64 ? 0 : 1 + clip_col(i) / 2; }
static int clip_byte(int i, int step) { return (step < 64 ? 8 * clip_col(i) : 32 * (i & 1)) + step / 8; }
static unsigned clip_starts(const uint8_t *row, int scene, int i, int page)
{
    /* Only stored starts count, even while the display previews a longer cycle. */
    row = clip_data(row, i);
    int step = page * 16, remaining = clip_row_len(row, i) - step;
    if (remaining <= 0 || !row) return 0;
    if (step >= 64) row = clip_read(clip_index(clip_pattern(scene, i), clip_part(i, step)), i);
    if (!row) return 0;
    const uint8_t *p = row + clip_byte(i, step);
    unsigned bits = p[0] | (unsigned)p[1] << 8;
    return remaining >= 16 ? bits : bits & ((1u << remaining) - 1u);
}
/* Age of the most recent start, wrapping once. len means no starts.
 * The Steps grid and aligned Auto must use the same origin. */
static int clip_age(const uint8_t *row, int scene, int slot, int first, int len)
{
    int distance = len;
    /* Scan each page once rather than looking up a lane per step. */
    for (int j = 0; j * 16 < len; j++) {
        unsigned bits = clip_starts(row, scene, slot, j);
        while (bits) {
            int st = j * 16 + __builtin_ctz(bits);
            int d = first - st;
            if (d < 0) d += len;
            if (d < distance) distance = d;
            bits &= bits - 1;
        }
    }
    return distance;
}
static int clip_empty(const uint8_t *row, int scene, int i)
{
    return clip_age(row, scene, i, 0, NSTEP) == NSTEP;
}
/* Keep a first take out of the project until the phone confirms the save.
 * Count from the entry step, not the wrapping playhead or the start of the song. */
static void clip_auto_advance(unsigned elapsed_h, int step_h)
{
    int step = clampi(clips.phase + (int)elapsed_h / step_h, 0, NSTEP - 1);
    clips.auto_step = (uint8_t)step;
    if (step < clips.auto_len) return;
    int bar_h = 2 * (int)seq_bar_six(&pats);
    int bars = ((step + 1) * step_h + bar_h - 1) / bar_h;
    clips.auto_len = (uint16_t)clampi((bars * bar_h + step_h - 1) / step_h, 1, NSTEP);
}
static void clip_auto_begin(const uint8_t *row)
{
    int i = clips.slot;
    if (!clips.replace) {
        if (!clip_empty(row, clips.scene, i)) return;
        clips.auto_len = (uint16_t)clip_len(row, i);
    }
    int h = clip_step_h(row, i);
    clips.auto_tick = (clips.clock & CLIP_TICK_MASK) / h * h;
    /* Replace learns the length again, even when the new take is shorter. */
    clip_auto_advance(0, h);
}
static int clip_pos(const uint8_t *row, int i)
{
    if (clip_growing(i)) return clips.auto_step;
    int step_h = clip_step_h(row, i);
    return clips.running || seq.paused ? (int)(clips.clock & CLIP_TICK_MASK) / step_h % clip_len(row, i) : -1;
}
static int clip_current_len(void) { return clip_len(clip_row(cur_scene(), 0), clips.slot); }
static int clip_half(int step)
{
    return step * clip_step_h(clip_row(cur_scene(), 0), clips.slot);
}
static int clip_marker(void)
{
    if (clip_comparing() && clip_cmp.cue >= 0) return clip_cmp.cue / clip_half(1);
    int cue = scrub_cursor();
    return cue >= 0 ? cue : clip_pos(clip_row(cur_scene(), 0), clips.slot);
}
/* Position is stable through a long step. Only its leading edge can start
 * audio, switch takes or mark a pass. If the UI missed the first half of a
 * sixteenth, still deliver that sixteenth once, as before. */
static int clip_due(const uint8_t *row, int i, uint32_t prev)
{
    int h = clip_step_h(row, i);
    return h == 1 || clip_scene(prev) != clip_scene(clips.clock) ||
           (clips.clock & CLIP_TICK_MASK) / h != (prev & CLIP_TICK_MASK) / h;
}
/* Build one visible page for both the LCD and keys. Find the preceding
 * start even across a page or pattern seam (a punched-in take may wrap).
 * One half-sixteenth is 750 / BPM centiseconds; ignore half a centisecond of
 * rounding at a boundary. Later starts retrigger, not overlapping voices. */
typedef struct { uint16_t starts, span, past, held; uint8_t locks[16]; } clip_grid_t;
static clip_grid_t clip_grid(int scene, const uint8_t *row)
{
    int slot = clips.slot, page = clips.page, first = page * 16;
    int len = clip_len(row, slot), ph = clip_pos(row, slot);
    clip_grid_t grid = {.starts = (uint16_t)clip_starts(row, scene, slot, page)};
    int key = clip_held();
    if (clip_comparing() && ui.btn == (1u << B_OCTUP) && clip_cmp.anchor >= 0)
        grid.held = (uint16_t)(1u << (clip_cmp.anchor & 15));
    else if (key >= 0 && ui.knote[key] / 16 == page) grid.held = (uint16_t)(1u << (ui.knote[key] & 15));
    if (first >= len) return grid;
    if (clip_growing(slot)) {
        grid.starts = clips.phase / 16 == page ? (uint16_t)(1u << (clips.phase & 15)) : 0;
        for (int j = 0; j < 16 && first + j <= ph; j++)
            if (first + j >= clips.phase) grid.span |= (uint16_t)(1u << j);
        return grid;
    }
    int step_h = clip_step_h(row, slot);
    const uint8_t *locks = ui.page == P_CLIP_EDIT ? clip_lookup(clip_lock_index(scene, slot, first), 0) : NULL;
    clip_sound_t s = clip_sound(slot);
    int cs = s.duration[0] + 128 * s.duration[1];
    int duration = 1;
    if (clip_id(&s)) {
        if (s.mode == 1) duration = len;
        else if (cs) {
            clip_cut_t cut = clip_cut(slot);
            float bpm = cut.bpm ? cut.bpm / 10.f : seq_tempo(&seq);
            float steps = clip_trim_ms(&s, cut, cs * 10.f - 5.f) * bpm / (7500.f * step_h);
            int whole = (int)steps;
            duration = clampi(whole + (steps - whole > .0001f), 1, len);
        }
    }
    int distance = clip_age(row, scene, slot, first, len);
    /* Comp shows the sounding take on every step, not just the splice.
     * Seed the page once from the preceding start and its last lock. */
    int saved = clip_comparing() && distance <= first ?
        clip_recent(clip_pattern(scene, slot), slot, 0, first, len, distance) : 0;
    if (clip_feel(row, slot, 1)) duration = 1;
    for (int j = 0; j < 16 && first + j < len; j++, distance++) {
        int step = first + j;
        if (grid.starts >> j & 1u) distance = 0;
        int lock = locks ? clip_value(locks[LV(step)], 0) : 0;
        if (clip_comparing()) {
            if (!distance || lock) saved = lock;
            if (distance > step) continue;  /* no start yet on a positioned pass */
            grid.locks[j] = (uint8_t)clip_number(saved);
        } else grid.locks[j] = (uint8_t)lock;
        if (distance >= duration) continue;
        grid.span |= (uint16_t)(1u << j);
        int elapsed = ph - step;
        if (elapsed < 0) elapsed += len;
        if (ph >= 0 && elapsed && elapsed + distance < duration &&
            (unsigned)((elapsed + distance) * step_h) <= (clips.clock & CLIP_TICK_MASK)) grid.past |= (uint16_t)(1u << j);
    }
    return grid;
}
/* Signed wall-clock ms follow the pattern. Mix bytes 37..40 are legacy. */
enum { CL_SHIFT = 37, CL_LIMIT = 100 };
static int clip_shift(int i)
{
    const uint8_t *p = clip_read(clip_base_now(i), i);
    int ms = p ? (int8_t)p[56 + clip_col(i)] : 0;
    return ms >= -CL_LIMIT && ms <= CL_LIMIT ? ms : 0;
}
static void clip_shift_set(int ms)
{
    int i = clips.slot;
    ms = clampi(ms, -CL_LIMIT, CL_LIMIT);
    if (ms == clip_shift(i)) return;
    undo_arr();
    int base = clip_base_now(i);
    uint8_t *p = clip_row(base, ms != 0);
    if (!p) return;
    p[56 + clip_col(i)] = (uint8_t)ms;
    if (seq.clip_click && clips.running && (clips.anchored >> i & 1u)) {
        clips.retime = i + 1;
        clips.retime_at = plat_ms() + 120;
    }
    clip_release_row(base, i, p);
    clip_pattern_dirty();
}
static int clip_tx(uint8_t *b, unsigned n)
{
    b[n - 1] = 0xf7;
    return phone_send(clips.link, b, n);
}
static __attribute__((noinline)) void clip_put14(uint8_t *p, int value)
{
    p[0] = value & 127;
    p[1] = (uint8_t)(value >> 7);
}
static int clip_sync_tempo(void)
{
    int bpm = clip_bpm();
    if (!clips.caps || bpm == clips.tempo_sent) return 1; /* only after the hello is answered */
    uint8_t b[18] = {0xf0, 0x7d, 0x4c, 0x43, 1, CL_TEMPO};
    clip_put14(b + 12, bpm);
    if (!clip_tx(b, sizeof b)) return 0;
    clips.tempo_sent = (uint16_t)bpm;
    return 1;
}
/* Wire roles overlap: a seek is a hit with a take tag AND a position,
 * a lock uses a take tag but must never start a stopped voice. */
static int clip_send(int op, int i)
{
    enum { MIX = 1, GRID = 2, TAG = 4, HIT = 8, CUE = 16 };
    static const uint8_t roles[CL_REMOVE_TAKE + 1] = {
        [CL_MIX] = MIX, [CL_PREPARE] = GRID, [CL_LOCK] = MIX | GRID | TAG,
        [CL_HIT] = MIX | GRID | HIT, [CL_SWITCH] = MIX | GRID | HIT,
        [CL_LAUNCH] = MIX | GRID | TAG | HIT,
        [CL_SEEK] = MIX | GRID | TAG | HIT | CUE, [CL_PREVIEW] = MIX | GRID | TAG | HIT | CUE,
    };
    /* An advance is a positioned launch, not a trim. Stopped auditions,
     * captures, in-place splices and legacy players keep their old wire form. */
    int retime = op == CL_RETIME;
    if (retime) op = CL_SEEK;
    int shift = op == CL_SEEK || ((op == CL_HIT || op == CL_LAUNCH) && clips.running) ? clip_shift(i) : 0;
    if (!clips.lead && shift < 0 && op != CL_SEEK) {
        if (op == CL_HIT) clips.arg = 0;
        op = CL_SEEK;
        clips.age_h = 0;
    }
    unsigned role = roles[op];
    uint8_t b[28] = {0xf0, 0x7d, 0x4c, 0x43, 1, (uint8_t)op, (uint8_t)i, clips.tag};
    clip_sound_t s = clip_sound_at(op == CL_PICK ? clips.target : clip_base_now(i), i);
    if (role & TAG) b[7] = clips.arg;
    /* A Verse gets one scheduled start per PLAY, not one per pattern cycle.
     * Only latch after USB accepts it. Stopped auditions stay independent. */
    unsigned bit = 1u << i;
    int verse = (role & HIT) && clips.running && s.mode == CL_VERSE;
    if (verse && !retime && (clips.verses & bit)) return 0;
    if (role & MIX) {
        if (!clip_id(&s)) return op == CL_MIX; /* nothing to mute on an empty lane */
        if (clips.level[i]) s.level = clips.level[i] - 1;
        if (clips.pan[i]) s.pan = clips.pan[i] - 1;
        if (clips.muted & bit) s.level = 0;
        else s.level = (uint8_t)((s.level * (100 - clips.attenuation) + 50) / 100);
    }
    if (op == CL_STOP) s.mode = 0; /* plain STOP must also be understood by v0.18 */
    memcpy(b + 8, &s, 9);
    if (op == CL_RECORD || op == CL_LOOP || op == CL_PUNCH)
        b[16] |= CL_REQUEST_LIVE_PEAKS;
    if (op == CL_MARK || op == CL_PICK || op == CL_REMOVE_TAKE) b[14] = clips.arg;
    if (op == CL_REMOVE_TAKE) b[15] = clips.count;
    int aligned = op == CL_PUNCH && clips.append;
    if (op == CL_PUNCH || op == CL_LOOP) b[14] = aligned ? clips.append : clip_passes() ? 127 : 0;
    if (op == CL_GROUPS) b[14] = CL_HELLO;
    unsigned n = 18;
    /* MARK carries the actual entry measured at mic readiness. Playback
     * and aligned arms use the same wire layout for the saved trim. */
    clip_cut_t timing = {0};
    if (op == CL_MARK && clips.append && clips.op == CL_PUNCH && !clips.pass)
        timing = (clip_cut_t){clips.rec_bpm, clips.entry_h, clips.cycle_h};
    else if ((role & GRID) || aligned) timing = clip_cut(i);
    if (timing.bpm && (role & (HIT | TAG)) && op != CL_PREVIEW && playing()) {
        if (!clip_sync_tempo()) return 0;
        b[16] |= 4; /* sequenced voice; stopped auditions keep their original speed */
    }
    if (timing.bpm) {
        clip_put14(b + 17, timing.bpm);
        clip_put14(b + 19, timing.start);
        clip_put14(b + 21, timing.end);
        n = 24;
    }
    if (role & CUE) {
        if (!shift) {
            /* Phone resolves the saved grid or, for a fractional cut, live BPM. */
            clip_put14(b + 23, clips.age_h);
            clip_put14(b + 25, clip_bpm());
            n = sizeof b;
        } else {
            int bpm = timing.bpm ? timing.bpm : clip_bpm();
            int ms = clip_ms(clips.age_h, bpm);
            /* A seek counts source milliseconds. Scale the manual delta
             * only when the player follows a different project tempo. */
            if (b[16] & 4) shift = (shift * clip_bpm() + (shift < 0 ? -bpm : bpm) / 2) / bpm;
            ms = ms > shift ? ms - shift : 0;
            for (int j = 0; j < 3; j++) b[23 + j] = (ms >> (7 * j)) & 127;
            n = 27;
        }
    }
    if (clips.lead) {
        /* Only negotiated HIT / LAUNCH can carry this trailer. Move the
         * deadline, never the start of the file, for negative Timing. */
        clip_put14(b + n - 1, clips.lead + shift);
        n += 2;
    }
    if (!clip_tx(b, n)) return 0;
    if (verse) clips.verses |= bit;
    if ((role & HIT) || op == CL_LANE_STOP) {
        if (!retime) clips.anchored &= ~bit;
        if (clips.retime == i + 1) clips.retime = 0;
    }
    if (role & HIT) clips.sounding = 1;
    if (op == CL_TRANSPORT) clips.timeline = 1;
    if (op == CL_PAUSE || op == CL_RESUME) clips.paused = op == CL_PAUSE;
    if (role & (HIT | TAG)) clips.active[i] = role & TAG ? clips.arg : 0;
    if (op == CL_STOP) {
        clips.planned = clips.refill = 0;
        clips.anchored = clips.retime = 0;
        /* Lane 1 marks a scene boundary. Lane 0 (also sent by older firmware)
         * is a full stop. The phone knows which actual voices are still playing. */
        clips.stop = clips.audition = 0;
        if (!i) clips.sounding = clips.verses = clips.timeline = clips.paused = 0;
        for (int j = 0; j < CLIP_LANES; j++) if (!(clips.verses >> j & 1u)) clips.active[j] = 0;
    }
    return 1;
}
static void clip_stop(void)
{
    clips.replay = 0;
    if ((clips.sounding || clips.timeline || clips.paused) && !clip_send(CL_STOP, 0)) clips.stop = 1;
    memset(clips.level, 0, sizeof clips.level);
    memset(clips.pan, 0, sizeof clips.pan);
    memset(clips.delayed, 0, sizeof clips.delayed);
    memset(clips.gate, 0, sizeof clips.gate);
}
static void clip_leave(void)
{
    clips.replay = 0;
    if (!playing() && clips.audition) clip_stop();   /* never strand a loop or stop the backing */
}
static void clip_request(int op);
/* Only a numbered take change preserves position during playback. */
static void clip_audition(int op)
{
    clips.replay = 0;
    if (clips_recording() || clips.finishing || clips.op == CL_PICK || clips.op == CL_REMOVE_TAKE) return;
    int i = clips.slot;
    if (!playing()) clip_stop();
    if (clips.stop || !clip_send(op == CL_SWITCH && playing() ? CL_SWITCH : CL_HIT, i)) {
        if (!clips.op) clip_request(CL_INFO);
        return;
    }
    /* An immediate audition replaces this lane's queue, including a live splice. */
    clips.planned &= ~(1u << i);
    clips.audition = (uint8_t)(i + 1);
}
static void clip_reset(void)
{
    clip_compare_leave();
    if (clips_recording() && clips.link == phone_link()) clip_send(CL_CANCEL, clips.slot);
    clip_stop();
    clip_disarm();
    if (clips.mode == REC_REPLACE) clips.mode = REC_AUTO;
    clips.op = clips.running = clips.page = clips.state = clips.handoff = 0;
    clips.pass = clips.count = clips.finishing = clips.focus = clips.queued = 0;
    clips.fx_bpm = 0;
    clips.clock = seq.clip_clock;
    seq.clip_click = clips.feel = clips.edit = 0;
    memset(clips.pages, 0, sizeof clips.pages);
    clips.retry = plat_ms();
    clips.visible = NSCENE;
    clip_prepare(CL_ALL, 0);
}
static void clip_request(int op)
{
    if (clips.op == CL_REMOVE_TAKE) return;
    if ((op == CL_NEXT || op == CL_PREV) && clip_base_now(clips.slot) == CLIP_OFF) {
        say_bb(S_NO_PATTERN, S_CLIP_CHOOSE);
        return;
    }
    /* FINISH and CANCEL must reach the same capture even if the USB queue
     * is temporarily full. Don't extend the timeout on each retry. */
    if (op == CL_CANCEL || op == CL_FINISH) clip_disarm();
    if (op == CL_CANCEL) {
        if (!clip_send(op, clips.slot)) {
            clips.finishing = CL_CANCEL;
            return;
        }
        clips.op = clips.pass = clips.finishing = 0;
        if (clips.handoff) { clips.state = CL_READY; return; }
        op = CL_INFO;
    }
    if (clips_recording() && op != CL_FINISH) return;
    if (op != CL_INFO) clips.queued = 0;
    if (op != CL_PICK) clip_leave();
    else clips.replay = 0;
    if (op != CL_FINISH) {
        /* A silent pick finishes the original recording, even across a scene change. */
        if (op != CL_PICK || clips.pick) clips.target = (uint8_t)clip_base_now(clips.slot);
        clips.tag = (clips.tag + 1u) & 127u;
    }
    /* Opt into two extra bytes only on firmware that understands them. */
    if (op == CL_INFO || op == CL_NEXT || op == CL_PREV) {
        clips.fx_bpm = 0;
        clip_send(CL_GROUPS, clips.slot);
    }
    if (!clips.finishing) clips.sent = plat_ms();
    clips.retry = clips.sent + 2000u;
    if (!clip_send(op, clips.slot)) {
        if (op == CL_FINISH) clips.finishing = CL_FINISH;
        else clips.op = clips.state = 0;
        return;
    }
    clips.finishing = 0;
    clips.op = (uint8_t)op;
    /* Background probes must not hide the recovery hint while the app is closed. */
    if (op != CL_INFO || clips.state != CL_NO_REPLY)
        clips.state = op == CL_FINISH ? CL_SAVING : CL_WAIT;
}
static int clip_before_take(void) { return clips.state == CL_WAIT || (clip_armed() && !clips.pass); }
/* Empty Auto is a single growing take. An assigned clip keeps its ID and
 * cycle; a phone without phase support must wait for step one (Loop). */
static void clip_record(int with_play)
{
    if (clips.handoff) { clips.handoff = 0; return; }
    if (clips.op == CL_PICK || clips.op == CL_REMOVE_TAKE || clips.finishing || clips.op == CL_FINISH) return;
    if (clips_recording()) {
        clip_request(clip_before_take() ? CL_CANCEL : CL_FINISH);
        return;
    }
    clip_sound_t sound = clip_sound(clips.slot);
    if (clip_base_now(clips.slot) == CLIP_OFF) { say_bb(S_NO_PATTERN, S_CLIP_CHOOSE); return; }
    /* Consume Replace even if the phone refuses or the user cancels. The
     * pending recording, not the next REC, owns the fresh pattern. */
    clips.append = clips.mode == REC_AUTO && clip_id(&sound) ? 125 : 0;
    clips.replace = clips.mode == REC_REPLACE;
    if (clips.replace) clips.mode = REC_AUTO;
    if (clip_passes() && clips.count == 16) { say_bb(S_TAKES_FULL, S_CHOOSE_ANOTHER_CLIP); return; }
    int steps = ui.page == P_CLIPS || clips.replace;
    int sync = with_play || clips.append || (!clips.mode && steps && (playing() || clip_count_in()));
    clips.pass = 0;
    clips.auto_len = 0;
    /* Free REC on SEQ starts at step one. EDIT may still capture just a sound. */
    clips.scene = steps ? (uint8_t)cur_scene() : NSCENE;
    int op = clips.mode || sync ? CL_PUNCH : CL_RECORD;
    if (clips.mode == REC_LOOP) op = CL_LOOP;
    clip_request(op);
    if (sync && !playing() && clip_armed()) clips.launch = CL_MIC;
}
static void clip_pick(int number)
{
    if (clips.handoff || clips.op == CL_REMOVE_TAKE) return;
    if (number == 1 && clips.count <= 1 && clip_replayable()) clip_audition(CL_HIT);
    else if (number > 0 && number <= clips.count) {
        clips.pick = clips.arg = (uint8_t)number;
        clip_request(CL_PICK);
    }
}
/* Only locks in this family follow the new take order. */
static unsigned clip_take_locks(int base, int removed, int apply)
{
    int i = clips.slot;
    unsigned exact = 0;
    for (int k = 0; k < NLANE; k++) {
        lane_t *l = pats.lane + k;
        int first = clip_group(i) + clip_col(i) * NQUART + 1;
        if (l->pat != base || !lane_is_clips(l) || l->param < first || l->param >= first + NQUART) continue;
        for (int j = 0; j < PAGE_STEPS; j++) {
            int n = l->val[j];
            if (n && (!removed || n == removed)) {
                exact++;
                if (apply) l->val[j] = 0;
            } else if (apply && n > removed && n <= 16) l->val[j]--;
        }
        if (apply) clip_release_empty(l->pat | (l->param << 7), l->val);
    }
    return exact;
}
static int clip_edit_stopped(void)
{
    return !playing() && !clips.paused && !seq.req_start && !seq.req_cont && !seq.count_in;
}
static int clip_edit_busy(void)
{
    return !clip_edit_stopped() || clips.op || clips.focus || clips.finishing;
}
static struct { int id; uint8_t slot, take, count, base; } clip_edit_target;
static int clip_edit_confirmable(void)
{
    clip_sound_t s = clip_sound(clips.slot);
    return ui.page == P_CLIP_EDIT && !clip_edit_busy() && clips.slot == clip_edit_target.slot &&
        clip_base_now(clips.slot) == clip_edit_target.base && clip_id(&s) == clip_edit_target.id;
}
static void clip_clear_confirm(void)
{
    if (!clip_edit_confirmable()) return;
    int i = clips.slot, base = clip_edit_target.base, index = clip_kit_row(base);
    clip_leave();
    undo_arr_window(0);
    clip_unlink(base);
    uint8_t *kit = clip_row(index, 0);
    if (kit) {
        memset(kit + clip_col(i) * sizeof(clip_sound_t), 0, sizeof(clip_sound_t));
        memset(kit + 4 * sizeof(clip_sound_t) + clip_col(i) * 5, 0, 5);
        clip_release_row(index, i, kit);
    }
    clip_shift_set(0);
    clip_take_locks(base, 0, 1);
    clips.count = clips.take = clips.active[i] = 0;
    memset(clips.peaks, 0, sizeof clips.peaks);
    clips.state = CL_READY;
    clip_prepare(1u << i, 0);
    mark_dirty();
    say_bb(S_CLIP_CLEARED, S_AUDIO_KEPT);
}
static void clip_remove_confirm(void)
{
    if (!clip_edit_confirmable() || clips.state != CL_READY || clips.take != clip_edit_target.take || clips.count != clip_edit_target.count) return;
    clips.arg = clips.take;
    clip_request(CL_REMOVE_TAKE);
    if (!clips.op) say_bb(S_TAKE_KEPT, S_CHECK_USB);
}
static void clip_edit_ask(int remove)
{
    char q[48];
    clip_sound_t s = clip_sound(clips.slot);
    if (clip_edit_busy() || !clip_id(&s)) return;
    clip_edit_target.id = clip_id(&s);
    clip_edit_target.slot = clips.slot;
    clip_edit_target.base = (uint8_t)clip_base_now(clips.slot);
    if (!remove) {
        s_cat(s_num(q, "Clear Clip C", clips.slot + 1u), "? Audio kept");
        ask(q, clip_clear_confirm);
        return;
    }
    if (clips.state != CL_READY || clips.count < 2 || !clips.take) return;
    clip_edit_target.take = clips.take;
    clip_edit_target.count = clips.count;
    char *end = s_cat(s_num(q, "Remove Take ", clips.take), "?");
    unsigned locks = clip_take_locks(clip_edit_target.base, clips.take, 0);
    if (locks) s_cat(s_num(end, " ", locks), locks == 1 ? " lock to default" : " locks to default");
    ask(q, clip_remove_confirm);
}
static void clip_place(int scene, int step);
static int clips_reply(const uint8_t *p, uint32_t n)
{
    if (n < 3 || p[0] != 0x7d || p[1] != 0x4c || p[2] != 0x43) return 0;
    if (!clips.link || phone_link() != clips.link) return 1;
    if (n == 5 + CLIP_LANES && p[3] == 1 && p[4] == 81) {
        memcpy(clips.peak, p + 5, CLIP_LANES);
        clips.peak_ms = plat_ms();
        return 1;
    }
    if (n == 5 && p[3] == 1 && p[4] == CL_CURRENT_ACK) {
        if (!clips.caps) {
            clips.caps = 1;
            memset(clip_hash, 0, sizeof clip_hash);
            clip_undo_ok = clip_undo_wait = clip_undo_more = 0;
            clips.fx_bpm = 0;
            clip_prepare(CL_ALL, 0);
        }
        return 1;
    }
    if (n >= 5 && p[3] == 1 && p[4] == CL_ROWS) {
        clip_rows_reply(p, n);
        return 1;
    }
    if (n >= 5 && p[3] == 1 && p[4] == CL_LIVE_PEAKS) {
        /* Live snapshots never touch the saved waveform or extend the timeout. */
        if (n <= 7 || n > 7 + sizeof clips.live_peaks || p[5] != clips.slot || p[6] != clips.tag ||
            clips.state != CL_CAPTURING || clips.finishing || !(clips.op == CL_RECORD || clip_armed()) ||
            n - 7 < clips.live_count) return 1;
        for (unsigned i = 7; i < n; i++) if (p[i] > 127) return 1;
        clips.live_count = (uint8_t)(n - 7);
        memcpy(clips.live_peaks, p + 7, clips.live_count);
        return 1;
    }
    if ((n != 110 && n != 112) || p[3] != 1 || p[4] != 65 || p[5] != clips.slot || p[6] != clips.tag ||
        !clips.op || p[7] > 3) return 1;
    if (n == 112 && (p[7] || !p[110] || p[110] > p[111] || p[111] > 16)) return 1;
    for (int i = 7; i < 110; i++) if (p[i] > 127) return 1;
    if (p[12] + 128 * p[13] > 6000) return 1;
    if (p[7] == 1) {
        if ((clips.op == CL_RECORD || clip_armed()) && clips.state == CL_WAIT) {
            clips.state = CL_CAPTURING;
            clips.live_count = 0;
            clips.rec_bpm = (uint16_t)clip_bpm();
            seq.clip_rec = 1;
            clips.sent = plat_ms();
            if (clips.op == CL_RECORD && clips.scene < NSCENE) {
                clips.pass = 1;
                clips.phase = 0;
                clip_auto_begin(clip_row(clips.scene, 0));
            }
        }
        return 1;
    }
    clip_sound_t s = clip_sound_at(clips.target, clips.slot);
    if (!p[7] && clips.op == CL_INFO && memcmp(s.id, p + 8, 4)) return 1;
    int pick = clips.op == CL_PICK, info = clips.op == CL_INFO, remove = clips.op == CL_REMOVE_TAKE;
    if (remove && (p[7] || !clip_edit_stopped() || clip_id(&s) != clip_edit_target.id ||
                   n != 112 || p[111] != clip_edit_target.count - 1 ||
                   p[110] != (clip_edit_target.take < clip_edit_target.count ? clip_edit_target.take : p[111]) ||
                   !memcmp(s.id, p + 8, 4) || !(p[8] | p[9] | p[10] | p[11]))) {
        clips.op = 0;
        clips.state = CL_READY;
        say_bb(S_TAKE_KEPT, S_TRY_AGAIN_WHILE_STOPPED);
        return 1;
    }
    if (pick && p[7]) {
        /* The alternate failed, not the current sound. Keep its waveform,
         * original ID and other numbered keys usable. */
        clips.op = 0;
        clips.state = CL_READY;
        say_bb(S_NO_TAKE, S_TRY_ANOTHER);
        return 1;
    }
    if (pick && (n != 112 || p[110] != (clips.pick ? clips.pick : clips.count))) return 1;
    if (!p[7] && clips.op != CL_INFO) {
        if (!(p[8] | p[9] | p[10] | p[11])) return 1;
        if (memcmp(s.id, p + 8, 4)) {
            if (clips_recording()) clip_disarm();
            clip_cut_t cut = clip_cut_at(clips.target, clips.slot);
            if (!pick && !remove) {
                s.start = 0; s.end = 127;
                cut = clips_recording() ? (clip_cut_t){clips.rec_bpm, 0, CL_TAIL} : (clip_cut_t){0};
            }
            memcpy(s.id, p + 8, 4);
            memcpy(s.duration, p + 12, 2);
            if (cut.bpm) clip_cut_fraction(&s, cut);
            if (remove) undo_arr_window(0);
            if (!clip_save(clips.target, &s, cut)) { clips.state = CL_ERROR; clips.op = clips.pass = clips.finishing = 0; return 1; }
            if (remove) clip_take_locks(clips.target, clip_edit_target.take, 1);
            if (clips.pass && clips_recording()) {
                /* A fresh pattern and the new ID share one undo snapshot. */
                if (clips.auto_len || clip_empty(clip_row(clips.scene, 0), clips.scene, clips.slot))
                    clip_place(clips.scene, clips.phase);
            }
        }
    }
    int recorded = clips_recording();
    if (recorded) {
        clip_disarm();
        clips.pass = clips.finishing = 0;
        if (p[7]) clips.handoff = 0;
        if (p[7] && clip_id(&s)) {
            clips.op = 0;
            clips.state = CL_READY;
            say_bb(S_TAKE_NOT_SAVED, S_CHECK_IPHONE);
            return 1;
        }
    }
    clips.count = n == 112 ? p[111] : 0;
    clips.take = n == 112 ? p[110] : 0;
    if (!p[7] && clips.op == CL_INFO) clip_prepare(CL_ALL, 0);
    clips.op = 0;
    clips.state = p[7] == 3 ? CL_ERROR : p[7] == 2 ? CL_MISSING : CL_READY;
    if (!p[7]) memcpy(clips.peaks, p + 14, sizeof clips.peaks);
    /* The phone returns the previous ID on append. Ask for the last saved
     * sibling without auditioning it or changing the base of a comp. */
    if (recorded && clips.take < clips.count && !clip_take_locks(clips.target, 0, 0)) {
        clips.pick = 0;
        clips.arg = clips.count;
        clip_request(CL_PICK);
    } else if (info && clips.queued) {
        int number = clips.queued;
        clips.queued = 0;
        if (!p[7]) clip_pick(number);
    } else if (remove) {
        say_bb(S_TAKE_REMOVED, S_AUDIO_KEPT);
    } else if (pick && clips.pick) {
        clips.verses &= ~(1u << clips.slot);
        clips.audition = 0;
        clip_audition(CL_SWITCH);
    }
    return 1;
}
/* Number the recorder edges instead of repeatedly opening the microphone.
 * LOOP waits for step one. PUNCH locks to the next clip step. */
static __attribute__((noinline)) void clip_edge(int scene, const uint8_t *row, uint32_t prev)
{
    if (!clip_armed() || clips.finishing || clips.state != CL_CAPTURING) return;
    if (clips.pass && scene != clips.scene) { clip_request(CL_FINISH); return; }
    if (!clip_due(row, clips.slot, prev)) return;
    if (clips.pass && !clip_passes()) {
        if (clips.auto_len) clip_auto_advance((clips.clock - clips.auto_tick) & CLIP_TICK_MASK,
                                              clip_step_h(row, clips.slot));
        return;
    }
    int pos = clip_pos(row, clips.slot);
    if (clips.pass ? pos != clips.phase : clips.op == CL_LOOP && pos) return;
    clips.phase = (uint8_t)pos;
    clips.scene = (uint8_t)scene;
    clips.arg = clips.pass + 1;
    if (!clips.pass) {
        clips.rec_bpm = (uint16_t)clip_bpm();
        if (clips.append && clips.op == CL_PUNCH) {
            int i = clips.slot, h = clip_step_h(row, i), len = clip_len(row, i);
            if (len * h * 75 > 60 * clips.rec_bpm) {
                clip_request(CL_CANCEL);
                say_bb(S_OVER_60_SEC, S_SHORTEN_PAT_LEN);
                return;
            }
            int age = clip_age(row, scene, i, pos, len);
            clips.entry_h = (uint16_t)((age == len ? pos : age) * h);
            clips.cycle_h = (uint16_t)(len * h);
        }
    }
    if (clips.pass == 16 || !clip_send(CL_MARK, clips.slot)) {
        if (clips.pass) clip_request(CL_FINISH);
    } else {
        clips.pass++;
        if (!clip_passes()) clip_auto_begin(row);
    }
}
/* Stop the backing now, but never retarget a live USB request. Before
 * the first edge there is only mic warm-up to discard, not a take. */
static void clip_handoff(int slot)
{
    if (clips.finishing || clips.op == CL_FINISH) return;
    engine_transport(0);
    clips.handoff = (uint8_t)(slot + 1);
    clip_request(clip_before_take() ? CL_CANCEL : CL_FINISH);
}
static void clip_select(int slot)
{
    if (clips.handoff) { clips.handoff = (uint8_t)(slot + 1); return; }
    /* Keep the request tag and destination until a take has been assigned.
     * A fast lane jump must not turn that reply into a stale message. */
    if (clips.op == CL_PICK || clips.op == CL_REMOVE_TAKE || clips.op == CL_FINISH || clips.finishing) {
        clips.focus = (uint8_t)(slot + 1);
        clips.queued = 0;
        return;
    }
    if (clips_recording()) {
        if (slot != clips.slot) clip_handoff(slot);
        return;
    }
    if (!clips.focus) clips.queued = 0;
    clips.focus = 0;
    ui.touched = -1;
    /* Never carry a pending Replace to a different target. */
    if (slot != clips.slot && clips.mode == REC_REPLACE) clips.mode = REC_AUTO;
    clips.pages[clips.slot] = clips.page;
    clips.slot = (uint8_t)slot;
    clips.count = clips.take = 0;
    clips.base[slot] = (uint8_t)clip_base_now(slot);
    clips.page = clips.pages[slot];
    clip_request(CL_INFO);
}
/* Legacy Local stays private to the scene. Numbered banks are shared by
 * reference, independently for each clip. 44..51 are swing and gate. */
static int clip_feel(const uint8_t *row, int i, int gate)
{
    const uint8_t *p = clip_data(row, i);
    int v = p ? p[44 + gate * 4 + clip_col(i)] : 0;
    return v <= (gate ? 100 : 50) ? v : 0;
}
static int clip_mix(void)
{
    unsigned mix = 0;
    for (int i = 0; i < CLIP_LANES; i += 4) {
        const uint8_t *p = clip_read(CLIP_MIX_ROW, i);
        if (!p) continue;
        mix |= (p[0] & 15) << i;
        if (!i && (p[0] & 16)) mix |= CL_MASTER;
    }
    return mix;
}
/* Mix row byte 0 is shared mute/master routing. Bytes 1..16 are per-lane
 * reverb %, space, delay % and beat division. Zero is a dry legacy kit. */
static int clip_fx_value(const uint8_t *row, int slot, int k)
{
    int value = row ? row[1 + 4 * slot + k] : 0;
    return value <= (k & 1 ? 2 : 100) ? value : 0;
}
/* Keep the CLIPS label bank in the device's boot-compressed data instead
 * of storing 104 flash pointers alongside the strings. Stable addresses
 * still identify the selected effect in the picker. */
static const struct { char name[16], knob[3][8]; } rack_fx[] UI_LABELS = {
    {"Compressor", {"THRESH", "RATIO", "ATTACK"}}, {"Limiter", {"CEIL", "RELEASE", "DRIVE"}},
    {"Noise gate", {"THRESH", "HOLD", "RELEASE"}}, {"De-esser", {"FREQ", "THRESH", "AMOUNT"}},
    {"Bell EQ", {"FREQ", "GAIN", "Q"}}, {"High pass", {"CUTOFF", "Q", "DRIVE"}},
    {"Low pass", {"CUTOFF", "Q", "DRIVE"}}, {"Bass boost", {"FREQ", "BOOST", "DRIVE"}},
    {"Pitch correct", {"AMOUNT", "SPEED", "TUNE"}}, {"Harmony", {"INTVL", "FINE", "TONE"}},
    {"Doubler", {"SPREAD", "DELAY", "DRIFT"}}, {"Formant", {"SHIFT", "FOCUS", "AMOUNT"}},
    {"Shimmer", {"SIZE", "SHIMMER", "TONE"}}, {"Reverse verb", {"LENGTH", "DECAY", "TONE"}},
    {"Ping pong", {"TIME", "FDBK", "TONE"}}, {"Flanger", {"RATE", "DEPTH", "FDBK"}},
    {"Vibrato", {"RATE", "DEPTH", "SHAPE"}}, {"Rotary", {"RATE", "DEPTH", "DRIVE"}},
    {"Widen", {"WIDTH", "DELAY", "BASS"}}, {"Granular", {"SIZE", "SCATTER", "PITCH"}},
    {"Stutter", {"RATE", "LENGTH", "FADE"}}, {"Tape stop", {"BRAKE", "HOLD", "RETURN"}},
    {"Reverse", {"LENGTH", "FDBK", "FADE"}}, {"Freeze", {"WINDOW", "DRIFT", "SMEAR"}},
    {"Tube", {"DRIVE", "BIAS", "TONE"}}, {"Amp cab", {"GAIN", "TONE", "CAB"}},
};
_Static_assert(NEF == 20, "Legacy insert IDs are on the wire");
enum { NRACK = NEF + sizeof rack_fx / sizeof rack_fx[0] };
static const char *rack_name(int ef) { return ef < NEF ? EFX[ef].name : rack_fx[ef - NEF].name; }
static int rack_order(int n) { return n < NEF ? EFX_ORDER[n] : n; }
/* The unused twelfth column is the shared stereo rack, never a clip.
 * Address it only for rack storage; selection and playback stay on C1–C11. */
static __attribute__((noinline)) int rack_lane(void) { return bus_fx(ui.page) ? CLIP_LANES : clips.slot; }
static __attribute__((noinline)) int rack_slot(void) { return ui.page == P_CLIP_MIX ? mix_fx - 1 : bus_fx(ui.page) ? ui.page - P_BUS1 : clips.rack; }
static __attribute__((noinline)) uint8_t *rack_row(int pattern, int create) { return clip_lookup(clip_addr(pattern, rack_lane()), create); }
/* Slot 1 stays in mix bytes 17..36, immediately before CL_SHIFT. Slots
 * 2..4 occupy the separate rack row (3 x 4 lanes x 5 bytes). */
static __attribute__((noinline)) uint8_t *rack_record(int lane, int slot, int create)
{
    uint8_t *row = clip_lookup(clip_addr(slot ? CLIP_RACK_ROW : CLIP_MIX_ROW, lane), create);
    return row ? row + (slot ? (slot - 1) * 20 : 17) + 5 * clip_col(lane) : 0;
}
static uint8_t *rack_at(int slot, int create) { return rack_record(rack_lane(), slot, create); }
static int mix_focus(void) { return mix_fx ? CLIP_LANES - 1 + mix_fx : clips.slot; }
static int clip_effect(const uint8_t *rec)
{
    int ef = rec ? rec[0] : 0;
    return ef < NRACK ? ef : EF_OFF;
}
static int rack_current(void) { return clip_effect(rack_at(rack_slot(), 0)); }
/* XOR with catalog defaults: old projects and absent rows have exactly the
 * original sound. Only an edit under “more knobs” needs a new lane. */
static int rack_x(int slot) { return (4 * slot + clip_col(rack_lane())) * 4; }
static __attribute__((noinline)) void rack_values(uint8_t *par)
{
    const uint8_t *r = rack_at(rack_slot(), 0), *x = rack_row(CLIP_EXTRA_ROW, 0);
    int ef = clip_effect(r);
    par[TP_SLOT[0][SL_EF]] = (uint8_t)ef;
    for (int j = 1; j <= SL_MIX; j++)
        par[TP_SLOT[0][j]] = r && (ef || r[4]) ? r[j] & 127 : j == SL_MIX ? 127 : 0;
    for (int j = 0; j < 4; j++)
        par[TP_SLOT[0][SL_X1 + j]] = ef < NEF ? EFX[ef].xdef[j] ^ (x ? x[rack_x(rack_slot()) + j] & 127 : 0) : 0;
}
static void rack_release(int slot)
{
    int index = slot ? CLIP_RACK_ROW : CLIP_MIX_ROW;
    uint8_t *p = rack_row(index, 0);
    if (p) clip_release_row(index, rack_lane(), p);
}
/* Swap whole records, including the mix. A full lane pool must never
 * erase the source: allocate the missing destination before writing. */
static __attribute__((noinline)) void rack_turn(int d, int move)
{
    int from = clips.rack, to = from + d;
    if (!move) to = (to + 5) % 5;
    else {
        if (from == 4 || to < 0 || to > 3) return;
        uint8_t *a = rack_at(from, 0), *b = rack_at(to, 0);
        if (!clip_effect(a)) return;
        undo_arr();
        if (!b && !(b = rack_at(to, 1))) return;
        swap_bytes(a, b, 5);
        uint8_t *x = rack_row(CLIP_EXTRA_ROW, 0);
        if (x) swap_bytes(x + rack_x(from), x + rack_x(to), 4);
        rack_release(from);
        clips.fx_bpm = 0;
        mark_dirty();
    }
    clips.rack = (uint8_t)to;
    ui.touched = -1;
}
static int rack_default(int ef, int k)
{
    if (k == 3) return rack_slot() ? 127 : 100;
    if (ef < NEF) return EFX[ef].def[k];
    if (ef == 29 && k == 0) return 99; /* harmony: fifth */
    if ((ef == 24 && k == 1) || (ef == 31 && k == 0)) return 80;
    return 64;
}
/* Commit a slot change once (one undo), not as nine parameter writes. */
static void rack_put(int j, int v)
{
    int slot = rack_slot(), ef = rack_current();
    clips.fx_bpm = 0;
    undo_arr();
    if (j >= SL_X1) {
        uint8_t *x = rack_row(CLIP_EXTRA_ROW, 1);
        if (!x || ef >= NEF) return;
        x[rack_x(slot) + j - SL_X1] = (uint8_t)v ^ EFX[ef].xdef[j - SL_X1];
        clip_release_row(CLIP_EXTRA_ROW, rack_lane(), x);
    } else {
        uint8_t *r = rack_at(slot, 1);
        if (!r) return;
        if (j == SL_EF) {
            uint8_t *x = rack_row(CLIP_EXTRA_ROW, 0);
            if (x) {
                memset(x + rack_x(slot), 0, 4);
                clip_release_row(CLIP_EXTRA_ROW, rack_lane(), x);
            }
            r[0] = (uint8_t)v;
            for (int k = 0; k < 3; k++) r[1 + k] = (uint8_t)rack_default(v, k);
            if (!r[4]) r[4] = ef && !slot ? 100 : 127;
        } else r[j] = (uint8_t)v;
        if (!r[0] && r[4] == 127) r[4] = 0;
        rack_release(slot);
    }
    mark_dirty();
}
static const char *const clip_spaces[] = {"Room", "Hall", "Plate"};
static const char *const clip_times[] = {"1/8", "1/8.", "1/4"};
/* Mix row 41..44: zero-filled projects get gentle reduction, including
 * an unallocated mix row. Encode Off distinctly from the default. */
/* Group zero, byte 45: attenuation in percent. Zero preserves legacy levels. */
enum { CL_NOISE = CL_SHIFT + 4, CL_NOISE_DEFAULT = 35, CL_ATTEN = CL_NOISE + 4 };
static int clip_bus(void) { return ui.page == P_MIX && clips.bus; }
static int clip_gain_pct(void)
{
    const uint8_t *p = clip_read(CLIP_MIX_ROW, 0);
    return p && p[CL_ATTEN] <= 100 ? 100 - p[CL_ATTEN] : 100;
}
static __attribute__((noinline)) int clip_noise(const uint8_t *row, int i)
{
    int value = (row ? row[CL_NOISE + clip_col(i)] : 0) ^ CL_NOISE_DEFAULT;
    return value <= 100 ? value : CL_NOISE_DEFAULT;
}
static void clip_mix_edit(int index, int old, int value, int mask)
{
    if (old == value) return;
    undo_arr();
    int addr = clip_addr(CLIP_MIX_ROW, index == CL_ATTEN ? 0 : clips.slot);
    uint8_t *row = clip_lookup(addr, 1);
    if (!row) return;
    row[index] = (uint8_t)(value ^ mask);
    if (index != CL_ATTEN) clips.fx_bpm = 0;
    clip_release_empty(addr, row);
    mark_dirty();
}
static int clip_send_value(int k) { return clip_fx_value(clip_row(CLIP_MIX_ROW, 0), clip_col(clips.slot), k); }
static __attribute__((noinline)) void clip_fx_sync(void)
{
    if (!clips.link || !clips.caps) return;
    int bpm = clip_bpm();
    if (clips.fx_bpm == bpm) return;
    /* Slot-major fields for eleven clips plus the shared bus. */
    enum { lanes = CLIP_LANES + 1 };
    uint8_t b[7 + CL_FX_BYTES] = {0xf0, 0x7d, 0x4c, 0x43, 1, CL_FX};
    /* Leave room for a request and its hello. The snapshot waits for a later poll. */
    if (plat_sysex_room() < sizeof b + 128) return;
    int delay = 0;
    for (int g = 0; g < lanes; g += 4) {
        const uint8_t *row = clip_read(CLIP_MIX_ROW, g);
        const uint8_t *ext = clip_read(CLIP_RACK_ROW, g);
        const uint8_t *x = clip_read(CLIP_EXTRA_ROW, g);
        for (int c = 0; c < 4 && g + c < lanes; c++) {
            int i = g + c;
            for (int k = 0; k < 4; k++) b[8 + 4 * i + k] = (uint8_t)clip_fx_value(row, c, k);
            b[8 + 40 * lanes + i] = (uint8_t)clip_noise(row, c);
            delay |= b[10 + 4 * i];
            for (int s = 0; s < 4; s++) {
                int dest = s * lanes + i, src = s * 4 + c;
                const uint8_t *p = s ? (ext ? ext + 5 * (src - 4) : 0) : (row ? row + 17 + 5 * c : 0);
                int ef = clip_effect(p);
                delay |= ef;
                if (ef) for (int j = 0; j < 5; j++) b[8 + 4 * lanes + 5 * dest + j] = p[j] & 127;
                if (x) for (int j = 0; j < 4; j++) b[8 + 24 * lanes + 4 * dest + j] = x[4 * src + j] & 127;
            }
        }
    }
    clip_put14(b + 6, delay ? bpm : 1200);
    if (clip_tx(b, sizeof b)) clips.fx_bpm = (uint16_t)bpm;
}
static void clip_mixer(void)
{
    unsigned mix = clip_mix();
    clip_fx_sync();
    engine_clip_fx(mix & CL_MASTER);
    int attenuation = 100 - clip_gain_pct();
    if (clips.attenuation != attenuation) {
        clips.attenuation = (uint8_t)attenuation;
        clips.gain_pending = CL_ALL;
    }
    /* Solo overrides the mixer, not a scene's note mutes. Keep the two LED banks independent. */
    clips.mix_mutes = (ui.solo ? ~(ui.solo >> NTRK) : mix) & CL_ALL;
    clips.scene_mutes = 0;
    for (int i = 0; i < CLIP_LANES; i += 4) {
        const uint8_t *row = clip_read(cur_scene(), i);
        if (row) clips.scene_mutes |= (row[CLIP_SCENE_MUTES] & 15) << i;
    }
    unsigned muted = clips.mix_mutes | clips.scene_mutes;
    for (int i = 0; i < CLIP_LANES; i++) {
        unsigned bit = 1u << i;
        if (((clips.muted ^ muted) | clips.gain_pending) & bit) {
            clips.muted = (clips.muted & ~bit) | (muted & bit);
            /* Retry only busy lanes, always with the latest gain and mute state. */
            if (clips.sounding && clips.link && !clip_send(CL_MIX, i)) clips.gain_pending |= bit;
            else clips.gain_pending &= ~bit;
        }
    }
}
static void clip_scene_toggle(int i)
{
    int index = clip_addr(cur_scene(), i);
    undo_arr();
    uint8_t *row = clip_lookup(index, 1);
    if (!row) return;
    row[CLIP_SCENE_MUTES] ^= 1 << clip_col(i);
    clip_release_empty(index, row);
    clip_mixer();
    mark_dirty();
}
static void clip_mix_change(int bit)
{
    undo_arr();
    int i = bit == CL_MASTER ? 0 : __builtin_ctz((unsigned)bit);
    int index = clip_addr(CLIP_MIX_ROW, i);
    uint8_t *p = clip_lookup(index, 1);
    if (p) {
        p[0] ^= bit == CL_MASTER ? 16 : 1 << clip_col(i);
        clip_release_empty(index, p);
        clip_mixer();
        mark_dirty();
    }
}
static int clip_step_ms(const uint8_t *row, int i)
{
    return clip_ms(clip_step_h(row, i), clip_bpm());
}
static void clip_gate(const uint8_t *row, int i, int elapsed)
{
    int gate = clip_feel(row, i, 1);
    clips.gate[i] = gate ? (plat_ms() + clip_step_ms(row, i) * gate / 100 - elapsed) | 1u : 0;
}
/* Zero denotes no lock. Values 1..101 encode probabilities 0..100%. */
static int clip_chance(int scene, int i, int pos)
{
    int v = clip_param(scene, i, pos, CL_CHANCE);
    return !v || (int)(plat_ms() * 2654435761u % 100u) < v - 1;
}
/* Find the most recent real start, not just a waveform painted across
 * step 1. A seek must not resurrect a take before its first start. */
static void clip_locate(int scene, const uint8_t *row, int i, unsigned half, int preview)
{
    if (!clip_data(row, i) || (clips.muted >> i & 1)) return;
    int h = clip_step_h(row, i), len = clip_len(row, i);
    int count = (int)half / h, step = count % len;
    clip_sound_t sound = clip_sound(i);
    if (!clip_id(&sound)) return;
    int back = clip_age(row, scene, i, step, len);
    if (back == len || back > count) return;
    int start = step - back;
    if (start < 0) start += len;
    if (!preview && !clip_chance(scene, i, start)) return;
    clips.age_h = (uint16_t)(back * h + half % h);
    int gate = clip_feel(row, i, 1);
    int elapsed = gate ? clip_ms(clips.age_h, clip_bpm()) : 0;
    if (gate && elapsed >= clip_step_ms(row, i) * gate / 100) return;
    int base = clip_base(scene, clip_bank(&pats.song, row, i));
    int take = clip_recent(base, i, 0, step, len, back);
    clips.level[i] = clip_recent(base, i, CL_LEVEL, step, len, back);
    clips.pan[i] = clip_recent(base, i, CL_PAN, step, len, back);
    if (clip_comparing() && i == clip_cmp.slot) {
        take = clip_number(take);
        if (!preview && clip_cmp.once) {
            clip_cmp.restore = (uint8_t)take;
            take = clip_cmp.once;
        } else if (clip_cmp.take) take = clip_cmp.take;
    }
    clips.arg = take == CL_TAKE_DEFAULT ? 0 : take;
    if (clip_send(preview ? CL_PREVIEW : CL_SEEK, i) && !preview) clip_gate(row, i, elapsed);
}
static void clip_preview(int half, int solo)
{
    if (clips_recording()) return;
    clip_stop();
    if (clips.stop) return;
    int scene = cur_scene();
    for (int i = 0; i < CLIP_LANES; i++)
        if (!solo || i == clips.slot) clip_locate(scene, clip_read(scene, i), i, half, 1);
}
/* During a forecast, return nonzero at the first real event. Never send a
 * later start across an intervening mix / take lock or a chance decision. */
static int clip_event(int scene, const uint8_t *row, int i, int pos, uint32_t tick)
{
    int hit = clip_starts(row, scene, i, pos / 16) >> (pos & 15) & 1u;
    /* Audition an assigned but unsequenced clip without writing a start. */
    if (seq.clip_click && i == clips.slot && !pos && clip_empty(row, scene, i)) hit = 1;
    int level = clip_param(scene, i, pos, CL_LEVEL), pan = clip_param(scene, i, pos, CL_PAN);
    int take = clip_lock(scene, i, pos);
    if (clips.lead) {
        if (!hit) return level | pan | take;
        if (clip_param(scene, i, pos, CL_CHANCE)) return 1;
        /* MIX and take changes affect a whole voice, not one queued buffer. */
        if ((clips.planned >> i & 1) &&
            (take != clips.active[i] || level != clips.level[i] || pan != clips.pan[i])) return 1;
    }
    int compare = clip_comparing() && i == clip_cmp.slot;
    if (compare) {
        /* A real start or switch wins over the temporary return splice. */
        if (!hit && !take) take = clip_cmp.restore;
        clip_cmp.restore = 0;
        if (!clip_cmp.loop && (hit || take)) clip_cmp.take = 0;
        compare = clip_cmp.take;
    }
    clips.arg = compare ? (hit ? clip_cmp.take : 0) : take == CL_TAKE_DEFAULT ? 0 : take;
    if (hit && !clip_chance(scene, i, pos)) return 1;
    if (level || hit) clips.level[i] = level;
    if (pan || hit) clips.pan[i] = pan;
    if (hit) {
        if (clip_send(clips.arg ? CL_LAUNCH : CL_HIT, i)) {
            if (clips.lead) {
                clips.planned |= 1u << i;
                clips.refill |= 1u << i;
            }
            clip_gate(row, i, 0);
            /* Do not re-open a gated hit or straighten a swung start. */
            if (!clips.gate[i] && (!(pos & 1) || !clip_feel(row, i, 0))) {
                clips.origin[i] = tick & CLIP_TICK_MASK;
                clips.anchored |= 1u << i;
            }
        }
    } else if (!compare && take == CL_TAKE_DEFAULT) {
        /* Tag zero in a positioned hit means the current kit default, not a numbered take. */
        clip_locate(scene, row, i, clips.clock & CLIP_TICK_MASK, 0);
    } else if (clips.arg) clip_send(CL_LOCK, i);
    else if (level || pan) clip_send(CL_MIX, i);
    return 1;
}
static __attribute__((noinline)) int clip_delta_ms(int halves, int bpm)
{
    return halves * 75000 / bpm; /* signed distance from next sixteenth, truncated as for ACK 79 */
}
static int clip_audible(const uint8_t *row, int i)
{
    return clip_data(row, i) || (seq.clip_click && i == clips.slot);
}
static int clip_predictable(void)
{
    return !seq.ext && !seq.song_on && !seq.clip_range && seq.cue >= NSCENE && !clip_comparing();
}
/* Predict from the audio countdown, not accumulated UI time. ACK 79 stops
 * after one attack. ACK 80 takes another round on the next poll, always
 * leaving room for real edges / STOP and giving every lane a turn first. */
static void clip_plan(int scene, int tick, int left)
{
    if (!clips.caps || !clip_predictable()) return;
    /* 11 × 27 B (long frame rounded to USB packets), plus a second
     * full chord and transport. Retry on another poll, never spin. */
    if (plat_sysex_room() < 640) return;
    unsigned lanes = clips.refill & ~(clips.muted | clips.verses);
    clips.refill = 0;
    int bpm = clip_bpm(), next = tick < 0 ? 0 : tick + 2 - seq.clip_mid;
    clips.plan_bpm = bpm;
    if (bpm > 3000) bpm = 3000; /* internal six_q8 limit */
    for (int i = 0; i < CLIP_LANES; i++) {
        if (!(lanes >> i & 1) || clips.delayed[i].count || (clips_recording() && i == clips.slot)) continue;
        const uint8_t *row = clip_read(scene, i);
        if (!clip_audible(row, i)) continue;
        if (clip_feel(row, i, 1) || clip_feel(row, i, 0)) continue;
        int h = clip_step_h(row, i), len = clip_len(row, i);
        int from = (clips.planned >> i & 1) ? (int)clips.origin[i] : tick;
        for (int n = from < 0 ? 0 : from / h + 1; ; n++) {
            int ms = left + clip_delta_ms(n * h - next, bpm);
            if (ms > 500) break;
            if (ms <= 0 || ms + clip_shift(i) <= 0) break; /* don't look through a late lock or chance decision */
            clips.lead = ms;
            int found = clip_event(scene, row, i, n % len, n * h);
            clips.lead = 0;
            if (found) break;
        }
    }
}
static __attribute__((noinline)) void clip_timers(uint32_t now, int scene)
{
    for (int i = 0; i < CLIP_LANES; i++) {
        if (clips.gate[i] && (int32_t)(now - clips.gate[i]) >= 0 && clip_send(CL_LANE_STOP, i))
            clips.gate[i] = 0;
        clip_queue_t *q = clips.delayed + i;
        if (q->count && (int16_t)(now - q->due[q->head]) >= 0) {
            int pos = q->step[q->head];
            uint32_t tick = clips.clock - (uint16_t)(clips.clock - q->tick[q->head]);
            q->head = (q->head + 1) & 7;
            q->count--;
            if (!(clips.muted >> i & 1u)) clip_event(scene, clip_read(scene, i), i, pos, tick);
        }
    }
}
/* Never enqueue SysEx in the audio interrupt. A stalled UI skips late hits
 * instead of bursting a backlog; each fresh clock can launch all eleven sounds. */
/* Reset the voice, not the whole backing. A song change may redirect all
 * eleven lanes. A late recording reply still belongs to its original base. */
static void clip_follow_patterns(void)
{
    if (clips.visible == cur_scene()) return;
    clips.visible = (uint8_t)cur_scene();
    for (int i = 0; i < CLIP_LANES; i++) {
        int base = clip_base_now(i), bit = 1 << i;
        if (clips.base[i] == base) continue;
        clips.base[i] = (uint8_t)base;
        /* Scene STOP already releases non-Verse voices. Manual switches
         * have no such boundary; release just the lane that changed. */
        if (clips.sounding && ((clips.verses & bit) || clip_scene(clips.clock) == cur_scene())) clip_send(CL_LANE_STOP, i);
        clips.verses &= ~bit;
        clips.anchored &= ~bit;
        clips.planned &= ~bit;
        clips.gate[i] = clips.delayed[i].count = clips.active[i] = 0;
        clips.level[i] = clips.pan[i] = 0;
        clip_prepare(bit, 0);
        if (i != clips.slot) continue;
        if (clips.mode == REC_REPLACE) clips.mode = REC_AUTO;
        /* Never start an armed pass on the next passage's clock. */
        if (clip_armed() && !clips.pass && !clips.finishing) clip_request(CL_CANCEL);
        if (clips.op && clips.op != CL_INFO) clips.focus = i + 1;
        else if (clips_page() || arrange_clips()) clip_select(i);
        else clips.count = clips.state = 0;
    }
}
static void clips_poll(void)
{
    uint32_t link = phone_link(), now = plat_ms();
    if (ui.page != P_CLIP_EDIT || clips_recording()) {
        clip_compare_leave();
        seq.clip_click = clips.edit = 0;
    } else if (cur_scene() != clip_cmp.scene || clips.slot != clip_cmp.slot || link != clips.link)
        clip_compare_leave();
    if (!seq.clip_click || clips.retime != clips.slot + 1) clips.retime = 0;
    if (link != clips.link) {
        clip_disarm();
        clips.link = link;
        memset(clips.peak, 0, sizeof clips.peak);
        clips.anchored = clips.retime = 0;
        clips.caps = clips.paused = clips.timeline = clips.handoff = 0;
        clips.planned = clips.refill = 0;
        memset(clips.gate, 0, sizeof clips.gate);
        memset(clips.delayed, 0, sizeof clips.delayed);
        clips.tempo_sent = 0;
        clips.grid_probe = now;
        clips.sounding = clips.stop = clips.op = clips.state = clips.audition = clips.verses = clips.replay = 0;
        clips.count = clips.pass = clips.finishing = clips.focus = clips.queued = 0;
        memset(clips.active, 0, sizeof clips.active);
        clips.retry = now;
        clip_prepare(CL_ALL, 0);
    }
    clip_follow_patterns();
    /* Sketchbook can reopen without the USB session changing. Replay the
     * current mix before the first sequenced hit of a new transport. */
    if (seq.playing && !seq.count_in && !clips.running) clips.fx_bpm = 0;
    clip_mixer();
    if (link && !clips.caps && (int32_t)(now - clips.grid_probe) >= 0 && clip_send(CL_GROUPS, clips.slot))
        clips.grid_probe = now + 2000u;
    /* Relative deadlines can't follow a tempo, timing or trim change. Cut
     * only lanes with outstanding starts before reprojecting them. */
    if (clips.planned) {
        if (clips.plan_bpm != clip_bpm() || !clip_predictable()) clips.invalidate = CL_ALL;
        for (int i = 0; i < CLIP_LANES; i++) if ((clips.planned & clips.invalidate) >> i & 1) {
            if (!clip_send(CL_LANE_STOP, i)) return;
            clips.verses &= ~(1u << i);
            clips.planned &= ~(1u << i);
            clips.refill |= 1u << i;
        }
    }
    clips.invalidate = 0;
    clip_sync_tempo();
    if (clips.finishing) {
        clip_request(clips.finishing);
        now = plat_ms();
    }
    if (clips.stop) clip_send(CL_STOP, clips.stop - 1);
    if (clips.op && now - clips.sent > (clips.state == CL_CAPTURING ? 65000u : clips_recording() ? 30000u : 4000u)) {
        if (clips_recording()) {
            clip_disarm();
            clip_send(CL_CANCEL, clips.slot);
        }
        clips.op = clips.pass = clips.queued = clips.finishing = 0;
        clips.state = CL_NO_REPLY;
        clips.retry = now + 1000u;
    }
    /* Wait for both the audio thread's stop and Sketchbook's save. Check
     * the target family before appending; never roll after an error. */
    if (clips.handoff && (!clips_page() || seq.req_start || seq.req_cont)) clips.handoff = 0;
    if (clips.handoff && !clips.op && !clips.finishing && !seq.req_stop && !clips.running) {
        int slot = clips.handoff - 1;
        clips.handoff = 0;
        if (clips.state == CL_READY && !playing()) {
            if (slot != clips.slot) {
                clip_select(slot);
                if (clips.op == CL_INFO) clips.handoff = (uint8_t)(slot + 1);
            } else clip_record(1);
        }
    }
    if (clips.focus && !clips.op && !clips.finishing) clip_select(clips.focus - 1);
    if (link && clips_page() && !clips.op && (clips.state == CL_OFF || clips.state == CL_NO_REPLY) &&
        (int32_t)(now - clips.retry) >= 0) clip_request(CL_INFO);
    if (!clip_trimming() || clips.running != playing()) clips.queued = 0;
    if (!clips_page() && clips.audition) clip_leave();
    /* A real start, lock or capture always wins over a pending preview. */
    if (clips.replay) {
        if (ui.page != P_CLIP_EDIT || playing() || seq.req_start || seq.req_cont || seq.count_in ||
            seq.req_stop || seq.rec || seq.rec_wait || ui.rec_armed || clips.running || clips.stop || clips.op ||
            clips.state != CL_READY || clips.focus || clips.finishing) clips.replay = 0;
        else if ((int32_t)(now - clips.prepare_at) >= 0) clip_audition(CL_HIT);
    }
    /* Debounce trim edits. The phone can prepare slices without opening
     * the audio session, including on project load before visiting this page. */
    if (link && clips.caps && clips.prepare && (int32_t)(now - clips.prepare_at) >= 0) {
        for (int i = 0; i < CLIP_LANES; i++) if (clips.prepare & (1u << i)) {
            /* Empty slots clear stale assignments on the phone after a project change.
             * Keep room for 11 positioned hits plus transport, or a key's request. */
            if (plat_sysex_room() < 360) break;
            if (!clip_send(CL_PREPARE, i)) break;
            clips.prepare &= ~(1u << i);
        }
    }
    if (link && clips.caps && !clip_undo_wait) clip_mirror(360);
    if (clips.op == CL_RECORD && clips.auto_len && clips.state == CL_CAPTURING && !clips.finishing) {
        /* No transport clock for a free take. Use the tempo at mic-ready. */
        unsigned halves = (now - clips.sent) * clips.rec_bpm / 75000u;
        clip_auto_advance(halves, clip_step_h(clip_row(clips.scene, 0), clips.slot));
    }
    if (clips.launch == CL_MIC && clips.state == CL_CAPTURING && !clips.finishing) {
        clips.launch = CL_CLOCK;
        if (!playing() && !seq.req_start && !seq.req_cont) {
            seq.song_on = 0;
            ui.rec_armed = 0;
            seq.count_in = (uint8_t)clip_count_in();
            engine_transport(3);
        }
    }
    /* During REC use the existing count-in as the lead. Never add time to
     * it, forecast a MARK, or clear the cancellation latch before beat 1. */
    uint32_t clock = seq.clip_clock;
    int wait = seq.clip_wait, left = (int)((seq.six_to_next >> 8) * 10 / 441);
    if (seq.count_in == 1 && seq.clip_ready && !seq.ext && !seq.clip_origin) {
        left += clip_ms(2 * ((int)seq_bar_six(&pats) - seq.countin_six), clampi(clip_bpm(), 200, 3000));
        wait = left <= 310;
    }
    if (!seq.playing || (seq.count_in && !wait)) {
        int ready = 0;
        if (clips.caps)
            for (int i = 0; i < CLIP_LANES && !ready; i++)
                ready = clip_audible(clip_read(cur_scene(), i), i);
        seq.clip_ready = ready;
        if (clips.launch == CL_CLOCK && !playing() && !seq.req_start && !seq.req_cont)
            clip_request(CL_CANCEL);
        /* Arming while stopped is intentional. Stopping a rolling transport
         * before the first pass, however, must also close the microphone. */
        if (clip_armed() && !clips.finishing && (clips.pass || (clips.running && !seq.playing)))
            clip_request(clips.pass ? CL_FINISH : CL_CANCEL);
        if (seq.paused && (clips.running || clips.paused)) {
            if (!clips.paused && !clip_send(CL_PAUSE, 0)) return;
            if (clips.running) clips.freeze = now;
        } else if (clips.running || clips.paused) clip_stop();
        clips.running = 0;
        clips.clock = clock;
        return;
    }
    /* A virtual predecessor only in the USB poller. The published playhead
     * and MARK clock remain stationary until the actual first sample. */
    uint8_t epoch = seq.clip_epoch + wait;
    if (wait) clock = ((uint32_t)seq.scene << 24) | CLIP_TICK_MASK;
    int restart = epoch != clips.epoch;
    if (clips.paused && !restart) {
        if (!clip_send(CL_RESUME, 0)) return;
        clips.running = 1;
        for (int i = 0; i < CLIP_LANES; i++) {
            if (clips.gate[i]) clips.gate[i] += now - clips.freeze;
            for (int j = 0; j < 8; j++) clips.delayed[i].due[j] += now - clips.freeze;
        }
    }
    int scene = clip_scene(clock);
    if (scene >= NSCENE) return;
    const uint8_t *row = clip_row(scene, 0);
    int change = scene != clip_scene(clips.clock);
    if (!restart && clips.running && !change && link) clip_timers(now, scene);
    /* A scrub can replace paused voices. Re-locate immediately if its cue
     * was cleared and resume returns to the original frozen position. */
    int tick = wait ? -1 : (int)(clock & CLIP_TICK_MASK);
    if (!restart && clips.running && clock == clips.clock) {
        if (clips.refill) clip_plan(scene, tick, left);
        return;
    }
    int start = restart || !clips.running;
    if (start) {
        clip_cmp.restore = 0;  /* a fresh seek, including a loop wrap, resolves its own take */
        clip_stop();
        if (clips.stop) return;
        if (!clip_sync_tempo() || !clip_send(CL_TRANSPORT, 0)) return;
    } else if (change) {
        memset(clips.delayed, 0, sizeof clips.delayed);
        if (!clip_send(CL_STOP, 1)) return;
    }
    uint32_t prev = start ? ~clock : clips.clock;
    clips.epoch = epoch;
    clips.running = 1;
    clips.clock = clock;
    if (!link || clips.stop) return;
    clips.refill = CL_ALL;
    if (wait) { clip_plan(scene, tick, left); return; }
    if (clips.launch == CL_CLOCK) clips.launch = 0;
    clip_edge(scene, row, prev);
    for (int i = 0; i < CLIP_LANES; i++) {
        if (!clip_col(i)) row = clip_read(scene, i);
        if (clips.planned >> i & 1) {
            if ((unsigned)tick < clips.origin[i]) continue;
            else {
                clips.planned &= ~(1u << i);
                /* Missing the exact half-step must not replay a longer step. */
                if (tick - clips.origin[i] < (unsigned)clip_step_h(row, i)) continue;
            }
        }
        if (!clip_audible(row, i)) continue;
        if ((clips.pass && i == clips.slot) || (clips.muted >> i & 1u)) continue;
        int pos = clip_pos(row, i);
        if (start && ((clock & CLIP_TICK_MASK) || (clip_comparing() && i == clip_cmp.slot))) {
            clip_locate(scene, row, i, clock & CLIP_TICK_MASK, 0);
            continue;
        }
        if (!clip_due(row, i, prev)) continue;
        int swing = (pos & 1) ? clip_feel(row, i, 0) : 0;
        int shift = clip_shift(i);
        int wait = swing ? clip_step_ms(row, i) * swing / 100 : 0;
        if (shift > 0) wait += shift;
        clip_queue_t *q = clips.delayed + i;
        if (wait || q->count) {
            if (q->count == 8) continue;
            int tail = (q->head + q->count++) & 7;
            q->step[tail] = (uint8_t)pos;
            q->tick[tail] = clock;
            q->due[tail] = now + wait;
        } else clip_event(scene, row, i, pos, clock);
    }
    clip_cmp.once = 0;  /* an empty or gated cue must not audition on a later seek */
    clip_plan(scene, tick, left);
    /* Settle fast turns, then re-cue just this voice at the next clock edge.
     * Use the accepted start, never re-roll chance or restart the backing. */
    if (clips.retime && (int32_t)(now - clips.retime_at) >= 0) {
        int i = clips.slot;
        clips.retime = 0;
        unsigned age = ((clock & CLIP_TICK_MASK) - clips.origin[i]) & CLIP_TICK_MASK;
        if ((clips.anchored & ~clips.muted & (1u << i)) && age < 8192) {
            clips.arg = clips.active[i];
            clips.age_h = (uint16_t)age;
            clip_send(CL_RETIME, i);
        }
    }
}
/* A lock changes only the playing pass. Never turn an interior edit into a
 * start, or a group selection into a change to the other scenes' default. */
static void clip_write(int step, int take, int live)
{
    int scene = cur_scene(), i = clips.slot, index = clip_lock_index(scene, i, step);
    if (step >= clip_len(clip_row(scene, 0), i) || take > clips.count) return;
    if (clip_lock(scene, i, step) != take) {
        undo_arr();
        uint8_t *p = clip_row(index, take != 0);
        if (!p) return;
        p[LV(step)] = (uint8_t)take;
        clip_release_empty(index, p);
        clip_pattern_dirty();
    }
    if (live && take) {
        clips.arg = (uint8_t)take;
        if (!clip_send(CL_LOCK, i)) say_bb(S_LOCK_SAVED, S_CHECK_USB);
    }
}
static int clip_held(void)
{
    if (clips.held_slot != clips.slot || clips.held_scene != cur_scene()) return -1;
    for (int w = 0; w < 16; w++) {
        int k = WHITE_K[w];
        if (ui.kmode[k] >= KM_CLIP && ui.kmode[k] <= KM_CLIP_LOCK) return k;
    }
    return -1;
}
/* Cancel the tap without opening or closing Trim's take-lock grid. */
static void clip_consume_key(int key)
{
    if (ui.kmode[key] != KM_CLIP_LOCK) ui.kmode[key] = KM_CLIP_USED;
}
/* The same held-step OCT gesture as instruments, but move only the take switch. */
static __attribute__((noinline)) int clip_move_take(int d)
{
    int key = clip_held();
    if (key < 0) return 0;
    ui.kmode[key] = KM_CLIP_LOCK;  /* never pick a default or place a start on release */
    if (!clip_trimming() || clips_recording() || clips.focus) return 1;
    int scene = cur_scene(), i = clips.slot, from = ui.knote[key];
    int len = clip_len(clip_row(scene, 0), i);
    int take = from < len ? clip_lock(scene, i, from) : 0;
    if (!take) {
        say_bb(S_NO_TAKE_LOCK, S_NOTHING_TO_MOVE_CL);
        return 1;
    }
    int to = (from + d + len) % len;
    if (to == from) return 1;
    if (clip_lock(scene, i, to)) {
        say_bb(S_TAKE_LOCK, S_STEP_ALREADY_LOCKED);
        return 1;
    }
    int src = clip_lock_index(scene, i, from), dst = clip_lock_index(scene, i, to);
    uint8_t *a = clip_row(src, 0), *b = clip_row(dst, 0);
    if (!b && lane_count(pats.lane) >= NLANE) {
        say_bb(S_LANES_FULL, S_NO_SPACE_FOR_CLIPS);
        return 1;
    }
    undo_arr();
    if (!b) b = clip_row(dst, 1);
    if (!b) return 1;
    b[LV(to)] = (uint8_t)take;
    a[LV(from)] = 0;
    clip_release_empty(src, a);
    ui.knote[key] = (uint8_t)to;
    clips.page = (uint8_t)(to / 16);
    ui.touched = -1;
    clip_pattern_dirty();
    return 1;
}
static int clip_live(void) { return clip_trimming() && (ui.keys >> BLACK_K[clips.slot] & 1u); }
/* All loop endpoints are transport sixteenths, independent of the clip's
 * step scale. BAR uses the song meter, not a 16-key display page. */
static int clip_compare_span(void) { return clip_half(clip_current_len()); }
static int clip_compare_length(void) { return (clip_compare_span() + 1) / 2; }
static int clip_compare_at(void)
{
    if (clip_cmp.cue >= 0) return clip_cmp.cue / 2;
    return (clips.clock & CLIP_TICK_MASK) % clip_compare_span() / 2;
}
static int clip_selected(void)
{
    if (!clip_comparing()) return clips.take;
    if (clip_cmp.take || !clips.count) return clip_cmp.take;
    int i = clips.slot, scene = cur_scene();
    if (clips.running) return clip_number(clips.active[i]);
    const uint8_t *row = clip_row(scene, 0);
    int len = clip_len(row, i), step = clip_marker();
    if (step < 0) step = 2 * clip_cmp.from / clip_step_h(row, i);
    int back = clip_age(row, scene, i, step, len);
    return back > step ? clips.take : clip_number(clip_recent(clip_pattern(scene, i), i, 0, step, len, back));
}
static int clip_compare_ready(void)
{
    return clips.count && clips.state == CL_READY &&
           !clip_edit_busy() && !seq.paused && !seq.req_stop && !seq.ext && !seq.rec && !seq.rec_wait && !ui.rec_armed;
}
/* Keep the cue in song time across lanes with different step scales. */
static void clip_compare_cue(int at)
{
    int end = 2 * clip_cmp.to, span = clip_compare_span();
    clip_cmp.cue = clampi(at, 2 * clip_cmp.from, (end < span ? end : span) - 1);
    clips.page = (uint8_t)(clip_marker() / 16);
}
static void clip_compare_loop(int from, int to)
{
    clip_cmp.loop = 1;
    clip_cmp.step = 0;
    clip_cmp.from = (uint16_t)from;
    clip_cmp.to = (uint16_t)to;
    if (clip_compare_running()) seq_start_clip_range(&seq, from, to, from);
    else clip_compare_cue(2 * from);
}
static void clip_compare_bar(int at, int move)
{
    int bar = seq_bar_six(&pats), len = clip_compare_length();
    /* Below bar one, resize at the left edge set by MOVE. Turning back
     * up returns to the bar containing that edge, even after a long slide. */
    int div = move && clip_cmp.division ? clip_cmp.division - move : -(at / bar + move);
    int from = move ? clip_cmp.from : at;
    if (div > 4) div = 4;
    while (div > 0 && (16 >> div) > len) div += move < 0 ? 1 : -1;
    if (div > 0) {
        int width = 16 >> div;
        from = clampi(from, 0, len - width);
        bar = width;
    } else {
        int base = move && clip_cmp.division ? from / bar : 0;
        from = clampi(base - div, 0, (len - 1) / bar) * bar;
    }
    clip_cmp.division = div > 0 ? div : 0;
    clip_cmp.take = 0;
    clip_compare_loop(from, from + bar < len ? from + bar : len);
}
static __attribute__((noinline)) void clip_compare_open(void)
{
    int step = scrub_cursor();
    int at = clip_half(step >= 0 ? step : clips.page * 16) / 2;
    clip_cmp.scene = cur_scene();
    clip_cmp.slot = clips.slot;
    scrub_clear();
    clip_stop();
    clip_compare_bar(at, 0);
}
static __attribute__((noinline)) void clip_compare_clear(void)
{
    clip_cmp.loop = clip_cmp.step = clip_cmp.division = 0;
    clip_cmp.from = 0;
    clip_cmp.to = clip_compare_length();
    clip_cmp.take = 0;
    seq.clip_range = 0;  /* roll past the old end, without restarting any voice */
}
static __attribute__((noinline)) void clip_compare_preview(void)
{
    int half = clip_cmp.cue;
    if (half < 0 || clips.op) return;
    seq_scrub_time(&seq, half);
    clip_preview(half, 0);
}
static void clip_compare_play(void)
{
    if (clip_compare_running()) {
        /* Pause on the sounding note, not the following sequencer edge. */
        int at = seq.clip_clock & CLIP_TICK_MASK;
        if (!clip_cmp.loop) at %= clip_compare_span();
        clip_compare_cue(at);
        seq_stop(&seq);
        seq.clip_range = 0;
        return;
    }
    if (!clip_compare_ready()) { say_bb(S_COMP, S_CHECK_CLOCK_USB); return; }
    /* A cursor tap is a one-step preview even when resuming a longer loop. */
    if (clip_cmp.step) {
        clip_cmp.once = clip_cmp.take;
        clip_cmp.take = clip_cmp.step = 0;
    }
    if (!clip_cmp.loop) {
        seq.song_on = seq.cl_on = 0;
        seq_start_time(&seq, clip_cmp.cue);
    } else {
        seq_start_clip_range(&seq, clip_cmp.from, clip_cmp.to, clip_cmp.cue / 2);
    }
    clip_cmp.cue = -1;
}
static __attribute__((noinline)) void clip_compare_use(void)
{
    const int scene = clip_cmp.scene, i = clip_cmp.slot, take = clip_cmp.take;
    const uint8_t *row = clip_row(scene, 0);
    const int len = clip_len(row, i), h = clip_step_h(row, i);
    if (scene != cur_scene() || i != clips.slot || clips.op || take > clips.count || !take) return;
    int first, end;
    if (!clip_cmp.step) {
        if (!clip_cmp.loop) return;
        const int a = 2 * clip_cmp.from, b = 2 * clip_cmp.to;
        if (a % h || (b < len * h && b % h)) { say_bb(S_USE_HERE, S_ALIGN_TO_CLIP_STEPS); return; }
        first = a / h;
        end = b < len * h ? b / h : len;
    } else {
        first = clip_cmp.cue / h;
        end = first + 1;
    }
    if (first >= end) return;
    /* A wrapping start would come from before the transport started. */
    int age = clip_age(row, scene, i, end - 1, len);
    if (age >= end) { say_bb(S_USE_HERE, S_NO_CLIP_START_IN_RANGE); return; }
    int restore = 0, base = clip_pattern(scene, i);
    if (end < len && !clip_lock(scene, i, end) &&
        !(clip_starts(row, scene, i, end / 16) >> (end & 15) & 1u)) {
        restore = clip_recent(base, i, 0, end - 1, len, age);
        if (!restore) restore = CL_TAKE_DEFAULT;
    }
    /* Preflight the same sparse writes before taking a single Undo snapshot.
     * Count each missing 64-step row once, including any return lock. */
    int used = lane_count(pats.lane);
    for (int apply = 0; apply <= 1; apply++) {
        if (apply) undo_arr();
        for (int j = first; j < end + !!restore; j++) {
            if (j != first && j != end && !(clip_starts(row, scene, i, j / 16) >> (j & 15) & 1u) &&
                !clip_lock(scene, i, j)) continue;
            uint8_t *p = clip_lookup(clip_control_index(base, i, j, 0), apply);
            if (apply) p[LV(j)] = (uint8_t)(j == end ? restore : take);
            else {
                if (!p && ++used > NLANE) { say_bb(S_LANES_FULL, S_TAKE_NOT_APPLIED); return; }
                j |= PAGE_STEPS - 1;
            }
        }
    }
    clip_cmp.take = 0;  /* follow the newly saved splices as the loop moves */
    mark_dirty();
    say_bb(S_TAKE_APPLIED, S_COMP_UPDATED);
}
static int clip_compare_note(void)
{
    return clip_cmp.cue >= 0 && (clip_cmp.step || !clip_cmp.loop ||
           (clip_cmp.to - clip_cmp.from) * 2 <= clip_half(1) || clip_cmp.to == clip_cmp.from + 1);
}
static __attribute__((noinline)) void clip_compare_tap(int take)
{
    if (take > clips.count) return;
    /* Only splice an already running voice. CL_LOCK keeps its sample
     * position and cannot start a stopped or expired take. No pattern write. */
    int i = clips.slot;
    if (clips.running && !seq.req_stop && !(clips.muted >> i & 1u)) {
        clips.arg = (uint8_t)take;
        if (!clip_send(CL_LOCK, i)) { say_bb(S_COMP, S_CHECK_USB); return; }
    }
    clip_cmp.once = clip_cmp.restore = 0;
    clip_cmp.take = (uint8_t)take;
    /* Vertical scrub: same song position, selected clip only. */
    if (clip_compare_note() && clip_compare_ready()) clip_preview(clip_cmp.cue, 1);
}
/* Translate inclusive clip steps to the transport's sixteenth boundaries. */
static void clip_compare_steps(int a, int b)
{
    if (a > b) { int tmp = a; a = b; b = tmp; }
    if (a < 0 || b >= clip_current_len()) return;
    clip_cmp.division = 0;
    clip_compare_loop(clip_half(a) / 2, (clip_half(b + 1) + 1) / 2);
}
static void clip_compare_key(int white, int black)
{
    if (ui.btn == (1u << B_OCTUP) && white >= 0) {
        int step = clips.page * 16 + white;
        if (clip_cmp.anchor < 0) clip_cmp.anchor = (int16_t)step;
        else clip_compare_steps(clip_cmp.anchor, step);
        return;
    }
    if (ui.btn) return;
    if (white < 0) {
        if (black < 0 || black >= CLIP_LANES || black == clips.slot || clip_compare_running()) return;
        clip_sound_t sound = clip_sound(black);
        if (!clip_id(&sound)) return;
        clip_select(black);
        clip_cmp.slot = clips.slot;
        clip_cmp.take = 0;  /* CL_INFO supplies this lane's default */
        int len = clip_compare_length();
        if (clip_cmp.to > len) clip_cmp.division = 0;
        clip_cmp.from = clampi(clip_cmp.from, 0, len - 1);
        clip_cmp.to = clip_cmp.loop ? clampi(clip_cmp.to, 1, len) : len;
        clip_compare_cue(clip_cmp.cue);
        return;
    }
    clip_compare_tap(white + 1);
}
static void clip_key(int white, int black)
{
    if (white < 0) {
        if (black >= 0 && black < CLIP_LANES && black != clips.slot) clip_select(black);
        return;
    }
    if (clips.handoff) return;
    if (clips_recording()) {
        if (clip_trimming() && !clip_live()) clip_handoff(clips.slot);
        return;
    }
    if (ui.page != P_CLIPS && !clip_trimming()) {
        if (!white && clip_replayable()) {
            if (ui.page == P_CLIP_FX && !playing() && clips.audition) clip_stop();
            else clip_audition(CL_HIT);
        }
        return;
    }
    if (clip_live()) {
        if (clips.focus) return;
        int step = clip_pos(clip_row(cur_scene(), 0), clips.slot);
        if (step < 0) say_bb(S_LOCK, S_START_PLAYBACK);
        else if (white < clips.count) clip_write(step, white + 1, 1);
        return;
    }
    if (clip_trimming()) {
        if (clips.focus || clips.op == CL_INFO) { clips.queued = (uint8_t)(white + 1); return; }
        if (lst.open) { clip_pick(white + 1); return; }
    }
    /* Tap on release: a step edit on Trim must never change the default. */
    int key = WHITE_K[white];
    clips.held_slot = clips.slot;
    clips.held_scene = (uint8_t)cur_scene();
    ui.kmode[key] = ui.page == P_CLIPS ? KM_CLIP : KM_TAKE;
    ui.knote[key] = (uint8_t)(16 * clips.page + white);
}
static __attribute__((noinline)) void clip_place(int scene, int step)
{
    int i = clips.slot;
    scene = clip_pattern(scene, i);
    int index = clip_index(scene, clip_part(i, step));
    uint8_t *row = clip_row(scene, 1);
    if (!row) return;
    uint8_t *bits = index == scene ? row : clip_row(index, 1);
    if (!bits) {
        clip_release_row(scene, i, row);
        return;
    }
    int scale = clip_row_scale(row, i);
    if (clips.pass && clips.auto_len) {
        clip_len_set(row, i, clips.auto_len);
        if (clips.replace) {
            /* Clear only this column of the active pattern. The continuation
             * row also holds the neighbouring clip. Leave its half alone. */
            memset(row + 8 * clip_col(i), 0, 8);
            int more = clip_index(scene, 1 + clip_col(i) / 2);
            uint8_t *late = clip_row(more, 0);
            if (late) {
                memset(late + 32 * (i & 1), 0, 32);
                if (late != bits) clip_release_row(more, i, late);
            }
            for (int part = 0; part < CLIP_PARAMS; part += 4 * NQUART)
                for (int q = 0; q < NQUART; q++)
                    clip_free(clip_addr(clip_index(scene, 3 + part + clip_col(i) * NQUART + q), i));
        }
    }
    uint8_t *byte = bits + clip_byte(i, step);
    uint8_t mask = (uint8_t)(1u << (step & 7));
    int len = clip_row_len(row, i);
    if (step >= len) {
        /* Keep the old whole-page extension on an unused page. Within a
         * shortened page, extend only to the tapped step, just like Steps. */
        clip_len_set(row, i, (step & ~15) >= len ? (step | 15) + 1 : step + 1);
        *byte |= mask;  /* a hidden start becomes visible, not silently erased */
    } else *byte ^= mask;
    clip_scale_set(row, i, scale);
    clip_release_row(index, i, bits);
    clip_pattern_dirty();
}
static void clip_pad_toggle(int step)
{
    if (clips_recording() || clips.focus || step < 0 || step >= NSTEP) return;
    undo_arr();
    clip_place(cur_scene(), step);
}
static int clip_current_bank(void) { return clip_bank(&pats.song, clip_row(cur_scene(), 0), clips.slot); }
/* K1 on both SEQ pages, K4 on Arrange. The pointer lives
 * in the scene; swing and gate live with the starts it points to. */
static __attribute__((noinline)) void clip_pattern_knob(int k, int d, int one)
{
    if ((clips.op && clips.op != CL_INFO) || clips.handoff || clips.focus) return;
    int scene = cur_scene(), i = clips.slot;
    const uint8_t *row = clip_row(scene, 0);
    if (k == 3) {
        if (!!(clip_mix() & CL_MASTER) != (one > 0)) clip_mix_change(CL_MASTER);
        return;
    }
    int old = k ? clip_feel(row, i, k - 1) : clip_bank(&pats.song, row, i);
    /* Only legacy songs can step left past the dash to recover Local. */
    int lo = !k && song_clip_default(&pats.song) != 1 ? -1 : 0;
    int next = clampi(old + (k ? d : one), lo, !k ? NPATT : k == 1 ? 50 : 100);
    if (next == old) return;
    int index = k ? clip_pattern(scene, i) : scene;
    undo_arr();
    uint8_t *p = clip_row(index, 1);
    if (!p) return;
    p[40 + 4 * k + clip_col(i)] = (uint8_t)(k ? next : !next ? NPATT + 1 :
        next < 0 || next == song_clip_default(&pats.song) ? 0 : next);
    if (!k) {
        scrub_clear();
        clips.visible = NSCENE;
        clips.page = (uint8_t)clampi(clips.page, 0, (clip_len(p, i) - 1) / 16);
    }
    clip_release_row(index, i, p);
    if (!k) clip_follow_patterns();
    clip_pattern_dirty();
}
static void clip_knob(int k, int d, int one)
{
    if (clip_comparing()) {
        if (k == 1 && clips.count) {
            clip_compare_tap(clampi(clip_selected() + one, 1, clips.count));
            return;
        }
        if (seq.req_stop || clip_compare_running()) return;
        if (k == 0) clip_compare_bar(clip_compare_at(), one);
        else if (k == 2) {
            /* Slide both ends together, never stretch a selection over earlier bars. */
            int width = clip_cmp.to - clip_cmp.from;
            int from = clampi(clip_cmp.from + one, 0, clip_compare_length() - width);
            if (clip_cmp.loop) clip_compare_loop(from, from + width);
        } else if (k == 3) {
            int h = clip_half(1);
            clip_cmp.step = 1;
            clip_compare_cue((clip_cmp.cue / h + one) * h);
            clip_compare_preview();
        }
        return;
    }
    int i = clips.slot;
    if (seq.clip_click && k < 2) {
        clip_shift_set(clip_shift(i) + one * (k ? 1 : 10));
        return;
    }
    int sends = ui.page == P_CLIP_FX || ui.page == P_CLIP_MIX;
    if (sends && (k < 2 || k >= 4)) {
        k = k < 2 ? 2 - k * 2 : k == 4 ? 3 : 1; /* delay, reverb; SEL time, space */
        int old = clip_send_value(k);
        int value = k & 1 ? clampi(old + one, 0, 2) : clampi(old + d, 0, 100);
        clip_mix_edit(1 + 4 * clip_col(i) + k, old, value, 0);
        return;
    }
    if (sends) k ^= 1; /* Sends: pan, level */
    clip_sound_t s = clip_sound(i);
    clip_cut_t cut = clip_cut(i);
    int replay = 0;
    int key = clip_held();
    if (ui.page == P_CLIPS || (clip_trimming() && key >= 0 && k < 2)) {
        if (key >= 0) {
            if (!k && clip_trimming()) ui.kmode[key] = KM_CLIP_LOCK;
            else clip_consume_key(key);
            int step = ui.knote[key];
            if (clips_recording()) return;
            if (clip_trimming()) {
                if (!k && clips.count && !clips.focus && !clips.op)
                    clip_write(step, clampi(clip_lock(cur_scene(), i, step) + one, 0, clips.count), 0);
            } else if (!k) return;
            else if (step >= clip_current_len()) say_bb(S_LOCK, S_OUTSIDE_LENGTH);
            else {
                int scene = cur_scene(), old = clip_param(scene, i, step, k);
                int v = old ? old : 1 + (k == CL_CHANCE ? 100 : k == CL_LEVEL ? s.level : s.pan);
                v = clampi(v + d, 0, k == CL_CHANCE ? 101 : 128);
                if (old == v) return;
                int index = clip_lock_index(scene, i, step) + (k * 4 * NQUART << 7);
                undo_arr();
                uint8_t *p = clip_row(index, v != 0);
                if (!p) return;
                p[LV(step)] = (uint8_t)v;
                clip_release_empty(index, p);
                clip_pattern_dirty();
            }
            return;
        }
        if (!k || clips.feel) {
            clip_pattern_knob(k, d, one);
            return;
        }
        if (k == 1 || k == 2) {
            if (clips_recording()) return;
            int scene = clip_pattern(cur_scene(), i);
            const uint8_t *current = clip_row(scene, 0);
            int old = k == 1 ? clip_row_len(current, i) : clip_row_scale(current, i);
            int n = k == 1 ? len_turn(old, d, one) : scale_turn(old, d, one, 0);
            if (n == old) return;
            undo_arr();
            uint8_t *row = clip_row(scene, 1);
            if (!row) return;
            int scale = k == 1 ? clip_row_scale(row, i) : n;
            if (k == 1) {
                clip_len_set(row, i, n);
                if (clips.page * 16 >= n) clips.page = (uint8_t)((n - 1) / 16);
            }
            clip_scale_set(row, i, scale);
            clip_release_row(scene, i, row);
            clip_pattern_dirty();
            return;
        }
        if (k == 3) s.mode = (uint8_t)clampi(s.mode + one, 0, CL_VERSE);
    } else if (k < 2) {
        if (!clip_id(&s) || !clip_cs(&s) || clips_recording()) return;
        int legacy = !cut.bpm, tail = legacy ? s.end == 127 : cut.end == CL_TAIL;
        int last = clip_trim_grid(&s, &cut);
        int *edge = k ? &cut.end : &cut.start;
        int next = clampi(*edge + one, k ? cut.start + 1 : 0, k ? last : cut.end - 1);
        if (next == *edge) return;
        *edge = next;
        if (cut.end == last && (k || tail)) cut.end = CL_TAIL;
        clip_cut_fraction(&s, cut);
        replay = !k || (legacy && cut.start);
    } else if (k == 2) s.level = (uint8_t)clampi(s.level + d, 0, 127);
    else s.pan = (uint8_t)clampi(s.pan + d, 0, 127);
    if (ui.page != P_CLIPS && k >= 2) {
        undo_arr();
        uint8_t *mix = clip_row(CLIP_SHARED, 1);
        if (!mix) return;
        mix += clip_col(i) * sizeof s;
        if (!mix[5]) mix[5] = 127;
        mix[6] = s.level;
        mix[7] = s.pan;
        mark_dirty();
        clip_send(CL_MIX, i);
        return;
    }
    if (!clip_save(clip_base_now(i), &s, cut)) return;
    if (replay && !playing() && !clips.op && clips.state == CL_READY) clips.replay = 1;
}
