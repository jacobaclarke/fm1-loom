/* SPDX-License-Identifier: MPL-2.0 */
#include <assert.h>
#include <stdio.h>
#include "../../base/bt/ble/ble_midi.h"
#include "ble_midi.h" /* SMC-Pad Core */
#include "midi_dispatcher.h"

static smc_midi_dispatcher_t pad;
static unsigned count;
static void led(uint8_t ch, uint8_t note, uint8_t vel, void *ctx)
{
    (void)ctx;
    assert(ch == 0 && note == 84 + count && vel == ((count & 1) ? 127 : 0));
    count++;
}
static void feed(uint8_t b, void *ctx) { (void)ctx; smc_midi_rx_feed_byte(&pad, b); }
static const uint8_t messages[] = {
    0xf0,0x7d,1,0x42,0xf7,
    0xf0,0x7d,0x50,0x50,6,1,127,0,0,0xf7,
    0xf0,0x7d,0x50,0x50,7,0xf7
};
static unsigned sx, off, clocks, reply_count;
static void check_sx(uint8_t b, void *ctx) {
    (void)ctx;
    assert(sx < sizeof messages && b == messages[sx++]);
}
static void check_off(uint8_t ch, uint8_t note, uint8_t vel, void *ctx) {
    (void)ctx;
    assert(ch == 0 && note == 84 && !vel);
    ++off;
}
static void clock_byte(uint8_t b, void *ctx) {
    (void)ctx;
    assert(b == 0xf8);
    ++clocks;
}
static void check_reply(void *ctx, uint32_t pkt, uint16_t ts) {
    (void)ctx; (void)ts;
    assert(pkt == (reply_count ? 0xf7014307u : 0x017df004u));
    ++reply_count;
}
static bool notify(const uint8_t *data, uint16_t len) {
    struct ble_midi_dec d = {0};
    return ble_midi_dec(&d, data, len, check_reply, NULL);
}
static void pocket_wire(void) {
    smc_ble_midi_t core;
    smc_ble_midi_init(&core, notify);
    smc_ble_midi_set_connected(&core, true);
    smc_ble_midi_set_subscribed(&core, true);
    smc_midi_set_host_callbacks(&pad, check_off, check_sx, NULL);
    pad.clock_cb = clock_byte;
    const uint32_t packets[] = {
        0x017df004,0xf74206,0x507df004,0x01065004,0xf80f,0x7f04,0xf705,
        0x548008,0x507df004,0xf7075007
    };
    const uint8_t reply[] = {0xf0,0x7d,1,0x43,1,0xf7};
    for (unsigned cap=6; cap<=36; ++cap) for (unsigned ts=0; ts<128; ++ts) {
        uint8_t buf[36];
        struct ble_midi_enc e = {0};
        sx = off = clocks = reply_count = 0;
        for (unsigned i=0; i<sizeof packets/sizeof packets[0];) {
            ble_midi_enc_begin(&e, buf, cap);
            while (i<sizeof packets/sizeof packets[0]) {
                int result = ble_midi_enc_add(&e, packets[i], ts+i);
                assert(result >= 0);
                if (!result) break;
                ++i;
            }
            assert(ble_midi_enc_len(&e));
            smc_ble_midi_parse_rx(buf, ble_midi_enc_len(&e), feed, NULL);
        }
        assert(sx == sizeof messages && clocks == 1 && off == 1);
        assert(smc_ble_midi_send_sysex(&core,reply,sizeof reply,ts));
        assert(reply_count == 2);
    }
    puts("Pocket wire: query/reply, RGB, clock, note-off and release passed");
}
int main(void)
{
    uint8_t buf[128];
    smc_midi_init(&pad, NULL);
    smc_midi_set_host_callbacks(&pad, led, NULL, NULL);
    for (unsigned cap = 20; cap <= 128; cap += 108) {
        for (unsigned ts = 0; ts < 8192; ++ts) {
            struct ble_midi_enc e = {0};
            count = 0;
            for (unsigned i = 0; i < 16;) {
                ble_midi_enc_begin(&e, buf, cap);
                while (i < 16) {
                    uint32_t pkt = 0x9009 | (84u + i) << 16 | ((i & 1u) ? 0x7f000000u : 0u);
                    if (!ble_midi_enc_add(&e, pkt, ts + i)) break;
                    i++;
                }
                assert(ble_midi_enc_len(&e));
                smc_ble_midi_parse_rx(buf, ble_midi_enc_len(&e), feed, NULL);
            }
            assert(count == 16);
        }
    }
    puts("SMC wire: 262144 ordered LED updates decoded");
    pocket_wire();
}
