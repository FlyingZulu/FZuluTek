#include "glo_r02.h"
#ifdef HOST_TEST
#include <stdio.h>
#endif
typedef struct {
 glo_frame f;
 glo_target t[GLO_KIND_COUNT];
 uint32_t calls,accepted;
 bool refuse;
 glo_command queued;
} fixture;
static unsigned checks,failures,hash,accepted,refused;
#define CHECK(x) do { checks++;if(!(x)){failures++; \
  hash=(hash^checks)*16777619u; \
  REPORT(#x,__LINE__); } }while(0)
#ifdef HOST_TEST
#define REPORT(x,l) fprintf(stderr,"FAIL %d: %s\n",(l),(x))
#else
#define REPORT(x,l) ((void)0)
#endif
static void mix(uint32_t v){hash=(hash^v)*16777619u;}
static void row(fixture *a,glo_kind k,uint32_t instance,int32_t val,uint8_t mask){
 glo_target t={100u+(unsigned)k,instance,200u+(unsigned)k,k,val,mask};
 a->t[a->f.count++]=t;
}
static glo_target *target(fixture *a,glo_kind k){
 for(size_t i=0;i<a->f.count;i++)if(a->t[i].kind==k)return &a->t[i];
 return NULL;
}
static void init(fixture *a,glo_screen s,unsigned inst){
 *a=(fixture){.f={.revision=0}};
 a->f=(glo_frame){9,11,13,inst,17,19,0,s,0,a->t};
 if(s==GLO_CLOSED)return;
 /* Purposefully scrambled descriptors. Tokens fictitious, never native IDs. */
 row(a,GLO_BACK,300,0,0);
 if(s==GLO_TEMPO){
  row(a,GLO_TAP,301,0,0);row(a,GLO_SIGNATURE,301,44,0);row(a,GLO_BPM,301,1240,0);row(a,GLO_SWING,301,50,0);
 }else{
  row(a,GLO_SAVE_OPEN,302,0,0);
  if(inst){row(a,GLO_RESTART,inst,1,3);row(a,GLO_PLACE,inst,GLO_POST,7);}
  row(a,GLO_SWING,301,50,0);row(a,GLO_FLY_OPEN,303,0,0);
  if(inst)row(a,GLO_CLOCK,inst,GLO_FREE,3);
  row(a,GLO_TEMPO_OPEN,301,0,0);
 }
}
static bool accept(void *p,const glo_command *c){
 fixture *a=p;a->calls++;
 if(a->refuse)return false;
 /* Owner-side queue admission only. Do not write audible/effective values.
  * Watermark published atomically under same dispatcher lock. */
 a->queued=*c;a->f.last_accepted=c->request;a->accepted++;accepted++;
 mix((uint32_t)c->kind);mix(c->parameter);mix((uint32_t)c->value);mix((uint32_t)c->delta);mix(c->tick);
 return true;
}
static glo_event ev(glo_input i,glo_kind k,int16_t d,bool choice,int32_t v,uint32_t n,uint32_t tick){
 return (glo_event){i,k,d,choice,v,n,tick};
}
static glo_result plan(fixture *a,glo_event e,glo_command *c){return glo_plan(&a->f,&e,c);}
static void no_route(fixture *a,glo_command c){
 uint32_t n=a->calls, w=a->f.last_accepted;
 CHECK(!glo_route(&a->f,&c,accept,a));
 CHECK(a->calls==n&&a->f.last_accepted==w);refused++;
}
static void no_plan(fixture *a,glo_event e){
 glo_command c={.revision=0};c.request=0xdeadbeefu;c.kind=GLO_BACK;
 CHECK(plan(a,e,&c)==GLO_REJECTED);
 CHECK(c.request==0xdeadbeefu&&c.kind==GLO_BACK);refused++;
}
static void test_order(void){
 for(unsigned mode=0;mode<3;mode++)for(unsigned inst=0;inst<2;inst++){
  fixture a;init(&a,(glo_screen)mode,inst?41:0);
  glo_kind ks[GLO_KIND_COUNT];size_t n=77;
  CHECK(glo_order(&a.f,ks,&n));
  CHECK(n==(mode==GLO_LIST?(inst?7u:4u):mode==GLO_TEMPO?4u:0u));
  if(mode!=GLO_TEMPO)for(size_t j=1;j<n;j++)CHECK(ks[j]>ks[j-1]);
  if(mode==GLO_LIST&&inst)CHECK(ks[0]==GLO_PLACE&&ks[3]==GLO_TEMPO_OPEN&&ks[4]==GLO_SWING);
  if(mode==GLO_TEMPO)CHECK(ks[0]==GLO_BPM&&ks[1]==GLO_SIGNATURE&&ks[2]==GLO_SWING&&ks[3]==GLO_TAP);
 }
}
static void test_commands(void){
 fixture a;glo_command c;init(&a,GLO_LIST,41);
 CHECK(plan(&a,ev(GLO_SELECT,GLO_PLACE,1,false,0,0,0),&c)==GLO_LOCAL);
 CHECK(a.calls==0&&a.f.last_accepted==0);
 CHECK(plan(&a,ev(GLO_ALGO,GLO_PLACE,1,true,GLO_PRE_M,1,0),&c)==GLO_READY);
 CHECK(c.kind==GLO_PLACE&&c.owner==100&&c.parameter==200&&c.target_instance==41&&c.expected==GLO_POST&&c.value==GLO_PRE_M);
 CHECK(glo_route(&a.f,&c,accept,&a));
 CHECK(target(&a,GLO_PLACE)->value==GLO_POST); /* no optimistic update */
 no_route(&a,c); /* duplicate before ACK */
 /* only fixture owner may publish applied snapshot after ack */
 target(&a,GLO_PLACE)->value=GLO_PRE_M;a.f.revision++;
 no_route(&a,c);
 CHECK(plan(&a,ev(GLO_ALGO,GLO_CLOCK,1,true,GLO_SYNC,2,0),&c)==GLO_READY);
 CHECK(glo_route(&a.f,&c,accept,&a));
 CHECK(target(&a,GLO_RESTART)->value==1&&target(&a,GLO_CLOCK)->value==GLO_FREE);
 target(&a,GLO_CLOCK)->value=GLO_SYNC;a.f.revision++;
 CHECK(plan(&a,ev(GLO_ALGO,GLO_RESTART,-1,true,0,3,0),&c)==GLO_READY);
 CHECK(glo_route(&a.f,&c,accept,&a));
 CHECK(target(&a,GLO_CLOCK)->value==GLO_SYNC&&target(&a,GLO_RESTART)->value==1);
 CHECK(plan(&a,ev(GLO_ALGO,GLO_SWING,2,false,0,4,0),&c)==GLO_READY&&c.delta==2&&c.target_instance==301&&c.kind==GLO_SWING);
 a.refuse=true;uint32_t w=a.f.last_accepted;CHECK(!glo_route(&a.f,&c,accept,&a));CHECK(a.f.last_accepted==w&&target(&a,GLO_SWING)->value==50);a.refuse=false;
 CHECK(glo_route(&a.f,&c,accept,&a));
 /* Open actions delegate, no direct save or recall. */
 for(unsigned k=GLO_TEMPO_OPEN;k<=GLO_SAVE_OPEN;k++){
  if(k==GLO_SWING)continue;
  CHECK(plan(&a,ev(GLO_ACTIVATE,(glo_kind)k,0,false,0,5+k,0),&c)==GLO_READY&&c.op==GLO_OP_OPEN);
  CHECK(glo_route(&a.f,&c,accept,&a));
 }
 CHECK(plan(&a,ev(GLO_EXISTING_BACK,GLO_PLACE,0,false,0,40,0),&c)==GLO_READY&&c.kind==GLO_BACK&&c.op==GLO_OP_BACK);
 CHECK(glo_route(&a.f,&c,accept,&a));
 /* Separate tempo scope, SELECT BPM / ALGO signature / GLO taps. No swing editing here. */
 init(&a,GLO_TEMPO,41);
 CHECK(plan(&a,ev(GLO_SELECT,GLO_SIGNATURE,-3,false,0,1,0),&c)==GLO_READY&&c.kind==GLO_BPM&&c.delta==-3);
 CHECK(glo_route(&a.f,&c,accept,&a));
 CHECK(plan(&a,ev(GLO_ALGO,GLO_SWING,2,false,0,2,0),&c)==GLO_READY&&c.kind==GLO_SIGNATURE);
 CHECK(glo_route(&a.f,&c,accept,&a));
 for(unsigned i=0;i<4;i++){uint32_t tick=0xffffff00u+i*500u;
  CHECK(plan(&a,ev(GLO_TAP_GLO,GLO_BPM,0,false,0,3+i,tick),&c)==GLO_READY&&c.tick==tick);
  CHECK(glo_route(&a.f,&c,accept,&a));
 }
 CHECK(plan(&a,ev(GLO_EXISTING_BACK,GLO_BPM,0,false,0,7,0),&c)==GLO_READY);
 CHECK(glo_route(&a.f,&c,accept,&a));
 CHECK(target(&a,GLO_BPM)->value==1240&&target(&a,GLO_SIGNATURE)->value==44);
 init(&a,GLO_CLOSED,0);
 CHECK(plan(&a,ev(GLO_TAP_GLO,GLO_BPM,0,false,0,1,1),&c)==GLO_UNHANDLED);
 CHECK(a.calls==0);
}
static void test_negative(void){
 fixture a;glo_command c,b;init(&a,GLO_LIST,41);
 CHECK(plan(&a,ev(GLO_ALGO,GLO_PLACE,1,true,GLO_PRE_M,1,0),&c)==GLO_READY);
 #define MUT(field,v) do {b=c;b.field=(v);no_route(&a,b);}while(0)
 MUT(revision,0);MUT(revision,10);MUT(kit,12);MUT(page,14);MUT(instance,42);MUT(epoch,18);
 MUT(global_scope,20);MUT(request,0);MUT(owner,0);MUT(owner,999);MUT(target_instance,301);
 MUT(parameter,201);MUT(screen,GLO_TEMPO);MUT(input,GLO_TAP_GLO);MUT(kind,GLO_CLOCK);
 MUT(op,GLO_OP_OPEN);MUT(expected,GLO_PRE_C);MUT(value,GLO_POST);MUT(value,-1);MUT(value,3);
 MUT(delta,1);MUT(tick,42);
 #undef MUT
 /* Capability removed without changing revision: reject even so. */
 target(&a,GLO_PLACE)->allowed=3;no_route(&a,c);
 no_plan(&a,ev(GLO_ALGO,GLO_PLACE,1,true,GLO_PRE_M,1,0));
 no_plan(&a,ev(GLO_ALGO,GLO_PLACE,1,false,0,1,0));
 no_plan(&a,ev(GLO_ALGO,GLO_PLACE,0,true,GLO_PRE_C,1,0));
 no_plan(&a,ev(GLO_TAP_GLO,GLO_PLACE,0,false,0,1,100));
 no_plan(&a,ev(GLO_ACTIVATE,GLO_SWING,0,false,0,1,0));
 no_plan(&a,ev(GLO_ALGO,GLO_SAVE_OPEN,1,false,0,1,0));
 no_plan(&a,ev(GLO_ALGO,GLO_SWING,0,false,0,1,0));
 no_plan(&a,ev(GLO_ALGO,GLO_SWING,1,false,0,0,0));
 no_plan(&a,ev(GLO_ALGO,GLO_SWING,1,true,70,1,0));
 no_plan(&a,ev(GLO_EXISTING_BACK,GLO_PLACE,1,false,0,1,0));
 /* Fail-closed on malformed owner frames. */
 init(&a,GLO_LIST,41);target(&a,GLO_PLACE)->owner=0;CHECK(!glo_frame_ok(&a.f));no_route(&a,c);
 init(&a,GLO_LIST,41);target(&a,GLO_PLACE)->instance=42;CHECK(!glo_frame_ok(&a.f));
 init(&a,GLO_LIST,41);target(&a,GLO_PLACE)->allowed=1;CHECK(!glo_frame_ok(&a.f));
 init(&a,GLO_LIST,41);target(&a,GLO_PLACE)->allowed=6;CHECK(!glo_frame_ok(&a.f));
 init(&a,GLO_LIST,41);target(&a,GLO_PLACE)->value=9;CHECK(!glo_frame_ok(&a.f));
 init(&a,GLO_LIST,41);target(&a,GLO_CLOCK)->allowed=8;CHECK(!glo_frame_ok(&a.f));
 init(&a,GLO_LIST,41);target(&a,GLO_RESTART)->kind=GLO_PLACE;CHECK(!glo_frame_ok(&a.f));
 init(&a,GLO_LIST,41);target(&a,GLO_CLOCK)->parameter=target(&a,GLO_PLACE)->parameter;CHECK(!glo_frame_ok(&a.f));
 init(&a,GLO_LIST,41);a.f.count=GLO_KIND_COUNT+1;CHECK(!glo_frame_ok(&a.f));
 init(&a,GLO_LIST,41);a.f.targets=NULL;CHECK(!glo_frame_ok(&a.f));
 init(&a,GLO_LIST,0);no_plan(&a,ev(GLO_ALGO,GLO_PLACE,1,true,GLO_PRE_M,1,0));
 init(&a,GLO_TEMPO,41);
 no_plan(&a,ev(GLO_ACTIVATE,GLO_SWING,0,false,0,1,0));
 no_plan(&a,ev(GLO_TAP_GLO,GLO_TAP,1,false,0,1,1));
 CHECK(plan(&a,ev(GLO_SELECT,GLO_BPM,1,false,0,1,0),&c)==GLO_READY);
 b=c;b.kind=GLO_SIGNATURE;b.owner=target(&a,GLO_SIGNATURE)->owner;b.parameter=target(&a,GLO_SIGNATURE)->parameter;b.expected=44;no_route(&a,b);
 b=c;b.kind=GLO_SWING;b.owner=target(&a,GLO_SWING)->owner;b.parameter=target(&a,GLO_SWING)->parameter;b.expected=50;no_route(&a,b);
 init(&a,GLO_LIST,41);CHECK(plan(&a,ev(GLO_ALGO,GLO_PLACE,1,true,GLO_PRE_C,1,0),&c)==GLO_READY);
 a.f.page++;no_route(&a,c);a.f.page--;a.f.kit++;no_route(&a,c);a.f.kit--;a.f.epoch++;no_route(&a,c);
}
static void test_matrix(void){
 /* Enumerate all advertised semantic choices, including forbidden and same;
  * vary context token (four racks of fixture, not physical mapping). */
 for(unsigned inst=40;inst<44;inst++)for(unsigned k=GLO_PLACE;k<=GLO_RESTART;k++){
  unsigned max=k==GLO_PLACE?7u:3u;
  for(unsigned mask=1;mask<=max;mask++)for(unsigned old=0;old<4;old++)for(int v=-1;v<=4;v++){
   fixture a;init(&a,GLO_LIST,inst);glo_target *t=target(&a,(glo_kind)k);
   t->value=(int32_t)old;t->allowed=(uint8_t)mask;
   bool legal=(mask&(mask-1u))!=0&&(mask&(1u<<old))!=0&&(k!=GLO_PLACE||(mask&1u)!=0);
   CHECK(glo_frame_ok(&a.f)==legal);
   bool pass=legal&&v>=0&&v<4&&(mask&(1u<<(unsigned)v))&&v!=(int)old;
   glo_command c;glo_result res=plan(&a,ev(GLO_ALGO,(glo_kind)k,1,true,v,1,0),&c);
   CHECK(res==(pass?GLO_READY:GLO_REJECTED));
   if(pass){CHECK(glo_route(&a.f,&c,accept,&a));CHECK(t->value==(int32_t)old);no_route(&a,c);}
   else{CHECK(!a.calls);refused++;}
  }
 }
}
static void exercise(volatile uint32_t *r){
 checks=failures=accepted=refused=0;hash=2166136261u;
 test_order();test_commands();test_negative();test_matrix();
 r[1]=checks;r[2]=failures;r[3]=accepted;r[4]=refused;r[5]=hash;
 r[6]=(uint32_t)sizeof(glo_frame);r[7]=(uint32_t)sizeof(glo_target);r[8]=(uint32_t)sizeof(glo_command);
 r[0]=0x474c4f32u;
}
#ifdef HOST_TEST
int main(void){uint32_t r[9];exercise(r);for(unsigned i=0;i<9;i++)printf("%08x\n",r[i]);return r[2]!=0;}
#else
void probe_main(void){exercise((volatile uint32_t *)0x01c10000);}
#endif
