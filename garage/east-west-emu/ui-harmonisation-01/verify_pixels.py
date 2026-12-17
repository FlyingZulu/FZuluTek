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
        actual=im.crop((x,y+4,x+20,y+24))
        assert ImageChops.difference(actual,original).getbbox() is None,(name,y)
    assert ImageChops.difference(im.crop((x,13,x+20,33)),im.crop((x,44,x+20,64))).getbbox() is None
font=(a/'Zulu-Hand-v06-candidate.json').read_bytes()
assert hashlib.sha1(b'blob '+str(len(font)).encode()+b'\0'+font).hexdigest()=='26820634113768d41a89631a204376878993b9eb'
manifest=json.loads((r/'manifest.json').read_text())
for name,digest in manifest['source_sha256'].items():
    assert hashlib.sha256((a/name).read_bytes()).hexdigest()==digest,name
assert hashlib.sha256((r/'zulu_ui_assets.h').read_bytes()).hexdigest()==manifest['asset_header_sha256']
print('PASS: 8 exact original RGB565 miniatures; 4 No Input icon areas unchanged; font blob and asset hashes exact.')
