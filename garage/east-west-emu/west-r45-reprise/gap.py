from pathlib import Path
import struct,subprocess,csv,sys
d=Path('runs/trace-gap-p900')
symbols=subprocess.check_output(['readelf','-sW',str(d/'witness/build/boosttest.elf')],text=True)
sym,=[l.split() for l in symbols.splitlines() if l.endswith(' z45gap')]
assert int(sym[2])==128
raw=(d/'ram.bin').read_bytes()
off=int(sym[1],16)-0x1c00000
assert 0<=off<=len(raw)-128
out=csv.writer(sys.stdout)
out.writerow('window start_tick phase0 block0 L0_before end_tick phase1 block1 L0_after gap_ticks blocks credit_residual'.split())
for i in range(4):
    row=struct.unpack_from('<8I',raw,off+32*i)
    a,phase,b,c,x,end,y,z=row
    assert 900<=phase<1140<=end and y>=b
    out.writerow([i+1,*row,(x-a)%2**32,y-b,c-z-256*(y-b)])
