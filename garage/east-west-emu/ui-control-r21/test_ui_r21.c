#include "ui_r21.h"
#include "pb_fixture.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint16_t data[240*240+2], prev[240*240];
static unsigned long checks;
#define CHECK(x) do{assert(x);checks++;}while(0)
static const char *const tl[9][4]={{"ATK","DEC","SUS","REL"},{"ATK","DEC","SUS","REL"},{"WAVE","TUNE","SHAPE","LEVEL"},{"SRC","ATK","REL","DEPTH"},{"SRC","GAIN","OFFSET","DEPTH"},{"SRC","RISE","FALL","DEPTH"},{"SRC","THR","HYST","DEPTH"},{"SRC","STEPS","OFFSET","DEPTH"},{"SRC","GAIN","OFFSET","DEPTH"}};
static void fixture(ui20_frame *f,ui21_view *v,ui20_page p,unsigned n,unsigned offset,unsigned rack){
 memset(f,0,sizeof *f);memset(v,0,sizeof *v);f->page=p;f->count=n;f->revision=v->revision=42;f->rack=rack;
 for(unsigned i=0;i<n;i++){
  unsigned k=(offset+i)%(p==UI20_PB?24:9);ui20_slot *a=&f->slots[i];ui21_visual *m=&v->slots[i];
  a->instance=m->instance=100+k;m->face=k;m->revision=42;a->kind=UI20_OTHER;a->name=ui21_face_name(p,k);a->active=true;
  a->sample_count=m->reference_count=32;m->focus=1;m->negative_mask=0;
  m->value_text=k==5?"120 MS":"420 MS";
  for(unsigned j=0;j<4;j++){const char *l=p==UI20_PB?pb_labels[k][j]:tl[k][j];a->p[j]=(ui20_param){l?500+k*4+j:0,l,20+j*20,30+j*20,j==0?1:0,ui21_face_color(p,k),0x07ff};}
  for(unsigned j=0;j<32;j++){
   if(p==UI20_PB){a->samples[j]=pb_samples[k][1][j];m->reference[j]=pb_samples[k][0][j];}
   else{
    /* Test curves based on visible R18 graph shapes. Not DSP or live telemetry. */
    int t=(int)j, val=0, ref=0;
    switch(k){
     case 0:case 1: val=t<5?-85+t*36:(t<14?95-(t-5)*12:(t<25?-13:-13-(t-25)*12));ref=val;break;
     case 2: val=(t%16<8?-70+(t%8)*20:70-(t%8)*20);ref=val;break;
     case 3: val=t<15?-60+t*8:60-(t-15)*7;ref=val+(t%3-1)*23;break;
     case 4: val=-75+150*t/(t+6);ref=val;break;
     case 5: val=t<6?-70:t<13?-70+(t-6)*20:t<23?70:70-(t-23)*17;ref=t<6||t>=23?-70:70;break;
     case 6: val=t<5||t>=25?-60:20;ref=-10;break;
     case 7: val=-80+(t/5)*25;ref=val;break;
     case 8: ref=t%8<4?-65+(t%4)*40:65-(t%4)*40;val=ref/2;break;
    }
    a->samples[j]=(int8_t)val;m->reference[j]=(int8_t)ref;
   }
  }
 }
}
static void dump(const char *file){
 FILE *o=fopen(file,"wb");assert(o);fprintf(o,"P6\n240 240\n255\n");for(int i=1;i<=240*240;i++){uint16_t c=data[i];fputc(((c>>11)&31)*255/31,o);fputc(((c>>5)&63)*255/63,o);fputc((c&31)*255/31,o);}fclose(o);
}
static void render(zu_surface *s,ui20_state *u,ui20_frame *f,ui21_view *v){
 for(int i=0;i<240*240;i++)s->pixels[i]=0x1234;
 CHECK(ui21_render_page(s,u,f,v));for(int i=0;i<240*46;i++)CHECK(s->pixels[i]==0x1234);
 CHECK(data[0]==0xabcd&&data[240*240+1]==0xdcba);
 memcpy(prev,s->pixels,sizeof prev);CHECK(ui21_render(s,u,f,v));CHECK(memcmp(prev,s->pixels,sizeof prev)==0);
}
int main(void){
 zu_surface s={data+1,240,240,240};data[0]=0xabcd;data[240*240+1]=0xdcba;
 ui20_state u;ui20_frame f;ui21_view v;
 for(unsigned p=0;p<2;p++)for(unsigned n=1;n<=3;n++)for(unsigned off=0;off<(p==UI20_PB?24:9);off++){
  fixture(&f,&v,p,n,off,p==UI20_TOOLS?off/3:0);
  ui20_init(&u,p);CHECK(ui20_select_instance(&u,&f,f.slots[0].instance));render(&s,&u,&f,&v);
  if(p==UI20_PB&&n==1){char path[32];snprintf(path,sizeof path,"pb-%02u.ppm",off);dump(path);}
  if(p==UI20_PB&&off==3){char path[32];snprintf(path,sizeof path,"pb-overview-%u.ppm",n);dump(path);}
  if(p==UI20_TOOLS&&n==3&&off%3==0){char path[32];snprintf(path,sizeof path,"tools-rack-%u.ppm",off/3);dump(path);}
  v.detail_instance=f.slots[0].instance;v.slots[0].negative_mask=2;render(&s,&u,&f,&v);
  if(p==UI20_TOOLS&&n==1){char path[32];snprintf(path,sizeof path,"tools-detail-%u.ppm",off);dump(path);}
  if(p==UI20_PB&&n==1){char path[32];snprintf(path,sizeof path,"pb-detail-%02u.ppm",off);dump(path);}
  v.detail_instance=0;f.slots[0].active=false;render(&s,&u,&f,&v);
  f.slots[0].samples[0]=99;v.slots[0].reference[1]=99;
  CHECK(ui21_render(&s,&u,&f,&v));CHECK(memcmp(prev,s.pixels,sizeof prev)==0);
  v.slots[0].revision--;CHECK(!ui21_render(&s,&u,&f,&v));CHECK(memcmp(prev,s.pixels,sizeof prev)==0);
 }
 fixture(&f,&v,UI20_PB,2,3,0);ui20_init(&u,UI20_PB);
 /* Specific validated two-face combination MOJO + PLATE, not sequential catalogue. */
 ui20_frame plate;ui21_view plate_v;fixture(&plate,&plate_v,UI20_PB,1,19,0);
 f.slots[1]=plate.slots[0];v.slots[1]=plate_v.slots[0];
 CHECK(ui20_select_instance(&u,&f,f.slots[0].instance));render(&s,&u,&f,&v);dump("pb-mojo-plate.ppm");
 v.detail_instance=f.slots[1].instance;CHECK(!ui21_render(&s,&u,&f,&v));CHECK(memcmp(prev,s.pixels,sizeof prev)==0);
 v.detail_instance=0;v.slots[0].face=24;CHECK(!ui21_render(&s,&u,&f,&v));CHECK(memcmp(prev,s.pixels,sizeof prev)==0);
 for(unsigned p=UI20_LFO;p<=UI20_LABOS;p++){
  memset(&f,0,sizeof f);f.page=p;f.revision=1;f.count=1;f.slots[0].instance=15;f.slots[0].name=p==UI20_LABOS?"MAREE":"LFO";f.slots[0].kind=p==UI20_LABOS?UI20_NATURE:UI20_OTHER;f.slots[0].art=0;
  ui20_init(&u,p);CHECK(ui20_select_instance(&u,&f,15));
  CHECK(ui20_render(&s,&u,&f));memcpy(prev,s.pixels,sizeof prev);
  CHECK(ui21_render_page(&s,&u,&f,NULL));CHECK(memcmp(prev,s.pixels,sizeof prev)==0);
 }
 printf("PASS %lu assertions; 24 PB + 9 Tools, 1..3, detail, no DSP\n",checks);
}
