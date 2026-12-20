"""Reproduce the user's R37 audition exactly through a guarded bind. 
Test float candidates versus heard NORMAL references before and after the WEST voice.
No audio master written, no firmware port implied."""
import ctypes as C, pathlib as P, numpy as np, wave,json,sys,hashlib,csv
root=P.Path(sys.argv[1]).resolve(); work=P.Path(sys.argv[2]).resolve()
fp=np.ctypeslib.ndpointer(dtype='<f4',ndim=1,flags='C_CONTIGUOUS');sp=np.ctypeslib.ndpointer(dtype='<i2',ndim=1,flags='C_CONTIGUOUS')
route=C.CDLL(str(work/'route.so'));route.route_negative_tests.restype=C.c_int
assert route.route_negative_tests()==18
route.route_audition.argtypes=[sp,sp,C.c_int,fp,fp,sp]+[C.c_uint]*4;route.route_audition.restype=C.c_int
old=C.CDLL(str(root/'r37-work/harness.so'));old.audition.argtypes=[sp,C.c_int,fp,sp,C.c_uint,C.c_uint];old.audition.restype=None
libs={k:C.CDLL(str(work/f'fx-{k}.so')) for k in ['float','double']}
for lib in libs.values():
 lib.fx_render.argtypes=[C.c_uint,C.c_uint,fp,fp,fp,fp,C.c_uint,C.c_uint];lib.fx_render.restype=C.c_int
def fx(lib,typ,sr,x,block):
 y=np.empty_like(x);assert lib.fx_render(typ,sr,*x,*y,x.shape[1],block);return y
def read(p):return np.fromfile(root/p,dtype='<f4').reshape(2,-1)
def pcm(x):
 v=np.rint(x.astype(float)*32767);assert abs(v).max()<32767;return v.astype('<i2')
N=168000
def render(a,b,wet,placement,effect,block):
 p=pcm(a);q=pcm(wet) if placement==1 else p;m=wet if placement==2 else b
 y=np.empty((2,N),dtype='<i2')
 for ch in range(2):assert route.route_audition(p[ch],q[ch],p.shape[1],b[ch],m[ch],y[ch],N,block,placement,effect)
 return y
def info(x,y,scale):
 d=(x.astype(float)-y.astype(float))*scale
 return dict(max_pcm16=float(np.max(abs(d))),rms_pcm16=float(np.sqrt(np.mean(d*d))),exact=bool(np.array_equal(x,y)),pass_threshold=bool(np.max(abs(d))<=1 and np.sqrt(np.mean(d*d))<=.1))
a=read('r37-work/carrier.f32');b=read('r37-work/mod.f32')
base=render(a,b,a,0,0,128)
assert np.array_equal(base,render(a,b,a,0,0,37))
dry0=np.empty_like(base)
for ch in range(2):
 p=pcm(a[ch]);old.audition(p,len(p),b[ch],dry0[ch],N,128)
assert np.array_equal(base,dry0)
manifest=json.loads((root/'r37/placement-results.json').read_text());g=manifest['global_listening_gain']
def wavslot(key,label,y):
 file=next(f for f in manifest['files'] if key in f['slots'])
 p=root/'r37-delivery'/file['file'];assert hashlib.sha256(p.read_bytes()).hexdigest()==file['sha256']
 v=y.T.astype(float)*g;v[-1200:]*=np.linspace(1.,0.,1200)[:,None]
 pcm=np.concatenate([np.rint(v).astype('<i2'),np.zeros((48000*4-N,2),dtype='<i2')])
 with wave.open(str(p),'rb') as f:f.setpos(file['slots'][key]*48000);raw=f.readframes(48000*4)
 assert raw==pcm.tobytes(),(key,label)
for f in manifest['files']:
 if 'dry' in f['slots']:
  p=root/'r37-delivery'/f['file'];v=base.T.astype(float)*g;v[-1200:]*=np.linspace(1.,0.,1200)[:,None];p0=np.concatenate([np.rint(v).astype('<i2'),np.zeros((48000*4-N,2),dtype='<i2')])
  with wave.open(str(p),'rb') as w:assert w.readframes(48000*4)==p0.tobytes()
types=[('ring24',100,1),('ring180',101,1),('ring880',102,1),('multi',21,2),('crush',16,3),('deci',15,4),('feed',19,5),('matiere',20,6),('pulse',23,7)]
result=[]
for name,typ,eff in types:
 for pl,source,label,x in [(1,'carrier','C',a),(2,'mod','M',b)]:
  historic=read(f'r37-work/{source}-{name}.f32')
  y0=render(a,b,historic,pl,eff,128);assert np.array_equal(y0,render(a,b,historic,pl,eff,37))
  wavslot(name+'-'+label,name,y0)
  c=fx(libs['double'],typ,48000,x,128);f=fx(libs['float'],typ,48000,x,128)
  assert np.array_equal(f,fx(libs['float'],typ,48000,x,37))
  # Source historical sound compared directly to candidate, then through actual donor.
  y=render(a,b,f,pl,eff,128);assert np.array_equal(y,render(a,b,f,pl,eff,37))
  result.append(dict(effect=name,placement=label,reference_wav_exact=True,reference_double=info(c,historic,32768),candidate_source=info(f,historic,32768),candidate_west=info(y,y0,1)))
phrase=read('r35-work/raw/dry.f32')
r35=[]
for name,typ,eff in types[3:]:
 hist=read(f'r35-work/raw/{name}-NORMAL.f32')
 y=fx(libs['float'],typ,44100,phrase,256);assert np.array_equal(y,fx(libs['float'],typ,44100,phrase,37))
 r35.append(dict(effect=name,**info(y,hist,32768)))
j=dict(negative_tests=18,dry_exact=True,reference_wav_slots=18,partition_exact=True,results=result,R35_phrase=r35,notes='R37 voice rate 48k; two independent mono fixtures, refs are NORMAL. A/B tolerances from R34, not claim of perceptual identity. No runtime owner or DSP admission.')
(root/'r39/route-results.json').write_text(json.dumps(j,indent=2)+'\n')
for v in result:print(v['effect'],v['placement'],v['candidate_source']['max_pcm16'],v['candidate_west']['max_pcm16'],v['candidate_west']['rms_pcm16'],v['candidate_west']['pass_threshold'])
for v in r35:print('R35',v)
print('PASS: 18 historic placement WAV slots, 7 dry slots, 18 negative tests, partitions exact')
