#include "dsp/modfx.h"
#define CASES 3u
#define STRIDE 12u
static r36_phaser ph;
static r36_ring rm;
static float l[APP_BLOCK],r[APP_BLOCK];
typedef struct{uint32_t count,max,sum,state,ready,xrun0,xrun1;} result;
static volatile result m[CASES];
static volatile uint32_t seq,done,readyidx=0xffffffffu;
static void setup(unsigned idx){
 if(idx<2){m[idx].state=sizeof ph;m[idx].ready=r36_phaser_init(&ph,44100,idx?6:4,.42f,.8f,.3f,.5f);}
 else{m[idx].state=sizeof rm;m[idx].ready=r36_ring_init(&rm,44100,180,0,.25f,.6f);}
}
void app_init(void){}
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12){
 if(n>APP_BLOCK||seq>=CASES*STRIDE){done=seq>=CASES*STRIDE;for(unsigned i=0;i<2*n;i++)lr[i]=0;return;}
 unsigned idx=seq/STRIDE,k=seq%STRIDE;
 if(readyidx!=idx){for(unsigned i=0;i<2*n;i++)lr[i]=0;return;}
 for(unsigned i=0;i<n;i++){l[i]=(float)((int)((i*89u+31u)%251u)-125)*(1.f/512.f);r[i]=(float)((int)((i*53u+11u)%239u)-119)*(1.f/640.f);}
 if(k==3)m[idx].xrun0=plat_xruns();
 if(m[idx].ready&&k>=3&&k<11&&n==APP_BLOCK){
  uint32_t t=plat_ticks24();
  if(idx<2)r36_phaser_process(&ph,l,r,l,r,n);else r36_ring_process(&rm,l,r,l,r,n);
  uint32_t dt=plat_ticks24()-t;m[idx].count++;m[idx].sum+=dt;if(dt>m[idx].max)m[idx].max=dt;m[idx].xrun1=plat_xruns();
 }
 float scale=(float)master_q12*(2097152.f/4096.f);for(unsigned i=0;i<n;i++){lr[2*i]=(int32_t)(l[i]*scale);lr[2*i+1]=(int32_t)(r[i]*scale);}
 seq++;
}
void app_panic(void){done=1;seq=CASES*STRIDE;}
void app_input_only(void){}
void app_say(const char*a,const char*b){(void)a;(void)b;}
static void bits(unsigned x,uint32_t v){for(unsigned b=0;b<32;b++)if((v>>b)&1u)cv_rect(x+b,0,1,4,C_WHITE);}
void app_frame(void){
 unsigned want=seq/STRIDE;if(want<CASES&&readyidx!=want){setup(want);__asm__ volatile("":::"memory");readyidx=want;}
 cv_begin(240,16,C_BLACK);bits(0,0x52333644u);bits(32,seq);bits(64,plat_xruns());bits(96,done);cv_blit(0,0);
 for(unsigned j=0;j<CASES;j++){cv_begin(240,8,C_BLACK);bits(0,m[j].count);bits(32,m[j].max);bits(64,m[j].sum);bits(96,0);bits(128,m[j].state);bits(160,m[j].ready);bits(192,m[j].count?m[j].xrun1-m[j].xrun0:0);cv_blit(0,16+8*j);}
}
void app_ui_init(void){app_frame();}
