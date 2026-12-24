/* SPDX-License-Identifier: MPL-2.0 */
/* Selected-track step surface for the player's SMC-PAD Core profile. Part of midicc.c's
 * main loop. No second sequencer, project format change, synthetic held keys or MIDI thru. */
static struct {
    uint32_t view, refreshed, target, pressed, probed, sampled;
    uint16_t invalid;
    uint32_t keys;
    uint8_t peak[NTRK], meter[NTRK], mode, marker, preview, value;
    uint8_t sent[16];
    uint8_t position[32]; /* legacy encoder positions + 1; zero until first turn */
    uint8_t locked, bar, seq_bank_sent, width, track, pause, resume_on_up, transport, rgb;
#if LOOM_SKETCH
    uint8_t clip_locked;
#endif
} smc;

#if LOOM_SKETCH
static int smc_clip_pinned(void) { return smc.clip_locked; }
#endif

/* Dispatch packet edges immediately: a complete tap may arrive within one UI frame. */
static void smc_black(int b, int vel, int cancel)
{
    int k = BLACK_K[b];
    uint32_t bit = 1u << k;
    if (vel) {
        smc_keys |= bit;
        if (ui.keys & bit) return;
        ui.keys |= bit;
    } else {
        if (!(smc_keys & bit)) return;
        smc_keys &= ~bit;
        if (tk_keys & bit) return;
        ui.keys &= ~bit;
        /* Disconnect releases voices, but must not commit a pending mute or save. */
        if (cancel && (ui.kmode[k] == KM_MUTE || ui.kmode[k] == KM_SOLO || ui.kmode[k] == KM_SAVE))
            ui.kmode[k] = KM_NONE;
    }
    key_edge(k, vel);
}
#ifdef APP_BLE_SYSEX_MAX
static struct { uint32_t epoch, id, renewed, held[4]; } smc_relay;

static int smc_relay_send(uint32_t pkt)
{
    uint32_t id = smc_relay.id;
    uint8_t frame[] = {0xf0, 0x7d, 0x46, 0x4c, 81, id & 127u, id >> 7 & 127u, id >> 14,
                       pkt ? (pkt >> 8 & 127u) : 1u, pkt >> 16 & 127u, pkt >> 24 & 127u, 0xf7};
    if (!pkt) frame[9] = 0xf7;
    return plat_ble_sysex_room() >= 36u && plat_ble_sysex_send(frame, pkt ? sizeof frame : 10u) == 0;
}
#endif

static void smc_link_poll(void)
{
    int up = btdev_ready() && s_eq(btdev_name(), "SMC-PAD");
#ifdef APP_BLE_SYSEX_MAX
    if (smc_relay.epoch && (kids_mode || up || smc_relay.epoch != plat_ble_sysex_session() ||
                           plat_ms() - smc_relay.renewed >= 3000u))
        smc_relay.epoch = 0;
    if (smc_relay.epoch) up = 2;
#endif
    if (up != smc_link) {
#ifdef APP_BLE_SYSEX_MAX
        if (smc_link == 2) {
            cq_put(C_RELAY_NOTE, 128, 0, 0);
            for (int n = 0; n < 128; n++)
                if (smc_relay.held[n >> 5] >> (n & 31) & 1u) key_midi(15, n, 0, 0);
            memset(smc_relay.held, 0, sizeof smc_relay.held);
        }
#endif
        for (int b = 0; b < NDRUM; b++)
            smc_black(b, 0, 1);
        ui.btn_used |= smc_buttons;           /* link loss isn't an octave or record tap */
        smc_buttons = 0;
        if (!kids_mode)
            button_edges(plat_buttons());
        if (ui.smc_page) step_hold_end();     /* never cancel a panel hold */
        if (!up && ui.scrub_pad)
            scrub_clear();
#if LOOM_SKETCH
        smc.clip_locked = 0;
#endif
        smc.seq_bank_sent = smc.locked = smc.pause = smc.resume_on_up = 0;
        smc.transport = 0xff;
        smc.view = ~0u;
        smc.invalid = 0xffff;
        smc_blue = smc_strikes = smc_drums = 0;
        smc.mode = smc.preview = 0;
        smc.keys = ~0u;
        smc_rgb = RGB_IDLE;
        smc.rgb = 0;
        smc_link = (uint8_t)up;
    }
}
/* At a playback boundary input belongs to the last page painted for this lane,
 * not the next page the audio interrupt has just entered. */
static int smc_bar(int t, int len, int use_painted)
{
#if LOOM_SKETCH
    if (clips_page()) return clips.page;       /* all clip views share the panel's page */
#endif
    if (ui.smc_page) return ui.smc_page - 1;
    int b = ui.bar;
    if (smc.locked) b = smc.bar;
    else if (playing())
        b = use_painted && (smc.view & ~15u) == step_surface(t) ? (int)(smc.view & 15u) : shown_pos(t) / 16;
    return clampi(b, 0, (len - 1) / 16);
}
static void smc_check_hold(void)
{
    if (ui.smc_page && (!ui.held || !steps_page(ui.page) || !step_editable() || ui.ask || ui.card ||
                        smc.target != step_surface(sel_trk()) || step_shown(ui.held_first) >= shown_len(sel_trk())))
        step_hold_end();
}
/* Cyan on Mix: each pair of rows shares four tracks, mute below solo. */
static int smc_mix(void) { return smc_link == 1 && !kids_mode && ui.page == P_MIX; }
static int smc_strip(int i) { return (i & 3) + ((i & 8) >> 1); }
static void cc_in(uint32_t pkt);
static void smc_key(uint32_t pkt)
{
    int n = (pkt >> 16) & 127, t = sel_trk();
    if (!smc_link)
        return;
    int absolute = (uint8_t)(pkt >> 8) == 0xb0;
    int panel = (uint8_t)(pkt >> 8) == 0xbf;
    int mixing = smc_mix();
    if (absolute || (panel && ((n >= 80 && n <= 87) || (n >= 117 && mixing)))) {
        if (!mixing) {
            if (absolute) cc_in(pkt); /* discard delayed Mix turns off-page */
        } else if (!lst.open && !ui.ask && !ui.card) {
            /* CC80–87: detents. Older Cyan also has relative jog/tempo on 117/118. */
            int strip = n >= 117 ? (n - 117) * 2 : n & 7;
            int p = home_held() ? TP_PAN : TP_LEVEL;
            if (p == TP_PAN) ui.btn_used |= 1u << B_HOME;
            int value = (int)(pkt >> 24);
            int delta = value - 64;
            if (absolute) {
                /* First sample anchors each bank without touching the current mix. */
                int prev = smc.position[n - 16];
                smc.position[n - 16] = (uint8_t)(value + 1);
                if (!prev) return;
                delta = clampi(value + 1 - prev, -4, 4);
            }
            if (delta) {
                set_tp(strip, p, proj.trk[strip].par[p] + delta);
                if (smc_rgb == RGB_LIVE) {
                    smc.preview = p == TP_PAN ? 100 : 98;
                    smc.value = proj.trk[strip].par[p];
                }
            }
        }
        return;
    }
    if (panel) {
        if (n == 117 || n == 118) {
            int delta = (int)(pkt >> 24) - 64;
            if (delta && n == 118)
                set_tempo_x10(proj.tempo_x10 + 10 * delta);
            else if (n == 117)
                step_jog(delta, 1);
            return;
        }
        static const uint8_t button[] = { B_PLAY, B_PLAY, B_REC, B_OCTDN, B_OCTUP };
        int down = (pkt >> 24) != 0;
        if (n == 113) {
            if (down == smc.pause)
                return;
            smc.pause = (uint8_t)down;
            if (down) {
                int stopped = seek_stopped();
                smc.resume_on_up = stopped && (seek_paused() || scrub_cursor() >= 0);
                if (!stopped) seek_pause(1);
            } else if (smc.resume_on_up) {   /* a Cyan pick consumes the release */
                smc.resume_on_up = 0;
                seek_resume(1);
            }
            return;
        }
        uint32_t bit = 1u << button[n - 112];
        smc_buttons = down ? smc_buttons | bit : smc_buttons & ~bit;
        button_edges(plat_buttons() | smc_buttons);
        return;
    }
    smc_check_hold();
    int vel = (pkt >> 12 & 15u) == 8 ? 0 : (int)(pkt >> 24 & 127u);
    if (n >= SMC_SOUND0 && n < SMC_SOUND0 + NDRUM) {
        if (!vel || (!lst.open && !ui.ask && !ui.card))
            smc_black(n - SMC_SOUND0, vel, 0);
        return;
    }
    if (!vel) {
        /* Core can restore its local idle colour on release; repaint even if the bit hasn't changed. */
        if (n >= SMC_STEP0) {
            int w = n - SMC_STEP0;
            smc.invalid |= 1u << w;
            if (ui.smc_page && ((smv.keys ? smv.keys : ui.held) >> w & 1u))
                step_key_up(w, smc.pressed);
        }
        return;
    }
    if (lst.open || ui.ask || ui.card || (ui.held && (!ui.smc_page || n < SMC_STEP0)) || ui.chordmode)
        return;
    if (n < SMC_TRACK0 + NTRK) {
        track_select(n - SMC_TRACK0);
        return;
    }
#if LOOM_SKETCH
    if (n < SMC_TRACK0 + 12) {
        int lane = n - SMC_TRACK0 - NTRK;
        if (clip_comparing()) clip_compare_key(-1, lane);
        else {
            track_select(AUX_CLIPS);
            clip_select(lane);
        }
        return;
    }
#endif
    if (mixing && n >= SMC_STEP0) {
        int i = n - SMC_STEP0;
        if (i & 4) mix_toggle_solo(smc_strip(i));
        else mix_toggle_mute(smc_strip(i));
        return;
    }
    if (clip_comparing() || (!clips_page() && !step_editable()))
        return;
    int len = seek_len(t);
    if (n >= SMC_TRACK0 + 12 && n < SMC_SOUND0) {
        /* Amber 13/14: previous/next, 15: freeze the visible page, 16: follow. */
        int d = n == SMC_TRACK0 + 12 ? -1 : n == SMC_TRACK0 + 13 ? 1 : 0;
        int lock = n != SMC_TRACK0 + 15, last = (len - 1) / 16;
#if LOOM_SKETCH
        if (clips_page()) {
            smc.clip_locked = lock;
            int pos = lock ? -1 : clip_marker();
            clips.page = (uint8_t)clampi(pos < 0 ? clips.page + d : pos / 16, 0, last);
            return;
        }
#endif
        smc.bar = (uint8_t)clampi(smc_bar(t, len, 1) + d, 0, last);
        smc.locked = lock;
        smc.view = ~0u;
    } else if (n >= SMC_STEP0) {
        int w = n - SMC_STEP0, b = smc_bar(t, len, 1), s = 16 * b + w;
        if (s >= len)
            return;
        if (smc.pause) {
            smc.resume_on_up = 0;
            scrub_pick(s, 1);
            return;
        }
#if LOOM_SKETCH
        if (clips_page()) {                      /* never edit the fallback instrument */
            clip_pad_toggle(s);
            return;
        }
#endif
        if (!steps_page(ui.page)) {              /* other pages own their knobs and held keys */
            step_toggle_at(s, vel);
            return;
        }
        if (!ui.held) {
            ui.smc_page = (uint8_t)(b + 1);
            smc.target = step_surface(t);
            smc.pressed = plat_ms();             /* only a single key can become a tap */
        } else if (smv.keys || (ui.held >> w & 1u))
            return;
        ui.btn_used |= ui.btn;
        step_key_down(w, vel);
    }
}
#ifdef APP_BLE_SYSEX_MAX
static int smc_relay_frame(const uint8_t *p, uint32_t n)
{
    if (n < 7 || p[0] != 0x7d || p[1] != 0x46 || p[2] != 0x4c || p[3] != 80) return 0;
    uint32_t epoch = plat_ble_sysex_session();
    if (!epoch || kids_mode || (btdev_ready() && s_eq(btdev_name(), "SMC-PAD"))) return 1;
    uint32_t id = p[4] | (uint32_t)p[5] << 7 | (uint32_t)p[6] << 14;
    if (!id) return 1;
    smc_link_poll();
    if (n == 8 && p[7] == 1) {
        if (smc_relay.epoch && smc_relay.id != id) {
            smc_relay.epoch = 0;
            smc_link_poll();
        }
        smc_relay.id = id;
        smc_relay.epoch = epoch;
        smc_relay.renewed = plat_ms();
        smc_link_poll();
        smc_relay_send(0);
    } else if (smc_relay.epoch == epoch && smc_relay.id == id) {
        if (n == 8 && !p[7]) {
            smc_relay.epoch = 0;
            smc_link_poll();
        } else if (n == 10 && p[8] < 128 && p[9] < 128 && (p[7] == 0x0f || p[7] == 0x1f)) {
            int note = p[8], vel = p[7] == 0x1f ? p[9] : 0;
            uint32_t *held = &smc_relay.held[note >> 5], bit = 1u << (note & 31);
            if (!vel && !(*held & bit)) return 1;
            *held = vel ? *held | bit : *held & ~bit;
            cq_put(C_RELAY_NOTE, (uint32_t)note, 0, (uint32_t)vel);
            key_midi(15, note, vel != 0, vel);
        } else if (n == 10 && p[9] < 128 &&
                   (((p[7] == 0x10 || p[7] == 0) && p[8] >= SMC_TRACK0 && p[8] < SMC_STEP0 + 16) ||
                    (p[7] == 0x3f && p[8] >= 112 && p[8] <= 118))) {
            smc_key((uint32_t)(p[7] | 0x80u) << 8 | (uint32_t)p[8] << 16 | (uint32_t)p[9] << 24);
        }
    }
    return 1;
}
#endif

#ifdef PLAT_HOST
static int smc_test_room = -1; /* simulate backpressure on the direct link */
#endif
static uint32_t smc_room(void)
{
#ifdef APP_BLE_SYSEX_MAX
    if (smc_link == 2) {
        /* Each feedback frame costs four slots. Leave 32 free for Sketchbook traffic. */
        uint32_t room = plat_ble_sysex_room();
        return room > 32u ? 8u + (room - 32u) / 4u : 0u;
    }
#endif
#ifdef PLAT_HOST
    if (smc_test_room >= 0) return (uint32_t)smc_test_room;
#endif
    return plat_midi_out_room(TO_BLE_DEV);
}

static int smc_send(uint32_t pkt)
{
#ifdef APP_BLE_SYSEX_MAX
    if (smc_link == 2) return smc_relay_send(pkt);
#endif
    plat_midi_send(pkt, TO_BLE_DEV);
    return 1;
}

/* Direct BLE only. Keep a whole SysEx together across audio ticks, with
 * eight slots left for notes. CIN 4 continues, CIN 5/6/7 finish. */
static int smc_frame(uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t lock = plat_lock();
    int ok = smc_room() >= (c ? 12u : 10u);
    if (ok) {
        plat_midi_send(a, TO_BLE_DEV);
        plat_midi_send(b, TO_BLE_DEV);
        if (c) {
            plat_midi_send(c, TO_BLE_DEV);
            plat_midi_send(0xf705u, TO_BLE_DEV);
        }
    }
    plat_unlock(lock);
    return ok;
}

static int smc_color(int i, int level, int mixer)
{
    /* Pocket components are squared on the pad. Match legacy orange,
     * violet and dim cyan, preserving a visible floor for soft hits. */
    uint32_t white = 39u + (uint32_t)level * 88u / 127u;
    uint32_t rgb = level == 126 ? 0x00407fu : level == 125 ? 0x7f005au :
                   level ? white * 65793u /* repeat the byte across RGB */ : i < smc.width ? 0x2d2d00u : 0;
    if (mixer) rgb = (uint32_t)level << ((i & 4) ? 8 : 0);
    return smc_frame(0x507df004u, 0x065004u | (uint32_t)(i+1) << 24, rgb << 8 | 4u);
}

/* Negotiated direct light stream. One MIDI event per change, eight slots
 * reserved for music. The controller owns the fades and preview timeouts. */
static int smc_cc(unsigned cc, unsigned value)
{
    return smc_room() > 8 && smc_send(0xbf0bu | cc << 16 | (value & 127u) << 24);
}

static void smc_paint(void)
{
    if (!smc_link)
        return;
    if (!kids_mode)
        smc_check_hold();
    uint32_t now = plat_ms();
    if ((smc_rgb == RGB_WAIT || smc_rgb == RGB_PREFIX) && now - smc.probed >= 1000u)
        smc_rgb = RGB_LEGACY; /* no more probes until reconnect */
    if (smc_link == 1 && !kids_mode && smc_rgb == RGB_IDLE) {
        smc.probed = now;
        smc_rgb = RGB_WAIT;
        if (!smc_cc(99, 3) || !smc_frame(0x017df004u, 0xf74206u, 0)) smc_rgb = RGB_IDLE;
    }
    int mixer = smc_mix();
    int live = smc_link == 1 && smc_rgb == RGB_LIVE;
    int bank = mixer ? 2 : steps_page(ui.page) || clips_page();
    if (mixer && smc.seq_bank_sent != 2) memset(smc.position, 0, sizeof smc.position);
    if (!bank) smc.seq_bank_sent = 0;
    else if (!kids_mode && smc.seq_bank_sent != bank && smc_room() > 8 && smc_send(0x036ebf0bu)) {
        /* Private pad feedback: channel 16, CC 110, value 3 = bank D. */
        smc.seq_bank_sent = (uint8_t)bank;
        smc.invalid = 0xffff;
    }
    uint32_t view = 0;
    uint16_t on = 0, marker = 0, tails = 0;
    uint8_t velocity[16] = {0};
    /* A track without a pattern still owns its Amber pad. MOD has no pad (sel_trk falls back to T1). */
    uint8_t track = proj.trk_sel < NTRK ? proj.trk_sel + 1 : 0;
    uint8_t width = 0;
    int pos = -1;
    if (kids_mode) {
        view = 0xfffffffeu;
        width = 16;
        track = 0;
        on = kids_lights();
    } else if (mixer) {
        view = 0xfffffffdu;
        width = 16;
        /* Retain short hits between BLE refreshes without streaming every meter frame. */
        if (smc.view != view) memset(smc.peak, 0, sizeof smc.peak);
        for (int t = 0; t < NTRK; t++) {
            unsigned a = ui_peak[t] >> 7;
            if (a > smc.peak[t]) smc.peak[t] = a > 124 ? 124 : a;
        }
        if (smc.view != view || now - smc.sampled >= (live ? 60u : 125u)) {
            smc.sampled = now;
            memcpy(smc.meter, smc.peak, NTRK);
            memset(smc.peak, 0, NTRK);
        }
#if LOOM_SKETCH
    } else if (clips_page()) {
        int scene = cur_scene(), first = 16 * clips.page;
        const uint8_t *row = clip_row(scene, 0);
        clip_grid_t grid = clip_grid(scene, row);
        /* Only C1–C4 have Amber shortcuts. Magenta selects all eleven. */
        track = clips.slot < 12 - NTRK ? NTRK + 1 + clips.slot : 0;
        view = step_surface(AUX_CLIPS) | clips.page;
        width = (uint8_t)clampi(clip_len(row, clips.slot) - first, 0, 16);
        pos = clip_marker() - first;
        on = grid.starts;
        tails = grid.span & ~grid.past;
        memset(velocity, 127, sizeof velocity);
#endif
    } else if (step_editable()) {
        int t = sel_trk(), len = shown_len(t), b = smc_bar(t, len, 0), first = 16 * b;
        width = (uint8_t)clampi(len - first, 0, 16);
        pos = step_marker(t) - first;
        view = step_surface(t) | (uint32_t)b;
        step_lights(t, first, len, &on, &tails, velocity);
        if (live && ui.held && smc_edit >= 3) {
            for (int i = 0; i < width; ++i) if (on >> i & 1u) {
                const step_t *st = pst(tpat(t), first+i);
                if (smc_edit == 4) {
                    hit_t h;
                    hit_view(t, first+i, &h);
                    velocity[i] = !h.cond ? 100 : h.cond >= COND_AB ? 101 : h.cond;
                } else if (smc_edit == 5) velocity[i] = 13 + st->nudge;
                else velocity[i] = clampi(st->len ? st->len : (tpat(t)->nlen + 24) / 25, 1, 124);
            }
        }
    }
    if (pos >= 0 && pos < width)
        marker = (uint16_t)(1u << pos);
    /* Bank changes are local to the pad: reassert the view even if it was hidden when we
     * last sent it. On edits send only changed bits. Leave queue headroom for musical MIDI. */
    uint8_t transport = (playing() ? 1 : 0) | ((seq.rec || seq.rec_wait || ui.rec_armed) ? 2 : 0);
    int rgb = smc_link == 1 && smc_rgb == RGB_READY && !kids_mode && (mixer || steps_page(ui.page)) && width;
    if (smc.rgb != rgb) {
        if (!rgb && !smc_frame(0x507df004u, 0xf7075007u, 0)) return;
        smc.rgb = (uint8_t)rgb;
        smc.invalid = 0xffff;
    }
    int mode = live && !kids_mode && width ? mixer ? 1 : steps_page(ui.page) ?
        (ui.held && smc_edit ? smc_edit : 2) : 0 : 0;
    if (smc.view != view || smc.width != width || smc.track != track || now - smc.refreshed >= 1000u) {
        if (smc_room() < (kids_mode ? 13u : 12u)) return;
        /* Select Cyan once per game refresh, including the first frame after reconnect. */
        if (kids_mode && !smc_send(0x036ebf0bu)) return;
        if (!smc_send(0x006fbf0bu | (uint32_t)width << 24) ||
            !smc_send(0x016dbf0bu) || /* identify native button protocol */
            (smc_link == 1 && !smc_send(0x006abf0bu | (uint32_t)mixer << 24)) ||
            !smc_send(0x006cbf0bu | (uint32_t)track << 24)) return; /* Amber selection */
        smc.transport = 0xff; /* resend state after the native-panel handshake */
        smc.width = width;
        smc.track = track;
        smc.view = view;
        smc.refreshed = now;
        if (!rgb) smc.invalid = 0xffff;
        if (live) { smc.keys = ~0u; smc.mode = 255; }
    }
    if (smc.transport != transport && smc_room() > 8 && smc_send(0x006bbf0bu | (uint32_t)transport << 24)) {
        smc.transport = transport;
    }
    if (live) {
        if (smc.mode != mode) {
            if (!smc_cc(96, mode)) return;
            smc.mode = mode;
            smc.marker = 255;
            smc.invalid = 0xffff;
        }
        if (!mixer || (smc.preview && smc_cc(smc.preview, smc.value))) smc.preview = 0;
        int mark = marker ? pos+1 : 0;
        if (mode && mark != smc.marker && smc_cc(97, mark)) smc.marker = mark;
        uint32_t keys = kids_mode ? 0 : tk_keys;
        for (int j=0; j<4; j++) {
            int shift = 7*j;
            uint32_t mask = 127u << shift;
            if (((keys ^ smc.keys) & mask) && smc_cc(102+j, keys >> shift))
                smc.keys ^= (smc.keys ^ keys) & mask;
        }
        if (smc_drums && smc_room() >= 10) {
            uint32_t lock = plat_lock();
            unsigned hits = smc_drums;
            smc_drums = 0;
            plat_unlock(lock);
            if (!kids_mode && eng_hit_trk == sel_trk()) {
                if (hits & 127u) smc_cc(76, hits);
                if (hits >> 7) smc_cc(77, hits >> 7);
            }
        }
    }
    for (int i = 0; i < 16; i++) {
        uint16_t bit = 1u << i;
        int v = velocity[i];
        /* Reserve 125/126 for overlays; legacy full white remains 127. */
        uint8_t level = marker & bit ? 126 : on & bit ?
            (kids_mode || v == 127 ? 127 : 1 + (clampi(v, 1, 126) - 1) * 123 / 125) :
            tails & bit ? 125 : 0;
        if (mixer) {
            int t = smc_strip(i);
            int active = i & 4 ? ui.solo >> t & 1u : proj.mixm[t] == MIX_MUTE;
            level = active ? 127 : !rgb ? 0 : !(i & 4) && smc.meter[t] ? 64 : 30;
            if (mode) level = active ? 127 : i & 4 ? 0 : eng_amix[t] == MIX_MUTE ? 126 : smc.meter[t];
        }
        else if (mode) level = on & bit ? (v == 125 ? 124 : v) : tails & bit ? 125 : 0;
        if (rgb && i >= width) level = 128; /* distinguish dark from dim idle */
        if (!(smc.invalid & bit) && smc.sent[i] == level) continue;
        if (mode) {
            if (!smc_cc(60+i, level)) break;
        } else if (rgb) {
            if (!smc_color(i, level & 127, mixer)) break;
        } else if (smc_room() <= 8 || !smc_send(0x9009u | (uint32_t)(SMC_STEP0 + i) << 16 | (uint32_t)level << 24)) break;
        smc.sent[i] = level;
        smc.invalid &= ~bit;
    }
}
