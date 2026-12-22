/* Arithmetic proof for exact budgeted loop in prepare.py (host model). */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
static unsigned q(unsigned lim,unsigned credit,unsigned cap,unsigned off){
 unsigned n=2048;while(n>lim||n>credit||n>cap-off)n>>=1;return n;
}
int main(void){
 uint64_t cases=0,transfers=0,wraps=0;
 for(unsigned budget=3072;budget<=6144;budget+=3072)
 for(unsigned cap=26624;cap<=53248;cap+=26624)
 for(unsigned off=0;off<cap;off+=512)
 for(unsigned credit=0;credit<=cap;credit+=512)
 for(unsigned block=0;block<=12;block++){
  unsigned left=budget,active=1,used=0,nq=0,physical=off,data=credit,attempt=0;
  unsigned rounds=budget==3072?4:6;
  for(unsigned k=0;k<rounds;k++){
   for(unsigned j=0;j<2;j++){
    if(active&&left>=512){
     unsigned n=0;if(attempt++!=block&&data>=512)n=q(left,data,cap,physical);
     assert(n<=left&&n<=data&&n<=cap-physical);
     if(n){assert(n>=512&&n<=2048&&n%512==0);transfers++;nq+=n;data-=n;physical+=n;if(physical==cap){wraps++;physical=0;}}
     left-=n;if(!n)active=0;
    }
   }
   if(k<2)used++;
   if((!active||left<512)&&used>=2)break;
  }
  assert(used==2&&left+nq==budget&&nq<=credit&&attempt<=rounds*2&&physical<cap);
  cases++;
 }
 printf("R40 budget exact: %llu randomized-free exhaustive cases, %llu transfers, %llu wraps; 2 SRC opportunities always\n",(unsigned long long)cases,(unsigned long long)transfers,(unsigned long long)wraps);
}
