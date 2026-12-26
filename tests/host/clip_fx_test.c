/* SPDX-License-Identifier: MPL-2.0
 * After ./build.sh --host, see clip_fx_test.sh. Exercise the real render, not a model of the master. */
#define main simulator_main
#include "../../base/host/plat_host.c"
#undef main
#include <assert.h>

static int32_t stereo[2 * APP_BLOCK], monitor[2 * APP_BLOCK];
static void render_blocks(int n)
{
    while (n--) {
        usb_play_at = usb_play_frames = 0;
        sim_render(monitor);
        assert(usb_play_frames == APP_BLOCK);
    }
}
static void check_monitor(int left, int right)
{
    for (unsigned i = 0; i < APP_BLOCK; ++i) {
        if (abs(monitor[2 * i] - left) >= 8 || abs(monitor[2 * i + 1] - right) >= 8) {
            fprintf(stderr, "frame %u: got %d/%d, expected %d/%d\n", i,
                    monitor[2 * i], monitor[2 * i + 1], left, right);
            exit(1);
        }
    }
}
int main(void)
{
    plat_host_dir = ".";
    boot();
    master = 4096;
    engine_master(MS_COMP, 0); /* neutral gain */
    assert(!eng_clip_fx && FM1B_UAC_CH == 10);
    for (unsigned i = 0; i < APP_BLOCK; ++i) {
        stereo[2 * i] = 262144;
        stereo[2 * i + 1] = -131072;
    }
    usb_play_buf = stereo;
    usb_play_n = APP_BLOCK;
    plat_usb_play_gain(2048);
    render_blocks(32);
    check_monitor(131072, -65536);
    engine_clip_fx(1);
    render_blocks(32);
    check_monitor(131072, -65536);    /* no dry duplicate, stereo and playback trim preserved */
    master = 2048;
    render_blocks(32);
    check_monitor(32768, -16384);
    plat_usb_audio_full(1);
    render_blocks(32);
    check_monitor(32768, -16384);     /* MASTER applied only once in either mode */
    master = 4096;
    plat_usb_audio_full(0);
    engine_master(MS_LEVEL, 50);
    render_blocks(64);
    check_monitor(32768, -16384);     /* master level is quadratic */
    plat_usb_play_gain(0);
    render_blocks(1);
    check_monitor(0, 0);
    plat_usb_play_gain(2048);
    render_blocks(64);
    check_monitor(32768, -16384);

    /* Generate echoes in the real master slot, then interrupt a second pulse with a
     * recording. Both the lookahead and pooled delay must be clean from frame zero. */
    engine_master(MS_CTYPE, EF_DELAY);
    engine_master(MS_CAMT, EFX[EF_DELAY].def[0]);
    engine_master(MS_CTONE, EFX[EF_DELAY].def[1]);
    engine_master(MS_CK3, EFX[EF_DELAY].def[2]);
    engine_master(MS_CMIX, 64);
    memset(stereo, 0, sizeof stereo);
    render_blocks(96);
    assert(engine_master_room());
    stereo[0] = 2097152;
    render_blocks(1);
    stereo[0] = 0;
    render_blocks(16);
    int echo = 0;
    for (int b = 0; b < 160; ++b) {
        render_blocks(1);
        for (unsigned i = 0; i < 2 * APP_BLOCK; ++i)
            echo |= monitor[i];
    }
    assert(echo);
    for (unsigned i = 0; i < APP_BLOCK; ++i) {
        stereo[2 * i] = 262144;
        stereo[2 * i + 1] = -131072;
    }
    render_blocks(1);
    usb_rec_f = tmpfile();
    assert(usb_rec_f);
    for (int b = 0; b < 176; ++b) {
        render_blocks(1);
        check_monitor(131072, -65536);
        for (unsigned i = 0; i < APP_BLOCK; ++i)
            for (int c = 0; c < 10; ++c)
                assert(!usb_ch[i][c]);
    }
    assert(eng_clip_fx && ftell(usb_rec_f) == (long)(176 * sizeof usb_ch));
    engine_key(1, 48, 1, 100);                 /* T2's sub (T1 is the kit) */
    int track = 0;
    for (int b = 0; b < 24; ++b) {
        render_blocks(1);
        for (unsigned i = 0; i < APP_BLOCK; ++i) {
            track |= usb_ch[i][3];
            for (int c = 4; c < 10; ++c)
                assert(!usb_ch[i][c]);
        }
    }
    assert(track);
    /* Check the recorder wrote the ten-channel tap, not the two-channel monitor. */
    int16_t frame[10];
    rewind(usb_rec_f);
    for (int b = 0; b < 176 * APP_BLOCK; ++b) {
        assert(fread(frame, sizeof frame, 1, usb_rec_f) == 1);
        for (int c = 0; c < 10; ++c)
            assert(!frame[c]);
    }
    fclose(usb_rec_f);
    usb_rec_f = 0;
    render_blocks(1);
    assert(clip_gain > 0);
    engine_clip_fx(0);
    render_blocks(1);
    assert(!clip_gain);
    puts("clip_fx: stereo gain, mute, master delay, tail-free capture, tracks and resume passed");
}
