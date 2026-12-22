"""Generate isolated R38 witnesses; capacities, audio expressions and thresholds unchanged."""
from pathlib import Path
import shutil,sys
base,dst=map(Path,sys.argv[1:3])
sq,mq,policy,trace=sys.argv[3:7];sq,mq=int(sq),int(mq);trace=int(trace)
assert sq in (32,64,128,256) and mq in (512,1024) and policy in ('base','fair','urgent','quota','quota-src','interleave','credit','idle','idle-interleave','idle-quota','loop-interleave','lcd-interleave','loop-quota','lcd-quota','media6','media6-src')
shutil.copytree(base,dst,ignore=shutil.ignore_patterns('build','web'))
p=dst/'fm1.toml';s=p.read_text();assert s.count('-DR14_QUANTUM=256')==1;p.write_text(s.replace('-DR14_QUANTUM=256',f'-DR14_QUANTUM={sq}'))
p=dst/'app.c';s=p.read_text();assert s.count('R09_QUANTUM=1024')==1;s=s.replace('R09_QUANTUM=1024',f'R09_QUANTUM={mq}')
a='r11_service();if(r14_service()){r11_service();}'
assert s.count(a)==2
if policy=='fair':s=s.replace(a,'r11_service();r14_service();')
if policy in ('quota','quota-src','interleave','credit'):
    if policy=='quota': replacement='r11_service();r14_service();r11_service();r11_service();'
    elif policy=='quota-src': replacement='r14_service();r11_service();r11_service();r11_service();'
    elif policy=='interleave': replacement='r11_service();r14_service();r11_service();r14_service();r11_service();'
    else:
        # Scheduling only: process at most 3 media quanta and 2 SRC quanta per entry.
        # Prioritize the SRC only if below 4 output callbacks, otherwise storage.
        replacement='if(r38_src_level()<1024u){r14_service();r11_service();r14_service();r11_service();r11_service();}else{r11_service();r11_service();r14_service();r11_service();r14_service();}'
        s=s.replace('static void mem_start(void){','unsigned r38_src_level(void);\nstatic void mem_start(void){')
        q=dst/'east/bridge.c';q.write_text(q.read_text()+'\nunsigned r38_src_level(void){return r14_q_used(&fifo); }\n')
    s=s.replace(a,replacement)
if policy.startswith('idle'):
    # No-work memoization only: producer does not re-scan unchanged rings.
    # Snapshot BEFORE scan ensures ISR consumption during scan invalidates cache.
    # Source-ready no-work caching remains tied to consumed-frame count.
    a0='static void mem_service(void){'
    s=s.replace(a0,'static unsigned mem_service(void){')
    start=s.index('static unsigned mem_service(void){');end=s.index('/* Called on the background/control thread',start)
    fun=s[start:end]
    fun=fun.replace('return;', 'return 0;')
    fun=fun.replace('za_store(&r->get,get+R09_QUANTUM);\n        return 0;', 'za_store(&r->get,get+R09_QUANTUM);\n        return 1;')
    fun=fun.replace('r09_next=(t+1)%tracks;return 0;', 'r09_next=(t+1)%tracks;return 1;')
    assert fun.count('return 1;')==2
    fun=fun.rstrip();assert fun.endswith('}');fun=fun[:-1]+'    return 0;\n}\n'
    s=s[:start]+fun+s[end:]
    s=s.replace('static void r11_service(void){','static uint32_t r38_idle_at=UINT32_MAX;\nstatic void r11_service(void){')
    s=s.replace('uint32_t t=plat_ticks24();\n    if(r09_last','uint32_t block=za_load(&blocks);if(block==r38_idle_at)return;\n    uint32_t t=plat_ticks24();\n    if(r09_last')
    s=s.replace('r09_last=t;mem_service();','r09_last=t;if(!mem_service())r38_idle_at=block;')
    if policy=='idle-interleave':s=s.replace(a,'r11_service();r14_service();r11_service();r14_service();r11_service();')
    if policy=='idle-quota':s=s.replace(a,'r11_service();r14_service();r11_service();r11_service();')
    q=dst/'east/bridge.c';z=q.read_text().replace('void r14_init(void){','static uint32_t r38_src_idle_at=UINT32_MAX;\nvoid r14_init(void){')
    z=z.replace('unsigned used=r14_q_used(&fifo);','uint32_t consumed=r14_used; if(consumed==r38_src_idle_at)return 0;\n unsigned used=r14_q_used(&fifo);',1)
    z=z.replace('if(used>=R14_TARGET){r14_skip++;return 0;}','if(used>=R14_TARGET){r14_skip++;r38_src_idle_at=consumed;return 0;}')
    q.write_text(z)
if policy in ('loop-interleave','lcd-interleave','loop-quota','lcd-quota'):
    replacement='r11_service();r14_service();r11_service();r14_service();r11_service();' if policy.endswith('interleave') else 'r11_service();r14_service();r11_service();r11_service();'
    if policy.startswith('loop'):s=s.replace(a,replacement,1)
    else:
        pos=s.rindex(a);s=s[:pos]+replacement+s[pos+len(a):]
if policy in ('media6','media6-src'):
    assert mq==512 and sq==128
    # Same 3072B maximum media demand per output callback, smaller publication
    # unit; fixed maximum work per entry, no advance knowledge of blackout.
    replacement='r11_service();r11_service();r14_service();r11_service();r11_service();r14_service();r11_service();r11_service();' if policy=='media6' else 'r14_service();r11_service();r11_service();r11_service();r14_service();r11_service();r11_service();r11_service();'
    pos=s.rindex(a);s=s[:pos]+'r11_service();r14_service();r11_service();r11_service();'+s[pos+len(a):]
    s=s.replace(a,replacement,1)
if policy=='urgent':
    s=s.replace(a,'if(r38_src_level()<1024u){r14_service();r11_service();}else{r11_service();r14_service();}')
    s=s.replace('static void mem_start(void){','unsigned r38_src_level(void);\nstatic void mem_start(void){')
    q=dst/'east/bridge.c';q.write_text(q.read_text()+'\nunsigned r38_src_level(void){return r14_q_used(&fifo);}\n')
if trace:
    a='static void mem_service(void){';assert s.count(a)==1
    s=s.replace(a,'''/* Single CPU monotonic 24MHz ticks: inclusive service minus accounted ISR.
       ISR sum bounded on this short run, no logging in callback. */
volatile uint32_t r38_irq_ticks,r38_irq_entries,r38_mem_calls,r38_mem_irq,r38_mem_inclusive,r38_mem_exclusive,r38_mem_peak_exclusive,r38_mem_reads,r38_mem_writes,r38_mem_idle,r38_mem_last_block,r38_first_empty,r38_loop_calls,r38_lcd_ticks,r38_src_first_bad,r38_src_before;
static void mem_service(void){''')
    s=s.replace('r09_hash=h;r09_drained+=R09_QUANTUM;','r38_mem_writes++;r09_hash=h;r09_drained+=R09_QUANTUM;')
    s=s.replace('r09_next=(t+1)%tracks;return;','r38_mem_reads++;r09_next=(t+1)%tracks;return;')
    s=s.replace('r09_last=t;mem_service();uint32_t elapsed=plat_ticks24()-t;', '''r09_last=t;uint32_t irq=r38_irq_ticks,ent=r38_irq_entries,rd=r38_mem_reads,wr=r38_mem_writes;
    mem_service();uint32_t elapsed=plat_ticks24()-t,preempt=r38_irq_ticks-irq;
    uint32_t exclusive=elapsed>preempt?elapsed-preempt:0;
    r38_mem_calls++;r38_mem_irq+=r38_irq_entries-ent;r38_mem_inclusive+=elapsed;r38_mem_exclusive+=exclusive;
    if(exclusive>r38_mem_peak_exclusive)r38_mem_peak_exclusive=exclusive;
    if(rd==r38_mem_reads&&wr==r38_mem_writes)r38_mem_idle++;
    r38_mem_last_block=za_load(&blocks);''')
    s=s.replace('if(r09_ready){\n        if(r32_finished)', 'if(r09_ready){\n        r38_loop_calls++;if(r32_finished)')
    s=s.replace('if(empty){za_store(&empty_blocks', 'if(empty){if(!r38_first_empty)r38_first_empty=b+1;za_store(&empty_blocks')
    s=s.replace('if(!za_load(&running)||n>APP_BLOCK)return;', 'if(!za_load(&running)||n>APP_BLOCK){r38_irq_ticks+=plat_ticks24()-whole_start;r38_irq_entries++;return;}')
    s=s.replace('r32_finished=1;za_store(&running,0);return;}r32_submit','r32_finished=1;za_store(&running,0);r38_irq_ticks+=plat_ticks24()-whole_start;r38_irq_entries++;return;}r32_submit')
    s=s.replace('if(whole>r09_whole_peak)', 'r38_irq_ticks+=whole;r38_irq_entries++;if(whole>r09_whole_peak)')
    s=s.replace('lcd_fill(0,y,240,R11_SLICE,(r09_draws&1u)?C_BLACK:APP_SPLASH_RGB);','uint32_t lcd_t=plat_ticks24();lcd_fill(0,y,240,R11_SLICE,(r09_draws&1u)?C_BLACK:APP_SPLASH_RGB);r38_lcd_ticks+=plat_ticks24()-lcd_t;')
    q=dst/'east/bridge.c';z=q.read_text()
    z=z.replace('static uint16_t dummy;', 'static uint16_t dummy;') # no-op for deterministic generator
    z=z.replace('void r14_init(void){','extern volatile uint32_t r38_irq_ticks,r38_irq_entries;\nvolatile uint32_t r38_src_inclusive,r38_src_exclusive,r38_src_peak_exclusive,r38_src_irq,r38_src_calls,r38_src_last_used,r38_src_fail_used,r38_src_fail_made;\nvoid r14_init(void){')
    z=z.replace('if(r14_sticky)return 0;\n if(R14_FAULT','r38_src_calls++;if(r14_sticky)return 0;\n if(R14_FAULT',1)
    z=z.replace('uint32_t t=plat_ticks24();\n unsigned ni','uint32_t t=plat_ticks24(),irq=r38_irq_ticks,ent=r38_irq_entries;\n unsigned ni')
    z=z.replace('if(e>r14_peak)r14_peak=e;', 'uint32_t preempt=r38_irq_ticks-irq,exclusive=e>preempt?e-preempt:0;r38_src_inclusive+=e;r38_src_exclusive+=exclusive;r38_src_irq+=r38_irq_entries-ent;if(exclusive>r38_src_peak_exclusive)r38_src_peak_exclusive=exclusive;r38_src_last_used=r14_used;if(e>r14_peak)r14_peak=e;')
    z=z.replace('r14_under++;r14_sticky=1;','r38_src_fail_used=r14_used;r38_src_fail_made=r14_made;r14_under++;r14_sticky=1;')
    q.write_text(z)
p.write_text(s)
