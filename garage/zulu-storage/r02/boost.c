#include "boost.h"
#include <string.h>
#include <limits.h>
#include "plat.h"

static void ring_init(zb_ring *r) { atomic_init(&r->put,0); atomic_init(&r->get,0); }
void zb_init(zb_storage *z) {
    memset(z,0,sizeof *z);
    for(unsigned i=0;i<ZB_TRACKS;i++) ring_init(&z->reader[i].ring);
    ring_init(&z->recorder.ring); atomic_init(&z->recorder.failed,0);
}
uint32_t zb_available(const zb_ring *r) {
    uint32_t get=atomic_load_explicit(&r->get,memory_order_acquire);
    uint32_t put=atomic_load_explicit(&r->put,memory_order_acquire);
    return put-get;
}
static void ring_write(zb_ring *r,const uint8_t *src,uint32_t n) {
    uint32_t put=atomic_load_explicit(&r->put,memory_order_relaxed), off=put&(ZB_RING-1);
    uint32_t a=ZB_RING-off; if(a>n)a=n;
    memcpy(r->bytes+off,src,a); memcpy(r->bytes,src+a,n-a);
    atomic_store_explicit(&r->put,put+n,memory_order_release);
}
static void ring_copy(const zb_ring *r,uint8_t *dst,uint32_t n) {
    uint32_t get=atomic_load_explicit(&r->get,memory_order_relaxed), off=get&(ZB_RING-1);
    uint32_t a=ZB_RING-off; if(a>n)a=n;
    memcpy(dst,r->bytes+off,a); memcpy(dst+a,r->bytes,n-a);
}
static void ring_consume(zb_ring *r,uint32_t n) {
    uint32_t get=atomic_load_explicit(&r->get,memory_order_relaxed);
    atomic_store_explicit(&r->get,get+n,memory_order_release);
}
static uint32_t u32(const uint8_t *b) {return (uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24;}
static unsigned u16(const uint8_t *b) {return (unsigned)b[0]|(unsigned)b[1]<<8;}
static void p32(uint8_t *b,uint32_t n){for(unsigned i=0;i<4;i++) b[i]=(uint8_t)(n>>(8*i));}
static void p16(uint8_t *b,unsigned n){b[0]=(uint8_t)n;b[1]=(uint8_t)(n>>8);}
static int read_exact(FIL *f,void *p,UINT n) { UINT got=0; return f_read(f,p,n,&got)==FR_OK && got==n; }
static int write_exact(FIL *f,const void *p,UINT n) { UINT got=0; return f_write(f,p,n,&got)==FR_OK && got==n; }
static int format_ok(uint32_t rate,unsigned ch){return (rate==44100||rate==48000)&&(ch==1||ch==2);}
static int wave_header(FIL *f,uint32_t rate,unsigned channels,uint32_t *start,uint32_t *size) {
    uint8_t h[16]; uint32_t riff_end; int format=0, data=0;
    if(f_size(f)<12||!read_exact(f,h,12)||memcmp(h,"RIFF",4)||memcmp(h+8,"WAVE",4))return 0;
    if(u32(h+4)>UINT32_MAX-8)return 0;
    riff_end=u32(h+4)+8;
    if(riff_end>f_size(f)||riff_end<12)return 0;
    while(f_tell(f)+8ull<=riff_end) {
        if(!read_exact(f,h,8))return 0;
        uint32_t length=u32(h+4), where=(uint32_t)f_tell(f);
        uint64_t next=(uint64_t)where+length+(length&1u);
        if(next>riff_end)return 0;
        if(!memcmp(h,"fmt ",4)) {
            if(format||length<16||!read_exact(f,h,16))return 0;
            if(u16(h)!=1||u16(h+2)!=channels||u32(h+4)!=rate||
               u32(h+8)!=rate*channels*2||u16(h+12)!=channels*2||u16(h+14)!=16)return 0;
            format=1;
        } else if(!memcmp(h,"data",4)) {
            if(data||!length||length%(channels*2))return 0;
            *start=where; *size=length; data=1;
        }
        if(f_lseek(f,(FSIZE_t)next)!=FR_OK)return 0;
    }
    return format&&data&&f_tell(f)==riff_end&&f_lseek(f,*start)==FR_OK;
}
int zb_reader_open(zb_reader *r,const char *path,uint32_t rate,unsigned ch) {
    if(r->opened||!format_ok(rate,ch)||!path)return ZB_INVALID;
    if(plat_sd_state()!=1||f_open(&r->file,path,FA_READ)!=FR_OK)return ZB_IO;
    if(!wave_header(&r->file,rate,ch,&r->start,&r->size)){f_close(&r->file);return ZB_INVALID;}
    ring_init(&r->ring);r->pos=0;r->rate=rate;r->channels=ch;r->opened=1;r->io_error=0;
    return ZB_OK;
}
int zb_reader_fill(zb_reader *r,uint8_t scratch[ZB_PAGE]) {
    if(!r->opened||r->io_error)return ZB_IO;
    if(plat_sd_state()!=1){r->io_error=1;return ZB_IO;}
    uint32_t room=ZB_RING-zb_available(&r->ring);
    if(room<ZB_PAGE)return ZB_FULL;
    uint32_t n=0;
    while(n<ZB_PAGE) {
        uint32_t step=r->size-r->pos;if(step>ZB_PAGE-n)step=ZB_PAGE-n;
        if(!read_exact(&r->file,scratch+n,step)){r->io_error=1;return ZB_IO;}
        n+=step;r->pos+=step;
        if(r->pos==r->size){r->pos=0;if(f_lseek(&r->file,r->start)!=FR_OK){r->io_error=1;return ZB_IO;}}
    }
    ring_write(&r->ring,scratch,n);return ZB_OK;
}
int zb_reader_render(zb_reader *r,void *out,uint32_t frames) {
    if(!r->opened||!out||frames>ZB_RING/(2*r->channels))return ZB_INVALID;
    uint32_t n=frames*r->channels*2;
    if(zb_available(&r->ring)<n){memset(out,0,n);return ZB_EMPTY;}
    ring_copy(&r->ring,out,n);ring_consume(&r->ring,n);return ZB_OK;
}
int zb_reader_close(zb_reader *r) {
    if(!r->opened)return ZB_INVALID;
    r->opened=0;return f_close(&r->file)==FR_OK?ZB_OK:ZB_IO;
}
static void wav(uint8_t h[44],uint32_t rate,unsigned ch,uint32_t n) {
    memset(h,0,44);memcpy(h,"RIFF",4);p32(h+4,n+36);memcpy(h+8,"WAVEfmt ",8);p32(h+16,16);
    p16(h+20,1);p16(h+22,ch);p32(h+24,rate);p32(h+28,rate*ch*2);
    p16(h+32,ch*2);p16(h+34,16);memcpy(h+36,"data",4);p32(h+40,n);
}
int zb_record_open(zb_recorder *r,const char *partial,const char *final,uint32_t rate,unsigned ch) {
    FILINFO f; uint8_t h[44];
    if(r->opened||!partial||!final||strlen(partial)>=sizeof r->partial||
       strlen(final)>=sizeof r->final||!strcmp(partial,final)||!format_ok(rate,ch))return ZB_INVALID;
    if(plat_sd_state()!=1||f_stat(final,&f)!=FR_NO_FILE||f_stat(partial,&f)!=FR_NO_FILE)return ZB_IO;
    if(f_open(&r->file,partial,FA_CREATE_NEW|FA_WRITE)!=FR_OK)return ZB_IO;
    wav(h,rate,ch,0);if(!write_exact(&r->file,h,sizeof h)){f_close(&r->file);return ZB_IO;}
    strcpy(r->partial,partial);strcpy(r->final,final);
    ring_init(&r->ring);atomic_store(&r->failed,0);r->bytes=0;r->rate=rate;r->channels=ch;r->opened=1;return ZB_OK;
}
int zb_record_push(zb_recorder *r,const void *pcm,uint32_t frames) {
    if(!r->opened||!pcm||frames>ZB_RING/(2*r->channels))return ZB_INVALID;
    if(atomic_load(&r->failed))return ZB_IO;
    uint32_t n=frames*r->channels*2;
    if(ZB_RING-zb_available(&r->ring)<n){atomic_store(&r->failed,1);return ZB_FULL;}
    ring_write(&r->ring,pcm,n);return ZB_OK;
}
int zb_record_drain(zb_recorder *r,uint8_t scratch[ZB_PAGE]) {
    if(!r->opened||atomic_load(&r->failed))return ZB_IO;
    if(plat_sd_state()!=1){atomic_store(&r->failed,1);return ZB_IO;}
    uint32_t n=zb_available(&r->ring);if(n>ZB_PAGE)n=ZB_PAGE;
    if(!n)return ZB_EMPTY;
    if(n>UINT32_MAX-36-r->bytes){atomic_store(&r->failed,1);return ZB_IO;}
    ring_copy(&r->ring,scratch,n);
    if(!write_exact(&r->file,scratch,n)){atomic_store(&r->failed,1);return ZB_IO;}
    r->bytes+=n;ring_consume(&r->ring,n);return ZB_OK;
}
int zb_record_finish(zb_recorder *r,uint8_t scratch[ZB_PAGE]) {
    if(!r->opened)return ZB_INVALID;
    uint8_t h[44]; int ok=!atomic_load(&r->failed);
    while(ok&&zb_available(&r->ring))ok=zb_record_drain(r,scratch)==ZB_OK;
    if(ok&&plat_sd_state()==1){
        wav(h,r->rate,r->channels,r->bytes);
        ok=f_lseek(&r->file,0)==FR_OK&&write_exact(&r->file,h,sizeof h)&&f_sync(&r->file)==FR_OK;
    }else ok=0;
    if(f_close(&r->file)!=FR_OK)ok=0;
    r->opened=0;
    if(!ok||f_rename(r->partial,r->final)!=FR_OK)return ZB_IO;
    return ZB_OK;
}
