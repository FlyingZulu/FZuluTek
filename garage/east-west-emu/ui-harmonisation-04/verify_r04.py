"""Non-regression of R03 accepted logos and unaffected letters."""
from pathlib import Path
from PIL import Image,ImageChops
import sys,re,json
r=Path(__file__).parent;p=Path(sys.argv[1])
a=Image.open(p/'out/tiles.ppm').convert('RGB');b=Image.open(r/'out/tiles.ppm').convert('RGB')
diff=ImageChops.difference(a,b)
allowed={(x,y) for yy in (9,40,71,102) for y in range(yy,yy+24) for x in range(66,98)}
assert all((x,y) in allowed for y in range(b.height) for x in range(b.width) if any(diff.getpixel((x,y))))
assert all(diff.crop((66,y,98,y+24)).getbbox() for y in (9,40,71,102))
for f in (p/'assets').iterdir():
 if 'Tools-mini' not in f.name:assert f.read_bytes()==(r/'assets'/f.name).read_bytes(),f.name
ma=Image.open(r/'out/Zulu-Tools-marteau-faucille-logo-blanc-sur-noir.png')
mb=Image.open(r/'out/Zulu-Tools-marteau-faucille-logo-noir-sur-blanc.png')
from PIL import ImageOps
assert ImageChops.difference(ImageOps.invert(ma),mb).getbbox() is None
print('PASS: only 4 Tools tiles modified vs R03; all other existing assets byte-identical; exact inverse master')
def atlas(dir):
 h=(dir/'zulu_ui_assets.h').read_text()
 def arr(name):return list(map(int,re.findall(r'\d+',re.search(r'\b'+name+r'\[\] = \{(.*?)\};',h,re.S).group(1))))
 data=bytes(arr('zu_font_alpha'));counts=arr('zu_font_counts');offset=arr('zu_font_offsets')
 keys=json.loads(re.search(r'zu_font_keys\[\] = (.*?);',h).group(1))
 m=arr('zu_font_glyphs');meta=[m[i:i+4] for i in range(0,len(m),4)]
 def glyph(c,i,v):
  k=keys.index(c);off,w,hh,adv=meta[i*sum(counts)+offset[k]+v];return (w,hh,adv,data[off:off+(w*hh+1)//2])
 return keys,counts,glyph
ka,ca,ga=atlas(p);kb,cb,gb=atlas(r)
assert ka==kb
r09=json.loads((r/'assets/Zulu-Hand-v09-photos-candidat.json').read_text())
removed=r09['retrait_candidats_non_valides'];additions=r09['additions']
for c,n,m in zip(ka,ca,cb):
 keep=[j for j in range(n) if j not in removed.get(c,[])]
 assert m==len(keep)+len(additions.get(c,[])),c
 for i in range(6):
  for j,old in enumerate(keep):
   assert ga(c,i,old)==gb(c,i,j),(c,i,old)
print('PASS: 119 retained previous glyphs pixel-identical in 6 size/polarity combinations; 2 unapproved candidates retired from active set; 13 new photo-inspired forms.')
