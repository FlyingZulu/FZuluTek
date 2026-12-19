"""R37 audio placement listening prototype. No runtime patch or master edits."""
import numpy as np, pathlib as P, subprocess, ctypes as C, wave, json, hashlib, sys, math
root=P.Path(sys.argv[1]).resolve(); work=P.Path(sys.argv[2]).resolve(); delivery=P.Path(sys.argv[3]).resolve()
sr=48000; n=sr*6; vlen=sr*7//2; slot=sr*4
t=np.arange(n)/sr
# Original deterministic diagnostic fixtures: musical harmonic source and independent audio modulator.
env=.80+.20*np.cos(2*np.pi*1.1*t); fade=np.minimum(1,t/.018)
carrier=(.24*np.sin(2*np.pi*261.6256*t)+.07*np.sin(2*np.pi*523.2512*t)+.04*np.sin(2*np.pi*784.8768*t))*env*fade
mod=(.20*np.sin(2*np.pi*130.8128*t)+.035*np.sin(2*np.pi*261.6256*t))*(.85+.15*np.sin(2*np.pi*.7*t))*fade
def planar(x):return np.stack([x,x]).astype('<f4')
for k,x in [('carrier',carrier),('mod',mod)]:planar(x).tofile(work/(k+'.f32'))
subprocess.run(['node',str(root/'r37/prepare_fx.cjs'),str(root/'r34-source/r33/host-source'),str(work)],check=True)
# Freeverb historical donor is 44.1k only, use explicit offline resampling, no donor edits.
from scipy.signal import resample_poly
fvwork=work/'fv44100';fvwork.mkdir(exist_ok=True)
for k,x in [('carrier',carrier),('mod',mod)]:
 resample_poly(planar(x),147,160,axis=1).astype('<f4').tofile(fvwork/(k+'.f32'))
subprocess.run(['node',str(root/'r37/prepare_fx.cjs'),str(root/'r34-source/r33/host-source'),str(fvwork),'freeverb'],check=True)
for k in ['carrier','mod']:
 x=np.fromfile(fvwork/(k+'-freeverb.f32'),dtype='<f4').reshape(2,-1)
 y=resample_poly(x,160,147,axis=1).astype('<f4');assert y.shape==(2,n);y.tofile(work/(k+'-freeverb.f32'))
lib=C.CDLL(str(work/'harness.so'))
fp=np.ctypeslib.ndpointer(dtype=np.float32,ndim=1,flags='C_CONTIGUOUS')
sp=np.ctypeslib.ndpointer(dtype=np.int16,ndim=1,flags='C_CONTIGUOUS')
lib.audition.argtypes=[sp,C.c_int,fp,sp,C.c_uint,C.c_uint];lib.audition.restype=None
lib.modfx.argtypes=[C.c_uint,fp,fp,fp,fp,C.c_uint,C.c_uint];lib.modfx.restype=None
new=['phaser4','phaser6','ring24','ring180','ring880']
def read(k):return np.fromfile(work/(k+'.f32'),dtype='<f4').reshape(2,n)
for source in ['carrier','mod']:
 x=read(source)
 for j,name in enumerate(new):
  y=np.empty_like(x);z=np.empty_like(x)
  lib.modfx(j,*x,*y,n,128);lib.modfx(j,*x,*z,n,37)
  assert np.array_equal(y,z) and np.isfinite(y).all();y.tofile(work/(source+'-'+name+'.f32'))
groups=[('01-Multibande-Phaser',['multi','phaser4','phaser6']),('02-RingMod',['ring24','ring180','ring880']),('03-Saturations',['od','rat','fuzz','mojo']),('04-Modulations',['chorus','flanger','trem']),('05-Delais',['bbd','tempo','ping','echo']),('06-Reverbes',['freeverb','plate','black','gate','espace']),('07-LoFi-Textures',['crush','deci','feed','matiere','pulse'])]
names=[i for _,g in groups for i in g]
a=read('carrier');b=read('mod')
# One fixed gain for each source family, if required for real PCM16 / nominal float input.
# No per-FX clipping, normalization or compression; ensure dry and all variants are compared at same level.
ca_peak=max(float(abs(read('carrier'+s)).max()) for s in ['']+['-'+i for i in names])
mo_peak=max(float(abs(read('mod'+s)).max()) for s in ['']+['-'+i for i in names])
cg=min(1.,.98/ca_peak);mg=min(1.,.98/mo_peak)
def to_pcm(x):v=np.rint(x.astype(float)*cg*32767);assert abs(v).max()<32767;return v.astype('<i2')
def run(car,mo):
 c=to_pcm(car);m=(mo*mg).astype('<f4');arr=np.empty((2,vlen),dtype='<i2');alt=np.empty_like(arr)
 for ch in range(2):
  lib.audition(c[ch],n,m[ch],arr[ch],vlen,128)
  lib.audition(c[ch],n,m[ch],alt[ch],vlen,37)
 assert np.array_equal(arr,alt) and abs(arr.astype('i4')).max()<32767
 return arr
dry=run(a,b);assert np.array_equal(dry[0],dry[1])
renders={};meas=[]
for i in names:
 ca=read('carrier-'+i);mo=read('mod-'+i)
 for label,car,md in [('C',ca,b),('M',a,mo)]:
  y=run(car,md);renders[(i,label)]=y
  e=y.astype(float)-dry
  meas.append(dict(effect=i,placement=label,peak=int(abs(y.astype('i4')).max()),rms_pcm=float(np.sqrt(np.mean(y.astype(float)**2))),delta_rms_pcm=float(np.sqrt(np.mean(e**2))),partition_exact=True))
peak=max(int(abs(q.astype('i4')).max()) for q in [dry,*renders.values()])
g=min(3.,.891250938*32767/peak)
def montage(q):
 v=q.T.astype(float)*g
 v[-1200:]*=np.linspace(1.,0.,1200)[:,None]
 out=np.rint(v).astype('<i2');assert abs(out.astype('i4')).max()<32767
 return np.concatenate([out,np.zeros((slot-vlen,2),dtype='<i2')]).tobytes()
files=[]
for name,ids in groups:
 p=delivery/('Zulu-R37-'+name+'.wav');seq=[('dry',dry)]+[(i+'-'+j,renders[(i,j)]) for i in ids for j in ('C','M')]
 with wave.open(str(p),'wb') as w:
  w.setnchannels(2);w.setsampwidth(2);w.setframerate(sr)
  for _,q in seq:w.writeframes(montage(q))
 with wave.open(str(p),'rb') as w:assert (w.getframerate(),w.getnchannels(),w.getsampwidth(),w.getnframes())==(sr,2,2,slot*len(seq))
 files.append(dict(file=p.name,seconds=4*len(seq),sha256=hashlib.sha256(p.read_bytes()).hexdigest(),slots={label:4*i for i,(label,_) in enumerate(seq)}))
res=dict(rate=sr,source_frames=n,voice_frames=vlen,carrier_gain=cg,modulator_gain=mg,raw_input_peaks=[ca_peak,mo_peak],global_listening_gain=g,raw_pcm_peak=peak,baseline_dual_mono_exact=True,effects=len(names),results=meas,files=files)
(root/'r37'/'placement-results.json').write_text(json.dumps(res,indent=2)+'\n')
print(f'PASS {len(names)} effects, {len(meas)} paths, block 128/37 bit-identical; input gains {cg:.5f}/{mg:.5f}, master gain {g:.5f}, peak {peak}')
