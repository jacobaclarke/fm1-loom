/* SPDX-License-Identifier: MPL-2.0 */
/* Host-only helper for export_upstream.py. One settings object followed by
 * the joined pattern stream, in and out. Reuse the firmware codec and types.
 * Without arguments it refuses fork-only content. With --flatten it writes
 * upstream's nearest equivalent and names each change on stderr ("lost: ..."):
 * the caller keeps the original in a companion file. */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "app.h"
#include "lz.c"
#include "project_samples.h"

#define HEAD offsetof(settings_t, trk)
#define PREFIX offsetof(patterns_t, mod_time)
#define LANES offsetof(patterns_t, tcond)
#define PUBLIC (PREFIX + sizeof music.tcond)
#define CAP ((PROJ_NOBJ - 1) * (PLAT_STORE_MAX - 4) - 12)
static patterns_t music;
static settings_t settings;
_Static_assert(HEAD == 67 && PUBLIC == 71948 && LANES == 72132 && sizeof music == 72140 &&
               PROJ_FORMAT == 169 && TS_16 == 8, "review 68b855f interchange layout");

#define REQUIRE(ok, ...) do { if (!(ok)) { fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); exit(1); } } while (0)
static int flatten;
/* Fork-only content: refuse, or (flatten) name it and let the caller simplify. */
#include <stdarg.h>
static int lost_if(int bad, const char *fmt, ...)
{
    if (!bad) return 0;
    va_list ap;
    va_start(ap, fmt);
    if (flatten) fputs("lost: ", stderr);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    if (!flatten) exit(1);
    return 1;
}
#define LOST(ok, ...) lost_if(!(ok), __VA_ARGS__)

static const uint8_t *next, *end;
static int take(void *ctx)
{
    (void)ctx;
    return next == end ? -1 : *next++;
}
static void unpack(const uint8_t *data, size_t n, void *out, size_t len)
{
    lz_src_t src = {take, NULL};
    next = data;
    end = data + n;
    REQUIRE(!lz_decompress(&src, out, len) && next == end, "invalid compressed data or length");
}
static uint8_t packed[CAP];
static size_t used;
static int emit(void *ctx, const uint8_t *p, uint32_t n)
{
    (void)ctx;
    if (n > CAP - used) return -1;
    memcpy(packed + used, p, n);
    used += n;
    return 0;
}

/* upstream's nearest scale: the same step length, or the closer of its neighbours (TS_HALF..TS_16 are shared) */
static int public_scale(int sc)
{
    int best = TS_16;
    for (int t = TS_HALF; t <= TS_16; ++t)
        if (abs(scale_halves(t) - scale_halves(sc)) < abs(scale_halves(best) - scale_halves(sc))) best = t;
    return best;
}
/* an AUTO slot's bars: the longest track pattern its scene plays, rounded up to whole bars */
static int auto_bars(const scene_t *sc, int bar)
{
    int six = bar;
    for (int t = 0; t < NSEQT; ++t) {
        const tpat_t *tp = &music.pat[t][sc->pat[t] % NPATT];
        int n = (tp_len(tp) * scale_halves(TP_SC(tp)) + 1) / 2;
        if (n > six) six = n;
    }
    six = (six + bar - 1) / bar;
    return six > SONG_BARS ? SONG_BARS : six;
}

static void to_public(uint32_t len)
{
    modpat_t shared[NPATT] = {0};
    for (int p = 0; p < NPATT; ++p) {
        for (int t = 0; t < NSEQT; ++t) {
            tpat_t *tp = &music.pat[t][p];
            if (LOST(TP_SC(tp) <= TS_16, "track %d pattern %d: private scale", t+1, p+1))
                tp->scale = scale_pack((unsigned)public_scale(TP_SC(tp)), (tp->scale >> 4) & 3u);
        }
        if (LOST(music.mod[p].scale <= TS_16, "MOD pattern %d: private scale", p+1))
            music.mod[p].scale = (uint8_t)public_scale(music.mod[p].scale);
    }
    for (int i = 0; i < NSCENE; ++i)
        if (LOST(!music.scene[i].lead && !music.scene[i].trim, "scene %d: pickup or trim", i+1))
            music.scene[i].lead = music.scene[i].trim = 0;
    REQUIRE(music.song.len <= NSONG, "invalid song length");
    const int bar = METER_SIX[meter_of(music.song.meter)];
    for (int i = 0; i < music.song.len; ++i) {
        song_slot_t *sl = &music.song.slot[i];
        if (LOST(sl->rep && sl->rep <= SONG_BARS, "song slot %d: AUTO or fractional bar length", i+1))
            sl->rep = (uint8_t)(sl->rep == SONG_AUTO ? auto_bars(&music.scene[sl->scene % NSCENE], bar) : 1);
    }
    int clips = 0;
    for (int i = 0; i < NLANE; ++i) {
        lane_t *l = &music.lane[i];
        if (!l->used) continue;
        if (l->trk == LANE_CLIPS) {
            if (!clips++) LOST(0, "CLIPS data in lane %d", i+1);
            memset(l, 0, sizeof *l);
            continue;
        }
        REQUIRE(l->trk < NALLTRK || lane_is_mod(l) || lane_is_cuts(l), "unknown lane %d", i+1);
        if (!lane_is_mod(l) || lane_page(l) || len < LANES) continue;
        int p = lane_mod_pat(l);
        modpat_t m = music.mod_time[i];
        if (!m.scale) m = music.mod[p]; /* use original default, not a preceding lane */
        if (LOST(m.scale >= TS_1 && m.scale <= TS_16, "MOD lane %d: private scale", i+1))
            m.scale = (uint8_t)(m.scale > TS_16 ? public_scale(m.scale) : TS_1);
        /* flatten: the first lane's timing (in list order) wins */
        if (LOST(!shared[p].scale || !memcmp(&shared[p], &m, sizeof m), "MOD pattern %d: different lane timings", p+1))
            continue;
        shared[p] = m;
    }
    for (int p = 0; p < NPATT; ++p)
        if (shared[p].scale) music.mod[p] = shared[p];
    if (len == PUBLIC) return; /* original upstream, conditions already in place */
    /* An empty CLIPS bank preference isn't music; CLIPS rows were checked above. */
    music.song.ends &= (uint8_t)~SONG_CLIP_LEGACY;
    if (len == sizeof music) memcpy(music.mod_time, music.tcond, sizeof music.tcond);
    else memset(music.mod_time, 0, sizeof music.tcond);
    /* Editor preferences upstream has no place for; SYNC moves to upstream's place (rsv[9] high nibble). */
    if (flatten && ((settings.rsv[0] & 12u) || (settings.new_stock & 15u) || (settings.rsv[9] & HELP_CARDS_OFF) ||
                    settings.entry_mode == ENTRY_FIXED || (settings.fixed_vel && settings.fixed_vel != ENTRY_DEFAULT_VEL)))
        fputs("lost: fork preferences (CLIPS count-in, new-project template, help cards, step entry)\n", stderr);
    settings.rsv[0] &= ~12u; /* CLIPS count-in shares the upstream count-in nibble */
    settings.rsv[9] = (settings.rsv[9] & 15u) | (settings.new_stock & 0xf0u);
    settings.new_stock = 0; /* retired upstream swing byte */
    settings.entry_mode = settings.fixed_vel = 0; /* upstream name padding */
}

int main(int argc, char **argv)
{
    flatten = argc == 2 && !strcmp(argv[1], "--flatten");
    REQUIRE(argc == 1 || flatten, "usage: upstream_slot [--flatten] < slot > slot");
    uint32_t n, header[4];
    uint8_t tracks[PLAT_STORE_MAX], data[CAP];
    REQUIRE(fread(&settings, 1, HEAD, stdin) == HEAD && settings.magic == PROJ_MAGIC,
            "invalid settings (little-endian host required)");
    REQUIRE(settings.format == PROJ_FORMAT || settings.format == PROJ_FORMAT_STEINWAY || settings.format == 40 || settings.format == 39,
            "unsupported format %u; load and resave in the fork first", settings.format);
    REQUIRE(fread(&n, 4, 1, stdin) && n <= sizeof tracks - HEAD - 4 && fread(tracks, 1, n, stdin) == n,
            "invalid track length");
    unpack(tracks, n, (uint8_t *)&settings + HEAD, sizeof settings.trk + sizeof settings.mixm + sizeof settings.mixk);
    REQUIRE(settings.tempo_x10 >= 400 && settings.tempo_x10 <= 3000 && settings.scene < NSCENE,
            "invalid project tempo or scene");
    for (int i = 0; i < NALLTRK; ++i) {
        const uint8_t *p = settings.trk[i].par;
        REQUIRE(i < NTRK ? p[TP_ENGINE] < NENGINE : i == AUX_FX1 || i == AUX_FX2 ?
                p[TP_CTYPE] < NEF : p[TP_ENGINE] < NFXPICK, "invalid engine on track %d", i+1);
    }
    REQUIRE(fread(header, 4, 4, stdin) == 4 && header[0] == 2 && header[3] <= CAP &&
            fread(data, 1, header[3], stdin) == header[3] && getchar() == EOF, "invalid stream header or length");
    uint32_t len = header[1];
    REQUIRE((settings.format == 39 && len == PREFIX) || (settings.format == 40 && (len == PUBLIC || len == LANES)) ||
            (settings.format >= 40 && len == sizeof music), "inconsistent settings and pattern format");
    unpack(data, header[3], &music, len);
    REQUIRE(crc32(0, (uint8_t *)&music, len) == header[2], "pattern CRC mismatch");
    /* Private saves with Steinway B in the factory bank: its user samples one row later. */
    int steinway = settings.format == PROJ_FORMAT_STEINWAY || (settings.format <= 40 && len > PUBLIC);
    if (steinway) project_samples(&settings, &music, 1);
    to_public(len);
    if (len > PUBLIC || steinway) {
        lz_sink_t track_sink = {emit, NULL};
        REQUIRE(!lz_compress((uint8_t *)&settings + HEAD, sizeof settings.trk + sizeof settings.mixm + sizeof settings.mixk, &track_sink)
                && used <= sizeof tracks - HEAD - 4, "converted settings too large");
        n = used;
        memcpy(tracks, packed, n);
        used = 0;
    }
    settings.format = 40;
    lz_sink_t sink = {emit, NULL};
    REQUIRE(!lz_compress((uint8_t *)&music, PUBLIC, &sink), "public project exceeds six stream objects");
    header[1] = PUBLIC;
    header[2] = crc32(0, (uint8_t *)&music, PUBLIC);
    header[3] = used;
    REQUIRE(fwrite(&settings, 1, HEAD, stdout) == HEAD && fwrite(&n, 4, 1, stdout) &&
            fwrite(tracks, 1, n, stdout) == n && fwrite(header, 4, 4, stdout) == 4 &&
            fwrite(packed, 1, used, stdout) == used && !fflush(stdout), "write failed");
    return 0;
}
