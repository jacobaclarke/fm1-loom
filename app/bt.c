/* SPDX-License-Identifier: MPL-2.0 */
/* LOOM-8's Bluetooth MIDI settings and device labels. The MIDI preference persists across projects and
 * restarts. The device picker uses fm1-base's lib/btdev.h. Included by pages.c after its string helpers. */

#define BT_MIDI_OFF 128u                             /* proj.rsv[2]: Bluetooth MIDI off (no advertising, no links) */
static uint32_t midi_search_started;
static uint8_t midi_boot_search;
#define BT_ROWS 8                                    /* the devices the MIDI picker shows */

#if !FM1B_BLE_CENTRAL
/* A diagnostics build without Bluetooth has no remembered MIDI peer. */
static int plat_ble_last_match(int i) { (void)i; return 0; }
static void plat_ble_keep_last(void) {}
#endif

static struct {
    uint8_t midi;                                    /* Bluetooth MIDI on, as the player set it */
    uint8_t boot;                                    /* apply saved settings once the radio is up */
    uint32_t t0;                                     /* when the list opened ("none found yet" after 8 s) */
    int32_t pin;                                     /* the pairing code said last (-1 none) */
} bt;
static char bt_nm[BT_ROWS][21];                       /* the list's device names (its rows point here) */

#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static int sim_passkey = -1;                         /* the script's "passkey N" (host.c): a pairing waiting */
#define BT_PASSKEY() sim_passkey
#else
#define BT_PASSKEY() plat_ble_passkey()
#endif

/* Connected, connecting, or idle. A computer's link leaves no room for a controller. */
static void bt_dev_text(char *t, const char *idle, const char *off)
{
    int d = plat_ble_device();
    *t = 0;
    if (!bt.midi) s_cat(t, off);
    else if (d == BLE_DEV_READY) s_cat(t, btdev_name());
    else if (d == BLE_DEV_CONNECTING || d == BLE_DEV_SEARCHING) bpe_cat(t, S_CONNECTING);
    else if (plat_ble_linked()) bpe_cat(t, S_COMPUTER_CONNECTED);
    else s_cat(t, idle);
}

static void bt_keep(void)
{
    proj.rsv[2] = (uint8_t)(bt.midi ? proj.rsv[2] & ~BT_MIDI_OFF : proj.rsv[2] | BT_MIDI_OFF);
}
