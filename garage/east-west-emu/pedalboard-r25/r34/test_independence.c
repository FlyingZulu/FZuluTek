#include "pb24.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N 4096
int main(void){
 static float l[N],r[N],a[N],b[N],x[N],y[N],z[N],w[N];
 static pr ratios[N];
 for(unsigned i=0;i<N;i++){l[i]=((int)(i%81)-40)*(1.f/128.f);r[i]=((int)(i%73)-36)*(1.f/137.f);ratios[i]=i<2048?2:1.8877486253633868;}
 unsigned cases=0;
 for(unsigned rate=44100;rate<=48000;rate+=3900)for(unsigned t=0;t<PB_COUNT;t++)for(unsigned sh=0;sh<=(t==PB_SHIM?2u:0u);sh++){
  pb_config p={.type=t,.rate=rate,.count=4,.mode=1,.shimmer=sh,.value={60,60,60,60},.bpm=120,.head=1,.fbhead=2,.drive=35,.shape=50},q=p;q.value[0]=23;q.value[1]=80;
  size_t n=pb24_bytes(&p),m=pb24_bytes(&q);assert(n!=(size_t)-1&&m!=(size_t)-1);
  void*pa=malloc(n?n:1),*pb=malloc(n?n:1),*pc=malloc(m?m:1);assert(pa&&pb&&pc);
  pb24 s,ref,other;assert(pb24_init(&s,&p,pa,n)&&pb24_init(&ref,&p,pb,n)&&pb24_init(&other,&q,pc,m));
  assert(pb24_process(&ref,l,r,a,b,ratios,N));memcpy(x,l,sizeof x);memcpy(y,r,sizeof y);
  for(unsigned i=0;i<N;i+=37){unsigned count=N-i<37?N-i:37;
   assert(pb24_process(&s,x+i,y+i,x+i,y+i,ratios+i,count));
   assert(pb24_process(&other,r+i,l+i,z+i,w+i,ratios+i,count));
  }
  assert(!memcmp(a,x,sizeof a)&&!memcmp(b,y,sizeof b));
  free(pa);free(pb);free(pc);cases++;
 }
 printf("PASS %u independent/in-place/partitioned cases at 44.1/48 kHz; %u stereo frames compared\n",cases,cases*N);
}
