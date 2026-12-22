"""Diagnostic-only R40 trace; never combine results with timing qualification."""
from prepare import HERE, edit
import csv
TRACE_DECL='static volatile uint32_t r11_stall_hits,r11_lcd_calls;'
TRACE_GLOBALS='''
/* R41 trace: background has exclusive writes to window counters;
 * callback has exclusive writes to WARN/min counters. Read after stop. */
volatile uint32_t r41_windows,r41_resumes,r41_missed,r41_invalid_start;
volatile uint32_t r41_start_min=UINT32_MAX,r41_start_rec_min=UINT32_MAX;
volatile uint32_t r41_start_read_min=UINT32_MAX,r41_resume_maxms;
volatile uint32_t r41_firstwarn_valid,r41_firstwarn_phase,r41_firstwarn_block;
volatile uint32_t r41_firstwarn_frames,r41_firstwarn_stream;
volatile uint32_t r41_min_valid,r41_min_phase,r41_min_stream;
static uint32_t r41_window_end;
static unsigned r41_pending;
'''
FUNCTIONS='''
static void r41_blocked(uint32_t end){
    if(r41_pending&&end==r41_window_end)return;
    if(r41_pending)r41_missed++;
    r41_pending=1;r41_window_end=end;r41_windows++;
    /* Trace only. Coherent cursor snapshot at the first *attempt* blocked,
       not at exact blackout start. No service or transfer. */
    uint32_t rec,used[4];
    uint32_t irq=plat_lock();__asm__ volatile("":::"memory");
    rec=storage.recorder.ring.put-storage.recorder.ring.get;
    for(unsigned t=0;t<tracks;t++){
        zb_ring *q=&storage.reader[t].ring;used[t]=q->put-q->get;
    }
    __asm__ volatile("":::"memory");plat_unlock(irq);
    zp_margin m=zp_bytes(storage.recorder.ring.cap,rec,2,0,1);
    uint32_t valid=m.valid,min=m.frames,readmin=UINT32_MAX,recmin=m.frames;
    for(unsigned t=0;t<tracks;t++){
        m=zp_bytes(storage.reader[t].ring.cap,used[t],1,0,0);
        valid&=m.valid;if(m.frames<min)min=m.frames;
        if(m.frames<readmin)readmin=m.frames;
    }
    if(!valid){r41_invalid_start++;return;}
    if(min<r41_start_min)r41_start_min=min;
    if(recmin<r41_start_rec_min)r41_start_rec_min=recmin;
    if(readmin<r41_start_read_min)r41_start_read_min=readmin;
}
static void r41_resumed(unsigned done){
    if(!r41_pending||!done)return;
    uint32_t lag=plat_ms()-r41_window_end;
    if(lag>r41_resume_maxms)r41_resume_maxms=lag;
    r41_resumes++;r41_pending=0;
}
'''
def transform_trace(s,case):
    cases={row['name']:row for row in csv.DictReader((HERE/'cases.csv').open())}
    row=cases[case];end=int(row['phase'])+int(row['stall'])
    s=edit(s,TRACE_DECL,TRACE_DECL+TRACE_GLOBALS)
    start=s.index('static unsigned r11_service(void){')
    endfn=s.index('static void r40_batch(void){',start)
    fn=s[start:endfn]
    fn=edit(fn,'unsigned phase=plat_ms()%3000u;','uint32_t r41_now=plat_ms();unsigned phase=r41_now%3000u;')
    fn=edit(fn,'r11_stall_hits++;return 0;',f'r41_blocked(r41_now-phase+{end}u);r11_stall_hits++;return 0;')
    fn=edit(fn,'unsigned done=mem_service();','unsigned done=mem_service();r41_resumed(done);')
    s=s[:start]+FUNCTIONS+fn+s[endfn:]
    s=edit(s,'uint32_t reserve=rec.frames,valid=rec.valid;','uint32_t reserve=rec.frames,valid=rec.valid,which=4u;')
    s=edit(s,'if(m.frames<reserve)reserve=m.frames;valid&=m.valid;', 'if(m.frames<reserve){reserve=m.frames;which=t;}valid&=m.valid;')
    s=edit(s,'if(reserve<r12_minframes)r12_minframes=reserve;',
    'if(reserve<r12_minframes){r12_minframes=reserve;r41_min_valid=valid;r41_min_phase=plat_ms()%3000u;r41_min_stream=which;}')
    s=edit(s,'if(level==ZP_WARN)r12_warn++;',
    '''if(level==ZP_WARN){
        if(!r41_firstwarn_valid){r41_firstwarn_phase=plat_ms()%3000u;
            r41_firstwarn_frames=reserve;r41_firstwarn_stream=which;
            r41_firstwarn_block=za_load(&blocks)+1u;r41_firstwarn_valid=1u;}
        r12_warn++;
    }''')
    return s
