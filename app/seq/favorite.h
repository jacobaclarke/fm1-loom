/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include "pattern.h"
#include <stddef.h>

/* V1 records. Caller owns the non-overlapping record buffer and selects
 * the appropriate instrument track (patterns_t itself does not know track engines).
 * Operate on a quiescent store: no concurrent editing or live recording. */
enum { FAV_OK, FAV_INVALID, FAV_FULL, FAV_OCCUPIED, FAV_TARGET };
#define FAV_NAME 16
/* A sizing call (out == NULL) also checks that the source can be encoded. */
int fav_encode(const patterns_t *p, int trk, int pat, const char *name,
               uint8_t *out, size_t cap, size_t *size);
/* Pure destination compatibility check for a whole page of lock/motion values.
 * Without a checker, parameter locks are refused. Euclid and pitch-class pool
 * are sequence data, not knob targets. Only a fresh destination may be used. */
typedef int (*fav_lock_ok)(void *ctx, unsigned param, const uint8_t values[PAGE_STEPS]);
int fav_restore(patterns_t *p, int trk, int pat, const uint8_t *record,
                size_t size, fav_lock_ok compatible, void *ctx);

/* Whole kit, keyed by drum number. Hit settings travel with the record.
 * The same empty-slot and lock policy requirements apply as for melodic. */
int fav_drum_encode(const patterns_t *p, int trk, int pat, const char *name,
                    uint8_t *out, size_t cap, size_t *size);
int fav_drum_restore(patterns_t *p, int trk, int pat, const uint8_t *record,
                     size_t size, fav_lock_ok compatible, void *ctx);
