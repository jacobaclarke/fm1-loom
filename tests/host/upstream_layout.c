/* SPDX-License-Identifier: MPL-2.0 */
/* The layout app/web/backup/upstream.js hard-codes, as the firmware's headers define it, in JSON on stdout.
 * tests/host/upstream_web.mjs compiles this like tools/upstream_slot.c and compares it with upstream.js's LAYOUT,
 * so a struct or enum change can't silently desynchronize the web exporter from the Python one. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "project_samples.h"

static settings_t s;
static patterns_t m;

/* a bitfield's byte offset within its struct and its shift (GCC/Clang: low bits first) */
#define BITS(name, obj, field, width)                                                     \
    do {                                                                                  \
        memset(&obj, 0, sizeof obj);                                                      \
        obj.field = (1u << (width)) - 1u;                                                 \
        const unsigned char *b = (const unsigned char *)&obj;                             \
        size_t i = 0;                                                                     \
        while (!b[i]) i++;                                                                \
        int sh = 0;                                                                       \
        while (!(b[i] >> sh & 1)) sh++;                                                   \
        printf("  \"%s\": [%zu, %d, %d],\n", name, i, sh, width);                         \
    } while (0)
#define N(name, v) printf("  \"%s\": %ld,\n", name, (long)(v))

int main(void)
{
    scene_t sc;
    song_slot_t sl;
    printf("{\n");
    N("HEAD", offsetof(settings_t, trk));
    N("TRKLEN", sizeof s.trk + sizeof s.mixm + sizeof s.mixk);
    N("S_FORMAT", offsetof(settings_t, format));
    N("S_ENTRY_MODE", offsetof(settings_t, entry_mode));
    N("S_FIXED_VEL", offsetof(settings_t, fixed_vel));
    N("S_TEMPO", offsetof(settings_t, tempo_x10));
    N("S_NEW_STOCK", offsetof(settings_t, new_stock));
    N("S_SCENE", offsetof(settings_t, scene));
    N("S_RSV", offsetof(settings_t, rsv));
    N("TRK_SIZE", sizeof(trk_t));
    N("MUSIC", sizeof(patterns_t));
    N("P_PAT", offsetof(patterns_t, pat));
    N("TPAT_SIZE", sizeof(tpat_t));
    N("TP_NST", offsetof(tpat_t, nst));
    N("TP_SCALE", offsetof(tpat_t, scale));
    N("P_LANE", offsetof(patterns_t, lane));
    N("LANE_SIZE", sizeof(lane_t));
    N("L_USED", offsetof(lane_t, used));
    N("L_TRK", offsetof(lane_t, trk));
    N("L_PAT", offsetof(lane_t, pat));
    N("L_PARAM", offsetof(lane_t, param));
    N("L_VAL", offsetof(lane_t, val));
    N("P_SCENE", offsetof(patterns_t, scene));
    N("SCENE_SIZE", sizeof(scene_t));
    N("SC_PAT", offsetof(scene_t, pat));
    BITS("SC_LEAD", sc, lead, 5);
    BITS("SC_TRIM", sc, trim, 5);
    N("P_SONG", offsetof(patterns_t, song));
    N("SG_LEN", offsetof(song_t, len));
    N("SG_METER", offsetof(song_t, meter));
    N("SG_ENDS", offsetof(song_t, ends));
    N("SG_SLOT", offsetof(song_t, slot));
    N("SLOT_SIZE", sizeof(song_slot_t));
    BITS("SL_SCENE", sl, scene, 5);
    BITS("SL_REP", sl, rep, 7);
    N("P_MOD", offsetof(patterns_t, mod));
    N("MODPAT_SIZE", sizeof(modpat_t));
    N("P_MOD_TIME", offsetof(patterns_t, mod_time));
    N("P_TCOND", offsetof(patterns_t, tcond));
    N("TCOND_SIZE", sizeof m.tcond);
    N("NSEQT", NSEQT); N("NPATT", NPATT); N("NSCENE", NSCENE); N("NSONG", NSONG); N("NLANE", NLANE);
    N("NTRK", NTRK); N("NALLTRK", NALLTRK); N("NDRUM", NDRUM); N("PAGE_STEPS", PAGE_STEPS); N("PAT_STEPS", PAT_STEPS);
    N("NQUART", NQUART); N("SONG_BARS", SONG_BARS); N("SONG_AUTO", SONG_AUTO);
    N("LANE_CLIPS", LANE_CLIPS); N("LANE_MOD", LANE_MOD); N("MODT_MST", MODT_MST); N("LANE_CUTS", LANE_CUTS);
    N("LANE_CUT", LANE_CUT); N("SONG_CLIP_LEGACY", SONG_CLIP_LEGACY); N("HELP_CARDS_OFF", HELP_CARDS_OFF);
    N("ENTRY_FIXED", ENTRY_FIXED); N("ENTRY_DEFAULT_VEL", ENTRY_DEFAULT_VEL);
    N("TS_HALF", TS_HALF); N("TS_1", TS_1); N("TS_16", TS_16); N("NTS", NTS); N("MET_44", MET_44); N("NMETER", NMETER);
    N("TP_ENGINE", TP_ENGINE); N("TP_E1", TP_E1); N("TP_CTYPE", TP_CTYPE); N("DM_SAMPLE", DM_SAMPLE);
    N("TP_DRUM0", TP_DRUM(0, 0)); N("DP_N", TP_DRUM(1, 0) - TP_DRUM(0, 0)); N("DP_MODEL", DP_MODEL); N("DP_K1", DP_K1);
    N("EG_DRUMLINE", EG_DRUMLINE); N("EG_SAMPLE", EG_SAMPLE); N("EG_TULLE", EG_TULLE); N("EG_SLICE", EG_SLICE);
    N("NENGINE", NENGINE); N("NEF", NEF); N("NFXPICK", NFXPICK); N("AUX_FX1", AUX_FX1); N("AUX_FX2", AUX_FX2);
    N("PROJ_MAGIC", PROJ_MAGIC); N("PROJ_FORMAT", PROJ_FORMAT); N("PROJ_FORMAT_STEINWAY", PROJ_FORMAT_STEINWAY);
    N("STEINWAY_ROW", STEINWAY_ROW); N("STEINWAY_PIANO", STEINWAY_PIANO); N("SMP_NUSER", SMP_NUSER);
    N("PROJ_NOBJ", PROJ_NOBJ); N("STORE_MAX", PLAT_STORE_MAX);
    printf("  \"HALVES\": [");
    for (int i = 0; i < NTS; ++i) printf("%s%d", i ? ", " : "", scale_halves((unsigned)i));
    printf("],\n  \"METER_SIX\": [");
    for (int i = 0; i < NMETER; ++i) printf("%s%d", i ? ", " : "", METER_SIX[i]);
    printf("]\n}\n");
    return 0;
}
