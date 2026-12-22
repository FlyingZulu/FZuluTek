"""Exercise the actual generated C scheduler against an exhaustive event fixture."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
from rearm import OLD_BATCH,transform_rearm
pre=r'''
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
static unsigned blocks,credit,media,src,transfers,events,mask,blocked;
static uint32_t za_load(unsigned *p){return *p;}
static void event(void){
    if(mask&(1u<<events)){blocks++;if(credit<8)credit++;}
    events++;
}
static unsigned r11_service(void){
    assert(++media<=8);unsigned done=0;
    event();
    if(credit&&!blocked){credit--;transfers++;done=2048;}
    event();return done;
}
static void r14_service(void){assert(++src<=4);event();}
'''
old=OLD_BATCH.replace('r40_batch','baseline')
new=transform_rearm(OLD_BATCH).replace('r40_batch','candidate')
post=r'''
static void reset(unsigned c,unsigned m,unsigned b){
    blocks=0xfffffffeu;credit=c;media=src=transfers=events=0;mask=m;blocked=b;
}
int main(void){
    /* Both media calls have two possible preemption points, SRC one. */
    uint64_t cases=0,improve=0,same=0,less=0;
    for(unsigned b=0;b<2;b++)for(unsigned c=0;c<=8;c++)for(unsigned m=0;m<(1u<<20);m++){
        reset(c,m,b);baseline();unsigned a=transfers;
        assert(src>=2&&src<=4&&media<=8);
        reset(c,m,b);candidate();unsigned d=transfers;
        assert(src>=2&&src<=4&&media<=8);
        if(b)assert(d==0);
        if(m==0)assert(a==d);
        improve+=d>a;same+=d==a;less+=d<a;cases++;
    }
    printf("cases=%llu more=%llu equal=%llu less=%llu\n",
           (unsigned long long)cases,(unsigned long long)improve,
           (unsigned long long)same,(unsigned long long)less);
    /* Event during SRC after failed empty media retry: baseline misses credit. */
    reset(0,1u<<2,0);baseline();assert(transfers==0);
    reset(0,1u<<2,0);candidate();assert(transfers==1);
    puts("PASS: max 8 media / 4 SRC; >=2 SRC; blocked never transfers; rearm after callback; wrap covered");
    return 0;
}
'''
with TemporaryDirectory() as td:
    p=Path(td)/'test.c';p.write_text(pre+old+new+post)
    for name,flags in [('opt',['-O2']),('ubsan',['-O1','-fsanitize=undefined'])]:
        exe=Path(td)/name
        subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror',*flags,str(p),'-o',str(exe)],check=True)
        print(name,flush=True);subprocess.run([str(exe)],check=True)
