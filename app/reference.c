/* SPDX-License-Identifier: MPL-2.0 */
/* HOME's optional USB reference. The phone owns the range and position; only
 * its MIDI transport starts or seeks the sequencer. Never saved in a track. */
enum { REF_UNLOAD, REF_STATUS, REF_PLAY, REF_RETRY, REF_SEEK, REF_START, REF_END,
       REF_TOGGLE_LOOP, REF_SET_LOOP, REF_ACK, REF_CAPTURE, REF_CAPTURE_ACK };
enum { REF_PLAYING = 1, REF_LOOP = 2, REF_TIMEOUT_MS = 1000 };  /* four missed heartbeats */
static struct {
    uint16_t total, bar, start, end;
    uint8_t flags, step;
} reference;
static uint32_t ref_link, ref_seen, ref_capture_link, ref_capture_seen;
static uint8_t ref_ack;

static int ref_send_to(uint32_t link, int op, int value)
{
    uint8_t b[] = {0xf0, 0x7d, 0x4c, 0x52, 1, (uint8_t)op, (uint8_t)value, 0xf7};
    return phone_send(link, b, sizeof b);
}
static int ref_send(int op, int value) { return ref_send_to(ref_link, op, value); }
/* A capture is not a loaded song. It neither adds a HOME page nor owns PLAY. */
static void ref_capture(uint32_t link)
{
    ref_capture_link = link;
    usb_audio_apply(link ? USB_PHONE_CAPTURE : proj.usb_full);
}
static void ref_turn(int op, int delta) { ref_send(op, 64 + clampi(delta, -64, 63)); }
static void ref_close(void)
{
    if (!ref_link) return;
    /* Continue can precede the next playing status. Don't let the sequencer
     * fall back to internal time if the cable goes before the phone's Stop. */
    if ((reference.flags & REF_PLAYING) || (seq.ext_src == TO_USB && (playing() || seq.req_start || seq.req_cont)))
        engine_transport(0);
    ref_link = 0;
    if (ui.page == P_REFERENCE) {
        ui.page = P_SONG;
        ui.touched = -1;
    }
}
static void ref_poll(void)
{
    if (ref_capture_link && (ref_capture_link != phone_link() || plat_ms() - ref_capture_seen >= REF_TIMEOUT_MS))
        ref_capture(0);
    if (!ref_link) return;
    if (ref_link != phone_link() || plat_ms() - ref_seen >= REF_TIMEOUT_MS)
        ref_close();
    else if (!ref_ack)
        ref_ack = (uint8_t)ref_send(REF_ACK, 64);
}
static unsigned ref_bar(const uint8_t *p) { return p[0] | p[1] << 7; }
static int ref_frame(const uint8_t *p, uint32_t n)    /* USB only, without F0 and F7 */
{
    if (n < 5 || p[0] != 0x7d || p[1] != 0x4c || p[2] != 0x52 || p[3] != 1) return 0;
    if (n == 6 && p[4] == REF_CAPTURE && p[5] < 128) {
        /* Zero releases. Echo the take token only after applying loopback. */
        ref_capture(p[5] ? phone_link() : 0);
        ref_capture_seen = plat_ms();
        if (ref_capture_link) ref_send_to(ref_capture_link, REF_CAPTURE_ACK, p[5]);
        return 1;
    }
    if (n == 5 && p[4] == REF_UNLOAD) ref_close();
    if (n != 15 || p[4] != REF_STATUS || p[5] > 3 || p[14] > 15) return 1;
    unsigned total = ref_bar(p + 6), bar = ref_bar(p + 8), start = ref_bar(p + 10), end = ref_bar(p + 12);
    if (total > 1024 || !bar || bar > total || !start || start > end || end > total) return 1;
    uint32_t link = phone_link();
    if (!link) return 1;
    if (ref_link != link) {
        ref_close();
        ref_link = link;
        ref_ack = 0;
    }
    reference.total = (uint16_t)total;
    reference.bar = (uint16_t)bar;
    reference.start = (uint16_t)start;
    reference.end = (uint16_t)end;
    reference.flags = p[5];
    reference.step = p[14];
    ref_seen = plat_ms();
    ref_poll();
    return 1;
}
