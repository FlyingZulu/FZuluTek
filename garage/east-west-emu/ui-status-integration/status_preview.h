/* HOST GRAPHIC PREVIEW ONLY. No audio or hardware build.
 * The validated mockup is the header fixture; other status icon ports remain to map.
 * Inputs below are controlled synthetic fixtures, never shipping modulation. */
#include "header_fixture.h"
#include <math.h>
enum {W=240,H=23,X=35,Y=4,VW=30,GH=9,N=W*H};
#include <stdlib.h>
typedef struct { char c; unsigned char rows[GH]; } Glyph;
static const Glyph glyphs[]={
 {'M',{17,27,21,21,17,17,17,17,17}},
 {'I',{14,4,4,4,4,4,4,4,14}},
 {'N',{17,25,25,21,21,19,19,17,17}},
 {'U',{17,17,17,17,17,17,17,17,14}},
 {'T',{31,4,4,4,4,4,4,4,4}},
 {'P',{30,17,17,17,30,16,16,16,16}},
 {'A',{14,17,17,17,31,17,17,17,17}},
 {'E',{31,16,16,16,30,16,16,16,31}},
 {'R',{30,17,17,17,30,20,18,17,17}},
 {'S',{15,16,16,16,14,1,1,1,30}},
 {' ',{0,0,0,0,0,0,0,0,0}}
};
static const Glyph *status_glyph(char c){
 for(size_t i=0;i<sizeof glyphs/sizeof *glyphs;i++)if(glyphs[i].c==c)return glyphs+i;
 return NULL;
}
static void status_title(uint16_t *f,const char *name,int offset) {
 const uint16_t color=(30u<<11)|(59u<<5)|27u;
 const int width=(int)strlen(name)*6-1;
 const int cycle=width+12;
 for(int y=Y;y<Y+GH;y++)for(int x=X;x<X+VW;x++)f[y*W+x]=0;
 for(int v=0;v<VW;v++){
   int u=width<=VW?v:(v+offset)%cycle;
   if(u>=width||u%6==5)continue;
   const Glyph *g=status_glyph(name[u/6]);
   for(int y=0;y<GH;y++)if(g?((g->rows[y]>>(4-u%6))&1):z_glyph(name[u/6])[y*5+u%6]=='1')f[(Y+y)*W+X+v]=color;
 }
}

static zu_vu_trace status_history;
static uint16_t status_pixels[N];
static uint8_t status_mask[W*5];
static uint32_t status_last;
static int status_tick;
static void status_sample(int t){
 const double p=6.283185307179586;
 int16_t q[4]={(int16_t)(32000*sin(t*p/39.0)),
 (int16_t)(32000*(2.0/3.141592653589793)*asin(sin(t*p/23.0))),
 (int16_t)(30000*sin(t*p/67.0+1.1)),
 (int16_t)(31000*tanh(1.7*sin(t*p/51.0)+0.4*sin(t*p/13.0)))};
 zu_vu_trace_sample(&status_history,q,15);
}
static void status_preview_reset(void){
 zu_vu_trace_reset(&status_history);
 status_tick=0;status_last=plat_ms();
 for(int t=-239;t<=0;t++)status_sample(t);
}
static void status_preview_draw(uint32_t now,int playing){
 uint32_t steps=(now-status_last)/55u;
 if(steps>240u){status_tick+=(int)(steps-240u);status_last+=(steps-240u)*55u;steps=240;}
 while(steps--){status_sample(++status_tick);status_last+=55u;}
 memcpy(status_pixels,fixture_rgb565,sizeof status_pixels);
 memcpy(status_mask,fixture_protect+16*W,sizeof status_mask);
 int level=155+(int)(83*sin(status_tick*6.283185307179586/180.0-0.8));
 for(int x=3;x<237;x++){
   unsigned p=status_pixels[18*W+x],r=p>>11,g=(p>>5)&63,b=p&31;
   if(g>r*2+3||r>b+5||p==0)
     status_pixels[18*W+x]=x<=level?(x<150?zu_rgb565(0,242,0):x<205?zu_rgb565(250,173,0):zu_rgb565(255,35,20)):zu_rgb565(35,37,35);
   status_mask[2*W+x]=1;
 }
 zu_surface surface={status_pixels,W,H,W};
 const zu_vu_trace_geometry geometry={3,236,18,2};
 (void)zu_vu_trace_draw(&surface,status_mask,sizeof status_mask,geometry,level,&status_history);
 status_title(status_pixels,"MINUIT PAPIER",(int)((now/110u)%89u));
 /* Transport is driven by the existing UI flag, not REC/SHIFT. */
 for(int y=6;y<13;y++)for(int x=29;x<34;x++)status_pixels[y*W+x]=0;
 for(int y=7;y<=11;y++)for(int x=29;x<=33;x++)
   if(!playing||x-29<=2*(2-abs(y-9)))
     status_pixels[y*W+x]=playing?zu_rgb565(0,255,90):zu_rgb565(255,255,255);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)cv_pset(x,y,status_pixels[y*W+x]);
}
