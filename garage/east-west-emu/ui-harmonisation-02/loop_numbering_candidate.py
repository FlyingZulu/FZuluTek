"""Reprise de la primitive Casio de GATED (17 px logiques), uniquement rangée LOOP."""
from pathlib import Path
from PIL import Image,ImageDraw
import numpy as np, hashlib,json,argparse
ROOT=Path(__file__).parent
N=1254;P=lambda v:round(v*N/620)
B=lambda *v:tuple(P(x) for x in v)
seg={'0':'abcdef','1':'bc','2':'abdeg','3':'abcdg','4':'bcfg','5':'acdfg','6':'acdefg','7':'abc','8':'abcdefg','9':'abcdfg'}
def digital(draw,s,cx,y,h,fill='#EEEEEE'):
    w=h*.57;gap=h*.20;t=h*.125;x=cx-(w*len(s)+gap*(len(s)-1))/2
    for ch in s:
        boxes={'a':(t*.3,0,w-t*.3,t),'b':(w-t,t,w,h*.5-t*.4),'c':(w-t,h*.5+t*.4,w,h-t),'d':(t*.3,h-t,w-t*.3,h),'e':(0,h*.5+t*.4,t,h-t),'f':(0,t,t,h*.5-t*.4),'g':(t*.3,h*.5-t*.5,w-t*.3,h*.5+t*.5)}
        for e in seg[ch]:
            a,b,c,d=boxes[e];draw.rectangle(B(x+a,y+b,x+c,y+d),fill=fill)
        x+=w+gap
xs=[13,52,90,128,164,201,237,274,311,348,386,423,460,497,534,571,609]
parser=argparse.ArgumentParser();parser.add_argument('--source-dir',type=Path,required=True);SOURCE=parser.parse_args().source_dir
(ROOT/'out').mkdir(exist_ok=True)
records=[]
for n in ('Audio','MIDI'):
    file=SOURCE/f'Zulu-LOOP-{n}-DA-SEND-contraste.png'; orig=Image.open(file).convert('RGB'); a=np.array(orig)
    out=orig.copy();d=ImageDraw.Draw(out);allowed=np.zeros((N,N),bool)
    for i,(l,r) in enumerate(zip(xs[:-1],xs[1:]),1):
        cx=(l+r)/2;x0,x1=P(cx)-29,P(cx)+29;y0,y1=P(183),P(200)
        # Background of the same original cell. The cursor's orange pixels lie outside this strip.
        bg=tuple(np.median(a[y0:y1+1,x0:x0+3,:].reshape(-1,3),axis=0).astype(int))
        d.rectangle((x0,y0,x1,y1),fill=bg)
        digital(d,f'{i:02}',cx,183,17,fill='#F54CDE' if i==8 else '#F5F5F5')
        allowed[y0:y1+1,x0:x1+1]=True
    b=np.array(out);diff=np.any(a!=b,axis=2)
    assert not (diff&~allowed).any()
    orange=(a[:,:,0]>150)&(a[:,:,1]>55)&(a[:,:,1]<205)&(a[:,:,2]<100)
    assert not (diff&orange).any()
    dest=ROOT/'out'/f'Zulu-LOOP-{n}-numeros-agrandis-candidat.png';out.save(dest)
    records.append({'source':file.name,'source_sha256':hashlib.sha256(file.read_bytes()).hexdigest(),'result':dest.name,'result_sha256':hashlib.sha256(dest.read_bytes()).hexdigest(),'changed_pixels':int(diff.sum()),'outside_mask':0})
    out.crop((0,260,1254,460)).save(ROOT/'out'/f'loop-{n}-retouche-upper.png')
(ROOT/'out'/'loop-numbering-check.json').write_text(json.dumps(records,indent=2))
print(records)
