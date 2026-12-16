/* Zulu Garage UI review. Source-level fm1-base simulation, NO SOUND ENGINE.
 * Parameters and modulation are test fixtures, not a production mapping. */
#include "fastmath.h"
#include "zulu_controls.h"
#include "zulu_font.h"
#include "zulu_logos.h"
#include <string.h>
#define ZPINK RGB(255,45,160)
#define ZYELLOW RGB(255,238,0)
#define ZMINT RGB(0,255,224)
#define ZGRAY RGB(100,100,100)
#define ZRED RGB(255,60,60)
#define ZPI 3.14159265f
enum {PLAYPAGE,FILTER,ENV,FXDRIVE,FXMOD,DELAY,REVERB,LFO,TURING,ARP,SCALE,SAMPLE,LOOP,BIM,DECK,ZU,LU,NP};
typedef struct { const char *name; const char *label[4]; } Page;
static const Page pages[NP] = {
#if ZULU_WEST
 {"VOICE",{"HARM","FOLD","LPG","FM"}},
#else
 {"VOICE",{"OSC 1","OSC 2","MIX","FM"}},
#endif
 {"FILTER",{"CUTOFF","RESO","DRIVE",
#if ZULU_WEST
 "GATE"
#else
 "ENV"
#endif
 }},
#if ZULU_WEST
 {"ENV",{"ATTACK","DECAY","RELEASE","GATE"}},
#else
 {"ENV",{"ATTACK","DECAY","SUSTAIN","RELEASE"}},
#endif
 {"DRIVE",{"DRIVE","TONE","LEVEL","MOJO"}},
 {"MOD",{"RATE","DEPTH","MIX","TYPE"}},
 {"DELAY",{"TIME","FEEDBK","TONE","MIX"}},
 {"REVERB",{"DECAY","DAMP","PRE","MIX"}},
 {"LFO",{"RATE","DEPTH","PHASE","SHAPE"}},
 {"TURING",{"MUTATE","TIME","PITCH","ARTIC"}},
 {"ARP",{"RATE","MIX","GATE","OCT"}},
 {"SCALE",{"ROOT","MODE","-","-"}},
 {"SAMPLE",{"START","END","PITCH","GAIN"}},
 {"LOOP",{"LEVEL","START","END","MIX"}},
 {"BIM",{"B1","B2","B3","B4"}},
 {"DECK",{"-","-","-","-"}},
 {"ZU",{"-","-","-","-"}}, {"LU",{"-","-","-","-"}}
};
static int page,previous,octave,morph,bpm,scale_ix,transport,turing,loop,deck_bank,zu,lu;
static int values[NP][4], act[4], latest, scope_mod, entry_logo;
static uint32_t touched[4],btn_prev,keys_prev,entry_at;
static z_deck deck;
static const char *scales[]={"","D DORIAN","ZULU JAZZ"};
static void znum(char *s,int v){char b[12];int n=0,i=0;unsigned u=(unsigned)(v<0?-v:v);if(v<0)s[i++]='-';do{b[n++]=(char)('0'+u%10);u/=10;}while(u);while(n)s[i++]=b[--n];s[i]=0;}
static int zw(const char *s,int z){return ((int)strlen(s)*6-1)*z;}
static void ztext(int x,int y,const char *s,int z,uint16_t col){
 for(;*s;s++,x+=6*z){const char *p=z_glyph(*s);for(int j=0;j<9;j++)for(int i=0;i<5;i++)if(p[j*5+i]=='1')cv_rect(x+i*z,y+j*z,z,z,col);}
}
static void center(int x,int y,const char *s,int z,uint16_t col){ztext(x-zw(s,z)/2,y,s,z,col);}
static void bm(const char *b,int w,int h,int x,int y,uint16_t col){for(int j=0;j<h;j++)for(int i=0;i<w;i++)if(b[j*w+i]=='1')cv_pset(x+i,y+j,col);}
static void disk(int x,int y,int r,uint16_t c){for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r)cv_pset(x+i,y+j,c);}
static void rim(int x,int y,int r,uint16_t c){for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){int q=i*i+j*j;if(q<=r*r&&q>=(r-1)*(r-1))cv_pset(x+i,y+j,c);}}
static int polarx(int x,int r,int v){return x+(int)(r*fm_cosf((135.f+2.7f*v)*ZPI/180.f));}
static int polary(int y,int r,int v){return y+(int)(r*fm_sinf((135.f+2.7f*v)*ZPI/180.f));}
static void elastic(int x,int y,int r,int a,int b,uint16_t col){
 if(a==b)return;
 int lo=a<b?a:b,hi=a>b?a:b;
 for(int k=lo;k<=hi;k++)disk(polarx(x,r,k),polary(y,r,k),1,col);
}
static void indexline(int x,int y,int r,int base,uint16_t c,int source){
 int lo=source&&polary(y,r,base)>y?12:7;
 for(int i=lo;i<=r-1;i++)disk(polarx(x,i,base),polary(y,i,base),2,c);
}
static void setpage(int p){
 if(p==page)return;
 if(p==ZU||p==LU){if(page<ZU)previous=page;}
 else if(p!=PLAYPAGE)previous=page;
 page=p;latest=-1;memset(act,0,sizeof act);entry_logo=(p==TURING||p==LOOP||p==SAMPLE);entry_at=plat_ms();
}
static int effective(int k,uint32_t t){
 int v=values[page][k];if(page!=FILTER||k==0||k==3||!scope_mod)return v;
 /* Known stimulus ONLY: independent bipolar and positive unipolar test input.
  * Actual motor must supply effective value later, never derive from clock in shipping UI. */
 float f=fm_sinf(t*0.004f);
 return clamp(v+(int)(k==1?28.f*f:20.f*(f+1.f)),0,100);
}
static void draw_header(void){
 char b[16]="";int x=4;
 cv_begin(240,48,C_BLACK);
 znum(b,bpm);ztext(x,6,b,1,C_WHITE);ztext(24,6,"BPM",1,C_WHITE);
 if(scale_ix)ztext(46,6,scales[scale_ix],1,C_WHITE);
 if(transport){for(int i=0;i<8;i++)cv_line(125+i,4+i/2,125+i,16-i/2,C_WHITE);}
 x=142;
 if(turing){bm(z_turing,z_turing_W,z_turing_H,x,5,C_WHITE);x+=22;}
 if(loop){bm(z_loop,z_loop_W,z_loop_H,x,3,C_WHITE);x+=26;}
 if(btn_prev&(1u<<B_REC))disk(211,9,3,ZRED);
 int bat=plat_battery();cv_rect(225,3,7,17,C_WHITE);cv_rect(226,4,5,15,C_BLACK);cv_rect(227,1,3,2,C_WHITE);
 if(bat>=0)cv_rect(227,18-4*clamp(bat,0,3),3,4*clamp(bat,0,3),C_WHITE);
 cv_line(4,22,235,22,ZGRAY);
 ztext(4,30,pages[page].name,1,C_WHITE);
 znum(b,zu);ztext(53,30,"ZU",1,ZPINK);ztext(66,30,b,1,ZPINK);
 znum(b,lu);ztext(208,30,"LU",1,ZYELLOW);ztext(221,30,b,1,ZYELLOW);
 cv_rect(85,33,117,4,ZGRAY);cv_rect(85+109*morph/100,28,8,14,C_WHITE);
 cv_line(0,47,239,47,ZGRAY);
 cv_blit(0,0);
}
static void draw_middle(uint32_t now){
 char b[16];int a=latest;
 cv_begin(240,119,C_BLACK);
 for(int j=2;j<119;j+=3)cv_rect(0,j,240,1,RGB(8,8,8)); /* VHS preview on background only */
 if(a>=0&&act[a]){
  center(120,4,pages[page].label[a],1,ZMINT);
  znum(b,values[page][a]);int n=(int)strlen(b);b[n]='%';b[n+1]=0;
  center(120,17,b,3,C_WHITE);
 } else if(entry_logo&&now-entry_at<1000u){
  if(page==TURING)bm(z_turing_full,z_turing_full_W,z_turing_full_H,(240-z_turing_full_W)/2,4,C_WHITE);
  if(page==LOOP)bm(z_loop_full,z_loop_full_W,z_loop_full_H,(240-z_loop_full_W)/2,4,C_WHITE);
  if(page==SAMPLE)bm(z_sample_full,z_sample_full_W,z_sample_full_H,(240-z_sample_full_W)/2,4,C_WHITE);
 } else {
  const char *hint=page==DECK?"4 X 4":page==BIM?"4 VOICES":page==ZU?"ZU BANK":page==LU?"LU BANK":page==PLAYPAGE?(ZULU_WEST?"WEST":"EAST"):pages[page].name;
  if(page==DECK||page==BIM||page==ZU||page==LU)center(120,7,hint,2,C_WHITE);
 }
 if(page==FILTER){
  ztext(7,57,"LP",1,C_WHITE);ztext(192,57,"24 DB",1,C_WHITE);
  cv_line(8,107,232,107,ZGRAY);cv_line(8,69,8,107,ZGRAY);
  int py=76;for(int x=9;x<233;x++){float q=(x-9)/223.f,fc=0.1f+0.8f*values[page][0]/100.f;float d=q-fc;float v=1.f/(1.f+fm_exp2f(d*25.f));int yy=106-(int)(30.f*v);cv_line(x-1,py,x,yy,C_WHITE);cv_line(x-1,py+1,x,yy+1,C_WHITE);py=yy;}
 } else if(page==ENV){
  int at=12+values[page][0]/3,dc=at+18+values[page][1]/3,sv=ZULU_WEST?91:106-values[page][2]/3;
  cv_line(10,109,at,63,C_WHITE);cv_line(at,63,dc,sv,C_WHITE);cv_line(dc,sv,164,sv,C_WHITE);cv_line(164,sv,230,109,C_WHITE);
 } else if(page==PLAYPAGE){
  for(int x=9;x<231;x++){int yy=89+(int)(16.f*fm_sinf((float)x*.12f));disk(x,yy,1,C_WHITE);}
 } else if(page==DELAY||page==REVERB){
  for(int k=0;k<8;k++){int h=35-4*k;cv_rect(15+28*k,106-h,page==DELAY?3:12,h,C_WHITE);}
 } else if(page==BIM){
  for(int r=0;r<4;r++)for(int k=0;k<16;k++){int x=8+k*14,y=55+r*13;cv_rect(x,y,10,9,((k+r*3)%(4+r)==0)?C_WHITE:ZGRAY);}
 } else if(page==TURING||page==ARP){
  for(int k=0;k<16;k++){int y=103-((k*7+3)%8)*5;cv_rect(8+k*14,y,9,4,C_WHITE);}
 } else if(page==SAMPLE||page==LOOP){
  cv_line(8,88,232,88,ZGRAY);
  for(int x=8;x<232;x+=2){int h=1+(int)(16.f*fm_fabsf(fm_sinf((float)x*.107f)*fm_sinf((float)x*.29f)));cv_line(x,88-h,x,88+h,C_WHITE);}
 } else if(page==LFO||page==FXMOD){
  for(int x=8;x<232;x++)disk(x,88+(int)(20.f*fm_sinf((x-8)*.055f)),1,C_WHITE);
 } else if(page==DECK){
  for(int i=0;i<4;i++){char n[3];znum(n,i+1);cv_rect(10+i*58,60,46,22,i==deck_bank?C_WHITE:ZGRAY);center(33+i*58,67,n,1,C_BLACK);}
  center(120,99,"UNASSIGNED",1,C_WHITE);
 } else if(page==SCALE){center(120,72,scale_ix?scales[scale_ix]:"OFF",2,C_WHITE);}
 else if(page==ZU||page==LU){for(int k=0;k<4;k++){char n[3];znum(n,k+1);cv_rect(12+58*k,68,43,23,((page==ZU?zu:lu)==k+1)?C_WHITE:ZGRAY);center(33+k*58,75,n,1,C_BLACK);}}
 else {center(120,82,"MOJO",2,C_WHITE);}
 cv_line(0,118,239,118,ZGRAY);cv_blit(0,48);
}
static void draw_knobs(uint32_t now){
 char b[16];cv_begin(240,73,C_BLACK);
 for(int k=0;k<4;k++){
  int x=30+k*60,y=27,r=act[k]?19:16,v=values[page][k];uint16_t bg=act[k]?C_WHITE:C_BLACK,fg=act[k]?C_BLACK:C_WHITE;
  disk(x,y,r,bg);if(!act[k])rim(x,y,r,C_WHITE);
  int source=page==FILTER&&scope_mod&&(k==1||k==2);
  if(source){uint16_t color=k==1?ZMINT:ZPINK;elastic(x,y,r+3,v,effective(k,now),color);}
  indexline(x,y,r,v,fg,source);
  if(source){uint16_t color=k==1?ZMINT:ZPINK;disk(x,y,3,color);center(x,y+5,k==1?"L1":"L2",1,fg);}
  center(x,52,pages[page].label[k],1,C_WHITE);
  if(page==DECK||page==ZU||page==LU||pages[page].label[k][0]=='-')center(x,64,"-",1,C_WHITE);
  else {znum(b,v);int n=(int)strlen(b);b[n]='%';b[n+1]=0;center(x,63,b,1,C_WHITE);}
 }
 cv_blit(0,167);
}
void app_init(void){
 page=previous=PLAYPAGE;octave=0;morph=50;bpm=124;scale_ix=1;zu=lu=1;latest=-1;scope_mod=1;transport=turing=loop=0;deck_bank=0;entry_logo=0;btn_prev=keys_prev=0;z_deck_init(&deck);
 for(int p=0;p<NP;p++)for(int i=0;i<4;i++)values[p][i]=20+15*i;
 values[FILTER][0]=64;values[FILTER][1]=50;values[FILTER][2]=50;values[FILTER][3]=80;
 memset(act,0,sizeof act);
}
void app_render(int32_t *lr,uint32_t n,uint32_t master){(void)master;for(uint32_t i=0;i<n*2;i++)lr[i]=0;uint32_t p;int port;while(plat_midi_in(&p,&port)){}}
void app_panic(void){}
void app_say(const char *a,const char*b){(void)a;(void)b;}
void app_ui_init(void){lcd_fill(0,0,240,240,C_BLACK);}
void app_input_only(void){
 uint32_t btn=plat_buttons(),keys=plat_keys(),newb=btn&~btn_prev,now=plat_ms();
 int rec=(btn>>B_REC)&1,black=page!=PLAYPAGE&&((keys>>25)&1);
 if(newb&(1u<<B_HOME)){if(page==PLAYPAGE&&previous!=PLAYPAGE)setpage(previous);else{int back=page;page=PLAYPAGE;previous=back;latest=-1;memset(act,0,sizeof act);}}
 if(newb&(1u<<B_OCTDN|1u<<B_OCTUP)){
  int up=(newb>>B_OCTUP)&1;
  z_action a=z_octave(up,rec,black);
  if(a==Z_ZU)setpage(ZU);else if(a==Z_LU)setpage(LU);else if(a==Z_OCT_UP||a==Z_OCT_DOWN)octave=clamp(octave+(up?1:-1),-2,2);
 }
 /* REVIEW HARNESS only: SELECT page browse, ALGO scale/bank, button pages/toggles.
  * Not the shipping shortcuts; REC+OCT and permanent PRESETS morph are approved. */
 if(!rec&&!black){
  if(newb&(1u<<B_ENV))setpage(ENV);
  if(newb&(1u<<B_FX))setpage(page>=FXDRIVE&&page<REVERB?page+1:FXDRIVE);
  if(newb&(1u<<B_LFO))setpage(LFO);
  if(newb&(1u<<B_ARP)){setpage(TURING);turing^=1;}
  if(newb&(1u<<B_SEQ))setpage(BIM);
  if(newb&(1u<<B_EDIT))setpage(DECK);
  if(newb&(1u<<B_GLO))setpage(SCALE);
  if(newb&(1u<<B_PLAY)){if(page==LOOP)loop^=1;else transport^=1;}
 }
 int d=plat_enc(EN_SELECT);
 if(d&&!rec&&!black)setpage(clamp(page+d,0,NP-1));
 d=plat_enc(EN_PRESET);if(d)morph=clamp(morph+2*d,0,100);
 d=plat_enc(EN_ALGO);
 if(d&&!rec&&!black){if(page==SCALE)scale_ix=clamp(scale_ix+d,0,2);else if(page==DECK){deck_bank=clamp(deck_bank+d,0,3);z_deck_bank(&deck,deck_bank);}else if(page==ZU)zu=clamp(zu+d,1,4);else if(page==LU)lu=clamp(lu+d,1,4);}
 for(int k=0;k<4;k++){
  d=plat_enc(EN_K1+k);
  if(d&&!rec&&!black&&page<DECK&&pages[page].label[k][0]!='-'){values[page][k]=clamp(values[page][k]+d,0,100);act[k]=1;touched[k]=now;latest=k;}
  if(act[k]&&now-touched[k]>=1200u)act[k]=0;
 }
 if(latest>=0&&!act[latest]){latest=-1;for(int k=0;k<4;k++)if(act[k]&&(latest<0||touched[k]>=touched[latest]))latest=k;}
 btn_prev=btn;keys_prev=keys;
 plat_leds(btn,keys);
}
void app_frame(void){app_input_only();uint32_t t=plat_ms();draw_header();draw_middle(t);draw_knobs(t);}
int app_expect(const char *what,int *got){
 #define E(n,v) if(!strcmp(what,n)){*got=(v);return 1;}
 E("page",page) E("octave",octave) E("morph",morph) E("scale",scale_ix) E("zu",zu) E("lu",lu) E("deck",deck_bank) E("turing",turing) E("loop",loop) E("active",act[0]+act[1]+act[2]+act[3]) E("v0",values[page][0]) E("v1",values[page][1]) E("v2",values[page][2]) E("v3",values[page][3]) E("silent",1)
 return 0;
}
