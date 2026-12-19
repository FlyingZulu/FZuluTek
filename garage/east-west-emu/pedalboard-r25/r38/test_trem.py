"""R38 selective 8ms de-click candidate, compare historical render and partitions."""
import ctypes as C, hashlib, json, math, pathlib as P, sys, wave
import numpy as np
root=P.Path(sys.argv[1]).resolve();out=P.Path(sys.argv[2]).resolve();work=P.Path(sys.argv[3]).resolve()
lib=C.CDLL(str(work/'trem_saw.so'))
class State(C.Structure):
 _fields_=[(i,C.c_double) for i in ['phase','inc','depth','mix','from']]+[(i,C.c_uint) for i in ['length','pos','smooth']]
ptr=np.ctypeslib.ndpointer(dtype='<f4',ndim=1,flags='C_CONTIGUOUS')
lib.trem_saw_init.argtypes=[C.POINTER(State),C.c_uint,C.c_double,C.c_double,C.c_double,C.c_uint]
lib.trem_saw_init.restype=C.c_int
lib.trem_saw_render.argtypes=[C.POINTER(State),ptr,ptr,ptr,ptr,C.c_size_t];lib.trem_saw_render.restype=None
def render(x,sr,rate=.6,depth=.6,mix=.6,smooth=0,block=256):
 s=State();assert lib.trem_saw_init(C.byref(s),sr,rate,depth,mix,smooth)
 y=np.empty_like(x)
 for i in range(0,x.shape[1],block):
  k=min(block,x.shape[1]-i)
  lib.trem_saw_render(C.byref(s),x[0,i:i+k],x[1,i:i+k],y[0,i:i+k],y[1,i:i+k],k)
 assert np.isfinite(y).all();return y
def wave_track(n,sr,rate):
 inc=.05*2**(7*rate)*2*math.pi/sr;ph=0.;w=np.empty(n);wrap=[]
 for i in range(n):
  w[i]=2*(ph/(2*math.pi))-1;ph+=inc
  if ph>=2*math.pi:
   ph-=2*math.pi
   if i+1<n:wrap.append(i+1)
 return w,wrap
def read(p):return np.fromfile(root/p,dtype='<f4').reshape(2,-1)
def check(name,x,sr,orig=None,rate=.6,depth=.6,mix=.6):
 y=render(x,sr,rate,depth,mix,0);z=render(x,sr,rate,depth,mix,1)
 if orig is not None:assert np.array_equal(y,orig),f'{name} baseline mismatch {np.max(abs(y-orig))}'
 assert np.array_equal(z,render(x,sr,rate,depth,mix,1,37))
 w,wrap=wave_track(x.shape[1],sr,rate);N=round(sr*.008)
 v=w.copy();mask=np.zeros(len(w),bool);t=np.arange(N)/(N-1);h=t*t*(3-2*t)
 for i in wrap:
  k=min(N,len(w)-i);v[i:i+k]=w[i-1]+h[:k]*(w[i:i+k]-w[i-1]);mask[i:i+k]=True
  if k==N:v[i+N-1]=w[i+N-1]
 def py(w):
  a=x.astype(float);amp=1-depth*(.5+.5*w)
  return (a+mix*(a*amp-a)).astype('<f4'),1+mix*(amp-1)
 y0,g0=py(w);z0,g1=py(v)
 assert np.array_equal(y,y0) and np.array_equal(z,z0)
 assert np.array_equal(y[:,~mask],z[:,~mask])
 def step(g):return float(np.max(np.abs(x[:,1:].astype(float)*np.diff(g))))
 q=dict(name=name,sr=sr,frames=x.shape[1],rate=rate,depth=depth,mix=mix,ramp_frames=N,wraps=len(wrap),peak_step_before=step(g0),peak_step_after=step(g1),changed_values=int(np.count_nonzero(y!=z)),outside_exact=True,partition_37_256_exact=True,reference_exact=orig is not None)
 return y,z,q
cases=[
 ('R35_phrase','r35-work/raw/dry.f32','r35-work/raw/trem-NORMAL.f32',44100),
 ('R37_pre_carrier_input','r37-work/carrier.f32','r37-work/carrier-trem.f32',48000),
 ('R37_pre_modulation_input','r37-work/mod.f32','r37-work/mod-trem.f32',48000)]
stats=[]
for name,source,ref,sr in cases:
 y,z,q=check(name,read(source),sr,read(ref));stats.append(q)
 if name=='R35_phrase':phrase=(y,z)
# Sustained reference at 44.1k, same original gain and fade, no edit of masters.
sr=44100;t=np.arange(sr*6)/sr
x=(.22*np.sin(2*np.pi*261.6256*t)+.06*np.sin(2*np.pi*523.2512*t)+.025*np.sin(2*np.pi*784.8768*t))*np.minimum(1,t/.018)
x=np.stack([x,x]).astype('<f4')
y,z,q=check('sustain_44100',x,sr);stats.append(q)
for sr0 in (44100,48000):
 n=sr0*2;t=np.arange(n)/sr0
 x0=np.stack([.3*np.sin(2*np.pi*237*t),.31*np.cos(2*np.pi*497*t)]).astype('<f4')
 for rate in (0.,.6,1.):
  for depth,mix in ((0.,1.),(1.,0.),(1.,1.)):
   a,b,q=check('edge',x0,sr0,None,rate,depth,mix);stats.append(q)
   if depth==0 or mix==0:assert np.array_equal(a,x0) and np.array_equal(b,x0)
# Compare same slot in R35 reference WAV, exact montage if present.
gain=json.loads((root/'r35/wav-manifest.json').read_text())['gain_common']
p=out/'Zulu-R38-Tremolo-Avant-Apres.wav'
def slot(q):
 a=q.T.astype(float)*gain;a[-round(44100*.025):]*=np.linspace(1.,0.,round(44100*.025))[:,None]
 pcm=np.rint(a*32767);assert abs(pcm).max()<32767
 return np.concatenate([pcm.astype('<i2'),np.zeros((44100,2),dtype='<i2')]).tobytes()
slots=[('phrase_original',phrase[0]),('phrase_8ms',phrase[1]),('tenue_original',y),('tenue_8ms',z)]
# y/z remain sustained 44100; edge checks use a/b.
timing={};time=0
with wave.open(str(p),'wb') as f:
 f.setnchannels(2);f.setsampwidth(2);f.setframerate(44100)
 for name,q in slots:
  timing[name]=time;time+=q.shape[1]//44100+1;f.writeframes(slot(q))
with wave.open(str(p),'rb') as f:
 assert (f.getframerate(),f.getnchannels(),f.getsampwidth(),f.getnframes())==(44100,2,2,time*44100)
 with wave.open(str(root/'r35-delivery/Zulu-R35-02-Modulations-AB.wav'),'rb') as prev:
  prev.setpos(45*44100);assert prev.readframes(9*44100)==f.readframes(9*44100)
result=dict(cases=stats,slots=timing,rate=44100,seconds=time,file=p.name,sha256=hashlib.sha256(p.read_bytes()).hexdigest(),gain=gain,original_R35_PCM_exact=True,state_bytes=C.sizeof(State),dynamic_params=False)
(root/'r38/results.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps({k:v for k,v in result.items() if k!='cases'},indent=2))
for q in stats[:4]:print(q)
