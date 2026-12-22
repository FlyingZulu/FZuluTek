"""R40 generation from exact R39 fixed512 long candidate; fixture only."""
from pathlib import Path
import shutil,sys
base,dst=map(Path,sys.argv[1:3])
name=sys.argv[3]; stop,phase,stall,cap,rounds,slice_=map(int,sys.argv[4:])
assert name in ('bounded','fixed','trace','prestrip','early','budgeted','urgent')
assert stop in (900,1800,10240) and cap in (512,1024,2048) and 3<=rounds<=9 and slice_ in (1,2,4)
shutil.copytree(base,dst,ignore=shutil.ignore_patterns('build','web'))
p=dst/'app.c'; s=p.read_text()
def edit(a,b,n=1):
 global s
 assert s.count(a)==n,(a,s.count(a),n)
 s=s.replace(a,b)
edit('r08_count>=10240u',f'r08_count>={stop}u')
edit('phase>=900u && phase<900u+R11_STALL',f'phase>={phase}u && phase<{phase}u+R11_STALL')
edit('#define R11_STALL 240u',f'#define R11_STALL {stall}u')
edit('#define R11_SLICE 4u',f'#define R11_SLICE {slice_}u',2)
# Existing 512 sector admission unchanged. Largest transfer bounded by credit, staging and physical end.
i=s.index('static void mem_service(void){');j=s.index('/* Called on the background/control thread',i)
fn=s[i:j].replace('static void mem_service(void){','static unsigned mem_service(void){')
fn=fn.replace('return;', 'return 0;')
assert fn.count('R09_QUANTUM')==11,fn.count('R09_QUANTUM')
# First three occurrences are selection/admission; separate transfer sizes for REC and reader.
rec0=fn.index('uint32_t get=za_relaxed')
rec1=fn.index('if(r32_finished)return')
a=fn[:rec0]; b=fn[rec0:rec1]; c=fn[rec1:]
def q_expr(credit,off):
 return f'unsigned q={cap}u;while(q>{credit}||q>r->cap-r->{off})q>>=1;'
b=b.replace('uint32_t get=za_relaxed',q_expr('rec','get_off')+'\n        uint32_t get=za_relaxed',1)
b=b.replace('R09_QUANTUM','q').replace('return 0;','return q;')
c=c.replace('/* put is page-aligned',q_expr('room','put_off')+'\n        /* put is page-aligned',1)
# keep room check 512; use q only for transfer
c=c.replace('k<R09_QUANTUM/512','k<q/512').replace('r->put_off+=R09_QUANTUM','r->put_off+=q').replace('put+R09_QUANTUM','put+q').replace('r09_next=(t+1)%tracks;return 0;','r09_next=(t+1)%tracks;return q;')
c=c.rstrip();assert c.endswith('}');c=c[:-1]+'    return 0;\n}\n'
s=s[:i]+a+b+c+s[j:]
# Prime loops unchanged; variable cap can fill earlier, redundant scans harmless but measured.
edit('static void r11_service(void){','static unsigned r11_service(void){')
edit('if(!za_load(&running)&&!r32_finished)return;','if(!za_load(&running)&&!r32_finished)return 0;')
edit('r11_stall_hits++;return;','r11_stall_hits++;return 0;')
edit('r09_last=t;mem_service();','r09_last=t;unsigned done=mem_service();')
edit('r09_worker_calls++;\n}', 'r09_worker_calls++;return done;\n}')
# Work-conserving finite batch; early no-work avoids extra scans. Always at least two SRC
# service opportunities; alternate one SRC after each pair of media attempts.
group='r11_service();r11_service();r14_service();r11_service();r11_service();r14_service();r11_service();r11_service();'
if name in ('fixed','trace'):
 code='static void r40_batch(void){'+group+'}\n'
else:
 code=f'''static void r40_batch(void){{
    unsigned active=1;
    for(unsigned k=0;k<{rounds}u;k++){{
        if(active){{if(!r11_service())active=0;}}
        if(active){{if(!r11_service())active=0;}}
        if(k<2u || active)r14_service();
        if(!active&&k>=1u)break;
    }}
}}
'''
 if name=='early':
  # Same bounded batch at both entry points; SRC first each pair.
  code=code.replace('if(k<2u || active)r14_service();','').replace('if(active){if(!r11_service())active=0;}','if(active){if(!r11_service())active=0;}',1)
  code=code.replace(f'for(unsigned k=0;k<{rounds}u;k++){{',f'for(unsigned k=0;k<{rounds}u;k++){{\n        if(k<2u || active)r14_service();')
assert s.count(group)==2
s=s.replace(group,'r40_batch();')
edit('static void mem_start(void){',code+'static void mem_start(void){')
if name=='prestrip':
 # First entry before first LCD strip instead of after last; total identical.
 edit('lcd_fill(0,y,240,R11_SLICE,(r09_draws&1u)?C_BLACK:APP_SPLASH_RGB);\n        r11_lcd_calls++;\n        if(R11_SLICE<16){r40_batch();}', 'if(R11_SLICE<16){r40_batch();}\n        lcd_fill(0,y,240,R11_SLICE,(r09_draws&1u)?C_BLACK:APP_SPLASH_RGB);\n        r11_lcd_calls++;')
if name=='trace':
 # Extra instrumentation only in isolated trace, never admitted against timing baseline.
 edit('static volatile uint32_t r11_stall_hits,r11_lcd_calls;', '''static volatile uint32_t r11_stall_hits,r11_lcd_calls;
volatile uint32_t r40_minblock,r40_minphase,r40_minwhich,r40_recmin=UINT32_MAX,r40_readmin=UINT32_MAX,r40_firstwarn,r40_firstwarnphase,r40_resume_maxms,r40_resumecount;
static unsigned r40_black_seen;
''')
 edit('uint32_t reserve=rec.frames,valid=rec.valid;', 'uint32_t reserve=rec.frames,valid=rec.valid,which=4u;if(rec.frames<r40_recmin)r40_recmin=rec.frames;')
 edit('if(m.frames<reserve)reserve=m.frames;valid&=m.valid;', 'if(m.frames<reserve){reserve=m.frames;which=t;}if(m.frames<r40_readmin)r40_readmin=m.frames;valid&=m.valid;')
 edit('if(reserve<r12_minframes)r12_minframes=reserve;', 'if(reserve<r12_minframes){r12_minframes=reserve;r40_minblock=za_load(&blocks)+1u;r40_minphase=plat_ms()%3000u;r40_minwhich=which;}')
 edit('if(level==ZP_WARN)r12_warn++;','if(level==ZP_WARN){if(!r12_warn)r40_firstwarn=za_load(&blocks)+1u;r12_warn++;}')
if name in ('budgeted','urgent'):
    # Fixed sector-multiple byte budget with fresh independent credit at each
    # transfer. Bound to 3072 (budgeted) or 6144 (urgent) bytes per entry.
    # No progress if blocked or no work. SRC always gets two opportunities.
    budget=3072 if name=='budgeted' else 6144
    edit('static unsigned mem_service(void){','static unsigned mem_service(unsigned lim){')
    edit(f'unsigned q={cap}u;while(q>',f'unsigned q={cap}u;while(q>lim||q>',2)
    edit('static unsigned r11_service(void){','static unsigned r11_service(unsigned lim){')
    edit('unsigned done=mem_service();','unsigned done=mem_service(lim);')
    edit('j++)mem_service();',f'j++)mem_service({cap}u);')
    edit('if(r32_finished){r11_service();','if(r32_finished){r11_service(2048u);')
    start=s.index('static void r40_batch(void){');end=s.index('static void mem_start(void){',start)
    batch=f'''static void r40_batch(void){{
    unsigned left={budget}u,active=1,used=0;
    for(unsigned k=0;k<{rounds}u;k++){{
        for(unsigned j=0;j<2u;j++){{
            if(active&&left>=512u){{unsigned n=r11_service(left);left-=n;if(!n)active=0;}}
        }}
        if(k<2u){{r14_service();used++;}}
        if((!active||left<512u)&&used>=2u)break;
    }}
}}
'''
    s=s[:start]+batch+s[end:]
p.write_text(s)
