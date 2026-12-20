/* Sequential full block measurement, diagnostic only. Chain 7 includes rejected
   precision variants, deliberately NEVER considered admission or firmware. */
#include "dsp/pb24.h"
#include "dsp/modfx.h"
#define CASES 13u
#define STRIDE 12u
#define POOL_FLOATS 1700u
static float pool[POOL_FLOATS] PLAT_POOL __attribute__((aligned(8)));
static pb24 s[6];
static r36_ring rm;
static float l[APP_BLOCK],r[APP_BLOCK];
typedef struct {uint32_t count,max,sum,pool,state,ready,xrun0,xrun1;} result;
static volatile result m[CASES];
static volatile uint32_t seq,done,readyidx=0xffffffffu;
static unsigned types[]={PB_MULTI,PB_CRUSH,PB_DECI,PB_FEED,PB_MATIERE,PB_PULSE};
static unsigned active_mask,ring_on;
static int initpb(unsigned slot,unsigned type,unsigned stress){
 pb_config cfg={.type=type,.rate=44100,.count=4,.mode=0,.value={60,60,60,60},.bpm=120,.head=0,.fbhead=2,.drive=35,.shape=50};
 if(stress&&type==PB_MULTI){cfg.mode=1;cfg.value[0]=10;cfg.value[1]=91;cfg.value[2]=23;cfg.value[3]=100;}
 if(stress&&type==PB_FEED){cfg.mode=1;cfg.value[0]=0;cfg.value[1]=100;cfg.value[3]=100;}
 if(stress&&type==PB_PULSE){cfg.mode=1;cfg.value[0]=10;cfg.value[1]=91;cfg.value[2]=100;}
 size_t need=pb24_bytes(&cfg);unsigned idx=seq/STRIDE;
 if(need>sizeof pool-m[idx].pool)return 0;
 int ok=pb24_init(&s[slot],&cfg,pool+m[idx].pool/4,need);
 if(ok){m[idx].pool+=need;m[idx].state+=sizeof(pb24);active_mask|=1u<<slot;}
 return ok;
}
static void setup(unsigned idx){
 active_mask=ring_on=0;int ok=1;
 if(idx==1||idx==8||idx==9){
  ring_on=r36_ring_init(&rm,44100,180,0,.25f,.6f);
  ok=ring_on;m[idx].state+=sizeof(rm);
 }
 if(idx>=2&&idx<=7)ok&=initpb(idx-2,types[idx-2],0);
 if(idx==8){ok&=initpb(0,PB_MULTI,0);ok&=initpb(5,PB_PULSE,0);}
 if(idx==9){for(unsigned j=0;j<6;j++)ok&=initpb(j,types[j],0);}
 if(idx==10)ok&=initpb(0,PB_MULTI,1);
 if(idx==11)ok&=initpb(3,PB_FEED,1);
 if(idx==12)ok&=initpb(5,PB_PULSE,1);
 m[idx].ready=ok;
}
void app_init(void){}
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12){
 if(n>APP_BLOCK||seq>=CASES*STRIDE){done=seq>=CASES*STRIDE;for(unsigned i=0;i<2*n;i++)lr[i]=0;return;}
 unsigned idx=seq/STRIDE,k=seq%STRIDE;
 if(readyidx!=idx){for(unsigned i=0;i<2*n;i++)lr[i]=0;return;}
 for(unsigned i=0;i<n;i++){unsigned j=i+k*APP_BLOCK;l[i]=(float)((int)((j*89u+31u)%251u)-125)*(1.f/512.f);r[i]=(float)((int)((j*53u+11u)%239u)-119)*(1.f/640.f);}
 if(k==3)m[idx].xrun0=plat_xruns();
 if(m[idx].ready&&k>=3&&k<11&&n==APP_BLOCK){
  uint32_t t=plat_ticks24();
  if(ring_on)r36_ring_process(&rm,l,r,l,r,n);
  for(unsigned j=0;j<6;j++)if(active_mask&(1u<<j))pb24_process(&s[j],l,r,l,r,0,n);
  uint32_t dt=plat_ticks24()-t;m[idx].count++;m[idx].sum+=dt;if(dt>m[idx].max)m[idx].max=dt;m[idx].xrun1=plat_xruns();
 }
 /* Scope excludes fixture, I/O and safe monitor conversion. This clamp is
    diagnostic DAC safety only, not a purported Pedalboard limiter. */
 float scale=(float)master_q12*(2097152.f/4096.f);for(unsigned i=0;i<n;i++){
  float a=l[i]>1?1:l[i]<-1?-1:l[i],b=r[i]>1?1:r[i]<-1?-1:r[i];
  lr[2*i]=(int32_t)(a*scale);lr[2*i+1]=(int32_t)(b*scale);
 }
 seq++;
}
void app_panic(void){done=1;seq=CASES*STRIDE;}
void app_input_only(void){}
void app_say(const char*a,const char*b){(void)a;(void)b;}
static void bits(unsigned x,uint32_t v){for(unsigned b=0;b<32;b++)if((v>>b)&1u)cv_rect(x+b,0,1,4,C_WHITE);}
void app_frame(void){
 unsigned want=seq/STRIDE;if(want<CASES&&readyidx!=want){setup(want);__asm__ volatile("":::"memory");readyidx=want;}
 cv_begin(240,16,C_BLACK);bits(0,0x52333944u);bits(32,seq);bits(64,plat_xruns());bits(96,done);cv_blit(0,0);
 for(unsigned j=0;j<CASES;j++){
  cv_begin(240,8,C_BLACK);bits(0,m[j].count);bits(32,m[j].max);bits(64,m[j].sum);bits(96,m[j].pool);bits(128,m[j].state);bits(160,m[j].ready);bits(192,m[j].count?m[j].xrun1-m[j].xrun0:0);cv_blit(0,16+8*j);
 }
}
void app_ui_init(void){app_frame();}
