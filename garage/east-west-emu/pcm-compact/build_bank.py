#!/usr/bin/env python3
"""Build a read-only FM1 bank from the original Bribri HTML; never executes its JS."""
import argparse, base64, hashlib, io, json, math, re, wave
from pathlib import Path
import numpy as np
from scipy.signal import resample_poly, correlate
from fractions import Fraction

N=256
GRAIN_RATE=16000
GRAIN_MAX=1600
MU=255
def hashbytes(b): return hashlib.sha256(b).hexdigest()
def pcm16(x): return np.clip(np.round(x*32768),-32768,32767).astype('<i2')
def resample(x, sr, dest):
 f=Fraction(dest,sr);return resample_poly(x,f.numerator,f.denominator)
def note_hz(s):
 m=re.fullmatch(r'([A-G])([#b]?)(-?\d+)',str(s or '').strip(),re.I)
 if not m:return None
 n={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}[m[1].upper()]+({'#':1,'b':-1}.get(m[2],0))+12*(int(m[3])+1)
 return 440*2**((n-69)/12)
def wave_cycle(x,sr,note):
 # choose a strong 80ms region, estimate period via normalized autocorrelation;
 # use nominal note only as a gentle prior, not a blind assumption.
 length=min(len(x),max(256,round(sr*.08)))
 candidates=np.arange(0,max(1,len(x)-length+1),max(1,length//3))
 start=int(max(candidates,key=lambda k:float(np.mean(x[k:k+length]**2))))
 a=x[start:start+length].astype(float);a-=a.mean()
 minlag=max(3,int(sr/1200)); maxlag=min(len(a)//2,int(sr/45))
 if maxlag<=minlag or np.max(np.abs(a))<1e-7:
  period=min(len(a),max(8,int(sr/110)));conf=0.
 else:
  c=correlate(a,a,mode='full',method='fft')[len(a)-1:]
  e=np.r_[0,np.cumsum(a*a)]
  k=np.arange(minlag,maxlag+1)
  den=np.sqrt((e[len(a)-k]-e[0])*(e[len(a)]-e[k]))
  scores=c[k]/np.maximum(den,1e-12)
  peak=np.r_[False,(scores[1:-1]>=scores[:-2])&(scores[1:-1]>=scores[2:]),False]
  inds=np.where(peak)[0]; inds=inds if len(inds) else np.arange(len(k))
  hz=note_hz(note)
  # prefer first near-best autocorrelation peak; if declared pitch use weak prior.
  if hz:
   rank=scores[inds]-.08*np.abs(np.log2((sr/k[inds])/hz))
   j=inds[np.argmax(rank)]
  else:
   good=inds[scores[inds]>=max(.35,float(np.max(scores[inds]))-.035)]
   j=good[0] if len(good) else inds[np.argmax(scores[inds])]
  period=int(k[j]);conf=float(scores[j])
 # choose cycle with smallest boundary discontinuity among several phases.
 picks=np.arange(0,min(max(1,len(a)-period),period*2),max(1,period//30))
 if len(picks): off=int(min(picks,key=lambda z:abs(a[z]-a[min(z+period,len(a)-1)])+.15*abs((a[min(z+1,len(a)-1)]-a[z])-(a[min(z+period,len(a)-1)]-a[min(z+period-1,len(a)-1)]))))
 else:off=0
 cyc=a[off:off+period];cyc=cyc-cyc.mean()
 if len(cyc)<2:cyc=np.zeros(2)
 # periodic resampling using Fourier domain lowpass + interpolation.
 from scipy.signal import resample as fft_resample
 cyc=fft_resample(cyc,N)
 # weakly periodic source: explicitly smooth boundary (derived texture, not original pitch).
 if conf<.45:
  cross=16; mid=(cyc[0]+cyc[-1])/2
  f=np.linspace(0,1,cross,endpoint=False)
  cyc[:cross]=mid*(1-f)+cyc[:cross]*f
  cyc[-cross:]=cyc[-cross:]*(1-f)+mid*f
 return pcm16(cyc),period,conf,start+off

def grain_excerpt(x,sr,bank):
 z=resample(x,sr,GRAIN_RATE);n=min(len(z),GRAIN_MAX)
 if n<1:return np.zeros(1,dtype=np.int8),0
 # Select the onset for attacks, strongest early window for textures. 
 # Leave 2ms edge fades to avoid clicks, preserve source-level amplitude.
 e=np.convolve(z*z,np.ones(min(32,len(z)))/min(32,len(z)),mode='same')
 onset=np.flatnonzero(e>=max(float(np.max(e))*.012,1e-10))
 first=int(onset[0]) if len(onset) else 0
 if bank in ('drums','hits','bells','objects','arcade','voice','strings','keys','bass','winds'):
  st=max(0,min(first-16,len(z)-n))
 else:
  candidates=np.arange(0,max(1,len(z)-n+1),max(1,n//4))
  st=int(max(candidates,key=lambda k:float(np.mean(z[k:k+n]**2))))
 a=z[st:st+n].copy();r=min(32,n//2)
 if r:a[:r]*=np.linspace(0,1,r);a[-r:]*=np.linspace(1,0,r)
 q=np.sign(a)*np.log1p(MU*np.minimum(np.abs(a),1))/np.log1p(MU)
 return np.clip(np.round(q*127),-127,127).astype(np.int8),st

def main():
 p=argparse.ArgumentParser();p.add_argument('catalogue',type=Path);p.add_argument('out',type=Path);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
 raw=a.catalogue.read_bytes();s=raw.decode('utf-8');m=re.search(r'<script id="data" type="application/json">(.*?)</script>',s,re.S);db=json.loads(m.group(1))
 entries=[];not_available=[];cycles=[];grains=[];source_total=0
 for item in db['items']:
  md={k:v for k,v in item.items() if k not in ('audio','raw')}
  if not item.get('audio'):
   not_available.append(md);continue
  b=base64.b64decode(item['audio'].split(',')[-1],validate=True)
  with wave.open(io.BytesIO(b)) as w:
   assert w.getnchannels()==1 and w.getsampwidth()==2, item['id']
   sr=w.getframerate();n=w.getnframes();pcm=w.readframes(n)
  source_total+=len(pcm);x=np.frombuffer(pcm,'<i2').astype(float)/32768
  cy,period,confidence,cycle_start=wave_cycle(x,sr,item.get('note'))
  gr,st=grain_excerpt(x,sr,item['bank'])
  md.update(index=len(entries),source_pcm_bytes=len(pcm),source_wav_sha256=hashbytes(b),source_rate=sr,source_frames=n,
            cycle_offset=len(cycles)*N,cycle_frames=N,cycle_source_start=cycle_start,estimated_period=period,period_confidence=round(confidence,3),cycle_kind='periodic_estimate' if confidence>=.7 else 'derived_texture',grain_offset=sum(len(g) for g in grains),grain_frames=len(gr),grain_start_at_16k=st,grain_rate=GRAIN_RATE,grain_codec='signed companded mu255 8-bit',grain_pcm_sha256=hashbytes(gr.tobytes()),cycle_pcm_sha256=hashbytes(cy.tobytes()))
  assert len(item['id'].encode('ascii'))<32, item['id']
  entries.append(md);cycles.append(cy);grains.append(gr)
 cc=np.concatenate(cycles);gg=np.concatenate(grains)
 lut=pcm16(np.sign(np.arange(-128,128))*np.expm1(np.minimum(np.abs(np.arange(-128,128))/127,1)*np.log1p(MU))/MU)
 def arr(name,ctype,data):
  return f'const {ctype} {name}[{len(data)}] = {{\n'+''.join('  '+','.join(map(str,data[i:i+20]))+',\n' for i in range(0,len(data),20))+'};\n'
 def q(s):return json.dumps(s,ensure_ascii=True)
 c='#include "zulu_pcm.h"\n#include <string.h>\n\n'+arr('zpcm_cycles','int16_t',cc)+arr('zpcm_grains','int8_t',gg)+arr('zpcm_decode','int16_t',lut)
 c+='const zpcm_entry zpcm_catalog[ZPCM_COUNT] = {\n'+''.join('  {'+q(x['id'])+','+str(x['cycle_offset'])+'u,'+str(x['grain_offset'])+'u,'+str(x['grain_frames'])+'u},\n' for x in entries)+'};\n'
 c+='int zpcm_find(const char *id) { if (!id) return -1; for (unsigned i=0;i<ZPCM_COUNT;i++) if (!strcmp(zpcm_catalog[i].id,id)) return (int)i; return -1; }\n'
 c+='int16_t zpcm_cycle_at(unsigned id, unsigned phase) { if(id>=ZPCM_COUNT) return 0; return zpcm_cycles[zpcm_catalog[id].cycle_offset+(phase & 255u)]; }\n'
 c+='int16_t zpcm_grain_at(unsigned id, unsigned frame) { if(id>=ZPCM_COUNT || frame>=zpcm_catalog[id].grain_frames) return 0; return zpcm_decode[128+(int)zpcm_grains[zpcm_catalog[id].grain_offset+frame]]; }\n'
 h=f'''#ifndef ZULU_PCM_H
#define ZULU_PCM_H
#include <stdint.h>
#define ZPCM_COUNT {len(entries)}u
#define ZPCM_CYCLE_FRAMES 256u
#define ZPCM_GRAIN_RATE {GRAIN_RATE}u
#define ZPCM_GRAIN_FRAMES_TOTAL {len(gg)}u
typedef struct {{ char id[32]; uint32_t cycle_offset, grain_offset; uint16_t grain_frames; }} zpcm_entry;
extern const zpcm_entry zpcm_catalog[ZPCM_COUNT];
extern const int16_t zpcm_cycles[ZPCM_COUNT*ZPCM_CYCLE_FRAMES];
extern const int8_t zpcm_grains[ZPCM_GRAIN_FRAMES_TOTAL];
extern const int16_t zpcm_decode[256];
int zpcm_find(const char *id);
int16_t zpcm_cycle_at(unsigned id, unsigned phase);
int16_t zpcm_grain_at(unsigned id, unsigned frame);
#endif
'''
 (a.out/'zulu_pcm.h').write_text(h);(a.out/'zulu_pcm.c').write_text(c)
 stats=dict(catalogue_sha256=hashbytes(raw),source_pcm_bytes=source_total,playable=len(entries),references_without_audio=len(not_available),cycle_bytes=cc.nbytes,grain_bytes=gg.nbytes,decode_bytes=lut.nbytes,total_wave_data_bytes=cc.nbytes+gg.nbytes+lut.nbytes,periodic_estimates=sum(x['cycle_kind']=='periodic_estimate' for x in entries),derived_textures=sum(x['cycle_kind']=='derived_texture' for x in entries))
 (a.out/'manifest.json').write_text(json.dumps(dict(profile='FM1 compact v1 / prototype',statistics=stats,entries=entries,unavailable=not_available),ensure_ascii=False,indent=2))
 print(json.dumps(stats,indent=2))
if __name__=='__main__':main()
