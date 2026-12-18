#include "ui_r20.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint16_t data[240*240+2], prev[240*240];
static unsigned checks, commands;
static ui20_command last;
static bool accept=true;
#define CHECK(x) do{assert(x);checks++;}while(0)
static bool send(void *ctx,const ui20_command *c){CHECK(ctx==&last);commands++;last=*c;return accept;}
static const char *names[]={"MAREE","HUMUS","MYCELIUM","OISEAUX","INSECTES","INTERNET","CHAOS","SAILOR","LULA"};
static const char *labels[9][4]={{"PERIOD","DRIFT","SHORE","WILD"},{"FEED","DECAY","FERTILITY","DEPTH"},{"SPEED","LIFE","CURIOSITY","MEMORY"},{"FLOCK","CHATTER","BOND","SKY"},{"DENSITY","AGITATION","SWARM","MUTATION"},{"AGE","STABILITY","HEAT","LEAK"},{"EDGE","MEMORY","TENSION","GRAVITY"},{"BOND","FOLLOW","TENSION","MEMORY"},{"BOND","FOLLOW","RETRAIT","RETOUR"}};
static ui20_frame fixture(ui20_page p,unsigned n,unsigned offset){
 ui20_frame f={.revision=42,.page=p,.rack=1,.count=n};
 for(unsigned i=0;i<n;i++){
  unsigned k=(offset+i)%9;ui20_slot *a=&f.slots[i];
  a->instance=100+k;a->name=p==UI20_LABOS?names[k]:(i==3?"ENV":"LFO");
  a->kind=p==UI20_LABOS?(k<5?UI20_NATURE:UI20_MACHINE):UI20_OTHER;
  a->art=k;a->active=true;a->sample_count=32;
  a->xy_valid[0]=a->xy_valid[1]=true;a->x[0]=33;a->y[0]=70;a->x[1]=80;a->y[1]=18;
  for(unsigned j=0;j<4;j++)a->p[j]=(ui20_param){500+k*4+j,p==UI20_LABOS?labels[k][j]:((const char*[]){"RATE","DEPTH","PHASE","SHAPE"})[j],20+j*20,30+j*20,1,0xc631,0x07ff};
  for(unsigned j=0;j<32;j++)a->samples[j]=(int8_t)(j%16<8?(j%8)*20-70:70-(j%8)*20);
 }
 return f;
}
static void dump(const char *file){
 /* Preview-only page rail, common source glyphs. Header is an external fixture. */
 zu_surface s={data+1,240,240,240};
 for(int y=26;y<46;y++)for(int x=0;x<58;x++)s.pixels[y*240+x]=0;
 bool lfo=!strcmp(file,"lfo.ppm");
 zu_draw_family(&s,0,26,lfo?ZU_LFO:ZU_LABOS,false,false);
 zfx_label(&s,21,26,37,20,lfo?"LFO":"LABOS",true,0xffff,50,42);
 FILE *o=fopen(file,"wb");assert(o);fprintf(o,"P6\n240 240\n255\n");for(int i=1;i<=240*240;i++){uint16_t c=data[i];fputc(((c>>11)&31)*255/31,o);fputc(((c>>5)&63)*255/63,o);fputc((c&31)*255/31,o);}fclose(o);}
static ui20_result ev(ui20_state *s,const ui20_frame *f,ui20_gesture t,int k,int delta){return ui20_event_apply(s,f,(ui20_event){t,k,delta},send,&last);}
static void paint(zu_surface *s,ui20_state *u,ui20_frame *f){
 for(int i=0;i<240*240;i++)s->pixels[i]=0x1234;
 CHECK(ui20_render(s,u,f));
 for(int i=0;i<240*46;i++)CHECK(s->pixels[i]==0x1234);
 CHECK(data[0]==0xabcd&&data[240*240+1]==0xdcba);
 memcpy(prev,s->pixels,sizeof prev);CHECK(ui20_render(s,u,f));CHECK(memcmp(prev,s->pixels,sizeof prev)==0);
}
int main(void){
 zu_surface s={data+1,240,240,240};data[0]=0xabcd;data[240*240+1]=0xdcba;
 ui20_state u;ui20_init(&u,UI20_LFO);ui20_frame f=fixture(UI20_LFO,4,0);
 CHECK(ev(&u,&f,UI20_REC_K,2,0)==UI20_LOCAL);CHECK(commands==0);
 CHECK(ev(&u,&f,UI20_K_DELTA,1,-2)==UI20_SENT);CHECK(last.instance==102&&last.parameter==509&&last.delta==-2&&last.revision==42);CHECK(f.slots[2].p[1].base==40);
 paint(&s,&u,&f);dump("lfo.ppm");
 CHECK(ev(&u,&f,UI20_REC_LFO,0,0)==UI20_NEED_FRAME&&u.page==UI20_LABOS);
 CHECK(ev(&u,&f,UI20_K_DELTA,1,1)==UI20_NEED_FRAME);
 for(unsigned n=1;n<=4;n++)for(unsigned off=0;off<9;off++){
  f=fixture(UI20_LABOS,n,off);CHECK(ui20_frame_ok(&f));
  CHECK(ev(&u,&f,UI20_REC_K,0,0)==UI20_LOCAL);u.detail=false;paint(&s,&u,&f);
  if(off==0){char name[32];snprintf(name,sizeof name,"labos-%u.ppm",n);dump(name);}
  CHECK(ev(&u,&f,UI20_SELECT_STEP,0,1)==UI20_LOCAL&&!u.detail);
  CHECK(ev(&u,&f,UI20_K_DELTA,0,1)==UI20_SENT&&u.detail);paint(&s,&u,&f);
  if(n==1){char name[32];snprintf(name,sizeof name,"lab-detail-%u.ppm",off);dump(name);}
  CHECK(ev(&u,&f,UI20_LFO_KEY,0,0)==UI20_LOCAL);paint(&s,&u,&f);
  CHECK(ev(&u,&f,UI20_BACK,0,0)==UI20_LOCAL&&!u.detail);
 }
 f=fixture(UI20_LABOS,2,0);CHECK(ev(&u,&f,UI20_REC_K,0,0)==UI20_LOCAL);
 accept=false;CHECK(ev(&u,&f,UI20_K_DELTA,0,2)==UI20_REJECTED&&!u.detail);accept=true;
 f.slots[0].p[0].parameter=0;unsigned before=commands;CHECK(ev(&u,&f,UI20_K_DELTA,0,1)==UI20_REJECTED&&commands==before);
 f.slots[1].instance=f.slots[0].instance;CHECK(!ui20_frame_ok(&f));
 f=fixture(UI20_LABOS,2,0);f.slots[0].sample_count=33;CHECK(!ui20_frame_ok(&f));
 f=fixture(UI20_LABOS,2,0);f.slots[0].samples[0]=101;CHECK(!ui20_frame_ok(&f));
 CHECK(ev(&u,&f,UI20_REC_LFO,0,0)==UI20_NEED_FRAME&&u.page==UI20_LFO);
 for(int p=0;p<2;p++){ui20_init(&u,p);f=fixture(p,3,0);
  CHECK(ui20_select_instance(&u,&f,102));CHECK(ev(&u,&f,UI20_K_DELTA,2,3)==UI20_SENT&&last.instance==102&&last.parameter==510&&last.page==(ui20_page)p);
  CHECK(ev(&u,&f,UI20_SELECT_STEP,0,1)==UI20_UNHANDLED);
  CHECK(!ui20_render(&s,&u,&f));CHECK(ui20_knob(&s,&f.slots[2].p[2],30,100,15,false,ZFX_ROUND));
 }
 f=fixture(UI20_LFO,4,0);ui20_command c={42,102,509,UI20_LFO,1,1,-2};
 CHECK(ui20_gate_route(&f,&c,send,&last));
 before=commands;c.revision=41;CHECK(!ui20_gate_route(&f,&c,send,&last));c.revision=42;
 c.parameter=508;CHECK(!ui20_gate_route(&f,&c,send,&last));c.parameter=509;
 c.instance=101;CHECK(!ui20_gate_route(&f,&c,send,&last));c.instance=102;
 c.rack=2;CHECK(!ui20_gate_route(&f,&c,send,&last));c.rack=1;
 c.page=UI20_LABOS;CHECK(!ui20_gate_route(&f,&c,send,&last));c.page=UI20_LFO;
 c.k=4;CHECK(!ui20_gate_route(&f,&c,send,&last));c.k=1;
 c.delta=0;CHECK(!ui20_gate_route(&f,&c,send,&last));c.delta=1;
 CHECK(commands==before);
 printf("PASS %u assertions, %u callback invocations (including one deliberately rejected), no DSP\n",checks,commands);
}
