#include "zulu_ui_common.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define W 240
static uint16_t a[W*W],b[W*W];
static zu_surface sa={a,W,W,W},sb={b,W,W,W};
static unsigned checks;
#define CHECK(x) do { assert(x); ++checks; } while(0)
static void fill(uint16_t *p,uint16_t c){for(unsigned i=0;i<W*W;i++)p[i]=c;}
static uint16_t at(uint16_t *p,int x,int y){return p[y*W+x];}
static void save(const char *path,uint16_t *p){
    FILE *f=fopen(path,"wb"); assert(f);fprintf(f,"P6\n%d %d\n255\n",W,W);
    for(unsigned i=0;i<W*W;i++){
        unsigned v=p[i]; unsigned char c[3]={(unsigned char)(((v>>11)*255+15)/31),
          (unsigned char)((((v>>5)&63)*255+31)/63),(unsigned char)(((v&31)*255+15)/31)};
        fwrite(c,1,3,f);
    }
    fclose(f);
}
int main(void){
    CHECK(zu_fx_badge_for_widget(false)==ZU_BADGE_FX);
    CHECK(zu_fx_badge_for_widget(true)==ZU_BADGE_POW);
    for(int f=0;f<ZU_FAMILY_COUNT;f++)for(int neg=0;neg<2;neg++){
        fill(a,0x1234);fill(b,0x1234);
        CHECK(zu_draw_family(&sa,17,19,(zu_family)f,neg,0));
        CHECK(zu_draw_family(&sb,17,19,(zu_family)f,neg,1));
        unsigned diff=0;
        for(int y=0;y<W;y++)for(int x=0;x<W;x++){
            bool in=x>=17&&x<49&&y>=19&&y<43;
            if(!in)CHECK(at(a,x,y)==0x1234&&at(b,x,y)==0x1234);
            else if(x<37 || x>=45 || y>=30) CHECK(at(a,x,y)==at(b,x,y));
            else diff+=at(a,x,y)!=at(b,x,y);
        }
        CHECK(diff>0);
        CHECK(zu_draw_family(&sb,17,19,(zu_family)f,neg,0));
        CHECK(!memcmp(a,b,sizeof a));
        fill(b,0);CHECK(zu_draw_family(&sb,-8,-10,(zu_family)f,neg,1));
    }
    for(int mode=0;mode<2;mode++)for(int active=0;active<2;active++){
        fill(a,0x1234);fill(b,0x1234);
        uint16_t color=zu_rgb565(242,211,75);
        CHECK(zu_draw_audio_slot(&sa,10,10,28,20,(zu_loop_mode)mode,active,0,color));
        CHECK(zu_draw_audio_slot(&sb,10,10,28,20,(zu_loop_mode)mode,active,1,color));
        for(int y=11;y<29;y++)for(int x=11;x<37;x++)CHECK(at(a,x,y)==at(b,x,y));
        CHECK(at(b,10,10)==0xffff);CHECK(at(b,9,10)==0x1234);
    }
    for(int c='A';c<='Z';c++){
        int next=zu_hand_variant((char)c,2,17,0), first=zu_hand_variant((char)c,1,17,0);
        CHECK(first!=next);CHECK(first==zu_hand_variant((char)c,1,17,0));
        CHECK(first!=zu_hand_variant((char)c,1,17,1));
    }
    for(int h=9;h<=16;h+=h==9?3:4)for(int neg=0;neg<2;neg++){
        fill(a,neg?0xffff:0);fill(b,neg?0xffff:0);
        CHECK(zu_hand_measure("CUTOFF",h,neg,1,13)>0);
        CHECK(zu_hand_draw(&sa,12,12,"CUTOFF",h,neg,neg?0:0xffff,1,13));
        CHECK(zu_hand_draw(&sb,12,12,"CUTOFF",h,neg,neg?0:0xffff,1,13));
        CHECK(!memcmp(a,b,sizeof a));
        fill(b,neg?0xffff:0);
        CHECK(zu_hand_draw(&sb,12,12,"CUTOFF",h,neg,neg?0:0xffff,2,13));
        CHECK(memcmp(a,b,sizeof a)!=0);
        memcpy(b,a,sizeof a);
        CHECK(!zu_hand_draw(&sa,12,12,"KIT 01",h,neg,neg?0:0xffff,1,13));
        CHECK(!memcmp(a,b,sizeof a));
    }
    for(int neg=0;neg<2;neg++){
        CHECK(zu_hand_fit_height("ATTACK",240,20,neg,1,77)==16);
        CHECK(zu_hand_fit_height("ATTACK",240,16,neg,1,77)==12);
        CHECK(zu_hand_fit_height("ATTACK",240,13,neg,1,77)==9);
        CHECK(zu_hand_fit_height("ATTACK",240,12,neg,1,77)==0);
        CHECK(zu_hand_fit_height("ATTACK",1,100,neg,1,77)==0);
        CHECK(zu_hand_fit_height("KIT 01",240,20,neg,1,77)==0);
        for(int w=1;w<=100;w++){
            int h=zu_hand_fit_height("ATTACK",w,20,neg,1,77);
            if(!h)continue;
            fill(a,0x1234);
            CHECK(zu_hand_draw(&sa,11,12,"ATTACK",h,neg,neg?0:0xffff,1,77));
            for(int y=0;y<W;y++)for(int x=0;x<W;x++)
                if(x<10||x>=10+w||y<10||y>=30)CHECK(at(a,x,y)==0x1234);
        }
    }
    CHECK(!zu_draw_family(&sa,0,0,(zu_family)99,0,1));
    CHECK(!zu_draw_audio_slot(&sa,0,0,16,10,ZU_LOOP,true,true,0xffff));
    CHECK(!zu_hand_draw(&sa,0,0,"ZOOM",10,false,0xffff,0,0));
    // Native 240x240 review strips; no pretend full module interface.
    fill(a,0);
    for(int f=0;f<4;f++){
        zu_draw_family(&sa,8+58*f,9,(zu_family)f,0,0);
        zu_draw_family(&sa,8+58*f,40,(zu_family)f,0,1);
        zu_draw_family(&sa,8+58*f,71,(zu_family)f,1,0);
        zu_draw_family(&sa,8+58*f,102,(zu_family)f,1,1);
    }
    uint16_t colors[]={zu_rgb565(184,120,82),zu_rgb565(242,211,75)};
    for(int mode=0;mode<2;mode++)for(int active=0;active<2;active++)for(int sel=0;sel<2;sel++)
        zu_draw_audio_slot(&sa,8+58*(active*2+sel),141+25*mode,28,20,(zu_loop_mode)mode,active,sel,colors[mode]);
    save("out/tiles.ppm",a);
    fill(a,0);
    const char *names[]={"CUTOFF","RESONANCE","PITCH","LENGTH","LEVEL","SLEW","DEPTH","TOOLS"};
    for(unsigned i=0;i<8;i++){
        const int y=9+27*i;
        zu_hand_draw(&sa,8,y,names[i],12,0,0xffff,1,12+i);
        zu_hand_draw(&sa,86,y,names[i],12,0,0xffff,2,12+i);
        zu_hand_draw(&sa,162,y,names[i],12,0,0xffff,3,12+i);
    }
    save("out/hand.ppm",a);
    fill(a,0);
    const char target[]="VMNT";
    for(unsigned row=0;row<4;row++){
        char word[2]={target[row],0};int y=9+30*row;
        for(unsigned v=0;v<7;v++){
            uint32_t page=0;
            while(page<16 && zu_hand_variant(word[0],page,127,0)!=(int)v)page++;
            CHECK(page<16);
            zu_hand_draw(&sa,8+(int)v*32,y,word,16,false,0xffff,page,127);
        }
    }
    const char* names2[]={"VOLUME","MOVEMENT","MODULATION","TRANSIENT"};
    for(unsigned i=0;i<4;i++){
      const int y=134+(int)i*24;
      zu_hand_draw(&sa,4,y,names2[i],12,0,0xffff,1,77+i);
      zu_hand_draw(&sa,124,y,names2[i],12,0,0xffff,2,77+i);
    }
    save("out/variants.ppm",a);
    // Native A specimen: render all six shapes (four historic, then two new).
    fill(a,0);
    for(unsigned i=0;i<6;i++) {
        uint32_t page=0;
        while(page<16 && zu_hand_variant('A',page,127,0)!=(int)i)page++;
        CHECK(page<16);
        for(int h=9; h<=16; h+=h==9?3:4) {
            int y=h==9?45:h==12?75:105;
            CHECK(zu_hand_draw(&sa,9+(int)i*39,y,"A",h,false,0xffff,page,127));
        }
    }
    for(unsigned i=0;i<3;i++){
        CHECK(zu_hand_draw(&sa,12,146+(int)i*23,"ATTACK",16,false,0xffff,i,127));
        CHECK(zu_hand_draw(&sa,125,146+(int)i*23,"SAMPLE",16,false,0xffff,i,127));
    }
    save("out/A-variants.ppm",a);
    const char review[]="AMNTRDWS";
    const unsigned counts[]={6,9,9,8,6,6,5,5};
    for(int h=9;h<=16;h+=h==9?3:4){
        fill(a,0);
        for(unsigned row=0;row<8;row++){
            char word[2]={review[row],0};
            const int y=8+28*(int)row;
            for(unsigned v=0;v<counts[row];v++){
                unsigned page=0;
                while(page<16&&zu_hand_variant(word[0],page,155,0)!=(int)v)page++;
                CHECK(page<16);
                CHECK(zu_hand_draw(&sa,6+25*(int)v,y,word,h,false,0xffff,page,155));
            }
        }
        char path[40];snprintf(path,sizeof path,"out/revue-photos-%d.ppm",h);save(path,a);
    }
    printf("PASS %u assertions (bounds, state independence, inversion, stable allographs, unsupported characters)\n",checks);
    return 0;
}
