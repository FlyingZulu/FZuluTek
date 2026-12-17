#include "zulu_vu_trace.h"
#include <string.h>

void zu_vu_trace_reset(zu_vu_trace *v) { if(v) memset(v,0,sizeof *v); }
void zu_vu_trace_sample(zu_vu_trace *v,const int16_t q15[4],uint8_t active) {
    if(!v||!q15)return;
    active&=15;
    for(unsigned ch=0;ch<4;ch++){
        unsigned bit=1u<<ch;
        if(!(active&bit)||!(v->active&bit))
            memset(v->samples[ch],0,sizeof v->samples[ch]);
        v->samples[ch][v->head]=(active&bit)?q15[ch]:0;
    }
    v->active=active;
    v->head=(uint16_t)((v->head+1u)%ZU_VU_TRACE_HISTORY);
    if(v->count<ZU_VU_TRACE_HISTORY)v->count++;
}
uint16_t zu_vu_trace_color(unsigned channel,bool lit){
    switch(channel){
    case 0:return zu_rgb565(169,244,93);
    case 1:return zu_rgb565(109,255,208);
    case 2:return zu_rgb565(21,155,83);
    case 3:return lit?zu_rgb565(180,123,234):zu_rgb565(92,86,100);
    default:return 0;
    }
}
/* Visual trial: transition starts beside the hand; the warm end is shared.
 * Channel identity remains unchanged in the green zone. RGB565 interpolation. */
static uint16_t mix565(uint16_t a,uint16_t b,int k,int n){
    int r=((a>>11)*(n-k)+(b>>11)*k+n/2)/n;
    int g=(((a>>5)&63)*(n-k)+((b>>5)&63)*k+n/2)/n;
    int bl=((a&31)*(n-k)+(b&31)*k+n/2)/n;
    return (uint16_t)((r<<11)|(g<<5)|bl);
}
static uint16_t gradient(unsigned ch,bool lit,int x,zu_vu_trace_geometry g){
    uint16_t c=zu_vu_trace_color(ch,lit);
    if(!lit)return c;
    int span=g.x_end-g.x0;
    int start=g.x0+span*63/100, amber=g.x0+span*81/100, red=g.x0+span*97/100;
    uint16_t orange=zu_rgb565(250,173,0), end=zu_rgb565(255,35,20);
    if(x<=start)return c;
    if(x<amber)return mix565(c,orange,x-start,amber-start);
    if(x<red)return mix565(orange,end,x-amber,red-amber);
    return end;
}
/* Subpixel position Q8, unchanged physical radius. Fractional coverage
 * is blended into neighbouring native RGB565 pixels; no new animation source. */
static int offset(int16_t q,int radius,int d,int span){
    int fade=span-d;if(fade>5)fade=5;
    return (int)(((int32_t)q*radius*fade*256)/(32768*5));
}
static void px(zu_surface *s,const uint8_t *mask,int x,int y,int first_y,uint16_t c,int a){
    size_t i=(size_t)y*(size_t)s->stride+(size_t)x;
    if(a>0&&!mask[(size_t)(y-first_y)*(size_t)s->stride+(size_t)x])
        s->pixels[i]=mix565(s->pixels[i],c,a,256);
}
bool zu_vu_trace_draw(zu_surface *s,const uint8_t *protect,size_t protect_len,
                      zu_vu_trace_geometry g,int lit_end,const zu_vu_trace *v) {
    if(!s||!s->pixels||!protect||!v||s->w<=0||s->h<=0||s->stride<s->w||
       (size_t)s->h>SIZE_MAX/(size_t)s->stride||
       
       g.radius<1||g.radius>2||
       (size_t)s->stride>SIZE_MAX/(size_t)(2*g.radius+1)||
       protect_len<(size_t)(2*g.radius+1)*(size_t)s->stride||g.x0<0||g.x_end<g.x0||
       g.x_end>=s->w||g.y<g.radius||g.y>=s->h-g.radius||
       g.x_end-g.x0>=ZU_VU_TRACE_HISTORY||v->head>=ZU_VU_TRACE_HISTORY||
       v->count>ZU_VU_TRACE_HISTORY)return false;
    /* Priority only when pixels coincide: Labos, emerald, mint, anis.
     * No invented vertical displacement to separate equal values. */
    const unsigned order[4]={3,2,1,0};
    int span=g.x_end-g.x0;
    for(unsigned k=0;k<4;k++){
        unsigned ch=order[k]; if(!(v->active&(1u<<ch)))continue;
        for(int d=0;d<=span&&d<(int)v->count;d++){
            int x=g.x0+d;bool lit=x<=lit_end;
            if(ch<3&&!lit)break;
            unsigned h=(v->head+ZU_VU_TRACE_HISTORY-1u-(unsigned)d)%ZU_VU_TRACE_HISTORY;
            int pos=offset(v->samples[ch][h],g.radius,d,span);
            if(!pos)continue;
            uint16_t c=gradient(ch,lit,x,g);
            /* The master baseline is never painted. */
            for(int y=-g.radius;y<=g.radius;y++){
                if(!y)continue;
                int gap=y*256-pos;if(gap<0)gap=-gap;
                int a=256-gap; if(a>0)a+=a*(256-a)/384;
                if(a>0)px(s,protect,x,g.y+y,g.y-g.radius,c,a);
            }
        }
    }
    return true;
}
