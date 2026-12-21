/* Garage R31 diagnostic. No production ABI/parameter mapping.
   Exact donor kernels; every knob/scenario here is a fixture. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <time.h>
#include <math.h>
#include "scoped.h"
#include "n2_core.h"
#include "cadence.h"
#include "pb24.h"
#include "modfx.h"
#include "r10.h"
#include "glo_r02.h"
#define FS 48000u
#define BLOCK 256u
#define CAP 280u
#define PIN 2048u
void west_render_r26(west_voice*,int16_t*,size_t,const west_params*,N2Blend*,int);
typedef struct { west_voice v; west_params p; N2Blend n; west_r30_src src; uint64_t frame; int notch; } lane;
typedef struct {glo_frame f; glo_target rows[4]; glo_command queued; unsigned accepted,rejected,calls;} control;
typedef struct {
 lane l[3]; int16_t raw[3][CAP],wet[CAP],pin[PIN]; int32_t q[3][BLOCK];
 float left[BLOCK],right[BLOCK]; zf_position pos[3]; zf_state fly;
 pb24 multi,pulse,crush; r36_ring ring; control ctl;
} assembly;
static assembly a;
static uint64_t now(void){struct timespec t;assert(clock_gettime(CLOCK_MONOTONIC,&t)==0);return (uint64_t)t.tv_sec*1000000000ull+t.tv_nsec;}
static west_params params(int mode){return (west_params){.note=60,.mode=mode,.gateMode=WEST_LPG,.grainMs=60,.releaseControl=70,.amount=.13f,.decaySeconds=.7f,.fmRatio=2.37f,.fmDepth=.75f,.fmMix=.13f,.attackMs=4,.grainPosition=.2f,.grainSpread=.2f,.grainMix=1,.grainWindow=.8f,.lpg=1};}
static void stage(lane *l,unsigned which){
 memset(l,0,sizeof *l);west_init(&l->v);west_r30_src_reset(&l->src);
 l->p=params(which==0?WEST_FM:WEST_GRANULAR);l->notch=which==1;n2_init(&l->n,l->notch);
 r30_request c={{which==0?"w8":which==1?"w8":"nappe-poche",which==0?R28_CYCLE:which==1?R28_GRAIN:R28_DIRECT,false},which==1?R30_D2_SOFT:R30_REFERENCE};
 r30_request m={{which==0?"fm-piano":NULL,which==0?R28_GRAIN:R28_INTERNAL,false},R30_REFERENCE};
 r28_plan plan;assert(r30_prepare(&plan,c,m));assert(r28_bind(&l->p,&plan));
}
static void render(lane *l,int16_t *out,unsigned n){
 unsigned i=0;
 while(i<n){uint64_t pos=l->frame;unsigned section=(unsigned)((pos/24000)%4),k=24000-(unsigned)(pos%24000);
  if(k>n-i)k=n-i;
  l->p.note=section==0?48:section==1?67:section==2?60:-1;
  west_render_r26(&l->v,out+i,k,&l->p,&l->n,l->notch);
  i+=k;l->frame+=k;
 }
}
static void fx_init(pb24 *s,unsigned t){pb_config p={.type=t,.rate=44100,.count=4,.mode=0,.value={60,60,60,60},.bpm=120,.head=0,.fbhead=2,.drive=35,.shape=50};assert(pb24_bytes(&p)==0);assert(pb24_init(s,&p,NULL,0));}
static bool cont(void *p,uint32_t i){(void)p;(void)i;return false;} /* no invented continuity cert */
static bool accept(void *p,const glo_command *c){control *x=p;x->calls++;x->queued=*c;x->f.last_accepted=c->request;x->accepted++;return true;}
static void controls_init(control *x){
 x->rows[0]=(glo_target){100,41,200,GLO_PLACE,GLO_POST,7};
 x->rows[1]=(glo_target){101,41,201,GLO_CLOCK,GLO_FREE,3};
 x->rows[2]=(glo_target){102,41,202,GLO_RESTART,1,3};
 x->rows[3]=(glo_target){103,301,203,GLO_SWING,50,0};
 x->f=(glo_frame){9,11,13,41,17,19,0,GLO_LIST,4,x->rows};
 assert(glo_frame_ok(&x->f));
}
static void controls(control *x,unsigned b){
 glo_kind which=(glo_kind)(b%3); glo_event e={GLO_ALGO,which,1,true,which==GLO_PLACE?GLO_PRE_M:which==GLO_CLOCK?GLO_SYNC:0,b+1,0};
 if(b%4==3)e=(glo_event){GLO_ALGO,GLO_SWING,1,false,0,b+1,0};
 glo_command c;assert(glo_plan(&x->f,&e,&c)==GLO_READY);assert(glo_route(&x->f,&c,accept,x));
 unsigned n=x->calls;assert(!glo_route(&x->f,&c,accept,x));x->rejected++;
 c.request++;c.epoch++;assert(!glo_route(&x->f,&c,accept,x));x->rejected++;
 assert(x->calls==n); /* fixture admission only, not owner ACK or audible changes */
}
static uint64_t hash(uint64_t h,const void *v,size_t n){const unsigned char*p=v;while(n--)h=(h^*p++)*1099511628211ull;return h;}
enum {VOICE,SRC,FLY,FX,GLO,TOTAL,NST};
static uint64_t sum[NST],peak[NST],samples[15000]; static unsigned counts[NST];
static void rec(unsigned k,uint64_t t){uint64_t d=now()-t;sum[k]+=d;if(d>peak[k])peak[k]=d;counts[k]++;if(k==TOTAL)samples[counts[k]-1]=d;}
static int cmp(const void *p,const void*q){uint64_t x=*(const uint64_t*)p,y=*(const uint64_t*)q;return (x>y)-(x<y);}
int main(int argc,char **argv){
 assert(argc==4);unsigned mode=(unsigned)atoi(argv[1]),blocks=(unsigned)atoi(argv[2]);assert(mode<=2&&blocks>0&&blocks<=15000);
 FILE *f=fopen(argv[3],"wb");assert(f);
 for(unsigned i=0;i<3;i++)stage(&a.l[i],i);
 lane pinvoice;stage(&pinvoice,0);render(&pinvoice,a.pin,PIN);
 a.pos[0]=(zf_position){0,.1f};a.pos[1]=(zf_position){1024,.9f};a.pos[2]=(zf_position){PIN-1,.1f};
 zf_window spec={.audio=a.pin,.position=a.pos,.begin=0,.frames=PIN,.capacity=PIN,.positions=3,.fade=128,.rate=FS,.revision=1,.kit=2,.format=ZF_PCM16,.lanes=1},win;
 assert(zf_prepare(&win,&spec,UINT64_MAX));assert(zf_init(&a.fly,1,2,PIN,FS,ZF_PCM16,1));assert(zf_bind(&a.fly,&win));
 assert(r36_ring_init(&a.ring,44100,180,0,.25f,.6f));fx_init(&a.multi,PB_MULTI);fx_init(&a.pulse,PB_PULSE);fx_init(&a.crush,PB_CRUSH);controls_init(&a.ctl);
 uint64_t rawhash[3]={14695981039346656037ull,14695981039346656037ull,14695981039346656037ull},mixhash=14695981039346656037ull,flyhash=mixhash;unsigned dry=0,wet=0,joins=0,none=0;
 for(unsigned b=0;b<blocks;b++){
  uint64_t total=now(),t=now();unsigned n=west_r30_src_required(&a.l[0].src,BLOCK);assert(n<=CAP);
  for(unsigned j=0;j<3;j++){assert(west_r30_src_required(&a.l[j].src,BLOCK)==n);render(&a.l[j],a.raw[j],n);}
  rec(VOICE,t);
  if(mode){
   t=now();
   if(b%128==0)assert(zf_set(&a.fly,1,2,1,(b%256)?0:1,128));
   /* Current R10 scout candidate, two WAIT lanes on same pinned trajectory. */
   for(unsigned j=0;j<2;j++){float live=j?.25f:.75f;zm_param p={.phase=ZM_WAIT,.value=live,.target=.1f,.gap=.1f-live};r10_result r;
    assert(r10_scan(&a.fly,1,2,a.fly.next,n,&p,&live,0,cont,NULL,&r));if(r.join==UINT32_MAX)none++;else joins++;}
   bool off=a.fly.wet==0.f&&a.fly.target==0.f&&!a.fly.ramp;
   assert(zf_process(&a.fly,1,2,a.fly.next,a.raw[0],a.wet,n,NULL,0));
   if(off){assert(!memcmp(a.raw[0],a.wet,n*sizeof(int16_t)));dry++;}else wet++;
   rec(FLY,t);
  }
  t=now();
  for(unsigned j=0;j<3;j++)assert(west_r30_src_process(&a.l[j].src,j==0&&mode?a.wet:a.raw[j],n,a.q[j],BLOCK));
  rec(SRC,t);
  t=now();
  for(unsigned i=0;i<BLOCK;i++){float y=((float)a.q[0][i]+(float)a.q[1][i]+(float)a.q[2][i])*(1.f/(3.f*8388608.f));a.left[i]=y;a.right[i]=y;}
  if(mode){r36_ring_process(&a.ring,a.left,a.right,a.left,a.right,BLOCK);assert(pb24_process(&a.multi,a.left,a.right,a.left,a.right,0,BLOCK));assert(pb24_process(&a.pulse,a.left,a.right,a.left,a.right,0,BLOCK));assert(pb24_process(&a.crush,a.left,a.right,a.left,a.right,0,BLOCK));}
  for(unsigned i=0;i<BLOCK;i++)assert(isfinite(a.left[i])&&isfinite(a.right[i]));
  rec(FX,t);
  if(mode==2){t=now();controls(&a.ctl,b);rec(GLO,t);}
  rec(TOTAL,total);
  /* Hash/output comparison excluded from processing timings. */
  for(unsigned i=0;i<3;i++)rawhash[i]=hash(rawhash[i],a.raw[i],n*sizeof(int16_t));
  if(mode)flyhash=hash(flyhash,a.wet,n*sizeof(int16_t));
  mixhash=hash(mixhash,a.left,sizeof a.left);mixhash=hash(mixhash,a.right,sizeof a.right);
  for(unsigned i=0;i<3;i++)assert(fwrite(a.raw[i],sizeof(int16_t),n,f)==n);
  assert(fwrite(a.left,sizeof(float),BLOCK,f)==BLOCK);assert(fwrite(a.right,sizeof(float),BLOCK,f)==BLOCK);
 }
 assert(!fclose(f));qsort(samples,blocks,sizeof(samples[0]),cmp);
 printf("mode=%u blocks=%u frames44=%u west_frames=%llu raw=%016llx,%016llx,%016llx mix=%016llx fly=%016llx dry=%u wet=%u wait_joins=%u wait_no_join=%u accepted=%u refused=%u\n",mode,blocks,blocks*BLOCK,(unsigned long long)a.l[0].frame,(unsigned long long)rawhash[0],(unsigned long long)rawhash[1],(unsigned long long)rawhash[2],(unsigned long long)mixhash,(unsigned long long)flyhash,dry,wet,joins,none,a.ctl.accepted,a.ctl.rejected);
 const char *names[]={"voices","src","fly","fx_mix","glo","total"};
 for(unsigned i=0;i<NST;i++)if(counts[i])printf("%s mean_us=%.3f peak_us=%.3f count=%u\n",names[i],(double)sum[i]/counts[i]/1000.,peak[i]/1000.,counts[i]);
 printf("p99_us=%.3f p999_us=%.3f host_assembly_bytes=%zu voice_lane=%zu fx_states=%zu fly=%zu pin=%zu control=%zu src_state=%zu\n",samples[(blocks*99)/100]/1000.,samples[(blocks*999)/1000]/1000.,sizeof a,sizeof(lane),sizeof a.multi+sizeof a.pulse+sizeof a.crush+sizeof a.ring,sizeof a.fly,sizeof a.pin,sizeof a.ctl,sizeof(west_r30_src));
 return 0;
}
