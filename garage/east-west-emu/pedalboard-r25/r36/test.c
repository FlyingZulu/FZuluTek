#include "modfx.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N 240000
static float l[N],r[N],a[N],b[N],c[N],d[N];
static void effect(int type,unsigned rate,unsigned block,unsigned stages,float hz,float dep,float reg,float mix,float*outa,float*outb,unsigned n){
 r36_phaser p;r36_ring q;
 if(type==0)assert(r36_phaser_init(&p,rate,stages,hz,dep,reg,mix));
 else assert(r36_ring_init(&q,rate,hz,dep,reg,mix));
 for(unsigned i=0;i<n;){unsigned m=n-i<block?n-i:block;if(type==0)r36_phaser_process(&p,l+i,r+i,outa+i,outb+i,m);else r36_ring_process(&q,l+i,r+i,outa+i,outb+i,m);i+=m;}
}
int main(void){
 unsigned cases=0;double worst=0;
 for(unsigned rate=44100;rate<=48000;rate+=3900)
 for(unsigned type=0;type<2;type++)
 for(unsigned variant=0;variant<8;variant++){
  unsigned n=rate*4;
  for(unsigned i=0;i<n;i++){float env=i<rate*2?1.f:0.f;l[i]=env*(.2f*sinf(i*.037f)+.13f*sinf(i*.29f))+(i==0?.4f:0);r[i]=env*.21f*cosf(i*.051f);}
  float hz=type?(variant&1?1600:1):(variant&1?5:.08f),dep=type?(variant&2?1:-1):(variant&2?1:0),reg=type?(variant&2?1:0):(variant&2?.6f:0),mix=variant&4?1:0;
  unsigned stages=variant&2?6:4;
  effect(type,rate,256,stages,hz,dep,reg,mix,a,b,n);
  for(unsigned block=1;block<=37;block+=36){effect(type,rate,block,stages,hz,dep,reg,mix,c,d,n);assert(!memcmp(a,c,n*sizeof(float))&&!memcmp(b,d,n*sizeof(float)));}
  if(mix==0)assert(!memcmp(a,l,n*sizeof(float))&&!memcmp(b,r,n*sizeof(float)));
  for(unsigned i=0;i<n;i++){assert(isfinite(a[i])&&isfinite(b[i]));worst=fmax(worst,fmax(fabsf(a[i]),fabsf(b[i])));}
  cases++;
 }
 r36_phaser p;memset(&p,0x55,sizeof p);r36_phaser p0=p;assert(!r36_phaser_init(&p,44100,5,1,1,.6f,1));assert(!memcmp(&p,&p0,sizeof p));
 r36_ring q;memset(&q,0x55,sizeof q);r36_ring q0=q;assert(!r36_ring_init(&q,44100,2000,0,0,1));assert(!memcmp(&q,&q0,sizeof q));
 /* Ring mod sideband witness: 400Hz mono input, 100Hz sine carrier, 1s full wet;
    correlations at 300, 500, and original 400Hz. */
 unsigned n=44100;for(unsigned i=0;i<n;i++)l[i]=r[i]=.4f*cosf(6.283185307f*400.f*i/n);
 effect(1,44100,37,4,100,0,0,1,a,b,n);
 double mag[3];unsigned hz[3]={300,400,500};
 for(unsigned k=0;k<3;k++){double x=0,y=0;for(unsigned i=0;i<n;i++){double ph=6.283185307179586*hz[k]*i/n;x+=a[i]*cos(ph);y+=a[i]*sin(ph);}mag[k]=2*hypot(x,y)/n;}
 assert(mag[0]>.19&&mag[2]>.19&&mag[1]<.0001);
 printf("PASS %u extreme cases, 44.1/48k, partition 1/37/256 identical, MIX0 identity, invalid init atomic; max peak %.8g; sidebands 300/400/500 Hz %.8g %.8g %.8g; host state phaser=%zu ring=%zu bytes\n",cases,worst,mag[0],mag[1],mag[2],sizeof(r36_phaser),sizeof(r36_ring));return 0;
}
