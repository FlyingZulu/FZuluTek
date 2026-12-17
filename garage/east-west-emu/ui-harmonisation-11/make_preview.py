"""Native Tools miniature derived solely from R11 candidate. Isolated R05 host bench."""
from pathlib import Path
import argparse, re, shutil, hashlib, subprocess
from PIL import Image,ImageOps,ImageChops,ImageDraw,ImageFont
r=Path(__file__).resolve().parent
ap=argparse.ArgumentParser()
ap.add_argument('--r05',type=Path,default=r.parent/'ui-harmonisation-r05')
ap.add_argument('--r09',type=Path,default=r)
args=ap.parse_args(); prev=args.r05; master=args.r09
a=r/'assets';o=r/'out';a.mkdir(exist_ok=True);o.mkdir(exist_ok=True)
svg=master/'assets/Zulu-Tools-R11-marteau-mecanicien-faucille.svg'
render=o/'master-render.png'
subprocess.run(['inkscape',str(svg),'--export-filename='+str(render),'--export-width=600','--export-height=600','--export-background=white','--export-background-opacity=1'],check=True,capture_output=True)
positive=Image.open(render).convert('L')
ref=master/'out/Zulu-Tools-R11-logo-noir-sur-blanc.png'
if ref.exists(): assert positive.tobytes()==Image.open(ref).convert('L').tobytes()
sha=lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
print('R11 candidate source sha256:',sha(svg))
mask=ImageOps.invert(positive)
crop=mask.crop(mask.point(lambda x:255 if x>=128 else 0).getbbox())
w,h=round(crop.width*20/crop.height),20
# Hand-hinted candidate from the R11 silhouette; keep 20 px and binary LCD format.
rowspec=(r/'mini_rows.txt').read_text().splitlines()
assert len(rowspec)==20 and all(len(row)==20 and set(row)<=set('.#') for row in rowspec)
mini=Image.new('L',(20,20));mini.putdata([255 if c=='#' else 0 for row in rowspec for c in row])
# Alternative grayscale preview only; not written into the renderer.
coverage=Image.new('L',(20,20));coverage.paste(crop.resize((w,h),Image.Resampling.LANCZOS),((20-w)//2,0))
smooth=coverage.point(lambda x: round(max(0,min(255,(x-13)*1.12))/17)*17)
for pol,img in [('blanc-sur-noir',smooth),('noir-sur-blanc',ImageOps.invert(smooth))]:
    img.save(a/f'Zulu-Tools-R11-mini-lissee-20px-{pol}.png')
for pol,im in [('blanc-sur-noir',mini),('noir-sur-blanc',ImageOps.invert(mini))]:
    im.save(a/f'Zulu-Tools-R11-mini-20px-{pol}.png')
assert set(mini.getdata())=={0,255}
assert ImageOps.invert(mini).tobytes()==Image.open(a/'Zulu-Tools-R11-mini-20px-noir-sur-blanc.png').tobytes()
# Make a temporary test copy of validated R05 renderer. Change only the 20 Tools bit rows.
bench=o/'bench';bench.mkdir(exist_ok=True);(bench/'out').mkdir(exist_ok=True)
for f in ['zulu_ui_common.c','zulu_ui_common.h','test_common.c','run.sh']:
    shutil.copyfile(prev/f,bench/f)
original=(prev/'zulu_ui_assets.h').read_text()
rows=[sum((int(mini.getpixel((x,y))>127)<<(19-x)) for x in range(20)) for y in range(20)]
new,n=re.subn(r'(static const uint32_t zu_icon_tools\[\] = \{).*?(\};)',lambda m:m.group(1)+'\n  '+','.join(map(str,rows))+',\n'+m.group(2),original,flags=re.S)
assert n==1 and new!=original
assert re.sub(r'(static const uint32_t zu_icon_tools\[\] = \{).*?(\};)',r'\1\2',new,flags=re.S)==re.sub(r'(static const uint32_t zu_icon_tools\[\] = \{).*?(\};)',r'\1\2',original,flags=re.S)
(bench/'zulu_ui_assets.h').write_text(new)
subprocess.run(['sh','run.sh'],cwd=bench,check=True)
before=Image.open(prev/'out/tiles.ppm').convert('RGB'); after=Image.open(bench/'out/tiles.ppm').convert('RGB')
delta=ImageChops.difference(before,after)
allowed={(x,y) for yy in (9,40,71,102) for y in range(yy,yy+24) for x in range(66,98)}
assert all((x,y) in allowed for y in range(after.height) for x in range(after.width) if any(delta.getpixel((x,y))))
assert all(delta.crop((66,y,98,y+24)).getbbox() for y in (9,40,71,102))
for y,im in [(9,mini),(71,ImageOps.invert(mini))]:
    assert after.crop((71,y+3,91,y+23)).convert('L').tobytes()==im.tobytes()
arrow=Image.open(prev/'assets/Zulu-No-Input-fleche-orange-32x24.png').convert('RGBA').getchannel('A')
ar=Image.new('L',(32,24));ar.paste(arrow,(-2,0))
for y in (9,71):
    diff=ImageChops.difference(after.crop((66,y,98,y+24)),after.crop((66,y+31,98,y+55)))
    assert all(not any(diff.getpixel((x,j))) or ar.getpixel((x,j)) for j in range(24) for x in range(32))
for pol,y in [('blanc-sur-noir',40),('noir-sur-blanc',102)]:
    after.crop((66,y,98,y+24)).save(a/f'Zulu-Tools-R11-mini-No-Input-32x24-{pol}.png')
print('PASS: R11 rendered, binary 20px inverses, unchanged R05 C and all other array bytes; only four Tools tiles modified; arrow untouched.')
# Native, not enlarged in the actual size sample. Comparison with R10 and lissée.
sheet=Image.new('RGB',(960,970),'#e9e9e9');d=ImageDraw.Draw(sheet)
reg='/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf';bold='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
def label(x,y,t,col='#181818',size=24,b=False,anchor='lm'):
    d.text((x,y),t,fill=col,font=ImageFont.truetype(bold if b else reg,size),anchor=anchor)
label(35,47,'TOOLS',size=38,b=True);label(925,47,'Manches alignés',size=24,anchor='rm')
for x,bg,fg,large in [(30,'white','black',positive),(490,'black','white',mask)]:
    d.rectangle((x,96,x+440,502),fill=bg)
    sheet.paste(large.convert('RGB').resize((365,365),Image.Resampling.LANCZOS),(x+37,111))
    # Baseline visually explicit, outside master pixels; actual source remains untouched.
    label(x+220,488,'Grand format',fg,19,anchor='mm')
label(35,538,'Miniatures — 20 × 20 px',size=27,b=True)
for x,bg,fg,base,sf,y0 in [(30,'white','black',ImageOps.invert(mini),ImageOps.invert(smooth),71),(490,'black','white',mini,smooth,9)]:
    d.rectangle((x,565,x+440,835),fill=bg)
    for j,(im,txt) in enumerate([(base,'Pixels nets'),(sf,'Lissée')]):
        cx=x+110+j*220
        sheet.paste(im.convert('RGB').resize((120,120),Image.Resampling.NEAREST),(cx-60,584))
        sheet.paste(im.convert('RGB'),(cx-10,720));label(cx,760,txt,fg,21,anchor='mm')
    label(x+220,807,'Taille réelle au-dessous',fg,18,anchor='mm')
label(35,861,'No Input — pixels nets',size=24,b=True)
for x,bg,y in [(30,'white',102),(490,'black',40)]:
    d.rectangle((x,888,x+440,953),fill=bg)
    t=after.crop((66,y,98,y+24))
    sheet.paste(t.resize((64,48),Image.Resampling.NEAREST),(x+150,895));sheet.paste(t,(x+235,907))
sheet.save(o/'Zulu-EW-R11-Tools-alignement-miniatures.png')
