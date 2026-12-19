"""Reconstruct R35 Auto-Pan at its exact settings; smooth only saw reset.
No alteration of donor, R35 or any other LFO shape. Numerical diagnostic."""
import numpy as np, math, sys, pathlib,json,hashlib
src,out=map(pathlib.Path,sys.argv[1:]);sr=44100;n=sr*8
def read(name):return np.fromfile(src/(name+'.f32'),dtype='<f4').reshape(2,n)
x=read('dry').astype(np.float64);a=read('pan-NORMAL');b=read('pan-float')
inc=.05*2**(7*.6)*2*math.pi/sr;ph=0.;wave=np.empty(n);wrap=[]
for i in range(n):
 wave[i]=2*(ph/(2*math.pi))-1
 ph+=inc
 if ph>=2*math.pi:
  ph-=2*math.pi
  if i+1<n:wrap.append(i+1)
def synth(w):
 gl=1+.6*(np.sqrt(1-.6*w)-1);gr=1+.6*(np.sqrt(1+.6*w)-1)
 return np.stack((gl,gr)) # gain used for impulse decomposition below
def render(w):
 # Exact order in JS: wet=x*sqrt(..); out=x+mix*(wet-x)
 g=np.stack((np.sqrt(1-.6*w),np.sqrt(1+.6*w)))
 return (x+.6*(x*g-x)).astype('<f4')
a0=render(wave);assert np.array_equal(a0,a),(abs(a0.astype(float)-a).max(),np.count_nonzero(a0!=a))
smooth=wave.copy();N=int(round(.004*sr));t=np.linspace(0,1,N);weight=t*t*(3-2*t)
for i in wrap:
 m=min(N,n-i);smooth[i:i+m]=wave[i-1]+weight[:m]*(wave[i:i+m]-wave[i-1])
y=render(smooth);g0=synth(wave);g1=synth(smooth)
affected=np.zeros(n,bool)
for i in wrap:affected[i:i+N]=True
assert np.array_equal(a[:,~affected],y[:,~affected])
# Difference in modulation gain alone x[n]*(g[n]-g[n-1]).
def impulse(g):return np.max(np.abs(x[:,1:]*(g[:,1:]-g[:,:-1])),axis=0)
d0=impulse(g0);d1=impulse(g1)
events=[]
for i in wrap:
 k=min(n-1,i+N-1)
 events.append(dict(sample=i,time_s=i/sr,dry_at_wrap=float(np.max(np.abs(x[:,i]))),gain_jump=float(np.max(abs(g0[:,i]-g0[:,i-1]))),modulation_step_before=float(d0[i-1]),modulation_peak_after_4ms=float(d1[i-1:k].max())))
m=dict(rate=sr,nominal_lfo_hz=.05*2**(7*.6),shape="saw rising (K4=60)",mix=.6,depth=.6,transition_frames=N,transition_ms=1000*N/sr,wraps=events,bit_exact_reference=True,unchanged_outside_windows=True,affected_frames=int(affected.sum()),actually_changed_values=int(np.count_nonzero(a!=y)),peak_modulation_before=float(d0.max()),peak_modulation_after=float(d1.max()),float_donor_max_error=float(np.max(abs(b.astype(float)-a))))
(out/'pan-results.json').write_text(json.dumps(m,indent=2)+'\n');y.tofile(out/'pan-p1.f32')
print(json.dumps(m,indent=2))
