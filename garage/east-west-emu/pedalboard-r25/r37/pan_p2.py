"""R37 P2: 8ms instead of 4ms; original saw, mix, depth and frequency unchanged."""
import numpy as np, pathlib as P, sys, math, wave, json, hashlib
root=P.Path(sys.argv[1]);out=P.Path(sys.argv[2]);sr=44100;n=sr*8
raw=root/'r35-work/raw'
x=np.fromfile(raw/'dry.f32',dtype='<f4').reshape(2,n).astype(float)
orig=np.fromfile(raw/'pan-NORMAL.f32',dtype='<f4').reshape(2,n)
old=np.fromfile(root/'r36-work/pan-p1.f32',dtype='<f4').reshape(2,n)
inc=.05*2**(7*.6)*2*math.pi/sr;ph=0.;w=np.empty(n);wrap=[]
for i in range(n):
 w[i]=2*(ph/(2*math.pi))-1;ph+=inc
 if ph>=2*math.pi:
  ph-=2*math.pi
  if i+1<n:wrap.append(i+1)
def render(w):
 g=np.stack((np.sqrt(1-.6*w),np.sqrt(1+.6*w)))
 return (x+.6*(x*g-x)).astype('<f4'),1+.6*(g-1)
def calc(ms):
 N=round(ms*sr/1000);z=w.copy();mask=np.zeros(n,bool);t=np.linspace(0,1,N);weight=t*t*(3-2*t)
 for i in wrap:
  k=min(N,n-i);z[i:i+k]=w[i-1]+weight[:k]*(w[i:i+k]-w[i-1]);mask[i:i+k]=True
 y,g=render(z);assert np.array_equal(y[:,~mask],orig[:,~mask])
 metric=float(np.max(np.abs(x[:,1:]*np.diff(g,axis=1))))
 return y,dict(ms=1000*N/sr,frames=N,affected=int(mask.sum()),actual_modified_values=int(np.count_nonzero(y!=orig)),max_modulation_step=metric,outside_windows_exact=True)
assert np.array_equal(render(w)[0],orig)
p1,m1=calc(4);assert np.array_equal(p1,old)
p2,m2=calc(8);assert m2['max_modulation_step']<m1['max_modulation_step']
gain=json.loads((root/'r36/audio-manifest.json').read_text())['gain']
wav=out/'Zulu-R37-AutoPan-P1-P2.wav'
with wave.open(str(wav),'wb') as f:
 f.setnchannels(2);f.setsampwidth(2);f.setframerate(sr)
 for p in (p1,p2):
  y=p.T.astype(float)*gain;y[-round(sr*.025):]*=np.linspace(1.,0.,round(sr*.025))[:,None]
  q=np.rint(y*32767);assert abs(q).max()<32767
  f.writeframes(np.concatenate([q.astype('<i2'),np.zeros((sr,2),dtype='<i2')]).tobytes())
with wave.open(str(wav),'rb') as f:assert (f.getframerate(),f.getnchannels(),f.getsampwidth(),f.getnframes())==(sr,2,2,sr*18)
# Ensure first 9s exactly match previous P1 delivered at 0:18.
with wave.open(str(root/'r36-delivery/Zulu-R36-AutoPan-P1.wav'),'rb') as f:
 f.setpos(sr*18);oldpcm=f.readframes(sr*9)
with wave.open(str(wav),'rb') as f:assert oldpcm==f.readframes(sr*9)
data=dict(P1=m1,P2=m2,ratio=m1['max_modulation_step']/m2['max_modulation_step'],sha256=hashlib.sha256(wav.read_bytes()).hexdigest(),slots={'P1':0,'P2':9},reference_P1_PCM_exact=True)
(root/'r37/pan-results.json').write_text(json.dumps(data,indent=2)+'\n');print(json.dumps(data,indent=2))
