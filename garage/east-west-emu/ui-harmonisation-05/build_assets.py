#!/usr/bin/env python3
"""Deterministic native mask build. No change to source drawings.
Requires Pillow + Inkscape. Outputs a C asset header; no target decoder."""
import hashlib, json, math, subprocess, tempfile
from pathlib import Path
from PIL import Image, ImageChops
HERE=Path(__file__).resolve().parent
A=HERE/'assets'
FAMILIES=('Pedalboard','Tools','LFO','Labos')
SIZES=(9,12,16)
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def pack_nibbles(a):
    a=[(v*15+127)//255 for v in a]
    if len(a)%2: a.append(0)
    return bytes((a[i]<<4)|a[i+1] for i in range(0,len(a),2))
def cbytes(name, values, typ='uint8_t'):
    return f'static const {typ} {name}[] = {{\n'+''.join('  '+','.join(map(str,values[i:i+24]))+',\n' for i in range(0,len(values),24))+'};\n'
def rowbits(im):
    return [sum((int(im.getpixel((x,y))>127)<<(im.width-1-x)) for x in range(im.width)) for y in range(im.height)]
def png(name): return Image.open(A/name)
def inverted(a,b):
    return a.size==b.size and ImageChops.difference(ImageChops.invert(a.convert('L')),b.convert('L')).getbbox() is None
font=json.loads((A/'Zulu-Hand-v06-candidate.json').read_text())
glyphs=font['glyphs']; keys=list(glyphs)
assert sum(len(glyphs[c]) for c in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ')==94
assert len(glyphs)==29
original_counts={k:len(v) for k,v in glyphs.items()}
additions=json.loads((A/'Zulu-Hand-v07-ajouts-candidat.json').read_text())['additions']
a08=json.loads((A/'Zulu-Hand-v08-A-ajouts-candidat.json').read_text())['additions']
assert set(a08)=={'A'} and 'A' not in additions
additions.update(a08)
for key,variants in additions.items():
    glyphs[key]+=variants
r09=json.loads((A/'Zulu-Hand-v09-photos-candidat.json').read_text())
for key,indices in r09['retrait_candidats_non_valides'].items():
    for index in sorted(indices,reverse=True):
        assert index>=original_counts[key]
        del glyphs[key][index]
for key,variants in r09['additions'].items():
    glyphs[key]+=variants
r10=json.loads((A/'Zulu-Hand-v10-retouches-candidat.json').read_text())
for key,indices in r10['retired'].items():
    for index in sorted(indices,reverse=True):
        assert index>=original_counts[key]
        del glyphs[key][index]
for key,replacements in r10['replacements'].items():
    for index,variant in replacements.items():
        assert int(index)>=original_counts[key]
        glyphs[key][int(index)]=variant
for key,variants in r10['additions'].items():
    glyphs[key]+=variants
letter_count=sum(len(glyphs[c]) for c in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ')
# Original SVG pen geometry and transform from Garage review14. Fixed 1 px margins 
# avoid cropping optical excursions; scale/weight follow the donor, not a new typeface.
shapes=[]; entries=[]; pos=0
for h in SIZES:
    for neg in (0,1):
        for char in keys:
            for index,(w,d,retrace,ys,dy) in enumerate(glyphs[char]):
                step=max(1,round((w+1.6)*h/16*.83))
                width=max(2,math.ceil((w+1.6)*h/16*.83)+2)
                height=h+4
                x=(pos%32)*18+1; y=(pos//32)*22+2
                t=f'translate({x} {y+dy*h/16}) scale({h/16*.83} {h/16*ys})'
                if d: shapes.append(f'<path d="{d}" transform="{t}" fill="none" stroke="#fff" stroke-width="{2.04 if neg else 1.68}" stroke-linecap="round" stroke-linejoin="round"/>')
                if retrace: shapes.append(f'<path d="{retrace}" transform="{t} translate(.55 .16)" fill="none" stroke="#fff" stroke-width="{1.40 if neg else 1.25}" stroke-linecap="round" stroke-linejoin="round"/>')
                entries.append((x-1,y-2,width,height,step,char,index,h,neg))
                pos+=1
width=32*18; height=math.ceil(pos/32)*22
with tempfile.TemporaryDirectory() as tmp:
    f=Path(tmp)/'atlas.svg'; raster=Path(tmp)/'atlas.png'
    f.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">'+''.join(shapes)+'</svg>')
    subprocess.run(['inkscape',str(f),'--export-filename='+str(raster),'--export-area-page'],check=True,capture_output=True)
    mask=Image.open(raster).convert('RGBA').getchannel('A')
    assert mask.size==(width,height)
    packed=bytearray(); meta=[]
    for x,y,w,h,adv,char,index,size,neg in entries:
        crop=mask.crop((x,y,x+w,y+h)); data=pack_nibbles(list(crop.getdata()))
        if glyphs[char][index][1]: assert any(data),(char,index,size,neg)
        meta.append((len(packed),w,h,adv));packed+=data
    assert len(packed)<65536
out=['/* Generated; do not edit. Source v06 intact + appended v07 + v08 + v09 + v10 candidates + validated PNGs. */','#include <stdint.h>','typedef struct { uint16_t offset; uint8_t w,h,advance; } zu_glyph_asset;']
out.append(cbytes('zu_font_alpha',packed))
out.append('static const zu_glyph_asset zu_font_glyphs[] = {\n'+''.join(' {%d,%d,%d,%d},\n'%m for m in meta)+'};')
offsets=[]; starts=0
for k in keys:
    offsets.append(starts);starts+=len(glyphs[k])
out.append(cbytes('zu_font_offsets',offsets))
out.append(cbytes('zu_font_counts',[len(glyphs[k]) for k in keys]))
out.append('static const char zu_font_keys[] = '+json.dumps(''.join(keys),ensure_ascii=True)+';')
out.append(f'#define ZU_FONT_VARIANTS {starts}\n#define ZU_FONT_BYTES {len(packed)}')
for fam in FAMILIES:
    p=f'Zulu-{fam}-mini-20px-'
    im=png(p+'blanc-sur-noir.png').convert('L'); neg=png(p+'noir-sur-blanc.png').convert('L')
    assert im.size==(20,20) and inverted(im,neg)
    out.append(cbytes('zu_icon_'+fam.lower(),rowbits(im),'uint32_t'))
arrow=png('Zulu-No-Input-fleche-orange-32x24.png').convert('RGBA')
assert arrow.size==(32,24)
points=[]
for y in range(24):
    for x in range(32):
        r,g,b,a=arrow.getpixel((x,y))
        if a:
            assert x>=20,('arrow overlaps logo',x,y)
            points += [x,y,r,g,b,a]
out.append(cbytes('zu_arrow_points',points))
c=png('Zulu-Cassette-pleine-blanc-sur-noir.png').convert('L')
cn=png('Zulu-Cassette-pleine-noir-sur-blanc.png').convert('L')
assert inverted(c,cn)
# Raster candidate at 20x14, preserving original aspect and keeping both polarities exact.
# Original source is not overwritten.
c=c.resize((20,14),Image.Resampling.LANCZOS)
out.append(cbytes('zu_cassette_alpha',pack_nibbles(list(c.getdata()))))
(HERE/'zulu_ui_assets.h').write_text('\n'.join(out)+'\n')
manifest={'source':'FlyingZulu/FZuluTek at 7d53e2da42758ad689639126f26d897480fdf1cc; review13 Zulu-Hand-v06-candidate.json','font_letter_variants':letter_count,'v06_letter_variants':94,'additions_by_letter':{k:len(glyphs[k])-original_counts[k] for k in keys if len(glyphs[k])!=original_counts[k]},'r09_sources':r09['sources'],'r09_new_by_letter':{k:len(v) for k,v in r09['additions'].items()},'r09_retired_candidates':r09['retrait_candidats_non_valides'],'r10_changes':r10['notes'],'font_total_variants':starts,'font_native_sizes':SIZES,'font_weights':['positive','negative heavier'],'font_coverage_bytes':len(packed),'source_sha256':{p.name:sha(p) for p in sorted(A.iterdir()) if p.is_file()},'asset_header_sha256':sha(HERE/'zulu_ui_assets.h'),'no_input_on_white_rgb':[198,83,0],'kit_hint':'9x9 pan rim, handle and highlight; native 20 px; large master unchanged','status':'native candidate on host; screens and hardware not validated'}
(HERE/'manifest.json').write_text(json.dumps(manifest,indent=2,ensure_ascii=False)+'\n')
print(f'{starts} forms x {len(SIZES)} sizes x 2 weights; {len(packed)} bytes alpha; {len(points)//6} arrow pixels')
