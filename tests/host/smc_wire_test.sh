#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Supply the installed SMC-Pad Core source tree; no hardware or configuration access.
set -eu
pad=$(cd "${1:?usage: smc_wire_test.sh /path/to/smc-pad-core}" && pwd)
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
${CC:-cc} -std=c11 -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -include app/smc_ble_profile.h -I"$pad/include" tests/host/smc_wire_test.c \
    base/bt/ble/ble_midi.c "$pad/src/ble_midi.c" "$pad/src/midi_dispatcher.c" -o "$tmp/test"
"$tmp/test"
