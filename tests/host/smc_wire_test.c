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
}
