#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build/host
for sd in 0 1; do
    "${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -DPLAT_HOST -DFM1B_SD=$sd \
        -Iapp -Ibase/include -Ibase/lib/cards -Ibase/lib/fatfs -Iapp/build/gen \
        tests/host/favbank_test.c app/seq/favorite.c app/seq/pattern.c -o build/host/favbank_test
    build/host/favbank_test
done
