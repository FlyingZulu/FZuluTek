"""Generate native pattern tiles from R19 vector catalogue and R18 Tools reference.
Usage: python build_assets.py /path/catalogue.html /path/tools-racks.png
Requires Node, Inkscape, Pillow. No source artwork altered."""
import sys, subprocess, json, tempfile, pathlib
from PIL import Image
src,tools=map(pathlib.Path,sys.argv[1:3])
js=src.read_text().split('<script>',1)[1]
js=js[:js.index('const letters=')]
js+='\nconsole.log(JSON.stringify({bank,shapes}));'
data=json.loads(subprocess.check_output(['node','-e',js]))
def rgb565(c):
 r,g,b=c
 return (r>>3)<<11 | (g>>2)<<5 | b>>3
def row(im):
 return '{'+','.join('0x%04x'%rgb565(c) for c in im.getdata())+'}'
def color(c): return '0x%04x'%rgb565(tuple(bytes.fromhex(c)))
out=['/* Generated from R19 SVG motifs and R18 metal racks. No controls or static LCD. */',
     'static const uint16_t pb_palette[24]={'+','.join(color(p[2]) for p in data['bank'])+'};',
     'static const char *const pb_names[24]={'+','.join(json.dumps(p[1].replace('È','E'),ensure_ascii=True) for p in data['bank'])+'};',
     'static const uint16_t pb_tile[24][20*20]={']
with tempfile.TemporaryDirectory() as d:
 d=pathlib.Path(d)
 for p in data['bank']:
  pat=p[4];tf='rotate(-28) scale(.85)' if pat=='zebre' else 'scale(.7142857143)'
  svg=f'<svg xmlns="http://www.w3.org/2000/svg" width="20" height="20" viewBox="0 0 20 20"><defs><pattern id="p" width="28" height="28" patternUnits="userSpaceOnUse" patternTransform="{tf}"><g color="#{p[3]}" fill="#{p[3]}">{data["shapes"][pat]}</g></pattern></defs><rect width="20" height="20" fill="#050505"/><rect width="20" height="20" fill="url(#p)"/></svg>'
  (d/'tile.svg').write_text(svg)
  subprocess.run(['inkscape',str(d/'tile.svg'),'--export-filename='+str(d/'tile.png')],check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
  out.append(row(Image.open(d/'tile.png').convert('RGB'))+',')
  if pat=='zebre':
   full=svg.replace('width="20" height="20"','width="240" height="160"').replace('viewBox="0 0 20 20"','viewBox="0 0 240 160"')
   (d/'zebra.svg').write_text(full)
   subprocess.run(['inkscape',str(d/'zebra.svg'),'--export-filename='+str(d/'zebra.png')],check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
   pix=list(Image.open(d/'zebra.png').convert('RGB').getdata())
   ink=tuple(bytes.fromhex(p[3]))
   bits=[sum((1<<j) if pix[i+j][0]>(ink[0]+5)//2 else 0 for j in range(8)) for i in range(0,len(pix),8)]
   zebra='static const uint8_t pb_zebra_bits[4800]={'+','.join(str(v) for v in bits)+'};\nstatic const uint16_t pb_zebra_ink='+color(p[3])+';'
out.append('};');out.append(zebra)
# 3 square panels, exact R18 source. Sample clean strips without controls and labels.
im=Image.open(tools).convert('RGB'); pw=im.width//3
out.append('static const uint16_t tools_palette[9]={')
colors=[];tiles=[]
for rack in range(3):
 pane=im.crop((rack*pw,0,(rack+1)*pw,im.height)).resize((240,240),Image.Resampling.LANCZOS)
 for j in range(3):
  x=5+j*77
  colors.append('0x%04x'%rgb565(pane.getpixel((x+12,77))))
  # side strip within metal face away from the graphs, knobs, labels, and dot
  strip=pane.crop((x+1,133,x+4,221)).resize((8,32),Image.Resampling.BILINEAR)
  tiles.append(row(strip))
out.append(','.join(colors)+'};')
out.append('static const uint16_t tools_tile[9][8*32]={'+',\n'.join(tiles)+'};')
pathlib.Path(__file__).with_name('fx_assets.h').write_text('\n'.join(out)+'\n')
