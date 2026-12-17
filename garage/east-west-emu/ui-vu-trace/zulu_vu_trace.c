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
static int offset(int16_t q, int radius,int d,int span) {
    /* Fade the last 5 native pixels. Rounded signed result, no float/DSP. */
    int fade=span-d; if(fade>5)fade=5;
    int32_t n=(int32_t)q*radius*fade;
    const int32_t den=32768*5;
    return n>=0?(int)((n+den/2)/den):-(int)((-n+den/2)/den);
}
static void px(zu_surface *s,const uint8_t *mask,int x,int y,int first_y,uint16_t c) {
    size_t i=(size_t)y*(size_t)s->stride+(size_t)x;
    if(!mask[(size_t)(y-first_y)*(size_t)s->stride+(size_t)x])s->pixels[i]=c;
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
        int previous=0;bool have=false;
        for(int d=0;d<=span&&d<(int)v->count;d++){
            int x=g.x0+d;bool lit=x<=lit_end;
            if(ch<3&&!lit)break;
            unsigned h=(v->head+ZU_VU_TRACE_HISTORY-1u-(unsigned)d)%ZU_VU_TRACE_HISTORY;
            int y=offset(v->samples[ch][h],g.radius,d,span);
            /* No stroke for zero values, including the inactive/initial history. */
            if(y!=0){
                uint16_t c=zu_vu_trace_color(ch,lit);
                px(s,protect,x,g.y+y,g.y-g.radius,c);
                /* Connect actual neighbouring samples only, baseline protected. */
                if(have&&previous!=0){
                    int lo=y<previous?y:previous, hi=y>previous?y:previous;
                    for(int j=lo+1;j<hi;j++)if(j)px(s,protect,x,g.y+j,g.y-g.radius,c);
                }
            }
            previous=y;have=true;
        }
    }
    return true;
}
