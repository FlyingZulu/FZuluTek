#include "boost_safe.h"
#include <string.h>
static int32_t get16(const uint8_t *p) {
    unsigned x=p[0]|((unsigned)p[1]<<8);
    return x>=32768 ? (int32_t)x-65536 : (int32_t)x;
}
static void put16(uint8_t *p,int32_t x) {
    uint16_t u=(uint16_t)x;
    p[0]=(uint8_t)u;p[1]=(uint8_t)(u>>8);
}
int zs_init(zs_voice *v,zb_reader *r) {
    if(!v||!r||!r->opened||(r->channels!=1&&r->channels!=2))return ZB_INVALID;
    memset(v,0,sizeof *v);v->reader=r;atomic_init(&v->fault,0);
    return ZB_OK;
}
void zs_media_fault(zs_voice *v){atomic_store_explicit(&v->fault,1,memory_order_release);}
static void start_down(zs_voice *v) {
    if(!v->waiting){
        v->waiting=1;v->down=ZS_FADE;v->up=0;
        for(unsigned c=0;c<2;c++)v->anchor[c]=v->last[c];
    }
}
static void silent(zs_voice *v,uint8_t *p,uint32_t frames,unsigned ch) {
    for(uint32_t i=0;i<frames;i++){
        if(v->down)v->down--;
        for(unsigned c=0;c<ch;c++){
            v->last[c]=v->anchor[c]*(int32_t)v->down/ZS_FADE;
            put16(p+2*(i*ch+c),v->last[c]);
        }
    }
}
int zs_render(zs_voice *v,void *pcm,uint32_t frames) {
    if(!v||!v->reader||!pcm)return ZB_INVALID;
    zb_reader *r=v->reader;unsigned ch=r->channels;
    if((ch!=1&&ch!=2)||frames>ZB_RING/(2*ch)||!r->opened)return ZB_INVALID;
    unsigned fault=atomic_load_explicit(&v->fault,memory_order_acquire);
    uint8_t *p=pcm;
    if(!frames)return fault?ZB_IO:ZB_OK;
    if(fault){start_down(v);silent(v,p,frames,ch);return ZB_IO;}
    if(v->waiting){
        uint32_t needed=frames*ch*2;
        if(needed<ZS_PREFILL)needed=ZS_PREFILL;
        if(v->down||zb_available(&r->ring)<needed){silent(v,p,frames,ch);return ZB_EMPTY;}
        v->waiting=0;v->up=ZS_FADE;
    }
    int rc=zb_reader_render(r,p,frames);
    if(rc==ZB_EMPTY){start_down(v);silent(v,p,frames,ch);return rc;}
    if(rc!=ZB_OK)return rc;
    if(!v->up){
        for(unsigned c=0;c<ch;c++)v->last[c]=get16(p+2*((frames-1)*ch+c));
        return ZB_OK; /* bit-identical stable blocks; no per-sample processing */
    }
    for(uint32_t i=0;i<frames;i++){
        unsigned gain=v->up?ZS_FADE-v->up+1:ZS_FADE;
        if(v->up)v->up--;
        for(unsigned c=0;c<ch;c++){
            uint8_t *s=p+2*(i*ch+c);int32_t x=get16(s);
            if(gain!=ZS_FADE){x=x*(int32_t)gain/ZS_FADE;put16(s,x);}
            v->last[c]=x;
        }
    }
    return ZB_OK;
}
