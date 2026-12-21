#include <stdint.h>
#include <stddef.h>
#include <assert.h>
#include <stdio.h>
extern uint32_t r34_checksum(const void*,size_t);
static uint32_t independent(const unsigned char*p,size_t n){
 uint32_t c=~0u;while(n--){c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^((c&1u)?0x82f63b78u:0u);}return ~c;
}
int main(void){
 static unsigned char p[4100];uint32_t x=2172739761u;
 for(unsigned i=0;i<sizeof p;i++){x^=x<<13;x^=x>>17;x^=x<<5;p[i]=(unsigned char)x;}
 assert(r34_checksum("123456789",9)==0xe3069283u);
 for(unsigned off=0;off<4;off++)for(unsigned n=0;n<=4096;n++)assert(r34_checksum(p+off,n)==independent(p+off,n));
 puts("CRC32C: known vector + 16388 lengths/offsets bit-identical to independent polynomial reference");
}
