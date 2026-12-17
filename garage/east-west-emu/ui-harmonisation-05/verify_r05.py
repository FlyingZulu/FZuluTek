"""Non-regression R04→R05. Only the requested raw shapes are changed."""
from pathlib import Path
from PIL import Image,ImageChops,ImageOps
import sys,re,json
r=Path(__file__).parent;p=Path(sys.argv[1])
a=Image.open(p/'out/tiles.ppm').convert('RGB');b=Image.open(r/'out/tiles.ppm').convert('RGB')
diff=ImageChops.difference(a,b)
allowed={(x,y) for yy in (9,40,71,102) for y in range(yy,yy+24) for x in range(66,98)}
assert all((x,y) in allowed for y in range(b.height) for x in range(b.width) if any(diff.getpixel((x,y))))
assert all(diff.crop((66,y,98,y+24)).getbbox() for y in (9,40,71,102))
for f in (p/'assets').iterdir():
 if 'Tools-mini' not in f.name and not f.name.startswith('Zulu-Tools-marteau-faucille-'):assert f.read_bytes()==(r/'assets'/f.name).read_bytes(),f.name
ma=Image.open(r/'out/Zulu-Tools-marteau-faucille-logo-blanc-sur-noir.png')
mb=Image.open(r/'out/Zulu-Tools-marteau-faucille-logo-noir-sur-blanc.png')
assert ImageChops.difference(ImageOps.invert(ma),mb).getbbox() is None
print('PASS: only 4 Tools tiles modified vs R04; all other existing assets byte-identical; exact inverse master')
def atlas(dir):
 h=(dir/'zulu_ui_assets.h').read_text()
 def arr(name):return list(map(int,re.findall(r'\d+',re.search(r'\b'+name+r'\[\] = \{(.*?)\};',h,re.S).group(1))))
 data=bytes(arr('zu_font_alpha'));counts=arr('zu_font_counts');offset=arr('zu_font_offsets')
 keys=json.loads(re.search(r'zu_font_keys\[\] = (.*?);',h).group(1))
 m=arr('zu_font_glyphs');meta=[m[i:i+4] for i in range(0,len(m),4)]
 def glyph(c,i,v):
  k=keys.index(c);off,w,hh,adv=meta[i*sum(counts)+offset[k]+v];return (w,hh,adv,data[off:off+(w*hh+1)//2])
 return keys,counts,glyph
ka,ca,ga=atlas(p);kb,cb,gb=atlas(r);assert ka==kb
changes=json.loads((r/'assets/Zulu-Hand-v10-retouches-candidat.json').read_text())
removed=changes['retired'];rep=changes['replacements'];adds=changes['additions'];preserved=0
for c,n,m in zip(ka,ca,cb):
 keep=[j for j in range(n) if j not in removed.get(c,[])]
 assert m==len(keep)+len(adds.get(c,[])),c
 for j,old in enumerate(keep):
  if str(j) in rep.get(c,{}):
   assert ga(c,4,old)!=gb(c,4,j)
  else:
   preserved+=1
   for i in range(6):assert ga(c,i,old)==gb(c,i,j),(c,i,old)
assert preserved==129
def bottom(g):
 w,h,adv,data=g
 return max(y for y in range(h) for x in range(w) if ((data[(y*w+x)//2]&15) if (y*w+x)%2 else (data[(y*w+x)//2]>>4))>=7)
old_w=bottom(ga('W',4,4));new_w=bottom(gb('W',4,4));others=[bottom(gb('W',4,k)) for k in range(4)]
assert new_w>old_w and new_w>=min(others)-1
print(f'PASS: {preserved} retained glyphs exact in all 6 size/polarity combinations; A #6 retired, R #6 and W #5 replaced, D #6 added; W bottom row {old_w} -> {new_w}, other W {others}.')
