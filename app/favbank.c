/* SPDX-License-Identifier: MPL-2.0 */
/* Existing pooled LFB1 banks remain part of backup and restore. Validate the
 * directory, lengths and packed record checksums, including legacy MOD entries,
 * without unpacking, editing, or migrating the records. */
#include "favbank.h"
enum { FB_HEAD = 4 + 2 * FAVBANK_SLOTS };
enum { FB_PREFIX = 24, FB_OVERHEAD = FB_PREFIX + 4 };

static unsigned favbank_len(const uint8_t *p) { return p[0] | (unsigned)p[1] << 8; }
static int favbank_record(const uint8_t *r, unsigned n)
{
    return r && n > FB_OVERHEAD && n <= FAVBANK_MAX && !memcmp(r, "LFAV\1", 5) &&
           r[5] >= 1 && r[5] <= 3 && favbank_len(r + 6) >= (r[5] == 3 ? 34 : 39) &&
           favbank_len(r + 6) <= FAVBANK_MAX && r[8] && hash_of(r, n - 4) == get32(r + n - 4);
}

int favbank_valid(const uint8_t *p, unsigned n)
{
    if (n < FB_HEAD || n > PLAT_STORE_MAX || memcmp(p, "LFB1", 4)) return 0;
    unsigned at = FB_HEAD;
    for (int i = 0; i < FAVBANK_SLOTS; i++) {
        unsigned len = favbank_len(p + 4 + 2*i);
        if (len > n - at || (len && !favbank_record(p + at, len))) return 0;
        at += len;
    }
    return at == n;
}
