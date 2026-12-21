"""Diagnostic-only split of two already independent R31 stress buses.
No engine/kernel edits. Keep CPU2 opt-in in disposable witness."""
import pathlib,sys
p=pathlib.Path(sys.argv[1]);mode=int(sys.argv[2])
app=p/'app.c';s=app.read_text()
a='#include "east/bridge.h"';assert s.count(a)==1
s=s.replace(a,a+'''
#ifndef PLAT_HOST
void r32_start(void);
void r32_submit(const uint8_t*,unsigned);
int r32_join(void);
void r32_probe(void);
#endif
''')
a='r08_fxbytes=r08_fx_bytes();r09_east_init();';assert s.count(a)==1
s=s.replace(a,'r08_fxbytes=r08_fx_bytes();r32_start();r09_east_init();')
a='r31_control_tick(za_load(&blocks));';assert s.count(a)==1
s=s.replace(a,a+'r32_probe();')
a='if(!r08_fx_run(capture_pcm,n))r08_badfx++;'
assert s.count(a)==1
s=s.replace(a,'''#ifndef PLAT_HOST
    r32_submit(capture_pcm,n);
#else
    if(!r08_fx_run(capture_pcm,n))r08_badfx++;
#endif''')
a='if(!r14_consume(n))r08_badowner++;';assert s.count(a)==1
# JOIN after the independent EAST/FLY/SRC consume, measure original owner time separately.
a2='z=plat_ticks24()-a;if(z>r08_ownerpeak)r08_ownerpeak=z;\n#endif\n    z=plat_ticks24()-start;'
assert s.count(a2)==1
s=s.replace(a2,'z=plat_ticks24()-a;if(z>r08_ownerpeak)r08_ownerpeak=z;\n    if(!r32_join())r08_badfx++;\n#endif\n    z=plat_ticks24()-start;')
app.write_text(s)
f=p/'dsp'/'stress.c'
f.write_text(f.read_text()+'\n'+pathlib.Path(__file__).with_name('parallel-stress.inc').read_text())
t=p/'fm1.toml';c=t.read_text()
assert 'cpu2 =' not in c
t.write_text(c.replace('o2_cflags = [','o2_cflags = ["-DR32_MODE='+str(mode)+'",')+'\ncpu2 = true\ncpu2_fallback = true\n')
# Finite qualification: 10240 renders then STOP/drain without another source read.
# ORACLE is a separate native serial FX reference, NOT a qualifying full chain.
blocks=int(sys.argv[3]) if len(sys.argv)>3 else 0
stall=int(sys.argv[4]) if len(sys.argv)>4 else 0
phase=int(sys.argv[5]) if len(sys.argv)>5 else 900
oracle=int(sys.argv[6]) if len(sys.argv)>6 else 0
if blocks:
    s=app.read_text()
    s=s.replace('#define R11_STALL 0u','#define R11_STALL '+str(stall)+'u',1)
    assert s.count('phase>=900u && phase<900u+R11_STALL')==1
    s=s.replace('phase>=900u && phase<900u+R11_STALL','phase>='+str(phase)+'u && phase<'+str(phase)+'u+R11_STALL',1)
    s=s.replace('static unsigned r09_next;','static unsigned r09_next;\nstatic volatile uint32_t r32_finished,r32_end_draws;',1)
    s=s.replace('(!R11_POLICY || best==tracks || r->cap-rec<=2u*low)','(r32_finished || !R11_POLICY || best==tracks || r->cap-rec<=2u*low)',1)
    needle='    for(unsigned j=0;j<tracks;j++){\n        unsigned t=R11_POLICY?best:'
    assert s.count(needle)==1
    s=s.replace(needle,'    if(r32_finished)return;\n'+needle,1)
    assert s.count('if(!za_load(&running))return;')==1
    s=s.replace('if(!za_load(&running))return;','if(!za_load(&running)&&!r32_finished)return;',1)
    needle='    if(r09_ready){\n        if(!za_load(&running))'
    assert s.count(needle)==1
    s=s.replace(needle,'    if(r09_ready){\n        if(r32_finished){r11_service();r32_probe();return;}\n        if(!za_load(&running))',1)
    needle='    r08_count++;'
    assert s.count(needle)==1
    s=s.replace(needle,needle+'\n#ifndef PLAT_HOST\n    if(r08_count>='+str(blocks)+'u){r32_end_draws=r09_draws;r32_finished=1;za_store(&running,0);}\n#endif',1)
    if oracle:
        needle='    if(!za_load(&running)||n>APP_BLOCK)return;'
        assert s.count(needle)==1
        s=s.replace(needle,needle+"""
#ifndef PLAT_HOST
    /* independent native serial reference on the known exact capture
       input; no storage/owner/SRC workload qualification in this case */
    unsigned ob=za_load(&blocks);
    for(unsigned j=0;j<n;j++){
        int32_t x=0;for(unsigned t=0;t<4;t++)x+=fixture_word(t,ob*APP_BLOCK+j);
        to_pcm(capture_pcm+4*j,x);to_pcm(capture_pcm+4*j+2,x);
    }
    r32_submit(capture_pcm,n);if(!r32_join())r08_badfx++;
    za_store(&blocks,ob+1);r08_count++;
    if(r08_count>="""+str(blocks)+"""u){r32_end_draws=r09_draws;r32_finished=1;za_store(&running,0);}
    return;
#endif
""",1)
    app.write_text(s)
    t.write_text(t.read_text().replace('-DR14_LIMIT=0','-DR14_LIMIT='+str(blocks*256)))

