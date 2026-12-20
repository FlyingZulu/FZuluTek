from pathlib import Path
import sys
w=Path(sys.argv[1]);p=w/'app.c';s=p.read_text()
s=s.replace('#include "boost_safe.h"','#include "boost_safe.h"\n#include "port/pressure.h"')
s=s.replace('static volatile uint32_t r10_water,r10_readmin=ZB_RING,r10_cap;','''static volatile uint32_t r10_water,r10_readmin=ZB_RING,r10_cap;
/* Diagnostics only, sampled once in callback; no UI or policy change.
 * Thresholds 50/20ms at nominal 44.1k, after the current block. */
static volatile uint32_t r12_warn,r12_critical,r12_invalid,r12_minframes=UINT32_MAX,r12_firstcrit;
''')
old='for(unsigned t=0;t<tracks;t++){uint32_t u=zb_available(&storage.reader[t].ring);if(u<r10_readmin)r10_readmin=u;}'
new='''zp_margin rec=zp_bytes(storage.recorder.ring.cap,used,2,n,1);
    uint32_t reserve=rec.frames,valid=rec.valid;
    for(unsigned t=0;t<tracks;t++){
        uint32_t u=zb_available(&storage.reader[t].ring);if(u<r10_readmin)r10_readmin=u;
        zp_margin m=zp_bytes(storage.reader[t].ring.cap,u,1,n,0);
        if(m.frames<reserve)reserve=m.frames;valid&=m.valid;
    }
    if(reserve<r12_minframes)r12_minframes=reserve;
    unsigned level=zp_level((zp_margin){reserve,valid},2205u,882u);
    if(level==ZP_INVALID)r12_invalid++;
    if(level==ZP_CRIT){if(!r12_critical)r12_firstcrit=za_load(&blocks)+1;r12_critical++;}
    if(level==ZP_WARN)r12_warn++;'''
assert old in s;s=s.replace(old,new)
s=s.replace('    else if(witness_eq(what,"r10_water"))','    else if(witness_eq(what,"r12_warn"))*got=(int)r12_warn;\n    else if(witness_eq(what,"r12_critical"))*got=(int)r12_critical;\n    else if(witness_eq(what,"r12_minframes"))*got=(int)r12_minframes;\n    else if(witness_eq(what,"r12_invalid"))*got=(int)r12_invalid;\n    else if(witness_eq(what,"r10_water"))')
p.write_text(s)
