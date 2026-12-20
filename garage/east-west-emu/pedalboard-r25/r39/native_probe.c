#include "pb24.h"
#include "modfx.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#ifndef PB_TYPE
#define PB_TYPE 21
#endif
#ifndef PB_RATE
#define PB_RATE 44100
#endif
#define FRAMES 256
#ifdef HOST_TEST
#include <stdio.h>
#endif
static void mark_start(void) __attribute__((noinline));
static void mark_stop(void) __attribute__((noinline));
static void mark_start(void){__asm__ volatile("":::"memory");}
static void mark_stop(void){__asm__ volatile("":::"memory");}
static void exercise(volatile uint32_t *dump, void *memory,size_t capacity){
 pb_config cfg={.type=PB_TYPE,.rate=PB_RATE,.count=4,.mode=0,.value={60,60,60,60},.bpm=120,.head=0,.fbhead=2,.drive=35,.shape=50};
 pb24 s;r36_ring q;float l[FRAMES],r[FRAMES];
 int isring=PB_TYPE==100;size_t need=isring?0:pb24_bytes(&cfg);
 dump[0]=0x52333444u;dump[1]=(uint32_t)need;dump[2]=isring?sizeof q:sizeof s;dump[3]=sizeof(pr);dump[4]=FRAMES;dump[5]=0;dump[6]=PB_TYPE;dump[7]=PB_RATE;
 if(need>capacity||(isring?!r36_ring_init(&q,PB_RATE,180,0,.25f,.6f):!pb24_init(&s,&cfg,memory,capacity))){mark_start();mark_stop();return;}
 float *pool=memory;for(size_t i=0;i<need/4;i++)pool[i]=(float)((int)((i*17u+37u)%251u)-125)*(1.f/2048.f);
 for(unsigned i=0;i<FRAMES;i++){l[i]=(float)((int)((i*89u+31u)%251u)-125)*(1.f/512.f);r[i]=(float)((int)((i*53u+11u)%239u)-119)*(1.f/640.f);}
 dump[5]=1;float *out=(float*)(void*)(dump+8);mark_start();
 if(isring)r36_ring_process(&q,l,r,out,out+FRAMES,FRAMES);else pb24_process(&s,l,r,out,out+FRAMES,0,FRAMES);
 mark_stop();
}
#ifdef HOST_TEST
int main(void){
 static _Alignas(8) unsigned char memory[8192];uint32_t dump[8+FRAMES*2];memset(dump,0,sizeof dump);exercise(dump,memory,sizeof memory);
 for(unsigned i=0;i<8+FRAMES*2;i++)printf("%08x\n",dump[i]);return 0;
}
#else
void probe_main(void){exercise((volatile uint32_t*)0x01c10000,(void*)0x01c20000,8192);}
#endif
