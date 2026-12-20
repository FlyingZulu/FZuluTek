from pathlib import Path
import sys
w=Path(sys.argv[1])
p=w/'port/boost.h';s=p.read_text()
s=s.replace('R11_READER_BYTES != 32768u)', 'R11_READER_BYTES != 32768u && R11_READER_BYTES != 24576u)').replace('R11_CAPTURE4_BYTES != 65536u)', 'R11_CAPTURE4_BYTES != 65536u && R11_CAPTURE4_BYTES != 49152u)')
s=s.replace('uint32_t cap;','''uint32_t cap;
    /* Each cursor is private to its SPSC owner. The atomic counters are
       occupancy only, so UINT32 wrap is independent of the physical ring. */
    uint32_t put_off,get_off;''')
p.write_text(s)
p=w/'port/boost.c';s=p.read_text()
s=s.replace('za_init(&r->get,0); }','za_init(&r->get,0); r->put_off=r->get_off=0; }')
s=s.replace('cap!=16384u&&cap!=32768u&&cap!=ZB_REC_MAX','cap!=16384u&&cap!=24576u&&cap!=32768u&&cap!=49152u&&cap!=ZB_REC_MAX')
s=s.replace('off=put&(r->cap-1)','off=r->put_off').replace('uint32_t get=za_relaxed(&r->get), off=get&(r->cap-1);','uint32_t off=r->get_off;')
s=s.replace('za_store(&r->put,put+n);','off+=n;if(off>=r->cap)off-=r->cap;r->put_off=off;\n    za_store(&r->put,put+n);')
s=s.replace('za_store(&r->get,get+n);','uint32_t off=r->get_off+n;if(off>=r->cap)off-=r->cap;r->get_off=off;\n    za_store(&r->get,get+n);')
p.write_text(s)
p=w/'app.c';s=p.read_text()
# Native memory fixture quanta all aligned. Host disk path uses actual ring code.
s=s.replace('r->bytes+(get&(r->cap-1))','r->bytes+r->get_off')
s=s.replace('za_store(&r->get,get+R09_QUANTUM);','r->get_off+=R09_QUANTUM;if(r->get_off==r->cap)r->get_off=0;za_store(&r->get,get+R09_QUANTUM);')
s=s.replace('r->bytes+((put+k*512u+2*i)&(ZB_RING-1))','r->bytes+r->put_off+k*512u+2*i')
s=s.replace('za_store(&r->put,put+R09_QUANTUM);','r->put_off+=R09_QUANTUM;if(r->put_off==r->cap)r->put_off=0;za_store(&r->put,put+R09_QUANTUM);')
p.write_text(s)
