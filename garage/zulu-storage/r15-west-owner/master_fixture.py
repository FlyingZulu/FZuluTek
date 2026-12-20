"""Use unchanged mono PCM16 excerpts of R30 masters, not a live engine."""
import hashlib,struct,sys
from pathlib import Path
src,gold,dst=map(Path,sys.argv[1:]); dst.mkdir(parents=True,exist_ok=True)
offsets={'FM-Porteuse-Modulation.raw':96000,'Grain-Textures.raw':96000,'PCM-Grain-ABC.raw':96000,'Transitions-N2.raw':528000}
data=b''
for row in gold.read_text().splitlines():
    sha,name=row.split(); raw=(src/name).read_bytes()
    assert hashlib.sha256(raw).hexdigest()==sha
    off=offsets[name]; part=raw[2*off:2*(off+8192)]; assert len(part)==16384
    assert any(part);data+=part
    print(name,off,8192,hashlib.sha256(part).hexdigest())
assert len(data)==65536
print('combined',hashlib.sha256(data).hexdigest())
samples=struct.unpack('<32768h',data)
(dst/'master48.h').write_text('#include <stdint.h>\nstatic const int16_t master48[32768]={\n'+''.join(','.join(map(str,samples[i:i+32]))+',\n' for i in range(0,len(samples),32))+'};\n')
b=dst/'bridge.c'
if b.exists():
    s=b.read_text(); old='unsigned phase=r14_src_in%96u;\n for(unsigned i=0;i<ni;i++){source48[i]=(int16_t)(phase*400-19000);if(++phase==96)phase=0;}'
    assert s.count(old)==1
    s=s.replace(old,'for(unsigned i=0;i<ni;i++)source48[i]=master48[(r14_src_in+i)&32767u];')
    b.write_text('#include "master48.h"\n'+s)
