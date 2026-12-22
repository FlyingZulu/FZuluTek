"""Decode the two independent diagnostic images. Units ticks24 and frames."""
from pathlib import Path
import struct,subprocess,csv,sys
out=csv.writer(sys.stdout)
out.writerow(['image','window','observed_gap','blocks_start','blocks_crossed','media_firsts','src','lcd','residual','first','last','render_overlap','outside_render','last_owner']+['credit_'+x for x in '0123R']+['wall_'+x for x in '0123R']+['render_'+x for x in '0123R'])
for mode in ('wall','render'):
    d=Path('runs/trace-'+mode+'-p900')
    symbols=subprocess.check_output(['readelf','-sW',str(d/'witness/build/boosttest.elf')],text=True)
    sym,=[l.split() for l in symbols.splitlines() if l.endswith(' z45')]
    assert int(sym[2])==4*21*4
    raw=(d/'ram.bin').read_bytes()
    off=int(sym[1],16)-0x1c00000
    assert 0<=off<=len(raw)-336
    for i in range(4):
        row=struct.unpack_from('<21I',raw,off+84*i)
        t,render,credit=row[:5],row[5:10],row[10:15]
        media,src,lcd,gap,start,count=row[15:]
        first,last=min(t),max(t)
        assert first>0 and gap>0 and all(0<=a<=b for a,b in zip(render,t))
        assert last>=media+src+lcd and all(0<c<=13312 for c in credit)
        assert mode=='render' or max(render)==0
        out.writerow([mode,i+1,gap,start,count,media,src,lcd,last-media-src-lcd,first,last,
            max(render) if mode=='render' else '',last-max(render) if mode=='render' else '',
            '0123R'[t.index(last)],*credit,*t,*render])
