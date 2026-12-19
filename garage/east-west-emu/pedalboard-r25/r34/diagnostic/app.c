/* Diagnostic only: a 32-frame slice inside a 256-frame callback. Sequential
 * shared pool only for lab measurements; not a production FX allocation. */
#include "dsp/pb24.h"
#ifdef R34_ELIGIBLE_FULL
#define CASES 8u
#define KERNEL_FRAMES 256u
#define POOL_FLOATS 55036u
#else
#define CASES 26u
#define KERNEL_FRAMES 32u
#define POOL_FLOATS 82800u
#endif
#define STRIDE 12u
static float pool[POOL_FLOATS] PLAT_POOL __attribute__((aligned(8)));
static pb24 s;
static float l[APP_BLOCK],r[APP_BLOCK];
static pr ratios[KERNEL_FRAMES];
static volatile uint32_t seq,done,ok,readyidx=0xffffffffu;
typedef struct {uint32_t count,max,min,sum,pool,state,xrun0,xrun1,ready;} result;
static volatile result m[CASES];
static unsigned type(unsigned idx){
#ifdef R34_ELIGIBLE_FULL
 static const uint8_t ids[]={1,2,9,11,12,18,22,23};return ids[idx];
#else
 return idx<=14?idx:idx<=16?14:idx-2;
#endif
 }
static void setup(unsigned idx){
 pb_config cfg={.type=type(idx),.rate=44100,.count=4,.mode=0,.shimmer=idx==15?1:idx==16?2:0,.value={60,60,60,60},.bpm=120,.head=0,.fbhead=2,.drive=35,.shape=50};
 size_t need=pb24_bytes(&cfg);m[idx].pool=need;m[idx].state=sizeof s;
 ok=need<=sizeof pool&&pb24_init(&s,&cfg,pool,sizeof pool);
 if(ok)for(size_t i=0;i<need/4;i++)pool[i]=(float)((int)((i*17u+37u)%251u)-125)*(1.f/2048.f);
 for(unsigned i=0;i<KERNEL_FRAMES;i++)ratios[i]=i<16?2:1.8877486253633868;
 m[idx].ready=ok;
}
void app_init(void){}
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12){
 if(n>APP_BLOCK){for(unsigned j=0;j<2*n;j++)lr[j]=0;return;}
 if(seq>=CASES*STRIDE){done=1;for(unsigned i=0;i<2*n;i++)lr[i]=0;return;}
 unsigned idx=seq/STRIDE,k=seq%STRIDE;
 for(unsigned i=0;i<n;i++){l[i]=(float)((int)((i*89u+31u)%251u)-125)*(1.f/512.f);r[i]=(float)((int)((i*53u+11u)%239u)-119)*(1.f/640.f);}
 /* For the eligible full-block run, prepare at UI time with dry audio. */
#ifdef R34_ELIGIBLE_FULL
 if(readyidx!=idx){for(unsigned i=0;i<2*n;i++)lr[i]=0;return;}
#else
 if(!k)setup(idx);
#endif
 if(k==3){m[idx].min=0xffffffffu;m[idx].xrun0=plat_xruns();}
 if(ok&&k>=3&&k<11&&n>=KERNEL_FRAMES){
  uint32_t t=plat_ticks24();pb24_process(&s,l,r,l,r,idx==16?ratios:0,KERNEL_FRAMES);uint32_t dt=plat_ticks24()-t;
  m[idx].count++;m[idx].sum+=dt;if(dt>m[idx].max)m[idx].max=dt;if(dt<m[idx].min)m[idx].min=dt;m[idx].xrun1=plat_xruns();
 }
 float scale=(float)master_q12*(2097152.f/4096.f);for(unsigned i=0;i<n;i++){lr[2*i]=(int32_t)(l[i]*scale);lr[2*i+1]=(int32_t)(r[i]*scale);}
 seq++;
}
void app_panic(void){done=1;seq=CASES*STRIDE;}
void app_input_only(void){}
void app_say(const char*a,const char*b){(void)a;(void)b;}
static void bits(unsigned x,uint32_t v){for(unsigned b=0;b<32;b++)if((v>>b)&1u)cv_rect(x+b,0,1,4,C_WHITE);}
void app_frame(void){
 /* Machine-readable 1-bit diagnostic chart, not product UI. */
#ifdef R34_ELIGIBLE_FULL
 unsigned want=seq/STRIDE;
 if(want<CASES&&readyidx!=want){setup(want);__asm__ volatile("":::"memory");readyidx=want;}
#endif
 cv_begin(240,16,C_BLACK);bits(0,0x52333444u);bits(32,seq);bits(64,plat_xruns());bits(96,done);cv_blit(0,0);
 for(unsigned j=0;j<CASES;j++){
  cv_begin(240,8,C_BLACK);bits(0,m[j].count);bits(32,m[j].max);bits(64,m[j].sum);bits(96,m[j].pool);bits(128,m[j].state);bits(160,m[j].ready);bits(192,m[j].count?m[j].xrun1-m[j].xrun0:0);cv_blit(0,16+8*j);
 }
}
void app_ui_init(void){app_frame();}
