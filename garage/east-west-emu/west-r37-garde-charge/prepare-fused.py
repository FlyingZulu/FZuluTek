"""Generate one-dispatch joint diagnostic from clean R35 witness. Not product scheduler."""
from pathlib import Path
import sys,subprocess
base,dst,comp,source=map(Path,sys.argv[1:5]);subst=int(sys.argv[5]);split=int(sys.argv[6]) if len(sys.argv)>6 else 3;assert split in (3,4,5)
d=Path(__file__).parent
subprocess.run([sys.executable,str(d/'prepare-joint.py'),str(base),str(dst),str(comp),str(source),'dual','279',str(subst),'1'],check=True)
p=dst/'modalprobe/modal-probe.c';s=p.read_text();assert 'R37_CHUNK=279' in s
f=(d/'fused.inc').read_text()
if split!=3:
    f=f.replace('r37_sum(working+3,3*sizeof(lane))','0u')
    f=f.replace('memcpy(r37_slot.l,working+3,3*sizeof(lane));','memset(r37_slot.l,0,sizeof r37_slot.l);memcpy(r37_slot.l,working+'+str(split)+','+str(6-split)+'*sizeof(lane));fused_expected.prev_crc=r37_sum(r37_slot.l,sizeof r37_slot.l);r37_slot.m.prev_crc=fused_expected.prev_crc;')
    f=f.replace('void r37_fused_work(uint32_t token){r37_worker(token);}', '''void r37_fused_work(uint32_t token){
    uint32_t t=plat_ticks24();plat_cpu2_sync();r37_job*j=&r37_slot;
    if(!r37_valid(&j->m)||j->m.gen!=token||r37_sum(j->c,j->m.n*sizeof(control))!=j->m.in_crc||r37_sum(j->l,sizeof j->l)!=j->m.prev_crc)return;
    for(unsigned m=SPLIT;m<6;m++){lane v=j->l[m-SPLIT];for(unsigned i=0;i<j->m.n;i++)j->term[i][m-SPLIT]=r37_step(&v,j->m.note,m,j->c[i]);j->l[m-SPLIT]=v;}
    j->seal=r37_seal(j,j->m.n);j->core=plat_core();uint32_t dt=plat_ticks24()-t;if(dt>r37_worker_peak)r37_worker_peak=dt;
    plat_cpu2_sync();j->complete=token;plat_cpu2_sync();
}'''.replace('SPLIT',str(split)))
    f=f.replace('mode<3;mode++','mode<'+str(split)+';mode++')
    f=f.replace('memcpy(working+3,r37_slot.l,3*sizeof(lane));','memcpy(working+'+str(split)+',r37_slot.l,'+str(6-split)+'*sizeof(lane));')
    f=f.replace('mode=3;mode<6','mode='+str(split)+';mode<6').replace('[mode-3]','[mode-'+str(split)+']')
p.write_text(s+'\n'+f)
p=dst/'app.c';s=p.read_text()
s=s.replace('int r37_joint_step(unsigned);','int r37_fused_prepare(unsigned);\nvoid r37_fused_left(void);\nvoid r37_fused_commit(void);')
a='r34_begin(whole_start);r32_submit(capture_pcm,n);'
assert s.count(a)==1
s=s.replace(a,'r34_begin(whole_start);if(!r37_fused_prepare(b)){r08_badowner++;za_store(&storage.recorder.failed,1);r32_finished=1;za_store(&running,0);return;}r32_submit(capture_pcm,n);r37_fused_left();')
a='else if(!r37_joint_step(b)){r08_badowner++;za_store(&storage.recorder.failed,1);r32_end_draws=r09_draws;r32_finished=1;za_store(&running,0);}'
assert s.count(a)==1;s=s.replace(a,'else r37_fused_commit();')
p.write_text(s)
p=dst/'dsp/stress.c';s=p.read_text()
s=s.replace('static void render_job(uint32_t seq){','void r37_fused_work(uint32_t);\nint r37_fused_check(void);\nstatic void render_job(uint32_t seq){')
a='work_ok=(g.job.seq==seq)&&r33_render(&g.job);'
assert s.count(a)==1;s=s.replace(a,a+'\n if(work_ok)r37_fused_work(seq);')
a='#ifdef R34_BUDGET\n if(plat_ticks24()-block_start>=DEADLINE-RESERVE)'
assert s.count(a)==1;s=s.replace(a,'if(offloaded&&!rc&&work_ok&&!r37_fused_check())work_ok=0;\n '+a)
p.write_text(s)
