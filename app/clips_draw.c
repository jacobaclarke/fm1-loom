/* SPDX-License-Identifier: MPL-2.0 */
/* Included by pages.c. Recording keeps the usual Steps or Clip trim page. */
/* On Trim the strip shows the default; on Comp it follows the audition. */
static void clip_take_strip(int y, int take, int next)
{
    const uint16_t ink = trk_ink(clips.slot);
    for (int n = 1; n <= clips.count; n++) {
        int x = 8 + (n - 1) * 14;
        char number[4];
        num_i(n, number);
        cv_rect(x, y, 13, 13, n == take ? ink : n == next ? K_TEXT : K_PANEL2);
        /* Two large digits would run into the next 13-pixel cell. */
        const felucca_font_t *font = n < 10 ? &FONT_XS : F_CAP;
        text_c(x + 6, cap_y(y, 13, font), font, number, n == take || n == next ? K_BG : K_TEXT);
    }
}
/* Take 1 at the top. Fit even sixteen passes below the step number.
 * The longer bar remains legible when the cursor inverts the cell. */
static void clip_take_bars(int x, int y, int take, int in, uint32_t bg)
{
    int count = clips.count;
    if (!count) return;
    int pitch = clampi(32 / count, 2, 7);
    int top = y + 13 + (32 - count * pitch) / 2;
    for (int n = 1; n <= count; n++, top += pitch) {
        int on = n == take;
        int height = on && pitch > 2 ? pitch - 2 : pitch >= 6 ? 2 : 1;
        uint32_t color = on ? (bg == CK_NOW ? CK_BG : in ? CK_NOW : CK_DIM) : CK_FAINT;
        ui_r(x + (on ? 3 : 6), top + (pitch - height) / 2, on ? 21 : 15, HRC(height, 0, color));
    }
}
/* One cell per black key, in key order. A local pattern isn't an empty slot. */
static void draw_clip_arrange(void)
{
    int8_t banks[CLIP_LANES];
    for (int i = 0; i < CLIP_LANES; i++) banks[i] = clip_bank(&pats.song, clip_read(cur_scene(), i), i);
    uint32_t h = hash_u(hash_tag(0xc3u), clips.slot | (unsigned)clips.scene_mutes << 8);
    if (!begin_main(hash_bytes(h, banks, sizeof banks))) return;
    for (int i = 0; i < CLIP_LANES; i++) {
        int x = 20 + 40 * (i % 6) + (i / 6) * 20, y = (i / 6) * (MAIN_H / 2);
        int selected = i == clips.slot, muted = clips.scene_mutes >> i & 1;
        char t[8];
        if (selected) ui_fr(x - 19, y + 1, 38, HFR(MAIN_H / 2 - 2, 4, CK_SEL, CK_BG));
        s_num(t, "C", i + 1);
        text_c(x, y + MAIN_H / 4 - 17, &FONT_XS, t, muted ? K_DIM : trk_ink(i));
        if (banks[i] > 0) s_num(t, "P", banks[i]);
        text_c(x, y + MAIN_H / 4, &FONT_XS, muted ? "M" : banks[i] < 0 ? "Loc" : banks[i] ? t : "-",
               selected || banks[i] || muted ? K_TEXT : K_DIM);
    }
    main_blit();
}

/* Same dB wells as Mix. The clip player uses linear gain, not tp_level_gain. */
static void draw_clip_mix(void)
{
    uint32_t now = plat_ms(), dt = mix_elapsed(now);
    uint8_t level[CLIP_LANES + 2];
    unsigned solo = ui.solo >> NTRK;
    int master = clip_bus(), focus = master ? CLIP_LANES + 2 : mix_focus();
    int gain = master ? clip_gain_pct() : 100;
    int strips = master ? CLIP_LANES : CLIP_LANES + 2;
    uint32_t h = hash_u(hash_tag(0xc2u), focus | (unsigned)clips.mix_mutes << 8);
    for (int i = 0; i < CLIP_LANES; i++) {
        level[i] = (clip_sound(i).level * gain + 50) / 100;
        int peak = now - clips.peak_ms < 100u ? clips.peak[i] : 0;
        h = hash_u(h, mix_read(wells + i, MIX_DB_LO + 0.5f * peak, now, dt) | (uint32_t)level[i] << 16);
    }
    /* F1/F2 are mix amounts, not additional audio channels. No peak hold. */
    for (int i = CLIP_LANES; i < strips; i++) {
        const uint8_t *r = rack_record(CLIP_LANES, i - CLIP_LANES, 0);
        level[i] = clip_effect(r) ? r[4] & 127 : 0;
        wells[i].db = lin_db(level[i] / 127.f);
        wells[i].hold = MIX_DB_LO;
        h = hash_u(h, level[i]);
    }
    if (!begin_main(hash_u(h, solo))) return;
    mix_scale(!master);
    for (int i = 0; i < strips; i++) {
        int fx = i >= CLIP_LANES, selected = i == focus, muted = clips.mix_mutes >> i & 1;
        int x = master ? 4 + 19 * i : 3 + 16 * i + 4 * fx;
        uint16_t ink = muted ? K_FAINT : trk_ink(fx ? i - CLIP_LANES : i);
        mix_strip(x, wells + i, level[i] / 127.f, selected, muted, ink);
        char number[4];
        num_i(fx ? i - CLIP_LANES + 1 : i + 1, number + fx);
        if (fx) number[0] = 'F';
        text_c(x + 7, LY(90, 50), F_CAP, number, selected ? K_TEXT : K_DIM);
        if (muted || (solo >> i & 1))
            text_c(x + 7, LY(104, 65), &FONT_XS, muted ? "M" : "S", muted ? K_DIM : ink);
    }
    main_blit();
}

static void draw_clips(void)
{
    int slot = clips.slot, scene = cur_scene(), page = clips.page;
    char label[32];
    int bank = clip_current_bank();
    if (!bank) bpe_cat(label, S_CLIP_CHOOSE);
    else clip_status(bank > 0 && ui.page == P_CLIP_EDIT ? s_cat(s_num(label, "P", bank), "  ") : label);
    uint32_t h = hash_s(hash_tag(0xc1u), label);
    h = hash_u(h, (uint32_t)ui.page | (uint32_t)slot << 8 | (uint32_t)clips.state << 16);
    if (clip_grid_visible()) {
        const uint8_t *row = clip_row(scene, 0);
        int len = clip_len(row, slot), ph = clip_marker();
        int step_h = clip_step_h(row, slot);
        clip_grid_t grid = clip_grid(scene, row);
        int first = 0, end = len * step_h;
        if (clip_comparing()) {
            first = 2 * clip_cmp.from;
            end = clip_cmp.loop ? 2 * clip_cmp.to : 0;
            h = hash_u(h, first | (uint32_t)end << 16);
            h = hash_u(h, clips.count | (uint32_t)clip_cmp.take << 8 | (uint32_t)clip_cmp.step << 16);
        }
        h = hash_bytes(h, (const uint8_t *)&grid, sizeof grid);
        h = hash_u(h, (uint32_t)step_h | (uint32_t)len << 16 | (uint32_t)page << 25);
        if (!begin_main(hash_u(h, (uint32_t)(ph + 1)))) return;
        int was = lt_on;
        loom_type(0);
        if (!LARGE) {
            text_fit(ST_X + 2, 0, &FONT_XS, label, 162, clips_recording() ? K_REC : K_DIM);
            step_bars(page, len, ph, -1);
        }
        for (int i = 0; i < 16; i++) {
            int step = 16 * page + i, on = grid.starts >> i & 1u;
            int spanning = grid.span >> i & 1u, past = grid.past >> i & 1u;
            int x = ST_X + i % 8 * ST_CW, y = ST_Y + i / 8 * (ST_CH + 4);
            /* No loop: illuminate the cursor alone, not the whole pattern. */
            int in = step < len && (!end ? step == ph : (step + 1) * step_h > first && step * step_h < end);
            uint32_t bg = step_cell(x, y, step, in, clip_comparing() ? in : spanning && !past, 0, ph, grid.held >> i & 1u);
            if (clip_comparing()) {
                int selected = clip_cmp.loop && !clip_cmp.step ? in : step == ph;
                int take = selected && clip_cmp.take ? clip_cmp.take : grid.locks[i];
                if (step == ph && clips.running) take = clip_selected();
                if (step < len) clip_take_bars(x, y, spanning ? take : 0, in, bg);
                continue;
            }
            uint32_t ink = bg == CK_NOW ? CK_BG : CK_TEXT;
            if (grid.locks[i]) {
                char take[5];
                if (grid.locks[i] == CL_TAKE_DEFAULT) memcpy(take, "Def", 4);
                else s_num(take, "T", grid.locks[i]);
                ui_t(x + ST_MID, y + ST_L1 + 4, take, FSPEC(FT_XS, AL_C, ink));
            } else if (on) ui_t(x + ST_MID, y + ST_L1 + 4, "on", FSPEC(FT_XS, AL_C, ink));
            if (spanning) {
                uint32_t rail = past ? CK_DIM : bg == CK_NOW ? CK_BG : CK_NOW;
                ui_r(x + 2, y + ST_CH - 10, ST_CW - 6, HRC(4, 1, rail));
                if (on) ui_r(x + 2, y + ST_CH - 14, 4, HRC(12, 1, rail));
            }
        }
        loom_type(was);
    } else if (seq.clip_click) {
        const int ms = clip_shift(slot), y = MAIN_H - 29;
        int beat = meter_beat(meter_of(pats.song.meter));
        int count = (seq_bar_six(&pats) + beat - 1) / beat;
        int active = clips.running ? seq_bar_step(&seq) / beat : -1;
        h = hash_u(h, (uint32_t)(active + 1) | (uint32_t)count << 8);
        if (!begin_main(hash_u(h, 0x5400u + ms))) return;
        const uint16_t ink = trk_ink(slot);
        int x = 234 - 10 * count;
        text_fit(8, 1, &FONT_XS, label, x - 12, K_DIM);
        for (int j = 0; j < count; j++)
            cv_rect(x + 10 * j, 6, 7, 6, j == active ? ink : K_FAINT);
        s_num_s(label, ms < 0 ? -ms : ms, ms < 0 ? " ms early" : ms ? " ms late" : " ms");
        text_c(120, cap_y(18, y - 22, &FONT_M), &FONT_M, label, K_TEXT);
        cv_rect(20, y, 201, 1, K_FAINT);
        for (int j = 20; j <= 220; j += 10)
            cv_rect(j, y, 1, j % 50 == 20 ? 9 : 4, K_DIM);
        cv_rect(120, y - 6, 1, 20, K_TEXT);
        cv_rect(118 + ms, y - 4, 5, 16, ink);
    } else {
        clip_sound_t s = clip_sound(slot);
        int assigned = clip_id(&s) != 0;
        h = hash_u(h, s.start | (uint32_t)s.end << 8 | (uint32_t)clips.tag << 16 | (uint32_t)assigned << 24);
        int live = (clips.state == CL_CAPTURING || clips.state == CL_SAVING) && clips.live_count;
        h = live ? hash_bytes(hash_u(h, clips.live_count), clips.live_peaks, clips.live_count)
                 : hash_bytes(h, clips.peaks, sizeof clips.peaks);
        if (!begin_main(h)) return;
        const uint16_t ink = trk_ink(slot);
        const int top = LY(24, 18);
        cv_text(8, 1, F_CAP, label, clips_recording() ? K_REC : K_TEXT);
        if (!assigned && !live) { main_blit(); return; }
        int ready = clips.state == CL_READY || clips.op == CL_PICK;
        if (clip_replayable() && !clip_show_takes()) cv_text(138, 1, F_CAP, "White 1: Play", ink);
        int bottom = MAIN_H - 3, mid = (bottom + top) / 2;
        int a = live ? 24 : 24 + 192 * s.start / 127, b = live ? 216 : 24 + 192 * s.end / 127;
        const uint8_t *peaks = live ? clips.live_peaks : ready ? clips.peaks : NULL;
        int count = live ? clips.live_count : 96;
        cv_rect(a, top, b - a, bottom - top, K_PANEL);
        if (live) cv_rect(a, mid, b - a, 1, K_FAINT);
        for (int j = 0; j < count; j++) {
            int x = 24 + 2 * j, v = peaks ? peaks[j] * (mid - top - 6) / 127 : 0;
            cv_rect(x, mid - v, 2, 1 + 2 * v, live ? K_REC : x < a || x >= b ? K_FAINT : ink);
        }
        if (!live) {
            cv_rect(a - 2, top, 2, bottom - top, K_TEXT);
            cv_rect(b, top, 2, bottom - top, K_TEXT);
            cv_rect(a - 2, top, 7, 3, K_TEXT);
            cv_rect(b - 5, bottom - 3, 7, 3, K_TEXT);
        }
    }
    main_blit();
}
