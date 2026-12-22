"""Compile actual generated batch snippets against a deterministic C fixture."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
from prepare import OLD_BATCH,transform
# The urgency mode also transforms these two exact anchors; only batch is compiled here.
context='''        return q;
    }
    if(r32_finished)return 0;
r09_next=(t+1)%tracks;return q;
'''
modes=['front3','front4','front5','urgent5','urgent6','urgent8']
pre=r'''
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
static unsigned code[8],media,src,logseq,nlog;
static unsigned r11_service(void){assert(media<8);unsigned v=code[media++];logseq=(logseq<<1);nlog++;return v;}
static void r14_service(void){assert(src<4);src++;logseq=(logseq<<1)|1u;nlog++;}
static void reset(void){media=src=logseq=nlog=0;}
'''
parts=[pre,OLD_BATCH.replace('r40_batch','baseline')]
for m in modes:
    s=transform(context+OLD_BATCH,m)
    batch=s[s.index('static void r40_batch'):].replace('r40_batch',m)
    parts.append(batch)
parts.append(r'''
int main(void){
    void (*f[])(void)={front3,front4,front5,urgent5,urgent6,urgent8};
    for(unsigned k=0;k<6561;k++){
        unsigned v=k,urgent=0;
        for(unsigned j=0;j<8;j++){unsigned x=v%3;v/=3;code[j]=x==0?0:x==1?512:513;urgent|=(x==2);}
        reset();baseline();unsigned a=media,b=src,c=logseq,d=nlog;
        for(unsigned m=0;m<6;m++){
            reset();f[m]();assert(media<=8 && src>=2 && src<=4);
            if(m>=3&&!urgent)assert(media==a && src==b && logseq==c && nlog==d);
            if(code[0]==0)assert(media==1 && src==2);
        }
    }
    printf("39366 cases: <=8 media, 2..4 SRC, no-urgency exact call order, no further media after refusal\n");
    return 0;
}
''')
with TemporaryDirectory() as td:
    p=Path(td)/'test.c';p.write_text('\n'.join(parts))
    for label,flags in [('O2',['-O2']),('UBSan',['-O1','-fsanitize=undefined'])]:
        exe=Path(td)/label
        subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror',*flags,str(p),'-o',str(exe)],check=True)
        print(label,flush=True);subprocess.run([str(exe)],check=True)
