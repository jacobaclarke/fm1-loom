/* SPDX-License-Identifier: MPL-2.0 */
/* Part of engine.c. Private one-shots: no track, note-offs, preset changes or new samples.
 * Reuse the normal command queue and the two mix buffers after the master has finished. */
enum { KIDS_TAP, KIDS_WIN, KIDS_READY, KIDS_CLEAR };
/* Factory rows (tools/gen_samples.py): Steinway B, strings, flute, piano, brass, bowl. */
static const uint8_t kids_rows[] = {SMP_TEXTURE + 1, 7, 9, 5, 8, SMP_TEXTURE};
enum { KIDS_PRESETS = sizeof kids_rows / sizeof kids_rows[0] };
typedef struct {
    int32_t pos;
    uint32_t age, length;
    float fr, inc;
    uint8_t row, tone;
} kids_voice_t;
static kids_voice_t kids_voices[4];
static uint8_t kids_next;

static void kids_note(uint32_t sound, uint32_t note, uint32_t preset)
{
    if (sound == KIDS_CLEAR) {
        for (int i = 0; i < 4; i++)
            kids_voices[i].length = 0;
        return;
    }
    kids_voice_t *v = &kids_voices[kids_next++ % 4];
    /* Each queued strike keeps its own sound, even if PRESETS turns before the next block. */
    v->row = sound == KIDS_TAP ? kids_rows[preset] : sound == KIDS_WIN ? SMP_TEXTURE : 5;
    const smp_t *s = smp_get(v->row);
    v->age = 0;
    /* The factory Steinway recording starts at frame 7577 (344 ms). Skip the
     * quiet lead-in here only; the project's sample and slice points stay intact. */
    v->pos = v->row == SMP_TEXTURE + 1 && s && s->n == 66150 && s->rate == 22050 ? 7520 : 0;
    v->fr = 0.0f;
    v->length = sound == KIDS_WIN ? 35280u : sound == KIDS_TAP ? 22050u : 13230u;
    /* Without the factory bank (or for streamed rows), vary a quiet overtone instead. */
    v->tone = !s || !s->ck ? preset + 1 : 0;
    int root = v->tone ? 69 : s->root;
    v->inc = fm_exp2f(((int)note - root) * (1.0f / 12.0f)) * (v->tone ? 440.0f : (float)s->rate) / 44100.0f;
}

static void kids_audio(int32_t *out, uint32_t n, float gain, float *mix, float *tmp)
{
    for (uint32_t i = 0; i < n; i++)
        mix[i] = 0;
    for (int j = 0; j < 4; j++) {
        kids_voice_t *v = &kids_voices[j];
        if (v->age >= v->length)
            continue;
        uint32_t m = v->length - v->age;
        if (m > n) m = n;
        if (v->tone) {
            for (uint32_t i = 0; i < m; i++) {
                tmp[i] = 0.22f * fm_sin_turns(v->fr) + 0.08f * fm_sin_turns(v->fr * v->tone);
                v->fr += v->inc;
                if (v->fr >= 1.0f) v->fr -= 1.0f;
            }
        } else {
            const smp_t *s = smp_get(v->row);
            smp_cache_t c;
            smp_cache_reset(&c);
            m = s && s->ck ? (uint32_t)smp_play(&c, s, &v->pos, &v->fr, v->inc, 1, 0, (int32_t)s->n, tmp, (int)m) : 0;
            if (!m) {
                v->length = 0;
                continue;
            }
        }
        const float decay = 1.0f / (float)v->length;
        for (uint32_t i = 0; i < m; i++, v->age++) {
            float attack = fm_minf(1.0f, (float)v->age / 220.0f);
            mix[i] += tmp[i] * attack * (1.0f - (float)v->age * decay);
        }
    }
    /* MASTER still turns down. Cap the combined peak even on a four-note smash. */
    float scale = fm_minf(gain, 1.0f) * 4194303.0f;
    for (uint32_t i = 0; i < n; i++)
        out[2*i] = out[2*i+1] = (int32_t)(scale * fm_clampf(mix[i] * 0.10f, -0.20f, 0.20f));
}
