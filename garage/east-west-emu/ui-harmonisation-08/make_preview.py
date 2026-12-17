from pathlib import Path
from PIL import Image,ImageOps,ImageDraw,ImageFont
import json, hashlib, subprocess
r=Path(__file__).parent
a=r/'assets';o=r/'out';o.mkdir(exist_ok=True)
prev=r.parent/'ui-harmonisation-r05'
if not prev.exists(): prev=r.parent/'ui-harmonisation-05'
positive=o/'Zulu-Tools-R08-marteau-mecanicien-faucille-noir-sur-blanc.png'
negative=o/'Zulu-Tools-R08-marteau-mecanicien-faucille-blanc-sur-noir.png'
subprocess.run(['inkscape',str(a/'Zulu-Tools-R08-marteau-mecanicien-faucille.svg'),'--export-filename='+str(positive),'--export-width=600','--export-height=600','--export-background=white','--export-background-opacity=1'],check=True,capture_output=True)
im=Image.open(positive).convert('L');im.save(positive)
inv=ImageOps.invert(im);inv.save(negative)
assert ImageOps.invert(inv).tobytes()==im.tobytes()
manifest=json.loads((prev/'manifest.json').read_text())
minis=[]
for variant in ['noir-sur-blanc','blanc-sur-noir']:
    n=f'Zulu-Tools-mini-20px-{variant}.png'
    p=prev/'assets'/n
    assert hashlib.sha256(p.read_bytes()).hexdigest()==manifest['source_sha256'][n]
    minis.append(Image.open(p).convert('L'))
assert ImageOps.invert(minis[0]).tobytes()==minis[1].tobytes()
# Exact visual preview, pure white and black backing; no artificial texture.
sheet=Image.new('RGB',(960,760),'#e9e9e9')
draw=ImageDraw.Draw(sheet)
reg='/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf';bold='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
def label(x,y,t,col='#181818',size=24,b=False,anchor='lm'):
    draw.text((x,y),t,fill=col,font=ImageFont.truetype(bold if b else reg,size),anchor=anchor)
label(35,47,'TOOLS',size=38,b=True)
label(925,47,'Marteau de mécanicien + faucille',size=24,anchor='rm')
for x,img,background,foreground,t in [(30,im,'white','black','Normal'),(490,inv,'black','white','Négatif')]:
    draw.rectangle((x,96,x+440,590),fill=background)
    sheet.paste(img.convert('RGB').resize((420,420),Image.Resampling.LANCZOS),(x+10,105))
    label(x+220,557,t,foreground,size=24,anchor='mm')
label(35,628,'Miniature de référence — inchangée',b=True,size=25)
for x,tile,bg,fg in [(30,minis[0],'white','black'),(490,minis[1],'black','white')]:
    draw.rectangle((x,655,x+440,735),fill=bg)
    sheet.paste(tile.convert('RGB'),(x+34,685))
    label(x+70,695,'20 × 20 px',fg,21)
    sheet.paste(tile.convert('RGB').resize((60,60),Image.Resampling.NEAREST),(x+326,665))
sheet.save(o/'Zulu-EW-R08-Tools-marteau-mecanicien-faucille.png')
print('OK : paire 600 × 600 inversée exactement ; miniatures R05 20 × 20 inchangées (SHA-256 manifeste), marteau agrandi et prolongé, deux rainures sur le manche de la faucille.')
