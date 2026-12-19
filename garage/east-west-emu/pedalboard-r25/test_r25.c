/* Host-only fixture. Reuses exact R20/R21; token identities, values and traces are synthetic.
   No parameter owner or DSP is implemented. No mapping by face in production. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main r21_legacy_main
#include "test_ui_r21.c"
#undef main
#pragma GCC diagnostic pop
static const char *const k4_new[24]={"MIX","MIX","MIX",NULL,"STEREO","STEREO","SHAPE","SHAPE",NULL,"TONE","WIDTH",NULL,NULL,"DAMP","GAIN","TONE",NULL,"DITHER","JITTER",NULL,NULL,"ROOT","RELEASE",NULL};
typedef struct{const ui20_frame *current;ui20_command seen;unsigned calls;bool accept;} Stub;
static bool backend(void *ctx,const ui20_command *c){Stub *b=ctx;b->seen=*c;b->calls++;return b->accept;}
static bool dispatch(void *ctx,const ui20_command *c){Stub *b=ctx;return ui20_gate_route(b->current,c,backend,b);}
static uint16_t old[240*240];
static void paint(zu_surface *s,ui20_state *u,ui20_frame *f,ui21_view *v){
 for(int i=0;i<240*240;i++)s->pixels[i]=0x1234;
 CHECK(ui21_render_page(s,u,f,v));CHECK(data[0]==0xabcd&&data[240*240+1]==0xdcba);
 for(int i=0;i<240*46;i++)CHECK(s->pixels[i]==0x1234);
}
static unsigned compare(const zu_surface *s,int x0,int y0,int x1,int y1){
 unsigned d=0;
 for(int y=0;y<240;y++)for(int x=0;x<240;x++)if(old[y*240+x]!=s->pixels[y*240+x]){
   CHECK(x>=x0&&x<=x1&&y>=y0&&y<=y1);d++;
 }
 return d;
}
int main(void){
 zu_surface s={data+1,240,240,240};data[0]=0xabcd;data[240*240+1]=0xdcba;
 unsigned routes=0,frames=0,labels_missing=0,layout_cases=0;
 for(unsigned face=0;face<24;face++)for(unsigned n=1;n<=3;n++)for(unsigned slot=0;slot<n;slot++)for(unsigned detail=0;detail<=1;detail++){
  ui20_frame f;ui21_view v;ui20_state u;fixture(&f,&v,UI20_PB,n,(face+24-slot)%24,0);
  ui20_init(&u,UI20_PB);ui20_slot *a=&f.slots[slot];ui21_visual *m=&v.slots[slot];
  CHECK(m->face==face);CHECK(ui20_select_instance(&u,&f,a->instance));
  // Other cards may already carry their new K4. Distinct test-only tokens.
  for(unsigned j=0;j<n;j++)if(j!=slot&&k4_new[v.slots[j].face]){
   f.slots[j].p[3]=(ui20_param){0x1a30+j,k4_new[v.slots[j].face],61,61,0,ui21_face_color(UI20_PB,v.slots[j].face),0};
  }
  if(detail)v.detail_instance=a->instance;
  paint(&s,&u,&f,&v);memcpy(old,s.pixels,sizeof old);
  Stub b={.current=&f,.accept=true};
  if(k4_new[face]){
   CHECK(!a->p[3].parameter);
   CHECK(ui20_event_apply(&u,&f,(ui20_event){UI20_K_DELTA,3,1},dispatch,&b)==UI20_REJECTED);CHECK(!b.calls);
   /* Deliberately independent fixture token, not inferred runtime mapping. */
   a->p[3]=(ui20_param){0x1a25,k4_new[face],61,61,0,ui21_face_color(UI20_PB,face),0};
  }
  int x=detail?2:(int)(240*slot/n+2),w=detail?236:(int)(240*(slot+1)/n-2-x);
  int kx=detail?x+w*7/8:x+w*3/4,ky=detail?86:121,r=detail?17:w>100?15:w>80?13:12,lw=detail?w/4:w/2;
  paint(&s,&u,&f,&v);
  unsigned d=compare(&s,kx-lw/2-2,ky-r-2,kx+lw/2+2,ky+r+17);
  CHECK(k4_new[face]?d>0:d==0);layout_cases++;
  /* Verify label contributes pixels, including long labels in three-card view. */
  const char *label=a->p[3].label;memcpy(old,s.pixels,sizeof old);a->p[3].label="";
  paint(&s,&u,&f,&v);
  if(!compare(&s,kx-lw/2-2,ky+r+2,kx+lw/2+2,ky+r+17)){
   labels_missing++;printf("LABEL_NOT_RENDERED face=%u label=%s n=%u detail=%u slot=%u\n",face,label,n,detail,slot);
  }
  a->p[3].label=label;paint(&s,&u,&f,&v);memcpy(old,s.pixels,sizeof old);
  unsigned before=b.calls;ui20_frame snap=f;
  for(unsigned k=0;k<4;k++)for(int delta=-1;delta<=1;delta+=2){
   CHECK(ui20_event_apply(&u,&f,(ui20_event){UI20_K_DELTA,k,delta},dispatch,&b)==UI20_SENT);
   CHECK(b.seen.instance==a->instance&&b.seen.parameter==a->p[k].parameter&&b.seen.k==k&&b.seen.delta==delta);
   CHECK(!memcmp(&snap,&f,sizeof f));routes++;
  }
  CHECK(b.calls==before+8);CHECK(ui21_render_page(&s,&u,&f,&v));CHECK(!memcmp(old,s.pixels,sizeof old)); // no optimistic animation
  ui20_command stale=b.seen;stale.revision--;CHECK(!dispatch(&b,&stale));stale=b.seen;stale.parameter++;CHECK(!dispatch(&b,&stale));stale=b.seen;stale.instance=999999;CHECK(!dispatch(&b,&stale));CHECK(b.calls==before+8);
  if(n>1){stale=b.seen;stale.instance=f.slots[(slot+1)%n].instance;CHECK(!dispatch(&b,&stale));CHECK(b.calls==before+8);}
  b.accept=false;CHECK(ui20_event_apply(&u,&f,(ui20_event){UI20_K_DELTA,3,1},dispatch,&b)==UI20_REJECTED);CHECK(!memcmp(&snap,&f,sizeof f));b.accept=true;
  f.revision++;v.revision++;for(unsigned i=0;i<n;i++)v.slots[i].revision++;
  CHECK(!dispatch(&b,&b.seen)); // stale prior command
  // Only a new donor frame can change actual LCD. Independent synthetic sample frames.
  for(int tick=0;tick<3;tick++){
   for(unsigned p=0;p<a->sample_count;p++)a->samples[p]=(int8_t)((p+tick)%2?90-tick*5:-90+tick*5);
   paint(&s,&u,&f,&v);
   int lx=detail?x+4:x+3,ly=detail?124:155,lw2=detail?w-27:w-6,lh=detail?94:46;
   CHECK(compare(&s,lx,ly,lx+lw2-1,ly+lh-1)>0);frames++;memcpy(old,s.pixels,sizeof old);
  }
  a->active=false;paint(&s,&u,&f,&v);memcpy(old,s.pixels,sizeof old);
  memset(a->samples,50,sizeof a->samples);paint(&s,&u,&f,&v);CHECK(!memcmp(old,s.pixels,sizeof old));
  v.slots[slot].revision--;CHECK(!ui21_render_page(&s,&u,&f,&v));CHECK(!memcmp(old,s.pixels,sizeof old));
 }
 printf("PASS routing and containment: %u configurations, %u routed events, %u LCD donor frames, %u missing K4 labels, %lu assertions (mainly pixels)\n",layout_cases,routes,frames,labels_missing,checks);
 printf("HOST FIXTURE ONLY; no DSP, no fm1-emu; missing labels are failures of visual coverage, not accepted.\n");
 return labels_missing?2:0;
}
