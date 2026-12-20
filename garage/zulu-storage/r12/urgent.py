from pathlib import Path
import sys
p=Path(sys.argv[1])/'app.c';s=p.read_text()
s=s.replace('static volatile uint32_t r12_work,r12_burstmax,r12_idle;','''static volatile uint32_t r12_work,r12_burstmax,r12_idle,r12_urgent;
#ifndef R12_TRIGGER
#define R12_TRIGGER 14112u /* 160ms, 44.1k mono; experiment only */
#endif
static int r12_low(void){
    zb_ring *r=&storage.recorder.ring;
    unsigned used=zb_available(r);
    if(used>r->cap||r->cap-used<2u*R12_TRIGGER)return 1;
    for(unsigned t=0;t<tracks;t++)if(zb_available(&storage.reader[t].ring)<R12_TRIGGER)return 1;
    return 0;
}''')
s=s.replace('if(plat_ticks24()-start>=R12_BUDGET_TICKS)break;','if(plat_ticks24()-start>=R12_BUDGET_TICKS||!r12_low())break;\n        r12_urgent++;')
p.write_text(s)
