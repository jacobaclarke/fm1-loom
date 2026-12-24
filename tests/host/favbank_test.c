/* SPDX-License-Identifier: MPL-2.0 */
/* Device algorithms and LOOM's real map, with only the NOR and USB link simulated. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "seq/favorite.h"

static uint8_t flash[1<<20], before[1<<20];
static int cut = -1, operations, playing, store_held;
static int st_read(uint32_t off, void *dst, uint32_t n)
{
    assert(off+n <= sizeof flash);
    memcpy(dst, flash+off, n);
    return 0;
}
static int st_erase(uint32_t off)
{
    assert(!(off & 4095) && off+4096 <= sizeof flash);
    if (operations++ == cut) return -1;
    memset(flash+off, 255, 4096);
    return 0;
}
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    assert(off+n <= sizeof flash);
    int fail = operations++ == cut;
    for (unsigned i=0; i<(fail ? n/2 : n); i++) flash[off+i] &= ((const uint8_t *)src)[i];
    return fail ? -1 : 0;
}
#include "../../base/device/storage.c"
uint8_t loom_io_buf[PLAT_STORE_MAX];
#define io_buf loom_io_buf
int plat_store_load(uint32_t o, void *p, uint32_t n) { return st_load(o,p,n); }
int plat_store_size(uint32_t o) { return st_size(o); }
int plat_store_room(void) { return st_pool_room(); }
int loom_store_save(uint32_t o, const void *p, uint32_t n) { return st_save(o,p,n); }
int app_backup_playing(void) { return playing; }
uint32_t pat_lock(void) { return 0; }
void pat_unlock(uint32_t f) { (void)f; }
static uint32_t hash_of(const uint8_t *p, unsigned n)
{
    uint32_t h=2166136261u;
    while (n--) h=(h ^ *p++) * 16777619u;
    return h;
}
static uint32_t get32(const uint8_t *p) { uint32_t v; memcpy(&v,p,4); return v; }
static void put32(uint8_t *p, uint32_t v) { memcpy(p,&v,4); }
#include "lz.c"
#include "favbank.c"
#include "legacy_favbank.h"

/* Exercise the card's flash path with the card absent. */
#if FM1B_SD
int app_backup_get(uint32_t o, uint32_t *n, uint32_t *c)
{
    (void)n; (void)c;
    return o >= OBJ_PROJ(1,0) && o < OBJ_UP0 ? -1 : 0;
}
int app_backup_read(uint32_t o,uint32_t a,void *p,uint32_t n)
{ (void)o; (void)a; (void)p; (void)n; return -1; }
int app_backup_put(uint32_t o,const void *p,uint32_t n)
{ (void)o; (void)p; (void)n; return 0; }
#endif
static int force_late, fail_refetch;
#define RS_POOL_ROOM (force_late ? 0u : APP_STORE_POOL_N)
#define ota_now_ms() 0u
#define ota_pack7(p,n,d) ((void)(p),(void)(d),(n))
#include "../../base/device/backup.c"
static uint8_t image[BU_MAXIMG];
static unsigned bytes;
static int rs_fetch(uint32_t off,uint8_t *dst,uint32_t n)
{
    if (fail_refetch && off==bytes-4-rs_rec.e[BU_NOBJ-1].len && --fail_refetch==0) return -1;
    assert(off+n<=bytes);
    memcpy(dst,image+off,n);
    return 0;
}
static int rs_note(uint32_t a) { (void)a; return 0; }
static int rs_playing(void) { return 0; }
static void rs_begin(void) {}
static void rs_show(uint32_t p) { (void)p; }
static int rs_ask(void) { return 1; }
static void rs_reload(void) {}
static int rs_rec_erase(void) { return st_erase(RS_REC); }
static int rs_rec_prog(uint32_t off,const void *p,uint32_t n) { return st_prog(RS_REC+off,p,n); }
static int rs_rec_read(uint32_t off,void *p,uint32_t n) { return st_read(RS_REC+off,p,n); }
static int bu_room(void) { return 1; }
static int bu_send(const uint8_t *p,uint32_t n) { (void)p; (void)n; return 0; }
static void bu_flush(void) {}
static void bu_hold(int on) { store_held=on; }

static void backup_image(unsigned version)
{
    bytes=0;
    bu_start(0);
    int rc;
    while ((rc=bu_next()) > 0) {
        if (bu.p) memcpy(image+bytes,bu.p,bu.n);
        else st_read(bu.at,image+bytes,bu.n);
        bu.crc=bu_crc(bu.crc,image+bytes,bu.n);
        bytes+=bu.n;
    }
    assert(!rc);
    bu_stop();
    if (version == 3) return;
    unsigned count=version==1 ? 22 : 24;
    bu_wr16(image+4,version);
    bu_wr16(image+6,count);
    bu_wr32(image+12,bu_crc(0,image,12));
    bytes=BU_HEAD;
    for (unsigned i=0; i<count; i++) {
        unsigned n=bu_rd16(image+bytes+2);
        bytes+=BU_REC+(n==BU_LEFT ? 0 : n);
    }
    bu_wr32(image+bytes,bu_crc(0,image,bytes));
    bytes+=4;
}
static int restore_image(void) { return restore_rx(bytes,bu_crc(0,image,bytes),0); }
static void reboot(void)
{
    memset(io_buf,0,sizeof loom_io_buf);
    st_pool_scan=APP_STORE_POOL_OLD;
    assert(!st_pool_boot());
}
static patterns_t pats_test;
static uint8_t record[FAVBANK_MAX], out[FAVBANK_MAX];
int main(void)
{
    printf("%s pool [%#x,%#x), %u sectors, %u payload bytes each, %u bank bytes after directory\n",
           FM1B_SD ? "SD" : "standard",APP_STORE_POOL_BASE,APP_STORE_POOL_BASE+APP_STORE_POOL_N*ST_SECTOR,
           APP_STORE_POOL_N,ST_PAYLOAD_MAX,ST_PAYLOAD_MAX-FB_HEAD);
    assert(st_pooled(OBJ_FAV) && !st_pooled(OBJ_BLE) && st_sector(OBJ_BLE,0)==0xFC000);
    assert(APP_STORE_POOL_BASE+APP_STORE_POOL_N*ST_SECTOR <= SMP_REG0);
    memset(flash,255,sizeof flash);
    reboot();
    assert(!st_save(OBJ_PROJ0,"project",8) && !st_save(OBJ_PRESETS,"kits",5) && !st_save(OBJ_UP0,"sound",6));
    patterns_init(&pats_test);
    size_t len;
    assert(!fav_encode(&pats_test,0,0,"Bass",record,sizeof record,&len));
    /* Tear each operation adding a second record and deleting the first.
     * Reopen flash from scratch after every cut. */
    assert(favbank_save(record,len)==1);
    for (int deleting=0;deleting<=1;deleting++) {
        memcpy(before,flash,sizeof flash);
        for (cut=0; ;cut++) {
            memcpy(flash,before,sizeof flash);
            operations=0;
            int ok=deleting ? favbank_delete(0) : favbank_save(record,len);
            reboot();
            assert(favbank_info(0,NULL,NULL)==(!deleting || !ok));
            assert(favbank_info(1,NULL,NULL)==(deleting || !!ok));
            if (ok) break;
            assert(cut<20);
        }
        cut=-1;
    }
    assert(favbank_save(record,len)==1 && favbank_delete(1));
    reboot();
    assert(!favbank_read(0,out,len-1) && favbank_read(0,out,sizeof out)==(int)len && !memcmp(record,out,len));
    assert(!favbank_rename(0,"") && !favbank_rename(0,"01234567890123456") && !favbank_delete(-1));
    record[10]^=1;
    assert(!favbank_save(record,len));
    record[10]^=1;
    playing=1;
    assert(!favbank_delete(0));
    playing=0;
    store_held=1;
    assert(!favbank_rename(0,"Busy"));
    store_held=0;
    char name[17];
    int kind;
    for (force_late=0; force_late<=1; force_late++) {
        for (unsigned v=1; v<=3; v++) {
            backup_image(v);
            assert(favbank_rename(0,"Changed"));
            assert(!restore_image());
            reboot();
            assert(favbank_info(0,name,&kind) && kind==1 && !strcmp(name,v==3 ? "Bass" : "Changed"));
            assert(favbank_rename(0,"Bass"));
        }
    }
    /* Rejected before commit even if the outer checks were re-made. */
    backup_image(3);
    unsigned bank=bytes-4-st_size(OBJ_FAV);
    image[bank+FB_HEAD+8]^=1;
    bu_wr32(image+bank-4,bu_crc(0,image+bank,bytes-4-bank));
    bu_wr32(image+bytes-4,bu_crc(0,image,bytes-4));
    assert(restore_image()==RS_E_OBJ && favbank_info(0,name,&kind) && !strcmp(name,"Bass"));
    force_late=1;
    backup_image(3);
    assert(favbank_rename(0,"Current"));
    fail_refetch=2;
    assert(restore_image()==RS_E_FETCH && favbank_info(0,name,&kind) && !strcmp(name,"Current"));
    assert(!restore_image());
    assert(!st_save(OBJ_UP0,"sound",6));
    for (int i=1;i<FAVBANK_SLOTS;i++) assert(favbank_save(record,len)==i+1);
    assert(!favbank_save(record,len));
    assert(favbank_delete(1) && !favbank_info(1,name,&kind) && favbank_info(2,name,&kind));
    assert(favbank_save(record,len)==2);
    memcpy(before,flash,sizeof flash);
    for (cut=0; ;cut++) {
        memcpy(flash,before,sizeof flash);
        operations=0;
        memcpy(out,record,len);
        memcpy(out+8,"0123456789abcdef",16);
        put32(out+len-4,hash_of(out,len-4));
        int ok=favbank_write(1,out,len);
        assert(favbank_info(0,name,&kind) && !strcmp(name,"Bass"));
        assert(favbank_info(2,name,&kind) && !strcmp(name,"Bass"));
        reboot();
        assert(favbank_info(1,name,&kind) && !strcmp(name,ok ? "0123456789abcdef" : "Bass"));
        assert(st_load(OBJ_PROJ0,out,sizeof out)==8 && !strcmp((char *)out,"project"));
        assert(st_load(OBJ_UP0,out,sizeof out)==6 && !strcmp((char *)out,"sound"));
        assert(st_load(OBJ_PRESETS,out,sizeof out)==5 && !strcmp((char *)out,"kits"));
        if (ok) break;
        assert(cut<20);
    }
    cut=-1;
    st_hdr_t h;
    int c=st_current(OBJ_FAV,&h);
    assert(c>=0);
    flash[st_sector(OBJ_FAV,c)+ST_PAYLOAD_OFF+8]^=1;
    reboot();
    assert(favbank_info(1,name,&kind) && !strcmp(name,"Bass"));
    for (int i=0;i<FAVBANK_SLOTS;i++) assert(favbank_delete(i));
    reboot();
    assert(!favbank_info(0,name,&kind));
    backup_image(3);
    assert(favbank_save(record,len)==1 && !restore_image());
    assert(!favbank_info(0,name,&kind));
    /* Three editable records coexist, including a dense kit whose raw
     * record exceeds a single sector payload. */
    assert(favbank_save(record,len)==1);
    tpat_t *kit=&pats_test.pat[1][0];
    for (int i=0;i<NSTEP;i++) {
        step_t *step=pat_stw(&pats_test,kit,i);
        kit_set(step,i%4 ? 1u<<10 : 3u);
        step->vel=97;
    }
    for (int p=0;p<9;p++) {
        int k=lane_alloc(pats_test.lane,1,0,LANE_VEL0+p,0);
        assert(k>=0);
        pats_test.lane[k].val[2]=87;
    }
    assert(!fav_drum_encode(&pats_test,1,0,"Dense",record,sizeof record,&len));
    assert(len>PLAT_STORE_MAX && favbank_save(record,len)==2);
    reboot();
    assert(favbank_read(1,out,sizeof out)==(int)len && !memcmp(out,record,len));
    /* Exact LFAV v1 output for a legacy MOD lane (Rise, single point).
     * Keep testing backups without retaining the retired lane encoder. */
    static const uint8_t rise[] = {
        76, 70, 65, 86, 1, 3, 98, 0, 82, 105, 115, 101, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9, 4, 0,
        127, 1, 10, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 189, 170, 230, 130,
    };
    len = sizeof rise;
    memcpy(out,rise,len);
    assert(favbank_save(out,len)==3);
    reboot();
    assert(favbank_info(2,name,&kind) && kind==3 && !strcmp(name,"Rise"));
    assert(favbank_read(2,record,sizeof record)==(int)len && !memcmp(out,record,len));
    assert(favbank_delete(0) && favbank_delete(1) && favbank_delete(2));
    assert(!fav_drum_encode(&pats_test,1,0,"Dense",record,sizeof record,&len));
    assert(favbank_save(record,len)==1);
    int saved=1;
    while (favbank_save(record,len)) saved++;
    assert(saved<FAVBANK_SLOTS && saved>0);
    for (unsigned o=OBJ_PROJ0+1; st_pool_room(); o++) assert(o<OBJ_BLE && !st_save(o,"x",1));
    memcpy(before,flash,sizeof flash);
    assert(!favbank_delete(0) && !memcmp(before,flash,sizeof flash));
    assert(favbank_read(0,out,sizeof out)==(int)len && !memcmp(out,record,len));
    puts("favbank OK");
}
