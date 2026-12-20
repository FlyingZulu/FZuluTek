#include "pressure.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 unsigned n=0;
 for(unsigned ch=1;ch<=2;ch++)for(unsigned cap=16384;cap<=65536;cap+=8192)
 for(unsigned used=0;used<=cap;used+=512)for(unsigned pending=0;pending<=256;pending+=128){
  for(int rec=0;rec<2;rec++){
   zp_margin p=zp_bytes(cap,used,ch,pending,rec);unsigned x=(rec?cap-used:used)/(ch*2);
   assert(p.valid&&p.frames==(x>pending?x-pending:0));n++;
  }
 }
 for(unsigned q=0;q<=8;q++)for(unsigned off=0;off<8192;off+=128)for(unsigned pending=0;pending<=256;pending+=128){
  zp_margin p=zp_chunks(q,off,pending);
  if(q==8&&off)assert(!p.valid);else{unsigned x=(8-q)*8192-off;assert(p.valid&&p.frames==(x>pending?x-pending:0));}n++;
 }
 assert(!zp_bytes(0,0,1,0,0).valid);assert(!zp_bytes(4096,4097,1,0,1).valid);
 assert(!zp_bytes(4096,2,2,0,1).valid);assert(!zp_bytes(4096,0,3,0,1).valid);
 assert(!zp_chunks(9,0,0).valid);assert(!zp_chunks(0,8192,0).valid);
 assert(zp_level((zp_margin){2206,1},2205,882)==ZP_OK);
 assert(zp_level((zp_margin){2205,1},2205,882)==ZP_WARN);
 assert(zp_level((zp_margin){882,1},2205,882)==ZP_CRIT);
 assert(zp_level((zp_margin){0,0},2205,882)==ZP_INVALID);
 printf("PASS %u valid/invalid frame margin cases + boundaries\n",n);
}
