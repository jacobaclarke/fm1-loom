/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
/* Core's BLE receiver needs a status after an inline timestamp. In a batch of 16
 * Note Ons, running status makes it interpret timestamp bytes as new MIDI statuses.
 * Send explicit statuses (standard BLE-MIDI) from the FM-1. Incoming MIDI is unchanged. */
#define BLE_MIDI_RUNNING_STATUS 0
