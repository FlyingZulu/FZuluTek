/* R02 harness reused verbatim except renamed top-level main in generated copy. */
#include "r02_helpers.inc"
#include "boost_safe.h"
#include "boost_worker.h"
#include <pthread.h>
#include <sched.h>
#include <limits.h>

static int32_t signed_word(const uint8_t *p) {
    unsigned x=from(p);return x>=32768?(int32_t)x-65536:(int32_t)x;
}
static void fresh(void){
    static uint8_t work[FF_MAX_SS];
    plat_sd_stop();memset(um.img,0,UM_BLOCKS*512u);um_plug();
    T(plat_sd_start()==SD_E_NOFS);
    T(f_mkfs("",0,work,sizeof work)==FR_OK&&plat_sd_start()==0);
}
static void anticlick(unsigned ch,unsigned rate){
    zs_voice v; uint8_t b[1024];uint32_t pos=0;uint32_t n=ZB_PAGE/(ch*2);
    zb_init(&z);fixture("T.WAV",7,rate,ch,3001);
    zb_reader *r=&z.reader[0];T(zb_reader_open(r,"T.WAV",rate,ch)==ZB_OK);
    T(zs_init(&v,r)==ZB_OK);T(zb_reader_fill(r,z.staging)==ZB_OK);
    uint32_t cmds=um.cmds;int32_t last[2]={0};
    while(pos<n){
        unsigned f=n-pos;if(f>37)f=37;
        T(zs_render(&v,b,f)==ZB_OK);
        for(unsigned i=0;i<f;i++)for(unsigned c=0;c<ch;c++)
            T(from(b+2*(i*ch+c))==sample(7,(pos+i)%3001,c));
        for(unsigned c=0;c<ch;c++)last[c]=signed_word(b+2*((f-1)*ch+c));
        pos+=f;
    }
    T(zb_available(&r->ring)==0&&um.cmds==cmds);
    unsigned step=0,maxdelta=0;
    for(unsigned j=0;j<3;j++){
        unsigned f=j==0?1:j==1?37:80;
        T(zs_render(&v,b,f)==ZB_EMPTY);
        for(unsigned i=0;i<f;i++,step++)for(unsigned c=0;c<ch;c++){
            unsigned gain=step<ZS_FADE?ZS_FADE-step-1:0;
            int32_t x=signed_word(b+2*(i*ch+c));
            T(x==last[c]*(int32_t)gain/ZS_FADE);
            int32_t prev=last[c]*(int32_t)(step<ZS_FADE?ZS_FADE-step:0)/ZS_FADE;
            unsigned d=(unsigned)abs(x-prev);if(d>maxdelta)maxdelta=d;
        }
    }
    T(maxdelta<=512&&um.cmds==cmds&&zb_available(&r->ring)==0);
    T(zb_reader_fill(r,z.staging)==ZB_OK);cmds=um.cmds;
    for(unsigned j=0;j<3;j++){
        unsigned f=j==0?1:j==1?37:80;
        T(zs_render(&v,b,f)==ZB_OK);
        for(unsigned i=0;i<f;i++)for(unsigned c=0;c<ch;c++){
            uint16_t u=sample(7,(pos+i)%3001,c);int32_t x=u>=32768?(int32_t)u-65536:u;
            unsigned i0=(pos-n)+i+1,gain=i0>ZS_FADE?ZS_FADE:i0;
            T(signed_word(b+2*(i*ch+c))==x*(int32_t)gain/ZS_FADE);
        }
        pos+=f;
    }
    T(um.cmds==cmds);uint32_t remain=zb_available(&r->ring);
    /* Actual read failure in model after removal, then worker publishes fault. */
    um.session=0;T(zb_reader_fill(r,z.staging)==ZB_IO);zs_media_fault(&v);
    cmds=um.cmds;T(zs_render(&v,b,128)==ZB_IO);
    for(unsigned i=ZS_FADE-1;i<128;i++)for(unsigned c=0;c<ch;c++)T(from(b+2*(i*ch+c))==0);
    T(zb_available(&r->ring)==remain&&um.cmds==cmds);
    um_plug();T(plat_sd_start()==0);cmds=um.cmds;
    T(zs_render(&v,b,256)==ZB_IO);
    for(unsigned i=0;i<256*ch;i++)T(from(b+2*i)==0);
    T(zb_available(&r->ring)==remain&&um.cmds==cmds);
    (void)zb_reader_close(r);
    T(f_unlink("T.WAV")==FR_OK);
    printf("PASS anti-click rate=%u ch=%u down_max_pcm_step=%u blocks=1/37/80 sticky_fault=1\n",rate,ch,maxdelta);
}

static _Atomic unsigned done;
static zs_voice voices[4];
static uint32_t turns,operations,idle;
static void *worker(void *unused) {
    (void)unused;turns=operations=idle=0;zs_worker w={0};
    while(!atomic_load_explicit(&done,memory_order_acquire)){
        int rc=zs_worker_tick(&w,&z,voices);
        T(rc==ZB_OK||rc==ZB_EMPTY);
        if(rc==ZB_OK)operations++;else{idle++;sched_yield();}
        turns++;
    }
    return NULL;
}
static void selector(void){
    zb_init(&z);zs_worker w={0};
    T(zs_worker_select(&w,&z)==UINT_MAX);
    for(unsigned i=0;i<4;i++){z.reader[i].opened=1;z.reader[i].rate=48000;z.reader[i].channels=1;atomic_store(&z.reader[i].ring.put,4096);}
    T(zs_worker_select(&w,&z)==0);w.next=2;T(zs_worker_select(&w,&z)==2);
    z.reader[1].channels=2;T(zs_worker_select(&w,&z)==1);
    z.recorder.opened=1;z.recorder.rate=48000;z.recorder.channels=2;atomic_store(&z.recorder.ring.put,ZB_RING);
    T(zs_worker_select(&w,&z)==4);
    atomic_store(&z.recorder.failed,1);z.reader[1].io_error=1;
    T(zs_worker_select(&w,&z)==2);
    for(unsigned i=0;i<4;i++)atomic_store(&z.reader[i].ring.put,ZB_RING);
    T(zs_worker_select(&w,&z)==UINT_MAX);
    puts("PASS selector urgent reader/recorder, rotating ties, no I/O eligible on idle");
}
static void concurrent(unsigned rate,unsigned ch) {
    uint32_t len[]={8191,12001,16403,19013};
    const uint32_t frames=245760;uint8_t b[4][1024],mix[1024],verify[1024];
    char names[4][16];FIL f;UINT got;pthread_t t;
    zb_init(&z);atomic_init(&done,0);
    for(unsigned i=0;i<4;i++){
        snprintf(names[i],sizeof names[i],"C%u.WAV",i);
        fixture(names[i],i,rate,ch,len[i]);
        T(zb_reader_open(&z.reader[i],names[i],rate,ch)==ZB_OK);
        T(zs_init(&voices[i],&z.reader[i])==ZB_OK);
        atomic_store(&z.reader[i].ring.get,UINT32_MAX-511);
        atomic_store(&z.reader[i].ring.put,UINT32_MAX-511);
        for(unsigned j=0;j<4;j++)T(zb_reader_fill(&z.reader[i],z.staging)==ZB_OK);
    }
    T(zb_record_open(&z.recorder,"C.PART","C.WAV",rate,2)==ZB_OK);
    atomic_store(&z.recorder.ring.get,UINT32_MAX-511);
    atomic_store(&z.recorder.ring.put,UINT32_MAX-511);
    T(pthread_create(&t,NULL,worker,NULL)==0);
    unsigned waits=0;uint64_t elapsed=0,max=0;
    for(uint32_t p=0;p<frames;p+=256){
        /* Test pacing OUTSIDE candidate callback, not a deadline or production policy. */
        uint64_t deadline=now_ns()+5000000000ull;
        for(;;){
            int ready=ZB_RING-zb_available(&z.recorder.ring)>=1024;
            for(unsigned k=0;k<4;k++)ready&=zb_available(&z.reader[k].ring)>=256*ch*2;
            if(ready)break;
            waits++;T(now_ns()<deadline);sched_yield();
        }
        uint64_t start=now_ns();
        for(unsigned k=0;k<4;k++)T(zs_render(&voices[k],b[k],256)==ZB_OK);
        for(unsigned i=0;i<256;i++)for(unsigned c=0;c<2;c++){
            unsigned sum=0;for(unsigned k=0;k<4;k++)sum+=from(b[k]+2*(i*ch+(ch==1?0:c)));
            little(mix+2*(i*2+c),(uint16_t)sum);
        }
        T(zb_record_push(&z.recorder,mix,256)==ZB_OK);
        uint64_t cost=now_ns()-start;elapsed+=cost;if(cost>max)max=cost;
        for(unsigned k=0;k<4;k++)for(unsigned i=0;i<256;i++)for(unsigned c=0;c<ch;c++)
            T(from(b[k]+2*(i*ch+c))==sample(k,(p+i)%len[k],c));
    }
    atomic_store_explicit(&done,1,memory_order_release);T(pthread_join(t,NULL)==0);
    T(zb_record_finish(&z.recorder,z.staging)==ZB_OK);
    T(f_open(&f,"C.WAV",FA_READ)==FR_OK&&f_size(&f)==44+frames*4&&f_lseek(&f,44)==FR_OK);
    for(uint32_t p=0;p<frames;p+=256){
        T(f_read(&f,verify,1024,&got)==FR_OK&&got==1024);
        for(unsigned i=0;i<256;i++)for(unsigned c=0;c<2;c++){
            unsigned sum=0;for(unsigned k=0;k<4;k++)sum+=sample(k,(p+i)%len[k],ch==1?0:c);
            T(from(verify+2*(i*2+c))==(uint16_t)sum);
        }
    }
    T(f_close(&f)==FR_OK&&f_unlink("C.WAV")==FR_OK);
    for(unsigned k=0;k<4;k++)T(zb_reader_close(&z.reader[k])==ZB_OK&&f_unlink(names[k])==FR_OK);
    printf("PASS threaded rate=%u ch=%u frames_per_reader=%u master_frames=%u turns=%u page_ops=%u idle=%u pacing_yields=%u mean_ns=%llu max_ns=%llu\n",rate,ch,frames,frames,turns,operations,idle,waits,(unsigned long long)(elapsed/(frames/256)),(unsigned long long)max);
}
static void removal_all(void){
    uint8_t b[1024]={0};uint32_t remain[4];FILINFO st;zb_init(&z);
    for(unsigned k=0;k<4;k++){
        char name[16];snprintf(name,sizeof name,"L%u.WAV",k);
        fixture(name,k,48000,1,3001);
        T(zb_reader_open(&z.reader[k],name,48000,1)==ZB_OK);
        T(zs_init(&voices[k],&z.reader[k])==ZB_OK);
        T(zb_reader_fill(&z.reader[k],z.staging)==ZB_OK);
        T(zs_render(&voices[k],b,256)==ZB_OK);
        remain[k]=zb_available(&z.reader[k].ring);
    }
    T(zb_record_open(&z.recorder,"L.PART","L.WAV",48000,2)==ZB_OK);
    T(zb_record_push(&z.recorder,b,256)==ZB_OK);
    um.session=0;T(plat_sd_state()==SD_E_NOCARD);
    uint32_t cmds=um.cmds;zs_worker_media_lost(&z,voices);
    zs_worker w={0};T(zs_worker_tick(&w,&z,voices)==ZB_EMPTY);
    for(unsigned k=0;k<4;k++){
        T(zs_render(&voices[k],b,256)==ZB_IO);
        for(unsigned i=ZS_FADE-1;i<256;i++)T(from(b+2*i)==0);
        T(zb_available(&z.reader[k].ring)==remain[k]);
    }
    T(zb_record_push(&z.recorder,b,256)==ZB_IO&&um.cmds==cmds);
    T(zb_record_finish(&z.recorder,z.staging)==ZB_IO);
    for(unsigned k=0;k<4;k++)(void)zb_reader_close(&z.reader[k]);
    um_plug();T(plat_sd_start()==0);T(f_stat("L.WAV",&st)==FR_NO_FILE);
    for(unsigned k=0;k<4;k++){
        char name[16];snprintf(name,sizeof name,"L%u.WAV",k);
        T(f_stat(name,&st)==FR_OK&&st.fsize==44+3001*2);T(f_unlink(name)==FR_OK);
    }
    puts("PASS global media loss: 4 readers fade, recorder refuses final, originals remain");
}
int main(void){
    T(upstream_main()==0);fresh();selector();
    for(unsigned rate=44100;rate<=48000;rate+=3900)for(unsigned ch=1;ch<=2;ch++)anticlick(ch,rate);
    for(unsigned rate=44100;rate<=48000;rate+=3900)for(unsigned ch=1;ch<=2;ch++)concurrent(rate,ch);
    removal_all();
    printf("RESULT R03 10/10; reader_frames_exact_threaded=3932160; master_frames_exact=983040; voice_bytes=%zu all4_bytes=%zu fault_lock_free=%d\n",sizeof(zs_voice),4*sizeof(zs_voice),atomic_is_lock_free(&voices[0].fault));
    free(um.img);free(sdm.img);return 0;
}
