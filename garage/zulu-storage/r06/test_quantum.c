/* Future C99 host test; NOT executed in R06 (offline executor). */
#include "quantum.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    unsigned checks=0;
    for(uint32_t c=512;c<=32768;c*=2)
      for(uint32_t off=0;off<c;off+=512)
        for(uint32_t frame=2;frame<=4;frame+=2)
          for(unsigned k=0;k<6;k++){
            uint32_t lengths[]={frame,512,1024,3584,4096,8192};
            uint32_t n=zs_r06_quantum(off,lengths[k],c,frame);
            assert(n && n<=4096 && n<=lengths[k] && n<=c-off && n%frame==0);
            checks++;
          }
    assert(zs_r06_read_plan(512,70144,0,4096,2,16384)==3584);
    assert(zs_r06_read_plan(512,70144,0,4096,2,3072)==0);
    assert(zs_r06_read_plan(512,70144,69632,4096,2,4096)==512);
    assert(zs_r06_read_plan(44,70144,0,4096,2,4096)==0);
    assert(zs_r06_read_plan(512,70146,0,4096,2,4096)==0);
    assert(zs_r06_read_plan(512,70144,70144,4096,2,4096)==0);
    assert(zs_r06_read_plan(512,70144,0,3000,2,4096)==0);
    assert(zs_r06_write_plan(512,0,4096,4,3584)==3584);
    assert(zs_r06_write_plan(512,0,4096,4,3072)==0);
    assert(zs_r06_write_plan(512,3584,4096,4,4096)==4096);
    assert(zs_r06_write_plan(512,UINT32_MAX-511u,4096,4,4096)==0);
    assert(zs_r06_write_plan(512,0,4096,0,4096)==0);
    printf("%u grid + 12 specific checks\n",checks);
    return 0;
}
