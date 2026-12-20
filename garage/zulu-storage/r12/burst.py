from pathlib import Path
import sys
p=Path(sys.argv[1])/'app.c';s=p.read_text()
s=s.replace('static volatile uint32_t r11_stall_hits,r11_lcd_calls;','''static volatile uint32_t r11_stall_hits,r11_lcd_calls;
#ifndef R12_BURST
#define R12_BURST 1u
#endif
#ifndef R12_PHASE
#define R12_PHASE 900u
#endif
#ifndef R12_BUDGET_TICKS
#define R12_BUDGET_TICKS 48000u
#endif
static volatile uint32_t r12_work,r12_burstmax,r12_idle;
''')
s=s.replace('static void mem_service(void){','static int mem_service(void){')
s=s.replace('        return;\n    }\n    for(unsigned j=0;j<tracks;j++){','        return 1;\n    }\n    for(unsigned j=0;j<tracks;j++){',1)
s=s.replace('if(t==tracks)return;','if(t==tracks)return 0;')
s=s.replace('r09_next=(t+1)%tracks;return;','r09_next=(t+1)%tracks;return 1;')
s=s.replace('    }\n}\n/* Called on the background','    }\n    return 0;\n}\n/* Called on the background',1)
a=s.index('    unsigned phase=plat_ms()%3000u;',s.index('static void r11_service'))
b=s.index('\n}',a)
s=s[:a]+'''    uint32_t start=plat_ticks24();unsigned done=0;
    for(unsigned j=0;j<R12_BURST;j++){
        unsigned phase=plat_ms()%3000u;
        if(R11_STALL && phase>=R12_PHASE && phase<R12_PHASE+R11_STALL){r11_stall_hits++;break;}
        uint32_t t=plat_ticks24();
        if(r09_last&&t-r09_last>r09_gap)r09_gap=t-r09_last;
        r09_last=t;int work=mem_service();uint32_t elapsed=plat_ticks24()-t;
        if(elapsed>r09_feed_peak)r09_feed_peak=elapsed;r09_worker_calls++;
        if(!work){r12_idle++;break;}done++;r12_work++;
        /* No more work after budget, including preemption. One quantum
           may exceed the budget itself: never claim a hard wall limit. */
        if(plat_ticks24()-start>=R12_BUDGET_TICKS)break;
    }
    if(done>r12_burstmax)r12_burstmax=done;'''+s[b:]
p.write_text(s)
