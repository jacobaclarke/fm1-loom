/* SPDX-License-Identifier: MPL-2.0 */
/* The factory bank has upstream's 17 rows. Private saves of format 168 (PROJ_FORMAT_STEINWAY)
 * were written with an 18th factory row, Steinway B at 17, and the 32 user slots at 18..49.
 * Move their references back: user slots down by one, Steinway B to the factory piano.
 * Translate references only, never sample data or empty locks.
 * Included by project.c and the offline exporter (tools/upstream_slot.c). */
#include "dsp/drumline.h"
#include "dsp/sample.h"
_Static_assert(SMP_NFROWS == 17 && SMP_NUSER == 32, "review the format 168 sample mapping");

#define PROJ_FORMAT_STEINWAY 168u          /* private saves with Steinway B at factory row 17 */
#define STEINWAY_ROW 17u
#define STEINWAY_PIANO 5u                  /* the factory piano (tools/gen_samples.py) */
#define STEINWAY_TOP (STEINWAY_ROW + SMP_NUSER)   /* user sample 32 then: one past today's last row */
#define SK_ROWS17 0x80u                    /* Sketchbook's wire, rsv[RSV_SCENES]: rows numbered as today */

/* is knob k of a track with parameters p a sample row? */
static int sample_knob(const uint8_t *p, int k)
{
    int e = p[TP_ENGINE];
    if (e == EG_SAMPLE || e == EG_TULLE || e == EG_SLICE)
        return k == TP_E1;
    if (e == EG_DRUMLINE)
        for (int j = 0; j < NDRUM; ++j)
            if (k == TP_DRUM(j, DP_K1))
                return p[TP_DRUM(j, DP_MODEL)] == DM_SAMPLE;
    return 0;
}

static void sample_index(uint8_t *v)
{
    if (*v == STEINWAY_ROW) *v = STEINWAY_PIANO;
    else if (*v > STEINWAY_ROW && *v <= STEINWAY_ROW + SMP_NUSER) *v -= 1;
}

/* tracks: the tracks' own values too (settings_valid does them for format 168 before it clamps the knobs);
 * music: the step locks and MOD pages (0: none) */
static void project_samples(settings_t *s, patterns_t *music, int tracks)
{
    for (int t = 0; t < NTRK; ++t) {
        uint8_t *p = s->trk[t].par;
        int kit = p[TP_ENGINE] == EG_DRUMLINE;
        if (!kit && p[TP_ENGINE] != EG_SAMPLE && p[TP_ENGINE] != EG_TULLE && p[TP_ENGINE] != EG_SLICE)
            continue;
        for (int k = 0; k < (kit ? NDRUM : 1); ++k) {
            if (kit && p[TP_DRUM(k, DP_MODEL)] != DM_SAMPLE) continue;
            int param = kit ? TP_DRUM(k, DP_K1) : TP_E1;
            if (tracks) sample_index(&p[param]);
            for (int i = 0; music && i < NLANE; ++i) {
                lane_t *l = &music->lane[i];
                if (!l->used || l->param != param || (l->trk != t && l->trk != LANE_MOD + t)) continue;
                for (int j = 0; j < PAGE_STEPS; ++j)
                    sample_index(&l->val[j]);
            }
        }
    }
}
