#include "zulu_ui_common.h"
#include "zulu_ui_assets.h"
#include <string.h>
zu_fx_badge zu_fx_badge_for_widget(bool active) { return active?ZU_BADGE_POW:ZU_BADGE_FX; }
uint16_t zu_rgb565(unsigned r,unsigned g,unsigned b) {
    return (uint16_t)(((r*31u+127u)/255u<<11)|((g*63u+127u)/255u<<5)|((b*31u+127u)/255u));
}
static bool surface_ok(zu_surface *s) {
    return s && s->pixels && s->w>0 && s->h>0 && s->stride>=s->w;
}
static void put(zu_surface *s,int x,int y,uint16_t c) {
    if((unsigned)x<(unsigned)s->w && (unsigned)y<(unsigned)s->h)
        s->pixels[(size_t)y*s->stride+x]=c;
}
static void mix(zu_surface *s,int x,int y,uint16_t c,unsigned a) {
    if(!a || (unsigned)x>=(unsigned)s->w || (unsigned)y>=(unsigned)s->h) return;
    uint16_t *p=&s->pixels[(size_t)y*s->stride+x];
    if(a>=255){*p=c;return;}
    uint16_t d=*p;
    unsigned r=(((c>>11)*a+(d>>11)*(255-a))+127)/255;
    unsigned g=((((c>>5)&63)*a+((d>>5)&63)*(255-a))+127)/255;
    unsigned b=(((c&31)*a+(d&31)*(255-a))+127)/255;
    *p=(uint16_t)((r<<11)|(g<<5)|b);
}
static void rect(zu_surface *s,int x,int y,int w,int h,uint16_t c) {
    for(int j=0;j<h;j++) for(int i=0;i<w;i++) put(s,x+i,y+j,c);
}
static void frame(zu_surface *s,int x,int y,int w,int h,uint16_t c) {
    rect(s,x,y,w,1,c);rect(s,x,y+h-1,w,1,c);
    rect(s,x,y,1,h,c);rect(s,x+w-1,y,1,h,c);
}
static void mask4(zu_surface *s,int x,int y,int w,int h,const uint8_t *p,uint16_t color) {
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        unsigned ix=(unsigned)(j*w+i), a=(ix&1)?p[ix/2]&15:p[ix/2]>>4;
        mix(s,x+i,y+j,color,a*17);
    }
}
bool zu_draw_family(zu_surface *s,int x,int y,zu_family family,bool neg,bool no_input_active) {
    static const uint32_t *const icons[]={zu_icon_pedalboard,zu_icon_tools,zu_icon_lfo,zu_icon_labos};
    if(!surface_ok(s)|| (unsigned)family>=ZU_FAMILY_COUNT) return false;
    const uint16_t bg=neg?0xffff:0,ink=neg?0:0xffff;
    /* 32x24 reference viewport. Caller must allocate existing appropriate area.
       Clear only this tile; sibling controls are never addressed.
       Normal and active share the same fixed centred anchor. The amber arrow
       moved 2 px toward the original glyph; its small overlap is intentional. */
    rect(s,x,y,32,24,bg);
    for(int j=0;j<20;j++)for(int i=0;i<20;i++)
        if(icons[family][j]&(1u<<(19-i)))put(s,x+5+i,y+j+3,ink);
    if(no_input_active)for(size_t k=0;k<sizeof zu_arrow_points;k+=6){
        const uint8_t *p=zu_arrow_points+k;
        /* Same alpha/anchor in both polarities. Darker saturated orange on white. */
        const uint16_t color=neg?zu_rgb565(198,83,0):zu_rgb565(p[2],p[3],p[4]);
        mix(s,x+p[0]-2,y+p[1],color,p[5]);
    }
    return true;
}
bool zu_draw_audio_slot(zu_surface *s,int x,int y,int w,int h,zu_loop_mode mode,
                        bool active,bool selected,uint16_t source) {
    if(!surface_ok(s)||w<22||h<16||(mode!=ZU_LOOP&&mode!=ZU_GATED))return false;
    /* Provisional grey RGB565 for bench; separate from source identity.
       Never mutate saved identity or select/toggle mode. */
    uint16_t color=active?source:zu_rgb565(71,71,71);
    uint16_t dark=zu_rgb565(13,13,16);
    rect(s,x,y,w,h,mode==ZU_GATED?color:dark);
    mask4(s,x+(w-20)/2,y+(h-14)/2,20,14,zu_cassette_alpha,mode==ZU_GATED?dark:color);
    if(selected)frame(s,x,y,w,h,0xffff);
    return true;
}
static int key_index(char c){
    const char *p=strchr(zu_font_keys,c);
    if(!c||!p)return -1;
    return (int)(p-zu_font_keys);
}
static uint32_t stable(uint32_t x){
    x^=x>>16; x*=UINT32_C(0x7feb352d);x^=x>>15;x*=UINT32_C(0x846ca68b);return x^(x>>16);
}
int zu_hand_variant(char c,uint32_t page,uint32_t label,unsigned occurrence) {
    int k=key_index(c);if(k<0)return -1;
    unsigned start=stable(label^((uint32_t)(uint8_t)c*UINT32_C(0x9e3779b9)))%zu_font_counts[k];
    /* Page ID and occurrence supply phase changes; shapes never flicker on redraw. */
    return (int)((start+page%zu_font_counts[k]+occurrence%zu_font_counts[k])%zu_font_counts[k]);
}
static int size_ix(int h){switch(h){case 9:return 0;case 12:return 1;case 16:return 2;default:return -1;}}
static const zu_glyph_asset *get_glyph(char c,int size,bool negative,uint32_t page,uint32_t label,unsigned occurrence) {
    int k=key_index(c),v=zu_hand_variant(c,page,label,occurrence);
    if(k<0||v<0||size<0)return NULL;
    unsigned index=(unsigned)(2*size+negative)*ZU_FONT_VARIANTS+zu_font_offsets[k]+(unsigned)v;
    return zu_font_glyphs+index;
}
int zu_hand_measure(const char *text,int height,bool negative,uint32_t page,uint32_t label) {
    int size=size_ix(height),w=0;unsigned occ[128]={0};
    if(!text||size<0)return -1;
    for(const unsigned char *p=(const unsigned char*)text;*p;p++){
        if(*p>=128)return -1;
        const zu_glyph_asset *g=get_glyph((char)*p,size,negative,page,label,occ[*p]++);
        if(!g||w>4096-g->advance)return -1;
        w+=g->advance;
    }
    return w;
}
int zu_hand_fit_height(const char *text,int width,int height,bool negative,uint32_t page,uint32_t label) {
    const int heights[]={16,12,9};
    if(!text||!*text||width<=0||height<=0)return 0;
    for(unsigned i=0;i<sizeof(heights)/sizeof(heights[0]);i++){
        const int h=heights[i];
        if(height<h+4 || zu_hand_measure(text,h,negative,page,label)<0)continue;
        int pen=0;unsigned occ[128]={0};bool fits=true;
        for(const unsigned char *p=(const unsigned char*)text;*p;p++){
            const zu_glyph_asset *g=get_glyph((char)*p,size_ix(h),negative,page,label,occ[*p]++);
            if(pen+g->w>width){fits=false;break;}
            pen+=g->advance;
        }
        if(fits)return h;
    }
    return 0;
}
bool zu_hand_draw(zu_surface *s,int x,int y,const char *text,int height,
                  bool negative,uint16_t ink,uint32_t page,uint32_t label) {
    if(!surface_ok(s)||zu_hand_measure(text,height,negative,page,label)<0)return false;
    int size=size_ix(height);unsigned occ[128]={0};
    for(const unsigned char *p=(const unsigned char*)text;*p;p++){
        const zu_glyph_asset *g=get_glyph((char)*p,size,negative,page,label,occ[*p]++);
        mask4(s,x-1,y-2,g->w,g->h,zu_font_alpha+g->offset,ink);
        x+=g->advance;
    }
    return true;
}
