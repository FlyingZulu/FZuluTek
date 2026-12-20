/* Isolated diagnostic bridge, independent state, pool outside process. */
#include "pb24.h"
#include "modfx.h"
#include <stdlib.h>
#include <math.h>
int fx_render(unsigned type,unsigned rate,const float *l,const float*r,float*a,float*b,unsigned n,unsigned block){
 if(!block)return 0;
 if(type>=100){
  const float hz[3]={24,180,880};if(type>102)return 0;
  r36_ring q;if(!r36_ring_init(&q,rate,hz[type-100],0,.25f,.6f))return 0;
  for(unsigned i=0;i<n;){unsigned k=n-i<block?n-i:block;r36_ring_process(&q,l+i,r+i,a+i,b+i,k);i+=k;}
 }else{
  pb_config cfg={.type=type,.rate=rate,.count=4,.mode=0,.value={60,60,60,60},.bpm=120,.head=0,.fbhead=2,.drive=35,.shape=50};pb24 s;
  size_t need=pb24_bytes(&cfg);if(need==(size_t)-1)return 0;void*pool=malloc(need?need:1);if(!pool)return 0;
  int ok=pb24_init(&s,&cfg,pool,need);
  for(unsigned i=0;ok&&i<n;){unsigned k=n-i<block?n-i:block;ok=pb24_process(&s,l+i,r+i,a+i,b+i,0,k);i+=k;}
  free(pool);if(!ok)return 0;
 }
 for(unsigned i=0;i<n;i++)if(!isfinite(a[i])||!isfinite(b[i]))return 0;
 return 1;
}
