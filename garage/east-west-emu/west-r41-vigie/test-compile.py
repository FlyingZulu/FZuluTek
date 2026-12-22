"""Compile exact emitted snippets against explicit mock ABI; no native claim."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
from prepare import OLD,transform
from diagnostic import transform_trace,TRACE_DECL
src=r'''
#include <stdint.h>
#include <assert.h>
#include "pressure.h"
typedef struct {volatile uint32_t put,get; uint32_t cap;} zb_ring;
static struct {struct {zb_ring ring;} reader[4],recorder;} storage;
static unsigned tracks=4,blocks=0,nowms=0;
static uint32_t plat_lock(void){return 0;}
static void plat_unlock(uint32_t q){(void)q;}
static uint32_t plat_ms(void){return nowms;}
static unsigned za_load(unsigned *p){return *p;}
static volatile uint32_t r12_minframes=UINT32_MAX,r12_warn;
'''+TRACE_DECL+r'''
static unsigned mem_service(void){
    zb_ring *r=&storage.recorder.ring;
    '''+OLD+r'''
    unsigned total=rec;
    for(unsigned t=0;t<tracks;t++)total+=reserve_used[t];
    return total?512u:0u;
}
static unsigned r11_service(void){
    unsigned phase=plat_ms()%3000u;
    if(phase>=900u && phase<900u+240u){r11_stall_hits++;return 0;}
    unsigned done=mem_service();return done;
}
static void r40_batch(void){(void)r11_service();}
static void pressure(void){
    zp_margin rec=zp_bytes(storage.recorder.ring.cap,storage.recorder.ring.put-storage.recorder.ring.get,2,256,1);
    uint32_t reserve=rec.frames,valid=rec.valid;
    for(unsigned t=0;t<tracks;t++){
        zp_margin m=zp_bytes(storage.reader[t].ring.cap,storage.reader[t].ring.put-storage.reader[t].ring.get,1,256,0);
        if(m.frames<reserve)reserve=m.frames;valid&=m.valid;
    }
    if(reserve<r12_minframes)r12_minframes=reserve;
    unsigned level=zp_level((zp_margin){reserve,valid},2205u,882u);
    if(level==ZP_WARN)r12_warn++;
}
'''.replace('if(m.frames<reserve)reserve=m.frames;valid&=m.valid;','if(m.frames<reserve)reserve=m.frames;valid&=m.valid;')
main=r'''
int main(void){
    storage.recorder.ring.cap=53248;
    for(unsigned t=0;t<tracks;t++){
        storage.reader[t].ring.cap=26624;storage.reader[t].ring.put=26624;
    }
    nowms=901;r40_batch();r40_batch();
    assert(r11_stall_hits==2);
    nowms=1143;r40_batch();
    storage.reader[2].ring.get=22016;
    nowms=1144;pressure();assert(r12_warn==1);
    (void)r11_lcd_calls;(void)za_load(&blocks);
    EXTRA
    return 0;
}
'''
for mode in ('snapshot','trace'):
    code=transform(src) if mode=='snapshot' else transform_trace(src,'bounded2048-s2-p900')
    extra='' if mode=='snapshot' else '''
    assert(r41_windows==1&&r41_resumes==1&&r41_missed==0);
    assert(r41_resume_maxms==3&&r41_start_min==13312);
    assert(r41_firstwarn_valid==1&&r41_firstwarn_frames==2048);
    assert(r41_firstwarn_stream==2&&r41_firstwarn_phase==1144);
    assert(r41_firstwarn_block==1&&r41_min_valid==1);
    '''
    with TemporaryDirectory() as td:
        p=Path(td)/'test.c';exe=Path(td)/'test'
        p.write_text(code+main.replace('EXTRA',extra))
        subprocess.run(['cc','-std=c11','-O2','-Wall','-Wextra','-Werror',
                        '-Wno-misleading-indentation','-I',str(Path(__file__).parent.resolve()),str(p),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
    print(f'PASS {mode}: generated C compiled and mock runtime assertions')
