"""Authenticated R25 masters -> a common 44.1k stereo listening fixture."""
from pathlib import Path
import numpy as np, scipy.signal as sig, hashlib,json,sys
src,out=map(Path,sys.argv[1:])
meas=json.loads((src/'mesures.json').read_text())
sr=44100
clips=[('fmP','FM-Perc',6.0,'FM percussive, correction choisie'),('gateFold','NotchGate-Fold',16.0,'Fold N2 perc'),('gateModal','NotchGate-Modal-EF',36.0,'Modal F N2 tenue'),('fmT','FM-Tenue',12.0,'FM profonde originale, sans correction')]
x=np.zeros(sr*8,np.float64); info=[]
for k,(raw,name,start,desc) in enumerate(clips):
 data=(src/(raw+'.raw')).read_bytes()
 sha=hashlib.sha256(data).hexdigest();assert sha==meas['WEST-R25-'+name+'.wav']['raw_sha256']
 a=np.frombuffer(data,dtype='<i2').astype(np.float64)/32768
 n=57600;idx=int(start*48000);v=sig.resample_poly(a[idx:idx+n],147,160)
 assert len(v)==int(1.2*sr)
 fade=np.linspace(0,1,int(.012*sr));v[:len(fade)]*=fade;v[-len(fade):]*=fade[::-1]
 off=int(k*1.35*sr);x[off:off+len(v)]=v
 info.append(dict(desc=desc,master=raw+'.raw',sha256=sha,source_start_s=start,source_duration_s=1.2,fixture_start_s=off/sr))
peak=float(np.max(np.abs(x)));gain=.38/peak
x=(x*gain).astype('<f4'); stereo=np.stack([x,x])
stereo.tofile(out/'dry.f32')
(out/'fixture.json').write_text(json.dumps(dict(rate=sr,frames=len(x),input_gain=gain,peak=float(abs(x).max()),channels="duplicated mono",resampler="scipy.signal.resample_poly 147/160",clip_fade_ms=12,clips=info),indent=2,ensure_ascii=False)+'\n')
