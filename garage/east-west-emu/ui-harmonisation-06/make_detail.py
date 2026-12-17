"""Generate large Tools master only. R05 paths and native tiles are immutable."""
from pathlib import Path
import argparse, hashlib, subprocess, tempfile, json
from xml.etree import ElementTree as ET
from PIL import Image, ImageOps, ImageDraw, ImageFont
import numpy as np
from scipy.ndimage import distance_transform_edt
r=Path(__file__).resolve().parent
ap=argparse.ArgumentParser()
ap.add_argument('--r05',type=Path,default=r.parent/'ui-harmonisation-r05')
prev=ap.parse_args().r05
a=r/'assets';o=r/'out';p=r/'planches'
o.mkdir(exist_ok=True);p.mkdir(exist_ok=True)
original=prev/'assets/Zulu-Tools-marteau-faucille-candidat.svg'
silhouette=a/'Zulu-Tools-marteau-faucille-R05-silhouette.svg'
detail=a/'Zulu-Tools-marteau-faucille-R06-detail.svg'
assert original.read_bytes()==silhouette.read_bytes()
ns={'s':'http://www.w3.org/2000/svg'}
orig_paths=[e.get('d') for e in ET.parse(silhouette).findall('.//s:path',ns)]
new_paths=[e.get('d') for e in ET.parse(detail).findall(".//s:g[@id='silhouette']/s:path",ns)]
assert orig_paths==new_paths and len(new_paths)==4
def raster(svg):
    with tempfile.TemporaryDirectory() as td:
        png=Path(td)/'render.png'
        subprocess.run(['inkscape',str(svg),'--export-filename='+str(png),'--export-width=600','--export-height=600'],check=True,capture_output=True)
        return Image.open(png).convert('RGBA').getchannel('A')
b=raster(silhouette); d=raster(detail)
ba=np.array(b); da=np.array(d)
changed=ba != da
assert changed.any() and (da<=ba).all()
assert b.getbbox()==d.getbbox()
distance=distance_transform_edt(ba==255)
assert distance[changed].min()>=3
# Keep miniature files byte-identical to R05 manifests. Never derive them from R06.
manifest=json.loads((prev/'manifest.json').read_text())
minis={}
for key in ('blanc-sur-noir','noir-sur-blanc'):
    name=f'Zulu-Tools-mini-20px-{key}.png'
    src=prev/'assets'/name
    assert hashlib.sha256(src.read_bytes()).hexdigest()==manifest['source_sha256'][name]
    minis[key]=Image.open(src).convert('L')
    assert minis[key].size==(20,20)
assert (np.array(minis['blanc-sur-noir'])+np.array(minis['noir-sur-blanc']).astype(int)==255).all()
d.save(o/'Zulu-Tools-marteau-faucille-R06-detail-blanc-sur-noir.png')
ImageOps.invert(d).save(o/'Zulu-Tools-marteau-faucille-R06-detail-noir-sur-blanc.png')
assert (np.array(d)+np.array(ImageOps.invert(d)).astype(int)==255).all()
# Mobile-friendly comparison, same logo scale and native miniature.
I=Image.new('RGB',(960,1130),'#e9e9e9'); draw=ImageDraw.Draw(I)
reg='/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'; bold='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
def label(x,y,t,fill='#202020',size=26,weight=False,anchor='lm'):
    draw.text((x,y),t,font=ImageFont.truetype(bold if weight else reg,size),fill=fill,anchor=anchor)
label(40,52,'TOOLS',size=38,weight=True)
label(920,52,'Grand logo détaillé',size=24,anchor='rm')
for y,neg in [(110,False),(525,True)]:
    bg='black' if neg else 'white'; fg='white' if neg else 'black'
    draw.rectangle((30,y,930,y+394),fill=bg)
    for x,mask,txt in [(255,b,'Silhouette validée'),(705,d,'Proposition détaillée')]:
        im=mask if neg else ImageOps.invert(mask)
        I.paste(im.convert('RGB').resize((315,315),Image.Resampling.LANCZOS),(x-157,y+15))
        label(x,y+358,txt,fg,size=24,weight=(mask is d),anchor='mm')
    draw.line((480,y+35,480,y+360),fill='#777777',width=1)
label(40,956,'Miniature inchangée — 20 × 20 px',size=25,weight=True)
for x,key,bg in [(55,'noir-sur-blanc','white'),(500,'blanc-sur-noir','black')]:
    draw.rectangle((x,989,x+405,1103),fill=bg)
    tile=minis[key].convert('RGB')
    I.paste(tile,(x+52,1036)); I.paste(tile.resize((80,80),Image.Resampling.NEAREST),(x+270,1006))
    label(x+90,1046,'20 px', 'black' if bg=='white' else 'white',size=21)
    label(x+259,1046,'×4', 'black' if bg=='white' else 'white',size=21,anchor='rm')
I.save(p/'Zulu-EW-R06-Tools-grand-logo-detail.png')
print(f'OK SVG: 4 paths strictly identical; {changed.sum()} internal pixels modified; nearest changed pixel {distance[changed].min():.2f}px from contour; exact inversion; 20px mini hashes identical to R05.')
