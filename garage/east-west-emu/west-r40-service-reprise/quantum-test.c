/* Model of exact quantum expression used by prepare.py; not target I/O. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned select_q(unsigned max,unsigned credit,unsigned cap,unsigned off){
    assert(max==512||max==1024||max==2048);
    assert(credit>=512&&off<cap&&off%512==0);
    unsigned q=max;while(q>credit||q>cap-off)q>>=1;return q;
}
static uint32_t rng=0x9ec5123u;
static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static uint8_t sample(uint32_t x){return (uint8_t)((x*29u+(x>>13)*19u)^0x5du);}
int main(void){
 uint64_t nc=0,wraps=0,bytes=0,irq=0;
 for(unsigned cap=26624;cap<=53248;cap+=26624)for(unsigned off=0;off<cap;off+=512)
 for(unsigned credit=512;credit<=cap;credit+=512)for(unsigned max=512;max<=2048;max*=2){
  unsigned q=select_q(max,credit,cap,off);
  assert(q>=512&&q<=max&&q<=credit&&q<=cap-off&&q%512==0);
  assert(q==max||2*q>credit||2*q>cap-off);
  nc++;wraps+=q<max&&2*q>cap-off;
 }
 /* Model reader (background producer, ISR consumer) and recorder
    (ISR producer, background consumer) with physical offsets independent
    of wrapping uint32 occupancy cursors. 512/1024/2048 all exact. */
 for(unsigned rec=0;rec<2;rec++)for(unsigned max=512;max<=2048;max*=2){
  unsigned cap=rec?53248:26624,po=0,go=0;uint32_t p=0xfffffe00u,g=p;
  uint8_t *ring=calloc(cap,1);assert(ring);
  for(unsigned i=0;i<200000;i++){
   unsigned used=p-g,step=rec?1024:512;assert(used<=cap);
   if(!rec){
    unsigned credit=cap-used;if(credit>=512){
     unsigned q=select_q(max,credit,cap,po);
     /* Consumer ISR can only free additional room after snapshot. */
     if(used>=step&&(rnd()&1)){for(unsigned k=0;k<step;k++)assert(ring[(go+k)%cap]==sample(g+k));g+=step;go=(go+step)%cap;irq++;}
     for(unsigned k=0;k<q;k++)ring[po+k]=sample(p+k);
     p+=q;po=(po+q)%cap;bytes+=q;assert(p-g<=cap);
    }
    if(p-g>=step&&(rnd()&1)){for(unsigned k=0;k<step;k++)assert(ring[(go+k)%cap]==sample(g+k));g+=step;go=(go+step)%cap;}
   }else{
    if(cap-used>=step){for(unsigned k=0;k<step;k++)ring[(po+k)%cap]=sample(p+k);p+=step;po=(po+step)%cap;}
    unsigned credit=p-g;if(credit>=512&&(rnd()&3)){
     unsigned q=select_q(max,credit,cap,go);
     /* Producer ISR may add committed data after snapshot, not retract it. */
     if(cap-credit>=step&&(rnd()&1)){for(unsigned k=0;k<step;k++)ring[(po+k)%cap]=sample(p+k);p+=step;po=(po+step)%cap;irq++;}
     for(unsigned k=0;k<q;k++)assert(ring[go+k]==sample(g+k));
     g+=q;go=(go+q)%cap;bytes+=q;assert(p-g<=cap);
    }
   }
  }
  free(ring);
 }
 printf("R40 quantum exact: %llu credit/offset selections, %llu physical wrap clamps; %llu bytes, %llu interleavings\n",(unsigned long long)nc,(unsigned long long)wraps,(unsigned long long)bytes,(unsigned long long)irq);
}
