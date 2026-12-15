#include "zulu_controls.h"
#include <assert.h>
#include <stdio.h>
typedef struct { unsigned rolls[ZULU_PROBI_COUNT]; unsigned sets; uint16_t param; int delta; } trace;
static void roll(void *ctx,unsigned n) { trace *t=ctx; assert(n<ZULU_PROBI_COUNT); t->rolls[n]++; }
static void set(void *ctx,uint16_t p,int delta) { trace *t=ctx; t->sets++;t->param=p;t->delta=delta; }
int main(void) {
 assert(z_octave(0,0,0)==Z_OCT_DOWN && z_octave(1,0,0)==Z_OCT_UP);
 assert(z_octave(0,1,0)==Z_ZU && z_octave(1,1,0)==Z_LU);
 assert(z_octave(0,0,1)==Z_NONE && z_octave(1,1,1)==Z_UNRESOLVED_SHIFT);
 puts("PASS 1: octave normal, REC ZU/LU, local SHIFT and conflict left open");
 z_deck d; trace t={0}; z_deck_init(&d);
 assert(!z_deck_turn(&d,0,1,set,&t));
 for(unsigned b=0;b<4;b++) for(unsigned k=0;k<4;k++) assert(z_deck_assign(&d,b,k,(uint16_t)(b*4+k)));
 for(unsigned b=0;b<4;b++) { assert(z_deck_bank(&d,b)); assert(t.sets==b*4); for(unsigned k=0;k<4;k++){assert(z_deck_turn(&d,k,1,set,&t));assert(t.param==b*4+k);} }
 assert(!z_deck_bank(&d,4) && !z_deck_assign(&d,4,0,1) && !z_deck_turn(&d,4,1,set,&t));
 assert(z_deck_bank(&d,0) && z_deck_turn(&d,0,-1,set,&t) && t.param==0 && t.delta==-1);
 puts("PASS 2: 16 independent assignments, bank selection silent, recall, bounds");
 z_probi p[ZULU_PROBI_COUNT]={0}; p[1].selected=p[3].selected=p[6].selected=true;
 assert(z_probi_global(p,ZULU_PROBI_COUNT,roll,&t)==3);
 assert(t.rolls[1]==1 && t.rolls[3]==1 && t.rolls[6]==1 && t.rolls[0]==0);
 p[3].selected=false; assert(z_probi_global(p,ZULU_PROBI_COUNT,roll,&t)==2 && t.rolls[3]==1);
 assert(z_probi_local(p,ZULU_PROBI_COUNT,3,roll,&t) && t.rolls[3]==2);
 p[3].selected=p[3].bypass=true;
 assert(z_probi_global(p,ZULU_PROBI_COUNT,roll,&t)==2 && t.rolls[3]==2);
 assert(!z_probi_local(p,ZULU_PROBI_COUNT,3,roll,&t));
 assert(t.rolls[1]==3 && t.rolls[6]==3);
 assert(!z_probi_local(p,ZULU_PROBI_COUNT,8,roll,&t));
 puts("PASS 3: Probi local/global, exclusion, bypass, independent callback routing");
 printf("Host contract only: deck=%zu bytes, flags=%zu bytes per instance; no audio or firmware validation.\n",sizeof(d),sizeof(z_probi));
}
