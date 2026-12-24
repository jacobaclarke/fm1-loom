/* Upstream v40 has 17 factory rows. The fork inserts Steinway B before
 * the 32 user slots. Translate references, never sample data or empty locks.
 * Included by project.c and the offline exporter. */
#include "dsp/drumline.h"
#include "dsp/sample.h"
_Static_assert(SMP_NFROWS == 18 && SMP_NUSER == 32, "review upstream sample mapping");

static int sample_index(uint8_t *v, int delta)
{
    if (delta < 0 && *v == 17) return -1;  /* no Steinway B upstream */
    if (*v >= 17 && *v < 17 + SMP_NUSER + (delta < 0)) *v += delta;
    return 0;
}

static int project_samples(settings_t *s, patterns_t *music, int delta)
{
    for (int t = 0; t < NTRK; ++t) {
        uint8_t *p = s->trk[t].par;
        int kit = p[TP_ENGINE] == EG_DRUMLINE;
        if (!kit && p[TP_ENGINE] != EG_SAMPLE && p[TP_ENGINE] != EG_TULLE && p[TP_ENGINE] != EG_SLICE)
            continue;
        for (int k = 0; k < (kit ? NDRUM : 1); ++k) {
            if (kit && p[TP_DRUM(k, DP_MODEL)] != DM_SAMPLE) continue;
            int param = kit ? TP_DRUM(k, DP_K1) : TP_E1;
            if (sample_index(&p[param], delta)) return -1;
            for (int i = 0; i < NLANE; ++i) {
                lane_t *l = &music->lane[i];
                if (!l->used || l->param != param || (l->trk != t && l->trk != LANE_MOD + t)) continue;
                for (int j = 0; j < PAGE_STEPS; ++j)
                    if (sample_index(&l->val[j], delta)) return -1;
            }
        }
    }
    return 0;
}
