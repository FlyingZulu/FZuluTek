"""Lossless WAV auditions, shared edit gain, 8 s plus 1 s silence per slot."""
import numpy as np, wave, pathlib as P, sys, json, hashlib
old,work,out=map(P.Path,sys.argv[1:]);sr=44100;n=sr*8
def read(p):
 a=np.fromfile(p,dtype='<f4').reshape(2,n).T;assert np.isfinite(a).all();return a
dry=read(old/'dry.f32');p1=read(work/'pan-p1.f32')
plans=[('AutoPan-P1',[dry,read(old/'pan-NORMAL.f32'),p1]),
       ('Phaser-P1-P2',[dry,read(work/'0.f32'),read(work/'1.f32')]),
       ('RingMod-R1-R2-R3',[dry,read(work/'2.f32'),read(work/'3.f32'),read(work/'4.f32')])]
peak=max(float(abs(a).max()) for _,aa in plans for a in aa);gain=min(1.5465411072188258,.891250938/peak)
def pcm(a):
 x=a.astype(float)*gain;fade=np.linspace(1.,0.,round(sr*.025));x[-len(fade):]*=fade[:,None]
 c=np.rint(x*32767);assert abs(c).max()<32767
 return np.concatenate([c.astype('<i2'),np.zeros((sr,2),dtype='<i2')]).tobytes()
rows=[]
for name,aa in plans:
 p=out/('Zulu-R36-'+name+'.wav')
 with wave.open(str(p),'wb') as w:
  w.setnchannels(2);w.setsampwidth(2);w.setframerate(sr)
  for a in aa:w.writeframes(pcm(a))
 with wave.open(str(p),'rb') as w:
  assert (w.getframerate(),w.getnchannels(),w.getsampwidth(),w.getnframes())==(sr,2,2,sr*9*len(aa))
  data=np.frombuffer(w.readframes(w.getnframes()),dtype='<i2');maxp=int(abs(data.astype('i4')).max());assert maxp<32767
 rows.append(dict(file=p.name,seconds=9*len(aa),peak_pcm16=maxp,sha256=hashlib.sha256(p.read_bytes()).hexdigest()))
(work/'audio-manifest.json').write_text(json.dumps(dict(gain=gain,shared_raw_peak=peak,files=rows),indent=2)+'\n')
print(json.dumps(rows,indent=2))
