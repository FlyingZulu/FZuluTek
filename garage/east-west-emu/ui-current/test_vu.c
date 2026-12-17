#include "zulu_vu_trace.h"
#include "header_fixture.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>
#define W 240
#define H 240
#define N (W*H)
#define CHECK(x) do { checks++; if(!(x)){fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x);return 1;} }while(0)
static unsigned long checks;
static uint16_t frame[N],base[N];
static uint8_t mask[N];
static const zu_vu_trace_geometry g={3,236,18,2};
#define STRIP (mask+(g.y-g.radius)*W)
#define STRIP_LEN ((2*g.radius+1)*W)
static zu_surface s={frame,W,H,W};
static void page(int id,int level){
    for(int y=0;y<H;y++) for(int x=0;x<W;x++){
        size_t i=(size_t)y*W+x;
        base[i]=(y<23)?fixture_rgb565[i]:(uint16_t)((x*7+y*31+id*127)&0xffff);
        mask[i]=(y<23)?fixture_protect[i]:1;
        if(y==18 && x>=3 && x<237){
            /* Synthetic Master fixture, keep all non-meter foreground pixels intact.
             * White/gray existing foreground omitted from the meter strip. */
            unsigned p=base[i]; unsigned rr=p>>11,gg=(p>>5)&63,bb=p&31;
            bool color=(gg>rr*2+3||rr>bb+5); 
            if(color||p==0){
                base[i]=x<=level?(x<150?zu_rgb565(0,242,0):x<205?zu_rgb565(250,173,0):zu_rgb565(255,35,20)):zu_rgb565(35,37,35);
            }
            mask[i]=1;
        }
    }
    memcpy(frame,base,sizeof frame);
}
static unsigned changes(int x0,int x1){
    unsigned n=0;for(int x=x0;x<=x1;x++)for(int y=16;y<=20;y++)n+=frame[y*W+x]!=base[y*W+x];return n;
}
static uint16_t blend(uint16_t a,uint16_t b,int k){
    int r=((a>>11)*(256-k)+(b>>11)*k+128)/256;
    int g=(((a>>5)&63)*(256-k)+((b>>5)&63)*k+128)/256;
    int bl=((a&31)*(256-k)+(b&31)*k+128)/256;
    return (uint16_t)((r<<11)|(g<<5)|bl);
}
static int isblend(uint16_t actual,uint16_t basec,uint16_t color){
    for(int a=1;a<=256;a++) if(blend(basec,color,a)==actual)return 1;
    return 0;
}
static void sample(zu_vu_trace *v,int t,uint8_t active){
    /* Host-only producer fixtures, not a component-generated animation. */
    const double p=6.283185307179586;
    int16_t q[4]={(int16_t)(32000*sin(t*p/39.0)),
      (int16_t)(32000*(2.0/3.141592653589793)*asin(sin(t*p/23.0))),
      (int16_t)(30000*sin(t*p/67.0+1.1)),
      (int16_t)(31000*tanh(1.7*sin(t*p/51.0)+0.4*sin(t*p/13.0)))};
    zu_vu_trace_sample(v,q,active);
}
int main(int argc,char **argv){
    zu_vu_trace v;
    zu_vu_trace_reset(&v);
    CHECK(sizeof v<=2048);
    page(0,160);
    CHECK(zu_vu_trace_draw(&s,STRIP,STRIP_LEN,g,160,&v));
    CHECK(!memcmp(frame,base,sizeof frame));
    CHECK(!zu_vu_trace_draw(&s,STRIP,STRIP_LEN-1,g,160,&v));
    zu_vu_trace_geometry bad=g;bad.x_end=240;CHECK(!zu_vu_trace_draw(&s,STRIP,STRIP_LEN,bad,160,&v));
    CHECK(!memcmp(frame,base,sizeof frame));
    /* Every trace can be independently activated or silenced. */
    for(unsigned ch=0;ch<4;ch++){
        zu_vu_trace_reset(&v);
        for(int t=0;t<310;t++)sample(&v,t,1u<<ch);
        page(0,91);
        CHECK(zu_vu_trace_draw(&s,STRIP,STRIP_LEN,g,91,&v));
        CHECK(changes(3,91)>0);
        for(int x=3;x<=91;x++)for(int y=16;y<=20;y++)if(frame[y*W+x]!=base[y*W+x])
            CHECK(isblend(frame[y*W+x],base[y*W+x],zu_vu_trace_color(ch,true)));
        if(ch==3)CHECK(changes(92,236)>0);else CHECK(changes(92,236)==0);
        unsigned warm=0;
        for(int t=310;t<390;t++){
            sample(&v,t,1u<<ch);
            page(0,236); CHECK(zu_vu_trace_draw(&s,STRIP,STRIP_LEN,g,236,&v));
            for(int x=218;x<=236;x++)for(int y=16;y<=20;y++)
                if(frame[y*W+x]!=base[y*W+x] && (frame[y*W+x]>>11)>25)warm++;
        }
        CHECK(warm>0);
        int16_t zero[4]={0};zu_vu_trace_sample(&v,zero,0);
        page(0,91);CHECK(zu_vu_trace_draw(&s,STRIP,STRIP_LEN,g,91,&v));CHECK(!memcmp(frame,base,sizeof frame));
    }
    /* Impulse from an actual supplied value moves one x pixel right on the next sample. */
    uint16_t tiny[240*9]={0};uint8_t prot[240*9]={0};zu_surface ts={tiny,240,9,240};
    zu_vu_trace_geometry tg={3,169,4,2};int16_t impulse[4]={32767,0,0,0},zero[4]={0};
    zu_vu_trace_reset(&v);zu_vu_trace_sample(&v,impulse,1);
    CHECK(zu_vu_trace_draw(&ts,prot+2*240,5*240,tg,160,&v));CHECK(tiny[6*240+3]==zu_vu_trace_color(0,true));
    memset(tiny,0,sizeof tiny);zu_vu_trace_sample(&v,zero,1);
    CHECK(zu_vu_trace_draw(&ts,prot+2*240,5*240,tg,160,&v));CHECK(tiny[6*240+4]==zu_vu_trace_color(0,true));CHECK(!tiny[6*240+3]);
    /* Sweep 12 synthetic page bodies, low/wide/peak level; mask preservation exhaustive. */
    zu_vu_trace_reset(&v);for(int t=0;t<240;t++)sample(&v,t,15);
    unsigned long changed=0;
    for(int p=0;p<12;p++)for(int l=0;l<=239;l+=13){
        sample(&v,241+p*19+l,15);
        page(p,l);CHECK(zu_vu_trace_draw(&s,STRIP,STRIP_LEN,g,l,&v));
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            int i=y*W+x;
            if(mask[i]||x<g.x0||x>g.x_end||y<g.y-g.radius||y>g.y+g.radius)CHECK(frame[i]==base[i]);
            if(frame[i]!=base[i]){
                changed++;
                if(x>l)CHECK(isblend(frame[i],base[i],zu_vu_trace_color(3,false)));
            }
        }
    }
    CHECK(changed>0);
    /* Fully zeroed active signals have no trace after history is filled. */
    for(int i=0;i<240;i++)zu_vu_trace_sample(&v,zero,15);
    page(1,180);CHECK(zu_vu_trace_draw(&s,STRIP,STRIP_LEN,g,180,&v));CHECK(!memcmp(frame,base,sizeof frame));
    /* Core host render timing excludes actual hardware/display and DSP. */
    for(int t=0;t<240;t++)sample(&v,t,15);
    const int iterations=20000;clock_t start=clock();
    for(int i=0;i<iterations;i++){zu_vu_trace_draw(&s,STRIP,STRIP_LEN,g,150,&v);}
    double us=1e6*(clock()-start)/CLOCKS_PER_SEC/iterations;
    printf("PASS %lu assertions; state %zu bytes; host draw %.2f us/call (%d iterations)\n",checks,sizeof v,us,iterations);
    if(argc>1){
        FILE *f=fopen(argv[1],"wb");CHECK(f!=NULL);
        for(int t=0;t<180;t++){
            int level=155+(int)(83*sin(t*6.283185307179586/180.0-0.8));
            sample(&v,t+500,15);page(0,level);CHECK(zu_vu_trace_draw(&s,STRIP,STRIP_LEN,g,level,&v));
            CHECK(fwrite(frame,sizeof(uint16_t),W*23,f)==W*23);
        }
        fclose(f);printf("180 RGB565 frames exported (240x23 crop of 240x240 framebuffer)\n");
    }
    return 0;
}
