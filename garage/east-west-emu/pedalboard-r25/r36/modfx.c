#include "modfx.h"
#include <math.h>
#include <string.h>
#define PI 3.14159265358979323846f
#define TAU (2.f*PI)
static int valid(float x,float lo,float hi){return isfinite(x)&&x>=lo&&x<=hi;}
/* 32-frame coefficient interpolator. The stereo sweep offset is 90 degrees,
   feedback is bounded to .60; no audio limiter/normalizer is concealed here. */
static float coefficient(uint32_t phase,unsigned rate,float depth){
 float u=(float)(phase>>8)*(1.f/16777216.f);
 float f=800.f*exp2f(2.2f*depth*sinf(TAU*u));
 float g=tanf(PI*f/(float)rate);
 return (g-1.f)/(g+1.f);
}
int r36_phaser_init(r36_phaser*s,unsigned rate,unsigned stages,float hz,float depth,float regen,float mix){
 if(!s||(rate!=44100&&rate!=48000)||(stages!=4&&stages!=6)||!valid(hz,.08f,5.f)||!valid(depth,0,1)||!valid(regen,0,.60f)||!valid(mix,0,1))return 0;
 r36_phaser q;memset(&q,0,sizeof q);q.rate=rate;q.stages=stages;q.depth=depth;q.regen=regen;q.mix=mix;
 q.inc=(uint32_t)(hz*(4294967296.f/(float)rate)+.5f);
 q.a[0]=coefficient(0,rate,depth);q.a[1]=coefficient(0x40000000u,rate,depth);*s=q;return 1;
}
void r36_phaser_process(r36_phaser*s,const float*l,const float*r,float*a,float*b,size_t n){
 for(size_t i=0;i<n;i++){
  if(s->tick==0){uint32_t target=s->phase+32u*s->inc;
   for(unsigned ch=0;ch<2;ch++)s->delta[ch]=(coefficient(target+ch*0x40000000u,s->rate,s->depth)-s->a[ch])*(1.f/32.f);
   s->tick=32;
  }
  float in[2]={l[i],r[i]},out[2];
  for(unsigned ch=0;ch<2;ch++){float v=in[ch]+s->regen*s->last[ch];float k=s->a[ch];
   for(unsigned j=0;j<s->stages;j++){float y=k*v+s->ap[ch][j];s->ap[ch][j]=v-k*y;v=y;}
   s->last[ch]=v;out[ch]=s->mix==0?in[ch]:in[ch]+s->mix*(v-in[ch]);s->a[ch]+=s->delta[ch];
  }
  a[i]=out[0];b[i]=out[1];s->phase+=s->inc;s->tick--;
 }
}
/* Balanced sine carrier, stereo phase. Fixed frequency, no dynamic
   modulation/routing yet. Quadrature oscillator avoids per-sample sinf. */
int r36_ring_init(r36_ring*s,unsigned rate,float hz,float fine,float spread,float mix){
 if(!s||(rate!=44100&&rate!=48000)||!valid(hz,1,1600)||!valid(fine,-1,1)||!valid(spread,0,1)||!valid(mix,0,1))return 0;
 float w=TAU*hz*exp2f(fine/12.f)/(float)rate,p=PI*spread;
 r36_ring q={.s=0,.c=1,.ds=sinf(w),.dc=cosf(w),.ss=sinf(p),.cs=cosf(p),.mix=mix,.tick=0};*s=q;return 1;
}
void r36_ring_process(r36_ring*s,const float*l,const float*r,float*a,float*b,size_t n){
 for(size_t i=0;i<n;i++){float x=l[i],y=r[i],sl=s->s,sr=sl*s->cs+s->c*s->ss;
  a[i]=s->mix==0?x:x+s->mix*(x*sl-x);b[i]=s->mix==0?y:y+s->mix*(y*sr-y);
  float sn=sl*s->dc+s->c*s->ds,cn=s->c*s->dc-sl*s->ds;s->s=sn;s->c=cn;
  if(++s->tick==256){float inv=1.f/sqrtf(sn*sn+cn*cn);s->s*=inv;s->c*=inv;s->tick=0;}
 }
}
