/* Zulu FX display candidate R19: RGB565, independent of sound and gestures.
   Caller supplies authorized positions, shape, state, and real modulation.
   Do not substitute for any validated page geometry. */
#ifndef ZULU_FX_STYLE_H
#define ZULU_FX_STYLE_H
#include "zulu_ui_common.h"
typedef enum { ZFX_ROUND, ZFX_DIAMOND } zfx_shape;
typedef struct {
  int x,y,r;
  unsigned base,effective,mod_id; /* 0..100; mod_id 0/1..4, independently of VU */
  uint16_t sector,mod_color;
  bool selected,show_sector;
  zfx_shape shape;
} zfx_knob;
static const int16_t zfx_dirs[101][2]={
{-724,724},{-757,689},{-789,653},{-819,615},{-847,576},{-873,535},{-897,493},{-920,450},{-940,407},{-958,362},{-974,316},{-988,270},{-999,223},{-1009,176},{-1016,128},{-1021,80},{-1023,32},{-1024,-16},{-1022,-64},{-1018,-112},{-1011,-160},{-1003,-208},{-992,-255},{-979,-301},{-963,-347},{-946,-392},{-927,-436},{-905,-479},{-881,-521},{-856,-562},{-828,-602},{-799,-640},{-768,-677},{-735,-713},{-701,-746},{-665,-779},{-628,-809},{-589,-838},{-549,-865},{-507,-889},{-465,-912},{-421,-933},{-377,-952},{-332,-969},{-286,-983},{-239,-996},{-192,-1006},{-144,-1014},{-96,-1019},{-48,-1023},{0,-1024},{48,-1023},{96,-1019},{144,-1014},{192,-1006},{239,-996},{286,-983},{332,-969},{377,-952},{421,-933},{465,-912},{507,-889},{549,-865},{589,-838},{628,-809},{665,-779},{701,-746},{735,-713},{768,-677},{799,-640},{828,-602},{856,-562},{881,-521},{905,-479},{927,-436},{946,-392},{963,-347},{979,-301},{992,-255},{1003,-208},{1011,-160},{1018,-112},{1022,-64},{1024,-16},{1023,32},{1021,80},{1016,128},{1009,176},{999,223},{988,270},{974,316},{958,362},{940,407},{920,450},{897,493},{873,535},{847,576},{819,615},{789,653},{757,689},{724,724}
};
static inline bool zfx_ok(const zu_surface *s){
 return s&&s->pixels&&s->w>0&&s->h>0&&s->stride>=s->w;
}
static inline void zfx_pixel(zu_surface *s,int x,int y,uint16_t c){
 if((unsigned)x<(unsigned)s->w&&(unsigned)y<(unsigned)s->h)
  s->pixels[(size_t)y*s->stride+x]=c;
}
static inline int zfx_abs(int v){return v<0?-v:v;}
static inline bool zfx_inside(zfx_shape shape,int r,int x,int y){
 return shape==ZFX_DIAMOND?zfx_abs(x)+zfx_abs(y)<=r:x*x+y*y<=r*r;
}
static inline bool zfx_in_sweep(int x,int y,unsigned v){
 if(!v)return false;
 int ax=zfx_dirs[0][0],ay=zfx_dirs[0][1],bx=zfx_dirs[v][0],by=zfx_dirs[v][1];
 int cross1=ax*y-ay*x,cross2=x*by-y*bx;
 /* Sweep length 270 degrees, increases clockwise in screen coordinates. */
 return v<=66?(cross1>=0&&cross2>=0):(cross1>=0||cross2>=0);
}
static inline bool zfx_casio_digit(zu_surface *s,int x,int y,unsigned digit,int h,uint16_t c);
static inline bool zfx_draw_knob(zu_surface *s,const zfx_knob *k){
 if(!zfx_ok(s)||!k||k->r<5||k->r>60||k->base>100||k->effective>100||k->mod_id>4||
    (k->shape!=ZFX_ROUND&&k->shape!=ZFX_DIAMOND)||k->x<-64||k->y<-64||
    k->x>s->w+64||k->y>s->h+64)return false;
 int r=k->r,ax=zfx_dirs[k->base][0],ay=zfx_dirs[k->base][1];
 const uint16_t ink=k->selected?0:0xffff;
 for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++){
  if(!zfx_inside(k->shape,r,x,y))continue;
  bool rim=!zfx_inside(k->shape,r-1,x,y);
  uint16_t c=k->selected?0xffff:0;
  if(!k->selected&&k->show_sector&&zfx_inside(k->shape,r-2,x,y)&&zfx_in_sweep(x,y,k->base))c=k->sector;
  if(rim)c=0xffff;
  /* short flat-ended needle, independent of sector or state; diamond use shorter reach */
  int along=x*ax+y*ay,across=zfx_abs(x*ay-y*ax);
  int reach=k->shape==ZFX_DIAMOND?(r*1024*1024)/(zfx_abs(ax)+zfx_abs(ay)):r*1024;
  if(along>=reach*48/100&&along<=reach*82/100&&across<=r*77&&
       zfx_inside(k->shape,r-2,x,y))c=ink;
  zfx_pixel(s,k->x+x,k->y+y,c);
 }
 if(k->mod_id){
  unsigned lo=k->base<k->effective?k->base:k->effective,hi=k->base>k->effective?k->base:k->effective;
  /* Visible arc is supplied by caller's actual effective value, never clock derived. */
  for(unsigned i=lo;i<=hi;i++){
   int vx=zfx_dirs[i][0],vy=zfx_dirs[i][1],reach=k->shape==ZFX_DIAMOND?
    (r+2)*1024/(zfx_abs(vx)+zfx_abs(vy)):(r+2);
   int x=(reach*vx+(vx>=0?512:-512))/1024,y=(reach*vy+(vy>=0?512:-512))/1024;
   zfx_pixel(s,k->x+x,k->y+y,k->mod_color);
  }
  int dr=r>=12?2:1;
  for(int y=-dr;y<=dr;y++)for(int x=-dr;x<=dr;x++)if(x*x+y*y<=dr*dr)zfx_pixel(s,k->x+x,k->y+y,k->mod_color);
  if(r>=12&&k->shape==ZFX_ROUND){
   int h=r>=19?7:5,w=(h*57+50)/100;if(w<3)w=3;int left=k->x-w-1,top=k->y+dr+2;
   for(int y=top;y<top+h;y++)for(int x=left;x<left+2*w+2;x++)
    if(zfx_inside(k->shape,r-1,x-k->x,y-k->y))zfx_pixel(s,x,y,k->selected?0xffff:0);
   for(int j=0;j<h;j++)zfx_pixel(s,left,top+j,k->mod_color);
   for(int j=0;j<w;j++)zfx_pixel(s,left+j,top+h-1,k->mod_color);
   zfx_casio_digit(s,left+w+2,top,k->mod_id,h,k->mod_color);
  }
 }
 return true;
}
/* Numeric glyphs from the shared Casio segmented convention: straight rectangular segments. */
static inline bool zfx_casio_digit(zu_surface *s,int x,int y,unsigned digit,int h,uint16_t c){
 if(!zfx_ok(s)||digit>9||h<5||h>40||x<-64||y<-64||x>s->w+64||y>s->h+64)return false;
 static const uint8_t seg[10]={63,6,91,79,102,109,125,7,127,111};
 int w=(h*57+50)/100,t=(h*125+500)/1000;if(t<1)t=1;
 if(w<3)w=3;
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
  bool a=j<t&&i>=t/2&&i<w-t/2,b=i>=w-t&&j>=t&&j<h/2,
       cc=i>=w-t&&j>h/2&&j<h-t,d=j>=h-t&&i>=t/2&&i<w-t/2,
       e=i<t&&j>h/2&&j<h-t,f=i<t&&j>=t&&j<h/2,
       g=zfx_abs(j-h/2)<=t/2&&i>=t/2&&i<w-t/2;
  unsigned bits=(a?1:0)|(b?2:0)|(cc?4:0)|(d?8:0)|(e?16:0)|(f?32:0)|(g?64:0);
  if(seg[digit]&bits)zfx_pixel(s,x+i,y+j,c);
 }
 if(digit==1)for(int j=0;j<t;j++)for(int i=w-2*t;i<w;i++)zfx_pixel(s,x+i,y+j,c);
 return true;
}
/* Text must use the existing Zulu Hand atlas; fit only within caller's approved rect. */
static inline bool zfx_label(zu_surface *s,int x,int y,int w,int h,const char *label,bool bold,uint16_t ink,uint32_t page,uint32_t id){
 int z=zu_hand_fit_height(label,w-2,h,bold,page,id);
 if(!z)return false; /* explicit no-fit, no fallback to foreign font */
 int tw=zu_hand_measure(label,z,bold,page,id);
 return zu_hand_draw(s,x+(w-tw)/2,y+(h-z)/2,label,z,bold,ink,page,id);
}
#endif
