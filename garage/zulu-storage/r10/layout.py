from pathlib import Path
import sys
w=Path(sys.argv[1])
p=w/'port/boost.h';s=p.read_text()
s=s.replace('enum { ZB_RING = 16384, ZB_PAGE = 4096, ZB_TRACKS = 4 };','''enum { ZB_RING = 16384, ZB_PAGE = 4096, ZB_TRACKS = 4, ZB_REC_MAX=65536, ZB_POOL_BYTES=98304 };
/* Garage R10: preallocated pool, slices pinned until STOP. */
#ifndef ZB_REC_PROFILE
#define ZB_REC_PROFILE 1
#endif''')
s=s.replace('uint8_t bytes[ZB_RING];','uint8_t *bytes;\n    uint32_t cap;')
s=s.replace('uint8_t staging[ZB_PAGE];','uint8_t pcm_pool[ZB_POOL_BYTES] __attribute__((aligned(4)));\n    uint8_t staging[ZB_PAGE];')
s=s.replace('void zb_init(zb_storage *z);','void zb_init(zb_storage *z);\nint zb_layout(zb_storage *z,unsigned tracks,unsigned capture_capacity);')
p.write_text(s)
p=w/'port/boost.c';s=p.read_text()
s=s.replace('for(unsigned i=0;i<ZB_TRACKS;i++) ring_init(&z->reader[i].ring);\n    ring_init(&z->recorder.ring); za_init(&z->recorder.failed,0);','(void)zb_layout(z,ZB_TRACKS,ZB_RING); za_init(&z->recorder.failed,0);')
pos=s.index('uint32_t zb_available')
s=s[:pos]+'''/* Control only, all readers and recorder closed. Validate before any mutation.
 * Cannot move pointers while a callback or file owner has retained them. */
int zb_layout(zb_storage *z,unsigned tracks,unsigned cap){
    if(!z||!tracks||tracks>ZB_TRACKS||
       (cap!=ZB_RING&&cap!=2*ZB_RING&&cap!=ZB_REC_MAX)||
       tracks*ZB_RING+cap>ZB_POOL_BYTES||z->recorder.opened)return ZB_INVALID;
    for(unsigned i=0;i<ZB_TRACKS;i++)if(z->reader[i].opened)return ZB_INVALID;
    for(unsigned i=0;i<ZB_TRACKS;i++){
        zb_ring *r=&z->reader[i].ring;
        r->cap=i<tracks?ZB_RING:0;r->bytes=i<tracks?z->pcm_pool+i*ZB_RING:NULL;ring_init(r);
    }
    zb_ring *r=&z->recorder.ring;
    r->cap=cap;r->bytes=z->pcm_pool+tracks*ZB_RING;ring_init(r);
    return ZB_OK;
}
''' + s[pos:]
s=s.replace('off=put&(ZB_RING-1)','off=put&(r->cap-1)').replace('off=get&(ZB_RING-1)','off=get&(r->cap-1)').replace('uint32_t a=ZB_RING-off','uint32_t a=r->cap-off')
s=s.replace('if(r->opened||!format_ok','if(r->opened||!r->ring.cap||!format_ok')
s=s.replace('if(!r->opened||!out||frames>ZB_RING/(2*r->channels))','if(!r->opened||!out||frames>r->ring.cap/(2*r->channels))')
s=s.replace('if(!r->opened||!pcm||frames>ZB_RING/(2*r->channels))','if(!r->opened||!pcm||frames>r->ring.cap/(2*r->channels))')
s=s.replace('if(ZB_RING-zb_available(&r->ring)<n)','if(r->ring.cap-zb_available(&r->ring)<n)')
s=s.replace('if(!q||n>ZB_RING)','if(!q||n>r->ring.cap)')
p.write_text(s)
p=w/'port/boost_worker.c';s=p.read_text()
s=s.replace('used>ZB_RING','used>r->ring.cap').replace('head=ZB_RING-used','head=r->ring.cap-used')
s=s.replace('head>ZB_RING','head>r->ring.cap')
# avoid overflow at expanded capture capacity; rates 44100/48000, 1 or 2 channels, divisible by 600.
s=s.replace('if(rate&&rate<=192000u&&(best==UINT_MAX||head*best_rate<best_head*rate)){','if(!rate||rate>192000u||rate%600u)continue;\n        rate/=600u; /* exact common factor, product <= 65536*320 */\n        if(best==UINT_MAX||head*best_rate<best_head*rate){')
p.write_text(s)
p=w/'app.c';s=p.read_text()
# candidates: all active 4 tracks reserve 32K; idle slots lend memory to 64K at a new take.
i=s.index('static void start(void){')
s=s[:i]+'''static unsigned rec_cap(void){
    if(!ZB_REC_PROFILE)return ZB_RING;
    return tracks<=2?ZB_REC_MAX:2*ZB_RING;
}
''' + s[i:]
# native mem_start earlier needs forward decl
s=s.replace('#ifndef PLAT_HOST\n/* Memory-only','static unsigned rec_cap(void);\n#ifndef PLAT_HOST\n/* Memory-only',1)
s=s.replace('static void mem_start(void){','static void mem_start(void){\n    if(zb_layout(&storage,tracks,rec_cap())!=ZB_OK){r08_badfx++;return;}')
s=s.replace('    partial[3]=final[3]', '    if(zb_layout(&storage,tracks,rec_cap())!=ZB_OK){stage=W_ERROR;return;}\n    partial[3]=final[3]',1)
s=s.replace('get&(ZB_RING-1)','get&(r->cap-1)')
# expose diagnostics both host and native, no reset beyond take boundaries
s=s.replace('static uint32_t arm_ms;','static uint32_t arm_ms;\nstatic volatile uint32_t r10_water,r10_readmin=ZB_RING,r10_cap;')
s=s.replace('    if(!za_load(&running)||n>APP_BLOCK)return;','    if(!za_load(&running)||n>APP_BLOCK)return;\n    r10_cap=storage.recorder.ring.cap;\n    uint32_t used=zb_available(&storage.recorder.ring);if(used>r10_water)r10_water=used;\n    for(unsigned t=0;t<tracks;t++){uint32_t u=zb_available(&storage.reader[t].ring);if(u<r10_readmin)r10_readmin=u;}')
s=s.replace('    else if(witness_eq(what,"r08_count"))','    else if(witness_eq(what,"r10_water"))*got=(int)r10_water;\n    else if(witness_eq(what,"r10_readmin"))*got=(int)r10_readmin;\n    else if(witness_eq(what,"r10_cap"))*got=(int)r10_cap;\n    else if(witness_eq(what,"r08_count"))')
p.write_text(s)
