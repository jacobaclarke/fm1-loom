/* SPDX-License-Identifier: MPL-2.0 */
#include "favorite.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

uint32_t pat_lock(void) { return 0; }
void pat_unlock(uint32_t f) { (void)f; }
static patterns_t a,b,before;
static uint8_t data[12000], again[12000];
static int cutoff(void *ctx, unsigned id, const uint8_t *v)
{
    (void)ctx; return id == 7 && v[2] == 88;
}
/* Re-sign malformed payloads to exercise the parser beyond the integrity check. */
static void resign(size_t bytes)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < bytes-4; ++i) h = (h ^ again[i]) * 16777619u;
    for (int i = 0; i < 4; ++i) again[bytes-4+i] = (uint8_t)(h >> (8*i));
}
static void kit_value(int param, int step, int value)
{
    int k = lane_alloc(a.lane,1,2,param,step);
    assert(k >= 0);
    a.lane[k].val[LV(step)] = (uint8_t)value;
}
static void kit_test(void)
{
    patterns_init(&a); patterns_init(&b);
    tpat_t *tp = &a.pat[1][2];
    tp_len_set(tp,256);
    tp->scale = scale_pack(TS_3,DIR_PING);
    for (int i = 0; i < NSTEP; ++i) {
        step_t *s = pat_stw(&a,tp,i);
        kit_set(s,i%4 ? 1u << 10 : 3u);
        s->nudge = i%4 ? -5 : 0;
        s->vel = 97;
    }
    hit_t kick = {.cond=60,.comp=SC_FLAM,.cval=3,.comp2=SC_HOLD,.cval2=1};
    hit_t snare = {.cond=COND_FILL,.comp=SC_MULTIPLY,.cval=2};
    a.hit[30] = a.hit[41] = kick;
    a.hit[12] = snare;
    kit_value(LANE_HIT0,0,30);
    kit_value(LANE_HIT0+1,0,12);
    kit_value(LANE_HIT0,128,41);
    kit_value(LANE_VEL0+1,0,116);
    kit_value(LANE_TUNE,0,TUNE_0+3);
    kit_value(LANE_TUNE0+1,0,TUNE_0-4);
    kit_value(LANE_DLEN,10,13);
    kit_value(LANE_EUC,EU_AT(10)+EU_PULSES,5);
    kit_value(LANE_EUC,EU_AT(10)+EU_ROT,2);
    kit_value(7,66,88);
    size_t bytes, other;
    assert(fav_drum_encode(&a,1,2,"Groove",NULL,0,&bytes)==FAV_OK && bytes < sizeof data);
    assert(fav_drum_encode(&a,1,2,"Groove",data,bytes-1,&other)==FAV_FULL);
    assert(fav_drum_encode(&a,1,2,"Groove",data,bytes,&other)==FAV_OK && bytes==other);
    assert(data[5]==2 && !strcmp((char *)data+8,"Groove"));
    kit_value(LANE_HIT0,0,NHIT);
    assert(fav_drum_encode(&a,1,2,"Bad",NULL,0,&other)==FAV_INVALID);
    patterns_init(&a);
    for (int i = 1; i < NHIT; ++i) b.hit[i].cond = 17;
    before = b;
    assert(fav_restore(&b,3,4,data,bytes,cutoff,NULL)==FAV_INVALID);
    assert(fav_drum_restore(&b,3,4,data,bytes,NULL,NULL)==FAV_FULL);
    assert(fav_drum_restore(&b,3,4,data,bytes,cutoff,NULL)==FAV_FULL);
    assert(!memcmp(&b,&before,sizeof b));
    b.hit[7] = snare; /* only one free slot, the other entry must be reused */
    before = b;
    memcpy(again,data,bytes);
    again[35+NSTEP*13+3] = NHIT; /* first hit lane's first dictionary index */
    resign(bytes);
    assert(fav_drum_restore(&b,3,4,again,bytes,cutoff,NULL)==FAV_INVALID && !memcmp(&b,&before,sizeof b));
    assert(fav_drum_restore(&b,3,4,data,bytes,cutoff,NULL)==FAV_OK);
    tp = &b.pat[3][4];
    assert(kit_mask(pat_st(&b,tp,0))==3 && kit_has(pat_st(&b,tp,255),11) && pat_st(&b,tp,255)->nudge==-5);
    assert(step_hit(&b,3,4,0,0)==&b.hit[0] && step_hit(&b,3,4,128,0)==&b.hit[0]);
    assert(step_hit(&b,3,4,0,1)==&b.hit[7] && !memcmp(&b.hit[0],&kick,sizeof kick));
    assert(step_vel(b.lane,3,4,0,1)==116 && step_tune_own(b.lane,3,4,0,1)==LOCK_NONE);
    assert(step_tune(b.lane,3,4,0)==0 && drum_len(b.lane,3,4,10)==13);
    assert(fav_drum_encode(&b,3,4,"Groove",again,sizeof again,&other)==FAV_OK);
    assert(bytes==other && !memcmp(data,again,bytes));
    printf("kit favorite round trip and failure checks passed (%zu bytes)\n",bytes);
}
/* A trick's chance is a project-local dictionary index, not the chance itself. */
static void chance_test(void)
{
    patterns_init(&a); patterns_init(&b);
    size_t bytes;
    a.tcond[2] = 75;
    b.tcond[2] = 15;
    a.lane[0] = b.lane[0] = (lane_t){.used=1,.trk=LANE_CUTS+1,.param=LANE_CUT,.val={7}};
    step_t *s = pat_stw(&a,&a.pat[1][2],0);
    s->comp = SC_PULSE | (3<<5);
    assert(fav_encode(&a,1,2,"Chance",data,sizeof data,&bytes)==FAV_OK);
    before = b;
    assert(fav_restore(&b,1,2,data,bytes,NULL,NULL)==FAV_OK);
    assert(pat_st(&b,&b.pat[1][2],0)->comp == (SC_PULSE | (1<<5)));
    assert(b.tcond[0]==75 && b.tcond[2]==15 && !memcmp(&before.lane[0],&b.lane[0],sizeof(lane_t)));
    a.hit[0] = (hit_t){.comp2=SC_FLAM | (3<<5)};
    kit_value(LANE_HIT0,0,0);
    assert(fav_drum_encode(&a,1,2,"Chance",data,sizeof data,&bytes)==FAV_OK);
    assert(fav_drum_restore(&b,1,3,data,bytes,NULL,NULL)==FAV_OK);
    assert(step_hit(&b,1,3,0,0)->comp2 == (SC_FLAM | (1<<5)));
    memset(b.tcond,20,NTCOND);
    before = b;
    assert(fav_drum_restore(&b,1,4,data,bytes,NULL,NULL)==FAV_FULL && !memcmp(&b,&before,sizeof b));
}
int main(void)
{
    patterns_init(&a); patterns_init(&b);
    tpat_t *src = &a.pat[1][2];
    src->nst = 128; src->scale = scale_pack(TS_7,DIR_REV); src->lstart = 2; src->lend = 95;
    src->groove = -18; src->shape = 62;
    step_t chord = {.note={48,52,55,59}, .vel=109,.len=53,.nudge=-7,.cond=68,.comp=SC_PULSE,.cval=2};
    *pat_stw(&a,src,2) = chord;
    pat_stw(&a,src,255)->comp = SC_SKIP; /* silent trick beyond the current length */
    int k = lane_alloc(a.lane,1,2,7,66); a.lane[k].val[2] = 88;
    k = lane_alloc(a.lane,1,2,LANE_EUC,0); a.lane[k].val[EU_PULSES] = 3;
    a.lane[k].val[EU_NOTE] = 60;
    size_t bytes = 0, other = 0;
    assert(fav_encode(&a,1,2,"Bass",NULL,0,&bytes)==FAV_OK && bytes < sizeof data);
    assert(fav_encode(&a,1,2,"Bass",data,bytes-1,&other)==FAV_FULL);
    assert(fav_encode(&a,1,2,"Bass",data,bytes,&other)==FAV_OK && bytes==other);
    assert(data[5]==1 && bytes==132 && fav_drum_restore(&b,5,3,data,bytes,cutoff,NULL)==FAV_INVALID);
    patterns_init(&a); /* source gone, and destination pool IDs deliberately different */
    pat_stw(&b,&b.pat[0][0],0)->vel = 111;
    before = b;
    /* No target compatibility callback is needed: ordinary lock lanes aren't exported. */
    assert(fav_restore(&b,5,3,data,bytes-1,cutoff,NULL)==FAV_INVALID);
    data[9] ^= 1;
    assert(fav_restore(&b,5,3,data,bytes,cutoff,NULL)==FAV_INVALID && !memcmp(&b,&before,sizeof b));
    data[9] ^= 1;
    assert(fav_restore(&b,5,3,data,bytes,NULL,NULL)==FAV_OK);
    assert(!memcmp(pat_st(&b,&b.pat[5][3],2),&chord,sizeof chord));
    assert(pat_st(&b,&b.pat[5][3],255)->comp==SC_SKIP && b.pat[5][3].pg[0]!=1);
    assert(fav_encode(&b,5,3,"Bass",again,sizeof again,&other)==FAV_OK && bytes==other && !memcmp(data,again,bytes));
    before = b;
    assert(fav_restore(&b,5,3,data,bytes,cutoff,NULL)==FAV_OCCUPIED && !memcmp(&b,&before,sizeof b));
    for (int i=0; i<NLANE; ++i) if (!b.lane[i].used) b.lane[i].used = 1;
    before = b;
    assert(fav_restore(&b,5,4,data,bytes,cutoff,NULL)==FAV_FULL && !memcmp(&b,&before,sizeof b));
    patterns_init(&b);
    for (int i=0; i<NPAGE; ++i) b.pat[i/NPATT][i%NPATT].pg[0] = i+1;
    b.pat[5][4].pg[0]=0; /* one page free, two needed */
    before = b;
    assert(fav_restore(&b,5,4,data,bytes,cutoff,NULL)==FAV_FULL && !memcmp(&b,&before,sizeof b));
    printf("melodic favorite round trip and failure checks passed (%zu bytes)\n",bytes);
    kit_test();
    chance_test();
    return 0;
}
