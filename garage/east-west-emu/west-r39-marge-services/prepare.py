"""Generate R39 only from exact R38 compact source. No product modifications.
Modes are independent switches; no rate or capacity change. 512B media is a
shorter quantum within the same rings (4 reader x 26624 and REC 53248 B).
"""
from pathlib import Path
import shutil,sys,subprocess
base,dst=map(Path,sys.argv[1:3])
flags=set(sys.argv[3].split('+'));stop,phase,stall=map(int,sys.argv[4:7]);assert stop in (1800,10240)
assert flags<=set(('base','pair','copy','snapshot','direct','presplit','media512','hybrid','fair5','burst','demand','tick','fir4','fir8','slice1','slice2','slice8','steer','lcdshort','lcdshort2','poll','trace','rescue','idle','unroll'))
shutil.copytree(base,dst,ignore=shutil.ignore_patterns('build','web'))
def edit(p,old,new,n=1):
 s=p.read_text();assert s.count(old)==n,(p,old,s.count(old));p.write_text(s.replace(old,new))
app=dst/'app.c'
edit(app,'r08_count>=10240u',f'r08_count>={stop}u')
edit(app,'phase>=900u && phase<900u+R11_STALL',f'phase>={phase}u && phase<{phase}u+R11_STALL')
edit(app,'#define R11_STALL 180u',f'#define R11_STALL {stall}u')
if 'presplit' in flags:
 p=dst/'modalprobe/modal-probe.c';original=p.read_text();q=dst/'modalprobe/orig.tmp';q.write_text(original)
 subprocess.run([sys.executable,str(Path(__file__).parent/'presplit.py'),str(q),str(p)],check=True);q.unlink()
# Single-core paired occupancy observation: no data copy, only two words.
if 'pair' in flags or 'snapshot' in flags:
 p=dst/'port/boost_atomic.h';s=p.read_text();a='#endif\n#endif';assert s.endswith(a+'\n')
 p.write_text(s[:-len(a+'\n')]+'''#endif
static inline uint32_t za_distance(za_word *put,za_word *get){
#ifdef PLAT_HOST
    uint32_t g=za_load(get),p=za_load(put);return p-g;
#else
    uint32_t f=plat_lock();
    __asm__ volatile("" ::: "memory");
    uint32_t p=*put,g=*get;
    __asm__ volatile("" ::: "memory");
    plat_unlock(f);return p-g;
#endif
}
#endif
''')
 p=dst/'port/boost.c';edit(p,'uint32_t get=za_load(&r->get);\n    uint32_t put=za_load(&r->put);\n    return put-get;','return za_distance(&r->put,&r->get);')
 p=dst/'east/queue.h';edit(p,'return za_load(&q->put)-za_load(&q->get);','return za_distance(&q->put,&q->get);')
if 'copy' in flags:
 p=dst/'east/queue.h';edit(p,'#include <stdint.h>','#include <stdint.h>\n#include <string.h>')
 edit(p,'for(unsigned i=0;i<n;i++)q->pcm[(p+i)&(R14_CAP-1)]=in[i];','unsigned off=p&(R14_CAP-1),a=R14_CAP-off;if(a>n)a=n;\n memcpy(q->pcm+off,in,a*sizeof(*in));if(a<n)memcpy(q->pcm,in+a,(n-a)*sizeof(*in));')
 edit(p,'for(unsigned i=0;i<n;i++)out[i]=q->pcm[(g+i)&(R14_CAP-1)];','unsigned off=g&(R14_CAP-1),a=R14_CAP-off;if(a>n)a=n;\n memcpy(out,q->pcm+off,a*sizeof(*out));if(a<n)memcpy(out+a,q->pcm,(n-a)*sizeof(*out));')
if 'snapshot' in flags:
 # Atomic 10 metadata reads on single CPU; callback cannot preempt snapshot.
 # Consumer frees reader room, producer creates REC data after snapshot, so
 # available room/data are conservative for background service. Re-read only
 # private owner pointer and check cap remains valid (lifecycle quiescent).
 edit(app,'uint32_t rec=zb_available(r);', '''uint32_t reserve_used[4],rec;
    uint32_t irq=plat_lock();__asm__ volatile("":::"memory");
    rec=r->put-r->get;
    for(unsigned t=0;t<tracks;t++){zb_ring *q=&storage.reader[t].ring;reserve_used[t]=q->put-q->get;}
    __asm__ volatile("":::"memory");plat_unlock(irq);''')
 edit(app,'uint32_t used=zb_available(q);','uint32_t used=reserve_used[t];')
 edit(app,'uint32_t put=za_relaxed(&r->put),room=ZB_RING-zb_available(r);','uint32_t put=za_relaxed(&r->put),room=ZB_RING-reserve_used[t];')
if 'unroll' in flags:
 assert 'snapshot' in flags
 # Four fixed readers in this witness, no data processing inside lock.
 edit(app,'for(unsigned t=0;t<tracks;t++){zb_ring *q=&storage.reader[t].ring;reserve_used[t]=q->put-q->get;}',
      '\n    '.join(f'reserve_used[{t}]=storage.reader[{t}].ring.put-storage.reader[{t}].ring.get;' for t in range(4)))
if 'direct' in flags:
 # This is RAM-fixture-specific: skip staging copy but still hash same bytes
 # BEFORE publication of get. Does NOT remove staging for physical FATFS.
 edit(app,'memcpy(storage.staging,r->bytes+r->get_off,R09_QUANTUM);','const uint8_t *chunk=r->bytes+r->get_off;')
 edit(app,'h=(h^storage.staging[i])*16777619u;','h=(h^chunk[i])*16777619u;')
if 'media512' in flags:
 edit(app,'R09_QUANTUM=1024','R09_QUANTUM=512')
if 'hybrid' in flags:
 # 512-byte tail filling independent of blackout phase. At most 1024B per
 # service; if no full quantum ready, consider 512B for closest headroom.
 # Use computed quantum for all publication/copy paths. Initial priming
 # always 1024B (capacity multiples).
 s=app.read_text();a=s.index('static void mem_service(void){');b=s.index('/* Called on the background/control thread',a)
 fn=s[a:b];fn=fn.replace('static void mem_service(void){','static void mem_service(void){\n    unsigned quantum=1024u;')
 # Make a single selection among all available 512-B jobs. Choose at most
 # 1024 only if room/data permits; never use partially published bytes.
 fn=fn.replace('q->cap-used>=R09_QUANTUM','q->cap-used>=512u')
 fn=fn.replace('rec>=R09_QUANTUM','rec>=512u')
 fn=fn.replace('uint32_t get=za_relaxed(&r->get);','quantum=rec>=1024u&&r->cap-r->get_off>=1024u?1024u:512u;\n        uint32_t get=za_relaxed(&r->get);')
 fn=fn.replace('if(room<R09_QUANTUM)continue;','if(room<512u)continue;quantum=room>=1024u&&r->cap-r->put_off>=1024u?1024u:512u;')
 fn=fn.replace('R09_QUANTUM','quantum');s=s[:a]+fn+s[b:];app.write_text(s)
if 'fair5' in flags or 'burst' in flags or 'demand' in flags:
 a='r11_service();r14_service();r11_service();r14_service();r11_service();'
 if 'fair5' in flags:b='r11_service();r11_service();r14_service();r11_service();r11_service();r14_service();r11_service();r11_service();'
 elif 'burst' in flags:b='r14_service();r11_service();r11_service();r14_service();r11_service();r11_service();'
 else:
  # Extra media quantum only if one is close to actual admissibility threshold;
  # criterion is live queue margin, not knowledge of blackout phase.
  p=dst/'east/bridge.c';p.write_text(p.read_text()+'\nunsigned r39_src_level(void){return r14_q_used(&fifo);}\n')
  edit(app,'static void mem_start(void){','''unsigned r39_src_level(void);
static unsigned r39_media_urgent(void){
    uint32_t reserve=(storage.recorder.ring.cap-zb_available(&storage.recorder.ring))/4u;
    for(unsigned t=0;t<tracks;t++){uint32_t n=zb_available(&storage.reader[t].ring)/2u;if(n<reserve)reserve=n;}
    return reserve<8192u;
}
static void mem_start(void){''')
  b='r11_service();r14_service();r11_service();r14_service();r11_service();if(r39_src_level()>=1024u&&r39_media_urgent())r11_service();'
 edit(app,a,b,2)
# Same 240x16 dirty region; only transfer slicing changes. Service count per frame
# can be lower/higher depending on mode. No drawing or input gestures changed.
for size in (1,2,8):
 if f'slice{size}' in flags:edit(app,'#define R11_SLICE 4u',f'#define R11_SLICE {size}u',2)
if 'lcdshort' in flags or 'lcdshort2' in flags:
 s=app.read_text();i=s.index('void app_frame(void){');before=s[:i];after=s[i:]
 a='r11_service();r14_service();r11_service();r14_service();r11_service();'
 assert after.count(a)==1
 after=after.replace(a,'r11_service();r14_service();r11_service();' if 'lcdshort' in flags else 'r11_service();r14_service();')
 app.write_text(before+after)
if 'steer' in flags:
 # Live pressure only: media demands 3 x 1024 B and SRC 2 x 128
 # per output block. Fixed at most 5 calls per entry, no new IRQ work.
 p=dst/'east/bridge.c';p.write_text(p.read_text()+'\nunsigned r39_level(void){return r14_q_used(&fifo);}\n')
 edit(app,'static void mem_start(void){','''unsigned r39_level(void);
static void r39_steer(void){
    if(r39_level()<1024u){r14_service();r11_service();r14_service();r11_service();r11_service();}
    else{r11_service();r11_service();r14_service();r11_service();r14_service();}
}
static void mem_start(void){''')
 edit(app,'r11_service();r14_service();r11_service();r14_service();r11_service();','r39_steer();',2)
if 'poll' in flags:
 # Same synthetic GLO polling, no events invented: duplicate blocks no-op.
 edit(app,'r11_lcd_calls++;','r11_lcd_calls++;r31_control_tick(za_load(&blocks));')
if 'rescue' in flags:
 # Extra service only from measured pressure, never known stall window.
 p=dst/'east/bridge.c';p.write_text(p.read_text()+'\nunsigned r39_level(void){return r14_q_used(&fifo);}\n')
 edit(app,'static void mem_start(void){','''unsigned r39_level(void);
static unsigned r39_head(void){
 uint32_t m=(storage.recorder.ring.cap-zb_available(&storage.recorder.ring))/4u;
 for(unsigned t=0;t<tracks;t++){uint32_t r=zb_available(&storage.reader[t].ring)/2u;if(r<m)m=r;}
 return m;
}
static void r39_rescue(void){
 for(unsigned k=0;k<2;k++){if(r39_head()>=8192u||r39_level()<1024u)break;r11_service();}
}
static void mem_start(void){''')
 edit(app,'r11_service();r14_service();r11_service();r14_service();r11_service();','r11_service();r14_service();r11_service();r14_service();r11_service();r39_rescue();',2)
if 'trace' in flags:
 # Small counters, no print or allocation in callback. Perturbs timing,
 # only diagnostic. Record min reserve by reader and REC separately.
 edit(app,'static volatile uint32_t r11_stall_hits,r11_lcd_calls;','''static volatile uint32_t r11_stall_hits,r11_lcd_calls;
volatile uint32_t r39_minrec=UINT32_MAX,r39_minr0=UINT32_MAX,r39_minr1=UINT32_MAX,r39_minr2=UINT32_MAX,r39_minr3=UINT32_MAX,r39_minblock,r39_minphase,r39_minwhich,r39_firstwarn;
''')
 edit(app,'uint32_t reserve=rec.frames,valid=rec.valid;','uint32_t reserve=rec.frames,valid=rec.valid,which=4u;if(rec.frames<r39_minrec)r39_minrec=rec.frames;')
 edit(app,'if(m.frames<reserve)reserve=m.frames;valid&=m.valid;','''if(m.frames<reserve){reserve=m.frames;which=t;}valid&=m.valid;
        volatile uint32_t *p=t==0?&r39_minr0:t==1?&r39_minr1:t==2?&r39_minr2:&r39_minr3;
        if(m.frames<*p)*p=m.frames;''')
 edit(app,'if(reserve<r12_minframes)r12_minframes=reserve;','if(reserve<r12_minframes){r12_minframes=reserve;r39_minblock=za_load(&blocks)+1u;r39_minphase=plat_ms()%3000u;r39_minwhich=which;}')
 edit(app,'if(level==ZP_WARN)r12_warn++;','if(level==ZP_WARN){if(!r12_warn)r39_firstwarn=za_load(&blocks)+1u;r12_warn++;}')
if 'idle' in flags:
 # Cache ONLY a no-work scan, invalidated by audio-block sequence. Snapshot
 # before scan, so interruption during scan causes next dispatch to retry.
 # Lifecycle remains quiescent and this finite witness never wraps blocks.
 s=app.read_text();i=s.index('static void mem_service(void){');j=s.index('/* Called on the background/control thread',i)
 fn=s[i:j].replace('static void mem_service(void){','static unsigned mem_service(void){')
 fn=fn.replace('return;', 'return 0;')
 fn=fn.replace('za_store(&r->get,get+R09_QUANTUM);\n        return 0;', 'za_store(&r->get,get+R09_QUANTUM);\n        return 1;')
 fn=fn.replace('r09_next=(t+1)%tracks;return 0;','r09_next=(t+1)%tracks;return 1;')
 assert fn.count('return 1;')==2
 fn=fn.rstrip();assert fn.endswith('}');fn=fn[:-1]+'    return 0;\n}\n'
 app.write_text(s[:i]+fn+s[j:])
 edit(app,'static void r11_service(void){','static uint32_t r39_idle_at=UINT32_MAX;\nstatic void r11_service(void){')
 edit(app,'uint32_t t=plat_ticks24();\n    if(r09_last','uint32_t b=za_load(&blocks);if(b==r39_idle_at)return;\n    uint32_t t=plat_ticks24();\n    if(r09_last')
 edit(app,'r09_last=t;mem_service();','r09_last=t;if(!mem_service())r39_idle_at=b;')
if 'tick' in flags:
 # Move synthetic GLO polling before inter-strip service (no owner ACK).
 edit(app,'r31_control_tick(za_load(&blocks));r32_probe();','r32_probe();')
 edit(app,'r09_draws++;','r09_draws++;r31_control_tick(za_load(&blocks));')
if 'fir4' in flags or 'fir8' in flags:
 # Exact regrouping: each parity absolute sum <65536, each subaccumulator
 # and regrouped parity same bounded int32. Never combine both parity sums
 # before R35 overflow/rounding check. No rounding change.
 p=dst/'east/cadence_fast.c';s=p.read_text();count=8 if 'fir8' in flags else 4
 s=s.replace('int32_t a=0,b=0;', 'int32_t '+','.join(f'x{i}=0' for i in range(count))+';')
 import re
 s,n=re.subn(r'[ab]\+=\(int32_t\)h\[(\d+)\]\*c\[\1\];',lambda m:f'x{int(m[1])%count}+=(int32_t)h[{m[1]}]*c[{m[1]}];',s)
 assert n==80,n
 a='uint32_t sum=(uint32_t)a+(uint32_t)b,sign=sum>>31;'
 assert s.count(a)==1
 s=s.replace(a,'int32_t a='+'+'.join(f'x{i}' for i in range(0,count,2))+',b='+'+'.join(f'x{i}' for i in range(1,count,2))+';\n  '+a)
 p.write_text(s)
