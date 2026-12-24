#!/bin/sh
# Run from loom-8 after ./build.sh --host. Use the same DSP objects, no simulator commands added.
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cc -std=c99 -O2 -w -Ibase/bsp/chip -Ibase/bsp/boards/fm1 base/tests/uac_play_fx_test.c -o "$d/uac"
"$d/uac"
cc -std=c99 -O0 -ffp-contract=off -DPLAT_HOST -DFM1B_APP_END=0x97000 -DFM1B_UAC_CH=10 -DFM1B_CPU2=1 \
    -DFM1B_CACHE_RAM=2 -DFM1B_RES=1 -DFM1B_BACKUP=1 -DFM1B_BLE=1 -DFM1B_BLE_CENTRAL=1 \
    -Ibase/device -Ibase/include -Ibase/lib -Iapp -Iapp/build/gen \
    tests/host/clip_fx_test.c app/build/host/o2/*.o -lm -o "$d/clip_fx"
(cd "$d" && ./clip_fx)
