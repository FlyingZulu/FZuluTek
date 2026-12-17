#!/usr/bin/env python3
"""Verify C native tile dump against the original PNG pixels."""
from PIL import Image,ImageChops
from pathlib import Path
import hashlib,json
r=Path(__file__).resolve().parent
a=r/'assets'
im=Image.open(r/'out/tiles.ppm').convert('RGB')
for i,name in enumerate(('Pedalboard','Tools','LFO','Labos')):
    x=8+i*58
    for y,pol in ((9,'blanc-sur-noir'),(71,'noir-sur-blanc')):
        original=Image.open(a/f'Zulu-{name}-mini-20px-{pol}.png').convert('RGB')
        actual=im.crop((x+5,y+3,x+25,y+23))
        assert ImageChops.difference(actual,original).getbbox() is None,(name,y)
    normal=im.crop((x,9,x+32,9+24))
    on=im.crop((x,40,x+32,40+24))
    diff=ImageChops.difference(normal,on)
    arrow=Image.open(a/'Zulu-No-Input-fleche-orange-32x24.png').convert('RGBA').getchannel('A')
    shifted=Image.new('L',(32,24))
    shifted.paste(arrow,(-2,0))
    assert all(not any(diff.getpixel((xx,yy))) or shifted.getpixel((xx,yy))>0 for yy in range(24) for xx in range(32))
font=(a/'Zulu-Hand-v06-candidate.json').read_bytes()
assert hashlib.sha1(b'blob '+str(len(font)).encode()+b'\0'+font).hexdigest()=='26820634113768d41a89631a204376878993b9eb'
manifest=json.loads((r/'manifest.json').read_text())
for name,digest in manifest['source_sha256'].items():
    assert hashlib.sha256((a/name).read_bytes()).hexdigest()==digest,name
assert hashlib.sha256((r/'zulu_ui_assets.h').read_bytes()).hexdigest()==manifest['asset_header_sha256']
print('PASS: 8 exact reference RGB565 miniatures (6 R03 + 2 Tools R05); 4 No Input tiles unchanged outside shifted arrow mask; font blob and asset hashes exact.')
