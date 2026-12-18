#include "ui_r21.h"
#include "fx_assets.h"
#include <string.h>
#define WHITE 0xffff
#define BLACK 0
#define GRAY 0x4a49
static const char *const tools_names[]={"ENV 1","ENV 2","OSC","EF","LOG","SLEW","GAP","QUANT","ATT"};
const char *ui21_face_name(ui20_page p,unsigned i){
 return p==UI20_PB&&i<24?pb_names[i]:p==UI20_TOOLS&&i<9?tools_names[i]:NULL;
}
uint16_t ui21_face_color(ui20_page p,unsigned i){
 return p==UI20_PB&&i<24?pb_palette[i]:p==UI20_TOOLS&&i<9?tools_palette[i]:0;
}
static void fill(zu_surface *s,int x,int y,int w,int h,uint16_t c){
 for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)zfx_pixel(s,i,j,c);
}
static void line(zu_surface *s,int x,int y,int x1,int y1,uint16_t c){
 int dx=zfx_abs(x1-x),sx=x<x1?1:-1,dy=-zfx_abs(y1-y),sy=y<y1?1:-1,err=dx+dy;
 for(;;){zfx_pixel(s,x,y,c);if(x==x1&&y==y1)break;int e=2*err;if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}}
}
static bool text(zu_surface *s,int x,int y,int w,int h,const char *label,uint16_t ink,uint32_t id){
 if(!label)return false;
 if(zfx_label(s,x,y,w,h,label,true,ink,21,id))return true;
 if(h<13)return false;
 /* Atlas uses real letters only; combine with Casio for mixed labels. */
 int len=0;for(size_t i=0;label[i];i++){
  char c=label[i];
  if(c>='0'&&c<='9')len+=6;
  else if(c==' ')len+=4;
  else {char g[2]={c,0};int n=zu_hand_measure(g,9,true,21,id+(unsigned)i);if(n<0)return false;len+=n;}
 }
 if(len>w-2)return false;
 int px=x+(w-len)/2,py=y+(h-9)/2;
 for(size_t i=0;label[i];i++){
  char c=label[i];if(c>='0'&&c<='9'){zfx_casio_digit(s,px,py,c-'0',9,ink);px+=6;}
  else if(c==' ')px+=4;
  else{char g[2]={c,0};zu_hand_draw(s,px,py,g,9,true,ink,21,id+(unsigned)i);px+=zu_hand_measure(g,9,true,21,id+(unsigned)i);}
 }
 return true;
}
/* Render only graphics from supplied traces; no oscillator/animation simulated here. */
static void trace(zu_surface *s,int x,int y,int w,int h,const int8_t *v,unsigned n,uint16_t c){
 if(n<2)return;
 for(unsigned i=1;i<n;i++){
  int x0=x+(i-1)*(w-1)/(n-1),x1=x+i*(w-1)/(n-1);
  int y0=y+(100-v[i-1])*(h-1)/200,y1=y+(100-v[i])*(h-1)/200;
  line(s,x0,y0,x1,y1,c);
 }
}
static void lcd(zu_surface *s,int x,int y,int w,int h,const ui20_slot *a,const ui21_visual *v,uint16_t col){
 fill(s,x,y,w,h,GRAY);fill(s,x+1,y+1,w-2,h-2,BLACK);
 for(int j=1;j<=3;j++)line(s,x+3,y+j*h/4,x+w-4,y+j*h/4,0x2104);
 if(a->active){
  trace(s,x+4,y+3,w-8,h-6,v->reference,v->reference_count,WHITE);
  trace(s,x+4,y+3,w-8,h-6,a->samples,a->sample_count,col);
 }
}
static void card(zu_surface *s,int x,int y,int w,int h,ui20_page p,unsigned face){
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
  if((i<2||i>=w-2)&&(j<2||j>=h-2))continue;
  unsigned at=(j%160)*240+i;
  unsigned v=p==UI20_PB?(face==3?((pb_zebra_bits[at/8]&(1u<<(at%8)))?pb_zebra_ink:0x0020):pb_tile[face][(j%20)*20+i%20]):tools_tile[face][(j%32)*8+i%8];
  zfx_pixel(s,x+i,y+j,(uint16_t)v);
 }
}
static void dot(zu_surface *s,int x,int y,bool active){
 uint16_t c=active?0x07ff:0x39e7;
 for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++)if(i*i+j*j<=4)zfx_pixel(s,x+i,y+j,c);
}
static void rotary(zu_surface *s,const ui20_slot *a,const ui21_visual *v,int k,int x,int y,int r,int labelw){
 if(!a->p[k].parameter)return;
 ui20_knob(s,&a->p[k],x,y,r,(v->negative_mask&(1u<<k))!=0,ZFX_ROUND);
 text(s,x-labelw/2,y+r+2,labelw,15,a->p[k].label,WHITE,a->instance+k+1);
}
static void tabs(zu_surface *s,unsigned rack){
 for(unsigned i=0;i<3;i++){
  int x=i*80+2;fill(s,x,47,76,15,GRAY);fill(s,x+1,48,74,13,i==rack?0xdedb:0);
  text(s,x,47,76,15,((const char*[]){"RACK 1","RACK 2","RACK 3"})[i],i==rack?BLACK:WHITE,100+i);
 }
}
/* Formatted physical value: Casio digits, other characters via exact Zulu Hand;
   if unsupported by font/geometry, leave the readout blank rather than guess. */
static bool readout(zu_surface *s,int x,int y,int w,const char *t,uint16_t col,uint32_t id){
 if(!t||strlen(t)>20)return false;
 int len=0;for(size_t i=0;t[i];i++){
  if(t[i]>='0'&&t[i]<='9')len+=9;
  else if(t[i]==' '||t[i]=='.'||t[i]==','||t[i]=='-'||t[i]=='+')len+=5;
  else {char c[2]={t[i],0};int n=zu_hand_measure(c,9,true,21,id+(unsigned)i);if(n<0)return false;len+=n+1;}
 }
 if(len>w-4)return false;
 fill(s,x,y,w,16,col);int px=x+(w-len)/2;
 for(size_t i=0;t[i];i++){
  char ch=t[i];
  if(ch>='0'&&ch<='9'){zfx_casio_digit(s,px,y+2,ch-'0',12,BLACK);px+=9;}
  else if(ch==' '){px+=5;}
  else if(ch=='.'||ch==','){fill(s,px+1,y+12,2,2,BLACK);px+=5;}
  else if(ch=='-'||ch=='+'){fill(s,px,y+7,4,1,BLACK);if(ch=='+')fill(s,px+2,y+5,1,5,BLACK);px+=5;}
  else {char c[2]={ch,0};zu_hand_draw(s,px,y+3,c,9,true,BLACK,21,id+(unsigned)i);px+=zu_hand_measure(c,9,true,21,id+(unsigned)i)+1;}
 }
 return true;
}
static void title_vertical(zu_surface *s,const char *t,int x,int y,int h,uint32_t id){
 /* Exact common atlas rendered into a small bounded scratch strip then rotated. */
 uint16_t pixels[112*16]={0};zu_surface tmp={pixels,112,16,112};
 if(!text(&tmp,0,0,112,16,t,WHITE,id))return;
 for(int j=0;j<16;j++)for(int i=0;i<112;i++)if(pixels[j*112+i]){
  int dy=y+(h-112)/2+111-i;if(dy>=y&&dy<y+h)zfx_pixel(s,x+j,dy,pixels[j*112+i]);
 }
}
static void pb(zu_surface *s,const ui20_slot *a,const ui21_visual *v,int x,int w,bool detail){
 uint16_t c=pb_palette[v->face];card(s,x,64,w,159,UI20_PB,v->face);
 if(detail){
  for(int k=0;k<4;k++)rotary(s,a,v,k,x+w*(2*k+1)/8,86,17,w/4);
  lcd(s,x+4,124,w-27,94,a,v,c);
  title_vertical(s,pb_names[v->face],x+w-18,124,94,a->instance);
 }else{
  int r=w>100?15:w>80?13:12;
  for(int k=0;k<4;k++)rotary(s,a,v,k,x+w*(1+2*(k%2))/4,79+(k/2)*42,r,w/2);
  lcd(s,x+3,155,w-6,46,a,v,c);
  fill(s,x+3,204,w-6,17,BLACK);
  text(s,x+3,204,w-6,17,pb_names[v->face],WHITE,a->instance);
 }
}
static void tools(zu_surface *s,const ui20_slot *a,const ui21_visual *v,int x,int w,bool detail){
 uint16_t c=tools_palette[v->face];card(s,x,64,w,174,UI20_TOOLS,v->face);
 if(detail){
  lcd(s,x+4,67,w-8,84,a,v,c);
  if(v->focus>=0&&a->p[v->focus].parameter&&v->value_text){
   fill(s,x+4,134,w-8,16,BLACK);
   text(s,x+5,134,w/3,16,a->p[v->focus].label,WHITE,a->instance+80);
   readout(s,x+w/3+7,134,w*2/3-14,v->value_text,c,a->instance+81);
  }
  for(int k=0;k<4;k++)rotary(s,a,v,k,x+w*(2*k+1)/8,180,22,w/4);
  fill(s,x+4,221,w-8,16,c);text(s,x+4,221,w-8,16,tools_names[v->face],BLACK,a->instance);
 } else {
  fill(s,x+3,67,w-6,16,c);text(s,x+3,67,w-6,16,tools_names[v->face],BLACK,a->instance);
  lcd(s,x+3,86,w-6,40,a,v,c);
  int r=w>100?18:15;
  for(int k=0;k<4;k++)rotary(s,a,v,k,x+w*(1+2*(k%2))/4,146+(k/2)*47,r,w/2);
  dot(s,x+w/2,233,a->active);
 }
}
bool ui21_render(zu_surface *s,const ui20_state *u,const ui20_frame *f,const ui21_view *v){
 if(!zfx_ok(s)||s->w!=240||s->h!=240||!u||!ui20_frame_ok(f)||u->page!=f->page||
   (f->page!=UI20_PB&&f->page!=UI20_TOOLS)||!v||v->revision!=f->revision||f->rack>=3)return false;
 int sel=-1,detail=-1;
 for(unsigned i=0;i<f->count;i++){
  const ui21_visual *m=&v->slots[i];const ui20_slot *a=&f->slots[i];
  if(m->revision!=f->revision||m->instance!=a->instance||!ui21_face_name(f->page,m->face)||
    m->negative_mask>15||m->reference_count>UI20_POINTS||m->focus<-1||m->focus>3)return false;
  for(unsigned j=0;j<m->reference_count;j++)if(m->reference[j]<-100||m->reference[j]>100)return false;
  if(u->selected[f->page]==a->instance)sel=(int)i;
  if(v->detail_instance==a->instance)detail=(int)i;
 }
 if(v->detail_instance&&(detail<0||detail!=sel))return false;
 fill(s,0,46,240,194,BLACK);tabs(s,f->rack);
 if(!f->count)return true;
 unsigned n=detail>=0?1:f->count;
 for(unsigned i=0;i<n;i++){
  unsigned k=detail>=0?(unsigned)detail:i;int x=240*i/n+2,w=240*(i+1)/n-2-x;
  if(f->page==UI20_PB){pb(s,&f->slots[k],&v->slots[k],x,w,detail>=0);dot(s,x+w-5,215,f->slots[k].active);}
  else tools(s,&f->slots[k],&v->slots[k],x,w,detail>=0);
 }
 if(f->page==UI20_PB){
  line(s,0,225,239,225,GRAY);
  if(sel>=0){text(s,0,226,180,14,ui21_face_name(f->page,v->slots[sel].face),WHITE,f->slots[sel].instance);
   zfx_casio_digit(s,208,228,sel+1,9,WHITE);line(s,219,237,222,228,WHITE);zfx_casio_digit(s,230,228,f->count,9,WHITE);}
 }
 return true;
}

bool ui21_render_page(zu_surface *s,const ui20_state *u,const ui20_frame *f,const ui21_view *v){
 if(!f)return false;
 return f->page==UI20_PB||f->page==UI20_TOOLS?ui21_render(s,u,f,v):ui20_render(s,u,f);
}
