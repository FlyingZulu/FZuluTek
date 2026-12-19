import re,sys,pathlib,struct,math
start,end,host,tag=map(str,sys.argv[1:])
def read(f):
 s=pathlib.Path(f).read_text()
 m=re.search(r'break c0 pc=0x[0-9a-f]+ \[(\d+)\]',s);assert m,(f,s[-1200:])
 vals=[]
 for row in s.split('dump 0x01c10000 (520 words):')[-1].splitlines():
  if row.lstrip().startswith('0x01c10'): vals.extend(row.split(':')[1].split())
 return int(m[1]),[int(x,16) for x in vals]
a,_=read(start); b,v=read(end);h=[int(x,16) for x in pathlib.Path(host).read_text().split()]
assert len(v)==len(h)==520,(len(v),len(h))
assert v[:2]==h[:2] and v[3:8]==h[3:8] and v[5]==1,(v[:8],h[:8])
def fl(x):return struct.unpack('<f',struct.pack('<I',x))[0]
diff=[fl(x)-fl(y) for x,y in zip(v[8:],h[8:])]
assert all(math.isfinite(x) for x in diff)
mx=max(map(abs,diff));rms=(sum(x*x for x in diff)/len(diff))**.5
exact=sum(x==y for x,y in zip(v[8:],h[8:]))
status='PASS' if mx<=1/32768 and rms<=.1/32768 else 'DIFF'
print(f'{tag},{status},{v[1]},{v[2]},{v[3]},{b-a},{(b-a)/256:.3f},{exact},{mx:.9g},{rms:.9g}',flush=True)
