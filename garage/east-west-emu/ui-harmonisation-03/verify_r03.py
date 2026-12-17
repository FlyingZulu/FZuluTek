"""Non-regression R02 -> R03. Run with path to the exact parent candidate."""
from pathlib import Path
from PIL import Image,ImageChops
import sys,re,json
r=Path(__file__).parent; p=Path(sys.argv[1])
def same(a,b):return ImageChops.difference(Image.open(a).convert('RGB'),Image.open(b).convert('RGB')).getbbox() is None
a=Image.open(p/'out/tiles.ppm').convert('RGB');b=Image.open(r/'out/tiles.ppm').convert('RGB')
arrow=Image.open(r/'assets/Zulu-No-Input-fleche-orange-32x24.png').getchannel('A')
allowed=set()
for k in range(4):
 x=8+58*k
 allowed|={(x+i-2,102+j) for j in range(24) for i in range(32) if arrow.getpixel((i,j))}
diff=ImageChops.difference(a,b)
assert all((x,y) in allowed for y in range(b.height) for x in range(b.width) if any(diff.getpixel((x,y))))
assert all(diff.crop((8+58*k,102,40+58*k,126)).getbbox() for k in range(4))
# Use RGB565 quantified full-coverage core contrast, not an accessibility claim at mini size.
def lin(c):return c/12.92 if c<=.04045 else ((c+.055)/1.055)**2.4
def ratio(rgb):
 l=sum(k*lin(x/255) for k,x in zip((.2126,.7152,.0722),rgb))
 return 1.05/(l+.05)
def rgb565(r,g,b):
 vals=[(x*n+127)//255 for x,n in zip((r,g,b),(31,63,31))]
 return tuple(round(x*255/n) for x,n in zip(vals,(31,63,31)))
assert ratio(rgb565(198,83,0))>ratio(rgb565(255,179,63))
print('PASS: every R02 C tile identical except active white No Input arrow masks; RGB565 core white contrast %.2f -> %.2f'%(ratio(rgb565(255,179,63)),ratio(rgb565(198,83,0))))
# Existing PNGs unchanged except both KIT miniatures.
for f in (p/'assets').iterdir():
 if 'KIT-mini' not in f.name:assert f.read_bytes()==(r/'assets'/f.name).read_bytes(),f.name
def atlas(dir):
 h=(dir/'zulu_ui_assets.h').read_text()
 def arr(name):
  return list(map(int,re.findall(r'\d+',re.search(r'\b'+name+r'\[\] = \{(.*?)\};',h,re.S).group(1))))
 data=bytes(arr('zu_font_alpha'));counts=arr('zu_font_counts');offset=arr('zu_font_offsets')
 keys=json.loads(re.search(r'zu_font_keys\[\] = (.*?);',h).group(1))
 meta=arr('zu_font_glyphs');meta=[meta[i:i+4] for i in range(0,len(meta),4)]
 def glyph(c,i,variant):
  k=keys.index(c);off,w,hh,adv=meta[i*sum(counts)+offset[k]+variant]
  return (w,hh,adv,data[off:off+(w*hh+1)//2])
 return keys,counts,glyph
ka,ca,ga=atlas(p);kb,cb,gb=atlas(r)
assert ka==kb
for c,n,m in zip(ka,ca,cb):
 assert m==n+(2 if c=='A' else 0)
 for i in range(6):
  for j in range(n):
   assert ga(c,i,j)==gb(c,i,j),(c,i,j)
print('PASS: all %d previous glyphs pixel-identical for all six size/polarity combinations; 2 A candidates only.'%sum(ca))
