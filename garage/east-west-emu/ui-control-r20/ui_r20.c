#include "ui_r20.h"
#include "lab_texture.h"
#include <string.h>
#define INK 0xffff
#define DIM 0x7bef
#define DARK 0x2104
static bool page_ok(ui20_page p){return (unsigned)p<UI20_PAGES;}
static unsigned limit(ui20_page p){return p==UI20_PB||p==UI20_TOOLS?3:4;}
void ui20_init(ui20_state *s,ui20_page p){
 if(!s)return;
 memset(s,0,sizeof *s);s->page=s->previous=page_ok(p)?p:UI20_LFO;
}
bool ui20_frame_ok(const ui20_frame *f){
 if(!f||!page_ok(f->page)||f->count>limit(f->page)||!f->revision||
    (f->page==UI20_TOOLS&&f->rack>=3))return false;
 for(unsigned i=0;i<f->count;i++){
  const ui20_slot *a=&f->slots[i];
  if(!a->instance||!a->name||a->sample_count>UI20_POINTS||
   (a->xy_valid[0]&&(a->x[0]>100||a->y[0]>100))||
   (a->xy_valid[1]&&(a->x[1]>100||a->y[1]>100))||(unsigned)a->kind>UI20_OTHER)return false;
  if(f->page==UI20_LABOS&&(a->kind==UI20_OTHER||(a->art>=9&&a->art!=255)))return false;
  for(unsigned j=0;j<i;j++)if(f->slots[j].instance==a->instance)return false;
  for(unsigned k=0;k<4;k++){
   const ui20_param *p=&a->p[k];
   if(p->base>100||p->effective>100||p->mod_id>4||(p->parameter&&!p->label))return false;
  }
  for(unsigned j=0;j<a->sample_count;j++)if(a->samples[j]<-100||a->samples[j]>100)return false;
 }
 return true;
}
bool ui20_gate_route(const ui20_frame *f,const ui20_command *c,ui20_send backend,void *ctx){
 if(!ui20_frame_ok(f)||!c||!backend||!c->delta||!c->parameter||!c->instance||
    c->revision!=f->revision||c->page!=f->page||c->rack!=f->rack||c->k>=4)return false;
 for(unsigned i=0;i<f->count;i++)if(f->slots[i].instance==c->instance)
   return f->slots[i].p[c->k].parameter==c->parameter&&backend(ctx,c);
 return false;
}
static int chosen(const ui20_state *s,const ui20_frame *f){
 for(unsigned i=0;i<f->count;i++)if(f->slots[i].instance==s->selected[f->page])return (int)i;
 return -1;
}
bool ui20_select_instance(ui20_state *s,const ui20_frame *f,uint32_t instance){
 if(!s||!ui20_frame_ok(f)||s->page!=f->page)return false;
 for(unsigned i=0;i<f->count;i++)if(f->slots[i].instance==instance){s->selected[s->page]=instance;return true;}
 return false;
}
ui20_result ui20_event_apply(ui20_state *s,const ui20_frame *f,ui20_event e,ui20_send send,void *ctx){
 if(!s||!page_ok(s->page))return UI20_REJECTED;
 /* REC+LFO is local navigation only; no DSP or note command. */
 if(e.type==UI20_REC_LFO){
  if(s->page==UI20_LABOS){s->page=s->previous;s->detail=false;}
  else{s->previous=s->page;s->page=UI20_LABOS;s->detail=false;}
  return UI20_NEED_FRAME;
 }
 if(e.type==UI20_BACK){if(!s->detail)return UI20_UNHANDLED;s->detail=false;return UI20_LOCAL;}
 if(!ui20_frame_ok(f)||f->page!=s->page)return UI20_NEED_FRAME;
 int sel=chosen(s,f);
 if(e.type==UI20_LFO_KEY&&s->page==UI20_LABOS){s->cd=!s->cd;return UI20_LOCAL;}
 if(e.type==UI20_REC_K&&(s->page==UI20_LABOS||s->page==UI20_LFO)){
  if(e.k>=f->count)return UI20_REJECTED;
  s->selected[s->page]=f->slots[e.k].instance;
  return UI20_LOCAL; /* direct select, no invented DSP or auto-activation */
 }
 if(e.type==UI20_SELECT_STEP){
  if(s->page<UI20_LFO)return UI20_UNHANDLED;
  if(!f->count||!e.delta)return UI20_UNHANDLED;
  int i=sel<0?(e.delta>0?0:f->count-1):sel+e.delta;
  if(i<0)i=0;
  if(i>=f->count)i=f->count-1;
  s->selected[s->page]=f->slots[i].instance;
  s->detail=false;return UI20_LOCAL;
 }
 if(e.type!=UI20_K_DELTA)return UI20_UNHANDLED;
 if(e.k>=4||!e.delta||sel<0||!send)return UI20_REJECTED;
 const ui20_slot *slot=&f->slots[sel];const ui20_param *p=&slot->p[e.k];
 if(!p->parameter)return UI20_REJECTED;
 ui20_command c={f->revision,slot->instance,p->parameter,s->page,f->rack,e.k,e.delta};
 if(!send(ctx,&c))return UI20_REJECTED;
 if(s->page==UI20_LABOS)s->detail=true;
 return UI20_SENT; /* actual frame returns from donor, no optimistic value mutation */
}
bool ui20_knob(zu_surface *s,const ui20_param *p,int x,int y,int r,bool selected,zfx_shape shape){
 if(!p||!p->parameter)return false;
 zfx_knob k={x,y,r,p->base,p->effective,p->mod_id,p->color,p->mod_color,selected,true,shape};
 return zfx_draw_knob(s,&k);
}
static void rect(zu_surface *s,int x,int y,int w,int h,uint16_t c){
 for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)zfx_pixel(s,i,j,c);
}
static void line(zu_surface *s,int x,int y,int x1,int y1,uint16_t c){
 int dx=zfx_abs(x1-x),sx=x<x1?1:-1,dy=-zfx_abs(y1-y),sy=y<y1?1:-1,err=dx+dy;
 for(;;){zfx_pixel(s,x,y,c);if(x==x1&&y==y1)break;int e=2*err;if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}}
}
static void label(zu_surface *s,int x,int y,int w,int h,const char *t,uint32_t p,uint32_t id){
 if(t)zfx_label(s,x,y,w,h,t,true,INK,p,id);
}
static void num(zu_surface *s,int x,int y,unsigned n){
 if(n==100){zfx_casio_digit(s,x-5,y,1,7,INK);zfx_casio_digit(s,x,y,0,7,INK);zfx_casio_digit(s,x+5,y,0,7,INK);}
 else{if(n>=10)zfx_casio_digit(s,x,y,n/10,7,INK);zfx_casio_digit(s,x+5,y,n%10,7,INK);}
}
/* Mirrored quarter disk. The 4 corner values use the same normalized local geometry. */
static void quarter(zu_surface *s,int cx,int cy,int r,int sx,int sy,const ui20_param *p,bool diamond){
 if(!p->parameter)return;
 for(int y=0;y<=r;y++)for(int x=0;x<=r;x++){
  if(!zfx_inside(diamond?ZFX_DIAMOND:ZFX_ROUND,r,x,y))continue;
  unsigned v=(x||y)?(unsigned)(100*y/(x+y)):0;
  bool rim=!zfx_inside(diamond?ZFX_DIAMOND:ZFX_ROUND,r-1,x,y);
  uint16_t col=rim?DIM:(v<=p->base?p->color:0);
  if(p->mod_id&&rim&&v>=(p->base<p->effective?p->base:p->effective)&&v<=(p->base>p->effective?p->base:p->effective))col=p->mod_color;
  zfx_pixel(s,cx+sx*x,cy+sy*y,col);
 }
 /* Angle via same quarter mapping as sector; flat short needle. */
 int x=(int)(100-p->base),y=(int)p->base;
 int den=diamond?100:((x>y?x:y)+(x<y?x:y)/2);
 int x0=x*r*48/(den*100),x1=x*r*82/(den*100);
 int y0=y*r*48/(den*100),y1=y*r*82/(den*100);
 line(s,cx+sx*x0,cy+sy*y0,cx+sx*x1,cy+sy*y1,INK);
}
static void graph(zu_surface *s,const ui20_slot *a,int x,int y,int w,int h,int pair){
 rect(s,x,y,w,h,0);line(s,x,y+h/2,x+w-1,y+h/2,DARK);line(s,x+w/2,y,x+w/2,y+h-1,DARK);
 if(!a->active)return;
 if(a->sample_count>1){
  for(unsigned i=1;i<a->sample_count;i++){
   int x0=x+(i-1)*(w-1)/(a->sample_count-1),x1=x+i*(w-1)/(a->sample_count-1);
   int y0=y+(100-a->samples[i-1])*(h-1)/200,y1=y+(100-a->samples[i])*(h-1)/200;
   line(s,x0,y0,x1,y1,INK);
  }
 }
 if(pair>=0&&pair<2&&a->xy_valid[pair]){int px=x+a->x[pair]*(w-1)/100,py=y+(100-a->y[pair])*(h-1)/100;
 for(int j=py-1;j<=py+1;j++)for(int i=px-1;i<=px+1;i++)if(i>=x&&i<x+w&&j>=y&&j<y+h)zfx_pixel(s,i,j,0x07ff);}
}
static void lab(zu_surface *s,const ui20_slot *a,int x,int y,int w,int h,bool selected,bool cd,bool detail){
 /* only original image texture; no donor static notes/wave or obsolete knobs */
 if(a->art<9)for(int j=0;j<h;j++)for(int i=0;i<w;i++){
   unsigned v=lab_texture[a->art][j*48/h][i*48/w];zfx_pixel(s,x+i,y+j,zu_rgb565(v,v,v));
 }
 else rect(s,x,y,w,h,DARK);
 int r=(w<h?w:h)/4;if(r>34)r=34;if(r<10)r=10;
 int top=y+(detail?34:18),bot=y+h-(detail?34:18);
 /* Nature white-on-black title in negative strip; machine title in LCD. */
 rect(s,x,y,w,16,0);
 if(a->kind==UI20_NATURE){
   int tw=zu_hand_measure(a->name,9,true,UI20_LABOS,a->instance);if(tw>0&&tw<w-8){
     rect(s,x+(w-tw)/2-3,y+1,tw+6,14,selected?0xffbe:0x9cf3);
     zfx_label(s,x+2,y,w-4,16,a->name,true,0,UI20_LABOS,a->instance);
   }
 }else{
   rect(s,x+3,y+1,w-6,14,selected?0x39e7:DARK);
   label(s,x+3,y,w-6,16,a->name,UI20_LABOS,a->instance);
 }
 for(int k=0;k<4;k++){
  int cx=k%2?x+w-5:x+4,cy=k>=2?bot:top;
  quarter(s,cx,cy,r,k%2?-1:1,k>=2?-1:1,&a->p[k],a->kind==UI20_MACHINE);
  if(detail){int lx=k%2?x+w-95:x+2,ly=k>=2?y+h-18:y+17;
   rect(s,lx,ly,93,15,0);label(s,lx,ly,74,15,a->p[k].label,UI20_LABOS,a->instance+k+1);
   if(a->p[k].parameter)num(s,lx+78,ly+4,a->p[k].base);
  }
 }
 int gx=x+r+7,gy=y+(detail?35:26),gw=w-2*r-14,gh=h-(detail?70:53);
 if(gw>=8&&gh>=8)graph(s,a,gx,gy,gw,gh,cd?1:0);
 /* AB/CD marker: no change of engine mapping; adapter supplies corresponding XY state. */
 label(s,x+w/2-12,y+h-16,24,16,cd?"CD":"AB",UI20_LABOS,a->instance+99);
}
bool ui20_render(zu_surface *s,const ui20_state *u,const ui20_frame *f){
 if(!s||!zfx_ok(s)||s->w!=240||s->h!=240||!u||!ui20_frame_ok(f)||u->page!=f->page||f->page<UI20_LFO)return false;
 rect(s,0,46,240,194,0);
 int sel=chosen(u,f);
 if(!f->count)return true;
 if(f->page==UI20_LABOS){
  if(u->detail&&sel>=0){lab(s,&f->slots[sel],2,48,236,190,true,u->cd,true);return true;}
  unsigned cols=f->count==1?1:2,rows=(f->count+cols-1)/cols;
  for(unsigned i=0;i<f->count;i++){
   int w=240/cols,h=194/rows,x=(i%cols)*w,y=46+(i/cols)*h;
   if(cols==2&&rows==2&&i==2&&f->count==3){w=240;x=0;}
   lab(s,&f->slots[i],x+2,y+2,w-4,h-4,(int)i==sel,u->cd,f->count==1);
  }
 }else{
  /* four real source slots; no fourth VU trace. */
  for(unsigned i=0;i<f->count;i++){
   int x=i*60;rect(s,x+2,48,56,36,(int)i==sel?0x39e7:DARK);
   label(s,x+4,49,52,13,f->slots[i].name,UI20_LFO,f->slots[i].instance);
   graph(s,&f->slots[i],x+5,64,50,16,-1);
  }
  if(sel>=0){
   const ui20_slot *a=&f->slots[sel];graph(s,a,7,91,226,76,-1);
   for(int k=0;k<4;k++){
    int x=k*60+30;ui20_knob(s,&a->p[k],x,190,17,false,ZFX_ROUND);
    label(s,x-28,209,56,13,a->p[k].label,UI20_LFO,a->instance+k+1);
    if(a->p[k].parameter)num(s,x-5,225,a->p[k].base);
   }
  }
 }
 return true;
}
