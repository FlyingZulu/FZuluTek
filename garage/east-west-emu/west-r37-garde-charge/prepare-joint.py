"""Generate new witness only; source R35 Fast4 intact. Stop after equal 320 blocks."""
from pathlib import Path
import sys,shutil,os
base,dst,comp,source=map(Path,sys.argv[1:5]);mode=sys.argv[5];frames=int(sys.argv[6]);subst=int(sys.argv[7]) if len(sys.argv)>7 else 0;shared=int(sys.argv[8]) if len(sys.argv)>8 else 0;assert shared in (0,1);assert subst in (0,1);assert mode in ('base','serial','dual') and frames in (64,279)
assert not dst.exists()
shutil.copytree(base,dst,ignore=shutil.ignore_patterns('build','web'))
p=dst/'app.c';s=p.read_text()
assert s.count('if(r08_count>=10240u)')==1
stop=int(os.environ.get('R37_STOP','320'));assert 1<=stop<=10240
s=s.replace('if(r08_count>=10240u)',f'if(r08_count>={stop}u)')
if mode!='base':
    target=dst/'modalprobe';target.mkdir()
    for f in ('west_voice.h','local_math.h','modal.inc','tables.h'):shutil.copyfile(comp/f,target/f)
    m=source.read_text()
    if shared:
        # Diagnostic adapter only; exact original fast4 checksum and table remain.
        g=dst/'dsp/guard.c'
        g.write_text(g.read_text()+'\nuint32_t r37_crc_shared(uint32_t c,const void*p,size_t n){return crc(c,p,n); }\n')
        i=m.index('static uint32_t r37_T4');j=m.index('static uint32_t r37_sum(',i)
        m=m[:i]+'extern uint32_t r37_crc_shared(uint32_t,const void*,size_t);\n#define r37_crc r37_crc_shared\nstatic void r37_crc_init(void){} /* R35 initialized table before r37_joint_init */\n'+m[j:]
    (target/'modal-probe.c').write_text('#define R37_JOINT\n#define R37_FRAMES '+str(frames)+'\n#define R37_SERIAL '+str(int(mode=='serial'))+'\n'+m)
    s=s.replace('void r32_start(void);','void r32_start(void);\nvoid r37_joint_init(void);\nint r37_joint_step(unsigned);')
    needle='r32_start();r09_east_init();';assert s.count(needle)==1;s=s.replace(needle,'r32_start();r37_joint_init();r09_east_init();')
    needle='    if(!r32_join()){r08_badfx++;za_store(&storage.recorder.failed,1);r32_end_draws=r09_draws;r32_finished=1;za_store(&running,0);}'
    assert s.count(needle)==1
    s=s.replace(needle,needle+'\n    else if(!r37_joint_step(b)){r08_badowner++;za_store(&storage.recorder.failed,1);r32_end_draws=r09_draws;r32_finished=1;za_store(&running,0);}')
    f=dst/'fm1.toml';t=f.read_text();assert t.count('"east/*.c"')==1;f.write_text(t.replace('"east/*.c"','"east/*.c","modalprobe/*.c"'))
p.write_text(s)

if subst:
    # EAST is a surrogate in R35; remove its DSP load only in a distinct diagnostic.
    # Identical deterministic, nonzero FLY input in all rows; no musical routing.
    q=dst/'east/bench.c';t=q.read_text()
    a='at_render(&east,e,n);seq++;'
    assert t.count(a)==1
    t=t.replace(a,'for(unsigned i=0;i<n;i++)e[i]=(float)((int)((i*97u+seq*53u)%4093u)-2046)*(1.f/4096.f);seq++;')
    q.write_text(t)
