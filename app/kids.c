/* SPDX-License-Identifier: MPL-2.0 */
/* Part of app.c. The game owns the two input drains and the lights, never a project track. */
#define KIDS_HOLD_MS 3000u
#define KIDS_GLOW_MS 850u

#ifdef PLAT_HOST
static uint32_t panel_buttons(void) { return plat_buttons(); }
/* The simulator doesn't run the radio stack. Keep its switch in simulated device flash. */
static int plat_panel_locked(void)
{
    uint8_t on;
    return plat_store_load(OBJ_BLE, &on, 1) == 1 && on == 1;
}
static int plat_panel_lock(int on)
{
    uint8_t flag = (uint8_t)on;
    return plat_store_save(OBJ_BLE, &flag, 1);
}
#elif !FM1B_BLE_OWN
/* No device settings record in the radio-free developer build. */
static int plat_panel_locked(void) { return 0; }
static int plat_panel_lock(int on) { (void)on; return -1; }
#endif

static struct {
    uint32_t since, glow, board;
    uint16_t remaining;                         /* bit i = white key i = Cyan pad i */
    uint8_t holding, latched, leaving, redraw, error, preset;
} kids;

/* Zero remaining is the celebration. No separate win flag or pad-only targets. */
static uint16_t kids_lights(void) { return kids.remaining ? kids.remaining : 0xffffu; }

static void kids_board(void)
{
    /* The odd stride visits all 16 positions. Joining or losing a pad never rerolls. */
    unsigned round = kids.board, count = round < 5 ? 3 + round : 8;
    kids.remaining = 0;
    for (unsigned i = 0; i < count; i++)
        kids.remaining |= 1u << ((round * 3 + i * 5) % 16);
    smc.invalid = 0xffff;                       /* repair missed feedback, even for targets that stay bright */
    kids.redraw = 1;
    cq_put(C_KIDS, KIDS_READY, 60, 0);
}

static void kids_enter(void)
{
    kids_mode = 1;
    rec_off();
    ui.rec_armed = 0;
    scrub_clear();
    engine_transport(0);
    engine_panic();
    hear_stop();
    ui.btn = ui.btn_used = ui.card = 0;
    plat_lights_mid(0, 0);                       /* clear the editor's independent LED plane */
    smc.seq_bank_sent = smc.pause = 0;
    kids_hits = 0;
    ccq_r = ccq_w;
    kids.board = kids.error = kids.leaving = kids.preset = 0;
    lcd_fill(0, 0, 240, 240, K_BG);
    cq_put(C_KIDS, KIDS_CLEAR, 0, 0);
    kids_board();
}

static void kids_boot(void)
{
    memset(&kids, 0, sizeof kids);
    kids.latched = !!(plat_buttons() & KIDS_PAIR);  /* held through a restart is not a fresh hold */
    if (kids_mode)
        kids_enter();
}

/* A single long chord cannot toggle twice. Both buttons must come up before another
 * attempt. Check physical buttons, not SMC-emulated ones, and reject a mash. */
static void kids_chord(uint32_t btn, uint32_t now)
{
    if (!(btn & KIDS_PAIR))
        kids.latched = 0;
    if (btn != KIDS_PAIR || panel_buttons() != KIDS_PAIR || tk_keys || kids.latched || kids.leaving ||
        (!kids_mode && (ui.keys || ui.held || smc_buttons || ui.ask || lst.open || (ui.btn & ~KIDS_PAIR)))) {
        if ((btn & KIDS_PAIR) == KIDS_PAIR)
            kids.latched = 1;                    /* a mash needs a fresh two-button press */
        kids.holding = 0;
        return;
    }
    if (!kids.holding) {
        kids.since = now;
        kids.holding = 1;
    }
    if (now - kids.since < KIDS_HOLD_MS)
        return;
    kids.latched = 1;
    kids.holding = 0;
    if (plat_panel_lock(!kids_mode)) {
        if (kids_mode)
            kids.error = kids.redraw = 1;
        else
            say_no("KIDS MODE", "NOT SAVED");
    } else if (kids_mode) {
        kids.leaving = kids.redraw = 1;
        cq_put(C_KIDS, KIDS_CLEAR, 0, 0);
    } else
        kids_enter();
}

static void kids_draw(void)
{
    uint16_t lights = kids_lights();
    cv_begin(240, 60, K_BG);
    ui_t(120, 0, smc_link ? "KIDS MODE + SMC-PAD" : "KIDS MODE", FCAP(FT_LB, AL_C, CK_DIM, 24));
    ui_t(120, 24, kids.leaving ? "RELEASE KEYS" : kids.error ? "STILL LOCKED" :
         kids.remaining ? "TAP THE LIGHTS" : "WELL DONE!", FCAP(FT_L, AL_C, CK_TEXT, 36));
    cv_blit(0, 36);
    cv_begin(240, 60, K_BG);
    for (int i = 0; i < 16; i++)
        ui_r(10 + 14 * i, 4, 10, HRC(20, 3, lights >> i & 1u ? CK_TEXT : CK_PANEL2));
    if (kids.remaining) {
        char left[16];
        s_num_s(left, (uint32_t)__builtin_popcount(kids.remaining), " LEFT");
        ui_t(120, 36, left, FCAP(FT_LB, AL_C, CK_DIM, 24));
    }
    cv_blit(0, 116);
    char label[24];
    const smp_t *s = smp_get(kids_rows[kids.preset]);
    if (s && s->ck)
        s_cat2(label, "PRESETS: ", s->name);
    else
        s_num(label, "PRESETS: TONE ", kids.preset + 1);
    cv_begin(240, 32, K_BG);
    ui_t(120, 0, label, FCAP(FT_LB, AL_C, CK_TEXT, 32));
    cv_blit(0, 190);
    kids.redraw = 0;
}

static int kids_input(int frame)
{
    uint32_t now = plat_ms(), btn = plat_buttons();
    kids_chord(btn, now);
    if (!kids_mode)
        return 0;
    for (int i = 0; i < NE; i++) {
        int d = plat_enc(i);                     /* drain even on the unlock frame */
        if (i == EN_PRESET && d && !kids.leaving) {
            kids.preset = (kids.preset + d % KIDS_PRESETS + KIDS_PRESETS) % KIDS_PRESETS;
            kids.redraw = 1;
            cq_put(C_KIDS, KIDS_TAP, 60, kids.preset);    /* preview only; no track or game action */
        }
    }
    if (frame) {
        bt_poll();                               /* keep the usual connection/retry path alive */
        int linked = smc_link;
        smc_link_poll();
        if (linked != smc_link)
            kids.redraw = 1;
    }
    uint32_t irq = plat_lock();
    uint32_t keys = kids_hits;
    kids_hits = 0;
    plat_unlock(irq);
    uint16_t hits = 0;
    for (int i = 0; i < 16; i++)
        if (keys >> WHITE_K[i] & 1u)
            hits |= 1u << i;
    uint32_t pkt;
    while (engine_cc_take(&pkt)) {
        unsigned p = ((pkt >> 16) & 127u) - SMC_STEP0;
        if (!smc_link || (pkt & 255u) != SMC_UI || p >= 16)
            continue;
        uint16_t bit = (uint16_t)(1u << p);
        /* A nonzero Note On is a strike. Don't require a wireless Note Off before
         * accepting a later strike: the remaining mask already deduplicates taps. */
        if ((uint8_t)(pkt >> 8) == 0x90 && (pkt >> 24))
            hits |= bit;
        smc.invalid |= bit;                     /* override the pad's local hit and release colours */
    }
    hits &= kids.remaining;
    if (kids.leaving) {
        /* Don't strand an unlock on a lost wireless note-off. A late pad release
         * has no matching held step in the editor, so it can't edit the project. */
        if (!btn && !tk_keys) {
            smc.seq_bank_sent = 0;
            smc.view = ~0u;
            ui.act_t = now;
            ui_redraw();
            tk_predict();
            kids.leaving = kids_mode = 0;
        }
    } else if (!kids.remaining) {
        if (now - kids.glow >= KIDS_GLOW_MS) {
            kids.board++;
            kids_board();
        }
    } else if (hits) {
        static const uint8_t scale[] = {60, 62, 64, 67, 69, 72, 74, 76};
        kids.redraw = 1;
        kids.remaining &= ~hits;
        for (int i = 0; i < 16; i++)
            if (hits >> i & 1u)
                cq_put(C_KIDS, KIDS_TAP, scale[i % 8], kids.preset);
        if (!kids.remaining) {
            kids.glow = now;
            smc.invalid = 0xffff;
            cq_put(C_KIDS, KIDS_WIN, 72, 0);
        }
    }
    if (frame && kids_mode) {
        if (kids.redraw)
            kids_draw();
        uint32_t panel = 0;
        uint16_t lights = kids_lights();
        for (int i = 0; i < 16; i++)
            if (lights >> i & 1u)
                panel |= 1u << WHITE_K[i];
        loom_lights(0, kids.remaining ? panel : (1u << NKEYS) - 1u, 0, 0, 0);
        smc_paint();
    }
    return 1;
}
