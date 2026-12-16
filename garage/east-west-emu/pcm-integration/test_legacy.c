/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "west_voice.h"
#include <assert.h>
#include <stdio.h>
int main(int argc,char **argv){assert(argc==2);FILE *f=fopen(argv[1],"wb");assert(f);int16_t a[4096],b[2048],out[256];float east[256];for(int i=0;i<4096;i++)a[i]=(int16_t)(i*97%24000-12000);for(int i=0;i<2048;i++)b[i]=(int16_t)(i*61%20000-10000);for(int i=0;i<256;i++)east[i]=(i%31-15)/16.f;west_sample sa={a,4096,24000,0,0},sb={b,2048,12000,0,0};
for(int test=0;test<12;test++){west_voice v;west_init(&v);for(int block=0;block<240;block++){
int mode=test<4?test:test==4?0:test==5?1:test==6||test==7||test==8?2:test==9||test==10?3:block<80?0:block<160?1:2;
int note=block<100?60:block<140?67:block<200?60:-1;bool pc=test==3||test==4||test==5||test==6||test==9||test==10,pm=test==6||test==7,em=test==8,direct=test==4||test==6||test==10,rev=test==9||test==10;
west_params p={.note=note,.mode=mode,.gateMode=test%3,.compression=test%3,.grainMs=60,.releaseControl=test==11?260:70,.amount=block<120?.25f:.60f,.decaySeconds=.5f,.harmonics=.3f,.fmRatio=2,.fmDepth=.4f,.fmMix=.1f,.attackMs=4,.grainPosition=block<120?.2f:.5f,.grainSpread=.2f,.grainMix=1,.grainWindow=.7f,.lpg=1,.percussive=test%2==1,.directCarrier=direct,.directModulator=test==6,.reverseCarrier=rev,.reverseModulator=test==7,.captured=pc?&sa:0,.fmCapture=pm?&sb:0,.eastSource=em?east:0};
west_render(&v,out,256,&p);assert(fwrite(out,sizeof *out,256,f)==256);}}
assert(!fclose(f));printf("WEST port state: %zu bytes (host ABI)\n",sizeof(west_voice));}
