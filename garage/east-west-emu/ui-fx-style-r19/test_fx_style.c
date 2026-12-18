#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "zulu_fx_style.h"
static uint16_t guard[240*240+2], prev[240*240];
static unsigned long tests;
#define CHECK(x) do{assert(x);tests++;}while(0)
int main(void){
 zu_surface s={guard+1,240,240,240};guard[0]=0x1234;guard[240*240+1]=0x4321;
 const uint16_t bg=0x18e3, orange=0xfd06, pink=0xf95a;
 for(int shape=0;shape<2;shape++)for(int r=5;r<=30;r+=5)for(unsigned v=0;v<=100;v++)for(int selected=0;selected<=1;selected++){
  for(int j=0;j<240*240;j++)s.pixels[j]=bg;
  zfx_knob k={120,120,r,v,100-v,0,orange,pink,selected,true,(zfx_shape)shape};
  CHECK(zfx_draw_knob(&s,&k));
  CHECK(s.pixels[120*240+120]==(selected?0xffff:(v?orange:0)));
  CHECK(s.pixels[0]==bg&&s.pixels[239*240+239]==bg);
  for(int j=0;j<240;j++)for(int i=0;i<240;i++)
   if(!zfx_inside(k.shape,r,i-120,j-120))CHECK(s.pixels[j*240+i]==bg);
  memcpy(prev,s.pixels,sizeof prev);CHECK(zfx_draw_knob(&s,&k));CHECK(memcmp(prev,s.pixels,sizeof prev)==0);
  k.mod_id=1;CHECK(zfx_draw_knob(&s,&k));CHECK(s.pixels[120*240+120]==pink);
  CHECK(guard[0]==0x1234&&guard[240*240+1]==0x4321);
 }
 zfx_knob bad={120,120,20,101,0,0,orange,pink,false,true,ZFX_ROUND};
 memcpy(prev,s.pixels,sizeof prev);CHECK(!zfx_draw_knob(&s,&bad));CHECK(memcmp(prev,s.pixels,sizeof prev)==0);
 for(int i=0;i<10;i++)CHECK(zfx_casio_digit(&s,5+i*14,5,i,14,0xffff));
 CHECK(!zfx_casio_digit(&s,5,5,10,14,0xffff));
 CHECK(zfx_label(&s,0,22,80,20,"CUTOFF",true,0xffff,1,1));
 CHECK(!zfx_label(&s,0,22,2,2,"CUTOFF",true,0xffff,1,1));
 CHECK(guard[0]==0x1234&&guard[240*240+1]==0x4321);
 printf("PASS %lu assertions; RGB565 candidate; no DSP or gestures\n",tests);
}
