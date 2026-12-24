/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <stdint.h>

/* Legacy bank limits: zero-based slots, LFAV size before compression. */
#define FAVBANK_SLOTS 16
#define FAVBANK_MAX 4096
int favbank_valid(const uint8_t *p, unsigned n);
