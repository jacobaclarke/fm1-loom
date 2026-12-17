/* SPDX-License-Identifier: MPL-2.0 */
/* Selected-track step surface for the player's SMC-PAD Core profile. Part of midicc.c's
 * main loop. No second sequencer, project format change, synthetic held keys or MIDI thru. */
static struct {
    uint32_t view, refreshed;
    uint16_t sent, invalid;
    uint8_t locked, bar;
} smc;

static void smc_link_poll(void)
{
    int up = btdev_ready() && s_eq(btdev_name(), "SMC-PAD");
    if (up != smc_link) {
        smc.locked = 0;
        smc.view = ~0u;
        smc.invalid = 0xffff;
        smc_link = (uint8_t)up;
    }
}
static int smc_editable(void)
{
    return !mod_sel() && sel_trk() < NTRK && !pat_none(sel_trk());
}
static int smc_bar(int t)
{
    int b = smc.locked ? smc.bar : playing() ? shown_pos(t) / 16 : ui.bar;
    return clampi(b, 0, (shown_len(t) - 1) / 16);
}
/* Low nibble = page, upper bits = track/pattern/lane. Zero denotes no instrument. */
static uint32_t smc_surface(int t)
{
    return 0x80000000u | ((uint32_t)cur_scene() << 24) | ((uint32_t)cur_pat(t) << 16) |
           ((uint32_t)t << 12) | ((uint32_t)(is_drum(t) ? 1 + ui.dsound : 0) << 4);
}
static int smc_displayed_bar(int t)
{
    /* At the page boundary a tap belongs to the page we most recently painted, not the
     * next page the audio interrupt has just entered. Never reuse another lane's page. */
    if (!smc.locked && playing() && (smc.view & ~15u) == smc_surface(t))
        return clampi(smc.view & 15u, 0, (shown_len(t) - 1) / 16);
    return smc_bar(t);
}
static void smc_key(uint32_t pkt)
{
    int n = (pkt >> 16) & 127, t = sel_trk();
    if (!smc_link)
        return;
    if ((pkt >> 12 & 15u) == 8 || !(pkt >> 24)) {
        /* Core can restore its local idle colour on release; repaint even if the bit hasn't changed. */
        if (n >= SMC_STEP0)
            smc.invalid |= 1u << (n - SMC_STEP0);
        return;
    }
    if (lst.open || ui.ask || ui.card || ui.held || ui.chordmode)
        return;
    if (n < SMC_TRACK0 + NTRK) {
        track_select(n - SMC_TRACK0);
        return;
    }
    if (!smc_editable())
        return;
    if (n >= SMC_SOUND0 && n < SMC_SOUND0 + NDRUM && is_drum(t)) {
        ui.dsound = (uint8_t)(n - SMC_SOUND0);
        say("SOUND", DL_SOUND_NAME[ui.dsound]);
    } else if (n >= SMC_TRACK0 + 12 && n < SMC_SOUND0) {
        /* Amber 13/14: previous/next, 15: freeze the visible page, 16: follow. */
        int d = n == SMC_TRACK0 + 12 ? -1 : n == SMC_TRACK0 + 13 ? 1 : 0;
        smc.bar = (uint8_t)clampi(smc_displayed_bar(t) + d, 0, (shown_len(t) - 1) / 16);
        smc.locked = n != SMC_TRACK0 + 15;
        smc.view = ~0u;
    } else if (n >= SMC_STEP0) {
        int s = 16 * smc_displayed_bar(t) + n - SMC_STEP0;
        if (s < shown_len(t))
            step_toggle_at(s);
    }
}
static void smc_paint(void)
{
    if (!smc_link)
        return;
    uint32_t now = plat_ms(), view = 0;
    uint16_t on = 0;
    if (smc_editable()) {
        int t = sel_trk(), b = smc_bar(t), first = 16 * b, len = shown_len(t);
        view = smc_surface(t) | (uint32_t)b;
        const tpat_t *tp = tpat(t);
        for (int i = 0; i < 16 && first + i < len; i++)
            if (step_on(pst(tp, first + i), t))
                on |= 1u << i;
    }
    /* Bank changes are local to the pad: reassert the view even if it was hidden when we
     * last sent it. On edits send only changed bits. Leave queue headroom for musical MIDI. */
    if (smc.view != view || now - smc.refreshed >= 1000u) {
        smc.view = view;
        smc.refreshed = now;
        smc.invalid = 0xffff;
    }
    uint16_t todo = smc.invalid | (smc.sent ^ on);
    for (int i = 0; todo && i < 16; i++) {
        uint16_t bit = 1u << i;
        if (!(todo & bit)) continue;
        if (plat_midi_out_room(TO_BLE_DEV) <= 8) break;
        /* Normal Core mode consumes note feedback for the visible bank, not arbitrary CCs. */
        plat_midi_send(0x9009u | (uint32_t)(SMC_STEP0 + i) << 16 | (on & bit ? 0x7f000000u : 0u), TO_BLE_DEV);
        smc.sent = (smc.sent & ~bit) | (on & bit);
        smc.invalid &= ~bit;
        todo &= ~bit;
    }
}
