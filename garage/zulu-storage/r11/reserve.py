from pathlib import Path
import sys
w=Path(sys.argv[1]);p=w/'port/boost.h';s=p.read_text()
s=s.replace('enum { ZB_RING = 16384, ZB_PAGE = 4096, ZB_TRACKS = 4, ZB_REC_MAX=65536, ZB_POOL_BYTES=98304 };','''/* Diagnostic build profiles; R10 remains the default. */
#ifndef R11_READER_BYTES
#define R11_READER_BYTES 16384u
#endif
#ifndef R11_CAPTURE4_BYTES
#define R11_CAPTURE4_BYTES 32768u
#endif
enum { ZB_RING = R11_READER_BYTES, ZB_PAGE = 4096, ZB_TRACKS = 4, ZB_REC_MAX=65536, ZB_POOL_BYTES=4*ZB_RING+R11_CAPTURE4_BYTES };
#if (R11_READER_BYTES != 16384u && R11_READER_BYTES != 32768u) || (R11_CAPTURE4_BYTES != 32768u && R11_CAPTURE4_BYTES != 65536u)
#error invalid diagnostic profile
#endif''')
p.write_text(s)
p=w/'port/boost.c';s=p.read_text()
s=s.replace('(cap!=ZB_RING&&cap!=2*ZB_RING&&cap!=ZB_REC_MAX)','(cap!=16384u&&cap!=32768u&&cap!=ZB_REC_MAX)')
s=s.replace('if(used>ZB_RING)','if(used>r->ring.cap)').replace('uint32_t room=ZB_RING-used','uint32_t room=r->ring.cap-used')
s=s.replace('uint32_t room=ZB_RING-zb_available(&r->ring);','uint32_t used=zb_available(&r->ring);\n    if(used>r->ring.cap){r->io_error=1;return ZB_IO;}\n    uint32_t room=r->ring.cap-used;')
s=s.replace('if(r->ring.cap-zb_available(&r->ring)<n){','uint32_t used=zb_available(&r->ring);\n    if(used>r->ring.cap||r->ring.cap-used<n){')
p.write_text(s)
p=w/'port/boost_safe.c';s=p.read_text().replace('frames>ZB_RING/(2*ch)','frames>r->ring.cap/(2*ch)');p.write_text(s)
p=w/'app.c';s=p.read_text().replace('tracks<=2?ZB_REC_MAX:2*ZB_RING','tracks<=2?ZB_REC_MAX:R11_CAPTURE4_BYTES').replace('if(!ZB_REC_PROFILE)return ZB_RING;','if(!ZB_REC_PROFILE)return 16384u;');p.write_text(s)
