/* SPDX-License-Identifier: MPL-2.0 */
#include "favorite.h"
/* The freestanding FM-1 compiler has no string.h; chip/libc.c supplies these. */
extern void *memcpy(void *, const void *, size_t);
extern void *memset(void *, int, size_t);
extern int memcmp(const void *, const void *, size_t);

/* LFAV | version | kind | record bytes LE16 | name[16], zero padded |
 * kind-specific payload | FNV-1a LE32. Melodic and kit payloads:
 * 8 pattern setting bytes | step count LE16 | lane count | sparse steps |
 * lane pages | kit only: hit_t dictionary (count inferred from length). Steps are ordered by index, including dormant
 * steps past the loop. Lane pages carry parameter and logical quarter only.
 * When a trick has its own chance, mark the step count (old readers reject it) and append
 * the referenced project conditions before the checksum. Ordinary V1 records stay identical. */
#define FAV_CHANCES 0x8000u
enum { MELODIC = 1, KIT = 2 };
enum { SETTINGS = 8 + FAV_NAME, COUNTS = SETTINGS + 8, HEAD = COUNTS + 3,
       EVENT = 13, LANE = 3 + PAGE_STEPS, CHECK = 4 };
_Static_assert(sizeof(hit_t) == 5 && sizeof(step_t) == EVENT - 1 && offsetof(tpat_t, pg) == 8 &&
               PAGE_STEPS == 64 && NSTEP == 256 && FAV_NAME == 16, "favorite v1 fields");
static unsigned u16(const uint8_t *p) { return p[0] | (unsigned)p[1] << 8; }
static void put16(uint8_t *p, unsigned n) { p[0] = (uint8_t)n; p[1] = (uint8_t)(n >> 8); }
static uint32_t check(const uint8_t *p, size_t n)
{
    uint32_t h = 2166136261u;
    while (n--) h = (h ^ *p++) * 16777619u;
    return h;
}
static int slot(int t, int n) { return (unsigned)t < NTRK && (unsigned)n < NPATT; }
static int belongs(const lane_t *l, int t, int n) { return l->used && l->trk == t && l->pat == n; }
static int header(int kind, const char *name, uint8_t *out, size_t cap, size_t *size, size_t bytes)
{
    if (!name || !size || bytes > UINT16_MAX) return FAV_INVALID;
    size_t len = 0;
    while (len <= FAV_NAME && name[len]) ++len;
    if (!len || len > FAV_NAME) return FAV_INVALID;
    *size = bytes;
    if (!out) return FAV_OK;
    if (cap < bytes) return FAV_FULL;
    memcpy(out,"LFAV\1",5); out[5] = (uint8_t)kind; put16(out+6,bytes);
    memset(out+8,0,FAV_NAME); memcpy(out+8,name,len);
    return FAV_OK;
}
static void finish(uint8_t *out, uint8_t *end)
{
    uint32_t h = check(out,end-out);
    put16(end,h); put16(end+2,h>>16);
}
static int valid_record(const uint8_t *r, size_t size, int kind, size_t minimum)
{
    if (!r || size < minimum+CHECK || memcmp(r,"LFAV\1",5) || r[5] != kind ||
        u16(r+6) != size || !r[8]) return 0;
    const uint8_t *end = r+size-CHECK;
    return check(r,size-CHECK) == (u16(end) | (uint32_t)u16(end+2)<<16);
}
static int valid_lane(int kind, unsigned id, unsigned q)
{
    if (q >= NQUART) return 0;
    /* Parameter locks, recorded knob movements and drum tuning belong to the instrument. */
    if (id == LANE_EUC || id == (kind == KIT ? LANE_DLEN : LANE_POOL)) return q == 0;
    return kind == KIT && (lane_is_hit(id) || id - LANE_VEL0 < NDRUM);
}
static int valid_hit(const hit_t *h)
{
    return !hit_plain(h) && h->cond < COND_END && SC_OF(h->comp) < NSC && SC_OF(h->comp2) < NSC;
}
static int encode(const patterns_t *p, int t, int n, const char *name, uint8_t *out,
                  size_t cap, size_t *size, int kind)
{
    if (!p || !slot(t,n)) return FAV_INVALID;
    /* Dictionary order follows first use, independent of source pool slots. */
    uint8_t map[NHIT], hits[NHIT];
    memset(map,LOCK_NONE,sizeof map);
    int nh = 0;
    const tpat_t *tp = &p->pat[t][n];
    int ns = 0, nl = 0;
    for (int q = 0; q < NQUART; ++q) if (tp->pg[q] > NPAGE) return FAV_INVALID;
    unsigned used = 0;
    for (int i = 0; i < NSTEP; ++i) {
        const step_t *s = pat_st(p,tp,i);
        ns += memcmp(s, &STEP_NONE, sizeof *s) != 0;
        used |= 1u << TC_OF(s->comp) | 1u << TC_OF(s->comp2);
    }
    for (int k = 0; k < NLANE; ++k) if (belongs(&p->lane[k],t,n)) {
        const lane_t *l = &p->lane[k];
        if (l->used > NQUART) return FAV_INVALID;
        if (!valid_lane(kind,l->param,lane_page(l))) continue;
        if (lane_is_hit(l->param)) for (int i = 0; i < PAGE_STEPS; ++i) {
            unsigned v = l->val[i];
            if (v == LOCK_NONE) continue;
            if (v >= NHIT || !valid_hit(&p->hit[v])) return FAV_INVALID;
            used |= 1u << TC_OF(p->hit[v].comp) | 1u << TC_OF(p->hit[v].comp2);
            if (map[v] != LOCK_NONE) continue;
            int j = 0;
            while (j < nh && memcmp(&p->hit[hits[j]],&p->hit[v],sizeof(hit_t))) ++j;
            if (j == nh) hits[nh++] = (uint8_t)v;
            map[v] = (uint8_t)j;
        }
        ++nl;
    }
    int extra = used > 1 ? NTCOND : 0;
    int rc = header(kind,name,out,cap,size,HEAD + ns*EVENT + nl*LANE + nh*sizeof(hit_t) + extra + CHECK);
    if (rc != FAV_OK || !out) return rc;
    memcpy(out+SETTINGS,tp,TPAT_SET); put16(out+COUNTS,ns | (extra ? FAV_CHANCES : 0)); out[COUNTS+2] = (uint8_t)nl;
    uint8_t *w = out + HEAD;
    for (int i = 0; i < NSTEP; ++i) {
        const step_t *s = pat_st(p,tp,i);
        if (!memcmp(s,&STEP_NONE,sizeof *s)) continue;
        *w++ = (uint8_t)i; memcpy(w,s,sizeof *s); w += sizeof *s;
    }
    for (int k = 0; k < NLANE; ++k) if (belongs(&p->lane[k],t,n)) {
        const lane_t *l = &p->lane[k];
        if (!valid_lane(kind,l->param,lane_page(l))) continue;
        put16(w,l->param); w[2] = (uint8_t)lane_page(l); memcpy(w+3,l->val,PAGE_STEPS);
        if (lane_is_hit(l->param)) for (int i = 0; i < PAGE_STEPS; ++i)
            if (l->val[i] != LOCK_NONE) w[3+i] = map[l->val[i]];
        w += LANE;
    }
    for (int i = 0; i < nh; ++i, w += sizeof(hit_t)) memcpy(w,&p->hit[hits[i]],sizeof(hit_t));
    for (int i = 0; i < extra; ++i) *w++ = used >> (i+1) & 1u ? p->tcond[i] : 0;
    finish(out,w);
    return FAV_OK;
}

/* Plan the destination dictionary before touching the project, including on FAV_FULL. */
typedef struct { uint8_t values[NTCOND], index[NTCOND+1]; } fav_chances_t;
static int plan_chances(fav_chances_t *c, const patterns_t *p, const uint8_t *table)
{
    memcpy(c->values,p->tcond,NTCOND);
    if (table) for (int i = 0; i < NTCOND; ++i) {
        if (!table[i]) continue;
        if (table[i] >= COND_END) return FAV_INVALID;
        int k = 0;
        while (k < NTCOND && c->values[k] != table[i]) ++k;
        if (k == NTCOND) {
            for (k = 0; k < NTCOND && c->values[k]; ++k) {}
            if (k == NTCOND) return FAV_FULL;
            c->values[k] = table[i];
        }
        c->index[i+1] = (uint8_t)((k+1)<<5);
    }
    return FAV_OK;
}
static int remap_trick(const fav_chances_t *c, uint8_t *v)
{
    uint8_t ref = c->index[TC_OF(*v)];
    if (SC_OF(*v) >= NSC || (TC_OF(*v) && !ref)) return 0;
    *v = (uint8_t)(SC_OF(*v) | ref);
    return 1;
}

/* Reserve only plain slots. Unreferenced nonplain entries may belong to undo. */
static int plan_hits(const patterns_t *p, const uint8_t *hits, int nh, uint8_t *map, const fav_chances_t *c)
{
    int free_slot = 0;
    for (int i = 0; i < nh; ++i, hits += sizeof(hit_t)) {
        hit_t h;
        memcpy(&h,hits,sizeof h);
        if (!valid_hit(&h) || map[i] == LOCK_NONE || !remap_trick(c,&h.comp) || !remap_trick(c,&h.comp2))
            return FAV_INVALID;
        for (int j = 0; j < i; ++j)
            if (!memcmp(hits,hits-(i-j)*sizeof h,sizeof h)) return FAV_INVALID;
        int k = 0;
        while (k < NHIT && memcmp(&h,&p->hit[k],sizeof h)) ++k;
        if (k == NHIT) {
            while (free_slot < NHIT && !hit_plain(&p->hit[free_slot])) ++free_slot;
            if (free_slot == NHIT) return FAV_FULL;
            k = free_slot++;
        }
        map[i] = (uint8_t)k;
    }
    return FAV_OK;
}
static int restore(patterns_t *p, int t, int n, const uint8_t *r, size_t size,
                   fav_lock_ok compatible, void *ctx, int kind)
{
    if (!p || !slot(t,n) || !valid_record(r,size,kind,HEAD)) return FAV_INVALID;
    int ns = u16(r+COUNTS), nl = r[COUNTS+2];
    int extra = ns & FAV_CHANCES ? NTCOND : 0;
    ns &= ~FAV_CHANCES;
    size_t base = HEAD + ns*EVENT + nl*LANE + extra + CHECK;
    if (ns > NSTEP || nl > NLANE || size < base || (size-base)%sizeof(hit_t)) return FAV_INVALID;
    int nh = (size-base)/sizeof(hit_t);
    if (nh > NHIT || (kind != KIT && nh)) return FAV_INVALID;
    fav_chances_t c = {0};
    int rc = plan_chances(&c,p,extra ? r+size-CHECK-extra : NULL);
    if (rc != FAV_OK) return rc;
    uint8_t map[NHIT];
    memset(map,LOCK_NONE,sizeof map);
    tpat_t empty, *dst = &p->pat[t][n]; pattern_init(&empty);
    if (memcmp(dst,&empty,sizeof empty)) return FAV_OCCUPIED;
    for (int k = 0; k < NLANE; ++k) if (belongs(&p->lane[k],t,n)) return FAV_OCCUPIED;
    const uint8_t *v = r+HEAD;
    int last = -1, pages = 0;
    for (int i = 0; i < ns; ++i, v += EVENT) {
        step_t s;
        memcpy(&s,v+1,sizeof s);
        if (*v <= last || !remap_trick(&c,&s.comp) || !remap_trick(&c,&s.comp2)) return FAV_INVALID;
        pages += last < 0 || *v / PAGE_STEPS != last / PAGE_STEPS;
        last = *v;
    }
    const uint8_t *lanes = v;
    for (int i = 0; i < nl; ++i, v += LANE) {
        unsigned id = u16(v);
        if (!valid_lane(kind,id,v[2])) return FAV_TARGET;
        if (lane_is_hit(id)) for (int j = 0; j < PAGE_STEPS; ++j) {
            unsigned index = v[3+j];
            if (index == LOCK_NONE) continue;
            if (index >= (unsigned)nh) return FAV_INVALID;
            map[index] = 0; /* referenced */
        }
        (void)compatible; (void)ctx;
        for (const uint8_t *a = lanes; a < v; a += LANE) if (!memcmp(v,a,3)) return FAV_INVALID;
    }
    if (pages > pat_pages_free(p) || nl > NLANE-lane_count(p->lane)) return FAV_FULL;
    rc = plan_hits(p,v,nh,map,&c);
    if (rc != FAV_OK) return rc;
    /* No failure past here: exclusive writer, distinct pages/lanes preflighted. */
    memcpy(p->tcond,c.values,NTCOND);
    for (int i = 0; i < nh; ++i, v += sizeof(hit_t)) {
        hit_t *h = &p->hit[map[i]];
        memcpy(h,v,sizeof *h);
        remap_trick(&c,&h->comp);
        remap_trick(&c,&h->comp2);
    }
    memcpy(dst,r+SETTINGS,TPAT_SET);
    v = r+HEAD;
    for (int i = 0; i < ns; ++i, v += EVENT) {
        step_t *s = pat_stw(p,dst,*v);
        memcpy(s,v+1,sizeof *s);
        remap_trick(&c,&s->comp);
        remap_trick(&c,&s->comp2);
    }
    for (int i = 0; i < nl; ++i, v += LANE) {
        int k = lane_alloc(p->lane,t,n,u16(v),v[2]*PAGE_STEPS);
        uint8_t *values = p->lane[k].val;
        memcpy(values,v+3,PAGE_STEPS);
        if (lane_is_hit(u16(v))) for (int j = 0; j < PAGE_STEPS; ++j)
            if (values[j] != LOCK_NONE) values[j] = map[values[j]];
    }
    return FAV_OK;
}

int fav_encode(const patterns_t *p, int t, int n, const char *name, uint8_t *out, size_t cap, size_t *size)
{
    return encode(p,t,n,name,out,cap,size,MELODIC);
}
int fav_restore(patterns_t *p, int t, int n, const uint8_t *r, size_t size, fav_lock_ok compatible, void *ctx)
{
    return restore(p,t,n,r,size,compatible,ctx,MELODIC);
}
int fav_drum_encode(const patterns_t *p, int t, int n, const char *name, uint8_t *out, size_t cap, size_t *size)
{
    return encode(p,t,n,name,out,cap,size,KIT);
}
int fav_drum_restore(patterns_t *p, int t, int n, const uint8_t *r, size_t size, fav_lock_ok compatible, void *ctx)
{
    return restore(p,t,n,r,size,compatible,ctx,KIT);
}
