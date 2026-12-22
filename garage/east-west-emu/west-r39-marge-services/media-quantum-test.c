/* Validate the hybrid contiguous selection correction for arbitrary whole-sector
 * cursors and admissible room/data; no media I/O, no actual USB timing. */
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
static unsigned quantum(unsigned cap,unsigned off,unsigned ready){
 if(ready<512)return 0;
 return ready>=1024&&cap-off>=1024?1024:512;
}
int main(void){
 const unsigned caps[]={26624,53248};unsigned cases=0,tail=0;
 for(unsigned c=0;c<2;c++)for(unsigned off=0;off<caps[c];off+=512)for(unsigned ready=0;ready<=caps[c];ready+=512){
  unsigned n=quantum(caps[c],off,ready);
  assert(n<=ready&&n<=caps[c]-off&&(n%512)==0);
  assert(n==(ready<512?0:ready>=1024&&off+1024<=caps[c]?1024:512));
  if(n==512&&ready>=1024)tail++;
  unsigned newoff=(off+n==caps[c]?0:off+n);assert(newoff<caps[c]);cases++;
 }
 printf("hybrid sector-boundary selections %u, clamped wrap cases %u\n",cases,tail);
}
