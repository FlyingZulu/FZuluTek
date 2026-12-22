/* Host model only: CPU0 foreground + ISR, 1/2/4 readers; no real IRQ/SPSC threads. */
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include "pressure.h"
typedef struct { uint32_t put,get,cap; } ring;
static uint32_t rng=0xfedcba98u;
static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static void irq_step(ring *rec, ring *rd,unsigned n) {
    if(rec->cap-(rec->put-rec->get)>=1024u) rec->put+=1024u;
    for(unsigned i=0;i<n;i++)if(rd[i].put-rd[i].get>=512u) rd[i].get+=512u;
}
static uint64_t test_snapshot(void) {
    uint64_t tested=0;
    for(unsigned n=1;n<=4;n*=2)for(unsigned j=0;j<50000;j++) {
        ring rec={0,0,53248u},rd[4];
        rec.get=rnd()&~3u; rec.put=rec.get+(rnd()%53u)*1024u;
        for(unsigned t=0;t<n;t++){
            rd[t]=(ring){0,rnd()&~1u,26624u};rd[t].put=rd[t].get+(rnd()%53u)*512u;
        }
        /* Every subset of preemption boundaries: between owner reads,
           immediately before lock; optional IRQ after unlock. */
        for(unsigned mask=0;mask<(1u<<(n+2));mask++){
            ring a=rec,b[4];for(unsigned t=0;t<n;t++)b[t]=rd[t];
            uint32_t own_rec=a.get, own_put[4], delta[4];
            if(mask&1u)irq_step(&a,b,n);
            for(unsigned t=0;t<n;t++){
                own_put[t]=b[t].put;
                if(mask&(2u<<t))irq_step(&a,b,n);
            }
            /* lock: exact legacy oracle at SAME instant, not same wall time */
            uint32_t irq_rec=a.put,ref_rec=a.put-a.get,ref[4];
            for(unsigned t=0;t<n;t++){delta[t]=b[t].get;ref[t]=b[t].put-b[t].get;}
            if(mask&(1u<<(n+1)))irq_step(&a,b,n); /* unlocked */
            assert(irq_rec-own_rec==ref_rec);
            assert(irq_rec-own_rec<=a.put-a.get); /* conservative REC data */
            for(unsigned t=0;t<n;t++){
                assert(own_put[t]-delta[t]==ref[t]);
                assert(ref[t]>=b[t].put-b[t].get); /* conservative room */
            }
            tested++;
        }
    }
    return tested;
}
enum { PERIOD=139264, CAP=13312, PENDING=256, WARN=2205, CRIT=882 };
static void test_phase(void) {
    /* phase = integer ticks from blackout start to next callback, [0,period).
       Count callbacks strictly before first effective replenishment; at an
       equal boundary test the adverse ordering separately via +1 tick. */
    const unsigned deficits[]={0,128,256,512,1024};
    const unsigned lags[]={0,1,PERIOD/2,PERIOD};
    puts("stall_ms,deficit_frames,lag_ticks,phases,minimum_frames,warn_or_worse,critical,invalid,max_callbacks");
    for(unsigned ms=180;ms<=240;ms+=60)
    for(unsigned d=0;d<sizeof deficits/sizeof *deficits;d++)
    for(unsigned l=0;l<sizeof lags/sizeof *lags;l++){
        unsigned min=UINT32_MAX,warn=0,crit=0,invalid=0,maxcb=0;
        uint32_t end=ms*24000u+lags[l];
        for(unsigned phase=0;phase<PERIOD;phase++){
            unsigned count= end>phase ? 1u+(end-1u-phase)/PERIOD : 0u;
            /* independent oracle by repeated tick addition */
            unsigned oracle=0;for(uint32_t t=phase;t<end;t+=PERIOD)oracle++;
            assert(count==oracle);if(count>maxcb)maxcb=count;
            unsigned frames=CAP-deficits[d]; unsigned spent=count*PENDING;
            frames=frames>spent?frames-spent:0u;
            zp_margin reader=zp_bytes(CAP*2u,frames*2u,1,PENDING,0);
            zp_margin rec=zp_bytes(CAP*4u,(CAP-frames)*4u,2,PENDING,1);
            assert(reader.valid&&rec.valid&&reader.frames==rec.frames);
            unsigned level=zp_level(reader,WARN,CRIT);
            if(reader.frames<min)min=reader.frames;
            warn+=(level==ZP_WARN||level==ZP_CRIT);crit+=level==ZP_CRIT;invalid+=level==ZP_INVALID;
        }
        printf("%u,%u,%u,%u,%u,%u,%u,%u,%u\n",ms,deficits[d],lags[l],PERIOD,min,warn,crit,invalid,maxcb);
    }
}
int main(void){
    printf("snapshot_interleavings=%llu\n",(unsigned long long)test_snapshot());
    test_phase();return 0;
}
