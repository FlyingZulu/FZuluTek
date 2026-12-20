from pathlib import Path
import sys
w=Path(sys.argv[1]);p=w/'app.c';s=p.read_text()
# Actual memory worker only; never in render. Consolidate timing and blackout check.
s=s.replace('static unsigned r09_next;', '''static unsigned r09_next;
#ifndef R11_STALL
#define R11_STALL 0u
#endif
#ifndef R11_SLICE
#define R11_SLICE 4u
#endif
#ifndef R11_POLICY
#define R11_POLICY 0u
#endif
static volatile uint32_t r11_stall_hits,r11_lcd_calls;
''')
s=s.replace('    if(zb_available(r)>=R09_QUANTUM){','''    unsigned best=tracks, low=UINT32_MAX;
    uint32_t rec=zb_available(r);
    if(R11_POLICY){
        for(unsigned j=0;j<tracks;j++){
            unsigned t=(r09_next+j)%tracks;zb_ring *q=&storage.reader[t].ring;
            uint32_t used=zb_available(q);
            if(q->cap-used>=R09_QUANTUM && used<low){low=used;best=t;}
        }
    }
    if(rec>=R09_QUANTUM && (!R11_POLICY || best==tracks || r->cap-rec<=2u*low)){''')
s=s.replace('unsigned t=(r09_next+j)%tracks;\n        r=&storage.reader[t].ring;', '''unsigned t=R11_POLICY?best:(r09_next+j)%tracks;
        if(t==tracks)return;
        r=&storage.reader[t].ring;''')
i=s.index('static void mem_start(void)')
s=s[:i]+'''/* Called on the background/control thread, including between LCD strips.
 * One bounded quantum, never an audio ISR call. Test blackout applies
 * identically to both entry points. */
static void r11_service(void){
    if(!za_load(&running))return;
    unsigned phase=plat_ms()%3000u;
    if(R11_STALL && phase>=900u && phase<900u+R11_STALL){r11_stall_hits++;return;}
    uint32_t t=plat_ticks24();
    if(r09_last&&t-r09_last>r09_gap)r09_gap=t-r09_last;
    r09_last=t;mem_service();uint32_t elapsed=plat_ticks24()-t;
    if(elapsed>r09_feed_peak)r09_feed_peak=elapsed;r09_worker_calls++;
}
'''+s[i:]
s=s.replace('uint32_t t=plat_ticks24();if(r09_last&&t-r09_last>r09_gap)r09_gap=t-r09_last;r09_last=t;mem_service();uint32_t elapsed=plat_ticks24()-t;\n        if(elapsed>r09_feed_peak)r09_feed_peak=elapsed;r09_worker_calls++;','r11_service();')
s=s.replace('if(za_load(&running)){r09_draws++;lcd_fill(0,0,240,16,(r09_draws&1u)?C_BLACK:APP_SPLASH_RGB);}', '''if(za_load(&running)){
    r09_draws++;
    for(unsigned y=0;y<16;y+=R11_SLICE){
        lcd_fill(0,y,240,R11_SLICE,(r09_draws&1u)?C_BLACK:APP_SPLASH_RGB);
        r11_lcd_calls++;
        if(R11_SLICE<16)r11_service();
    }
}''')
p.write_text(s)
