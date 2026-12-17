from pathlib import Path
from PIL import Image,ImageDraw,ImageFont,ImageOps
import sys,subprocess,tempfile
r=Path(__file__).parent;o=r/'out';p=r/'planches';p.mkdir(exist_ok=True)
src=Path(sys.argv[1])
def font(n,b=False):return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans'+('-Bold' if b else '')+'.ttf',n)
def text(d,xy,s,n=20,fg='#ECECEC',b=False,anchor=None):d.text(xy,s,font=font(n,b),fill=fg,anchor=anchor)
def center(im,a,x,y):im.paste(a,(x-a.width//2,y-a.height//2))
def pix(a,k):return a.resize((a.width*k,a.height*k),Image.Resampling.NEAREST)
def fit(a,sz):a=a.copy();a.thumbnail(sz,Image.Resampling.LANCZOS);return a
# Tools master and native render, never fake a device UI.
im=Image.new('RGB',(960,760),'#181818');d=ImageDraw.Draw(im)
text(d,(24,16),'TOOLS · marteau et faucille',31,b=True);text(d,(24,58),'Même dessin maître et miniature 20 × 20 px',20,fg='#C2C2C2')
for j,pol in enumerate(['noir-sur-blanc','blanc-sur-noir']):
  x=24+j*468;bg='white' if not j else 'black';fg='black' if not j else 'white'
  d.rectangle((x,100,x+443,382),fill=bg)
  m=Image.open(o/f'Zulu-Tools-marteau-faucille-logo-{pol}.png').convert('RGB');center(im,fit(m,(244,244)),x+133,241)
  n=Image.open(r/'assets'/f'Zulu-Tools-mini-20px-{pol}.png').convert('RGB');center(im,pix(n,6),x+340,221);center(im,n,x+340,317)
  text(d,(x+340,350),'20 px',17,fg=fg,anchor='mm')
text(d,(24,403),'Les quatre familles · No Input',24,b=True)
t=Image.open(o/'tiles.ppm').convert('RGB')
for j,yy in enumerate([40,102]):
  y=444+j*111
  for i,name in enumerate(['Pedalboard','Tools','LFO','Labos']):
    x=8+58*i;cx=125+230*i
    tile=t.crop((x,yy,x+32,yy+24));center(im,pix(tile,3),cx,y+40);center(im,tile,cx+83,y+41)
    if not j:text(d,(cx,y+90),name,19,anchor='mm')
text(d,(24,708),'Le tournevis disparaît des deux tailles ; la flèche reste identique.',18,fg='#BDBDBD')
im.save(p/'Zulu-EW-R04-Tools-marteau-faucille.png')
# Source photo crops vs native allographs.
photo=Image.open(src/'1796145072109-01(2).webp')
spec=Image.open(o/'revue-photos-16.ppm').convert('RGB'); small=Image.open(o/'revue-photos-9.ppm').convert('RGB')
rows=[('A',5,2,[((0,515,130,625),'MIRAGE'),((1090,220,1280,287),'CASCADE')]),
 ('M',7,2,[((330,510,492,607),'MIX'),((1115,520,1275,618),'MIX')]),
 ('N',7,2,[((730,229,889,317),'TUNE'),((927,512,1090,656),'RESOLUTION')]),
 ('T',6,2,[((730,229,889,317),'TUNE'),((920,402,1103,485),'FILTER')]),
 ('R',4,2,[((169,116,331,190),'CRUSH'),((735,536,841,614),'DRY')]),
 ('D',4,1,[((1284,420,1500,485),'SPREAD')]),
 ('W',4,1,[((1300,520,1520,655),'LOW')]),
 ('S',4,1,[((1300,520,1520,655),'PASS')])]
im=Image.new('RGB',(1100,1320),'#181818');d=ImageDraw.Draw(im)
text(d,(24,12),'Zulu Hand · retour à ton écriture manuscrite',29,b=True)
text(d,(24,51),'Extraits de ta feuille d’effets à gauche ; variantes natives à droite.',19,fg='#C2C2C2')
text(d,(24,82),'Orange : nouveaux tracés. Le A bouclé au sommet et le dernier T sont écartés.',19,fg='#C2C2C2')
for row,(c,old,new,refs) in enumerate(rows):
  y=120+123*row
  d.rectangle((16,y,1084,y+115),fill='#242424')
  text(d,(22,y+14),c,25,b=True)
  for j,(box,name) in enumerate(refs):
    cx=126+j*143; part=fit(photo.crop(box),(132,77));center(im,part,cx,y+53)
    text(d,(cx,y+100),name,13,anchor='mm',fg='#C5C5C5')
  yy=8+28*row
  for k in range(old+new):
    x=6+25*k
    glyph=spec.crop((x-2,yy-3,x+18,yy+20)); x2=375+80*k
    center(im,pix(glyph,3),x2,y+39); tiny=small.crop((x-2,yy-3,x+14,yy+13));center(im,tiny,x2,y+85)
    if k>=old:text(d,(x2,y+105),'+',15,fg='#FFB33F',anchor='mm',b=True)
# Optional special A; not activated in alphabet.
with tempfile.TemporaryDirectory() as td:
  f=Path(td)/'a.png';subprocess.run(['inkscape',str(r/'assets/Zulu-Hand-A-anarchie-proposition.svg'),'--export-filename='+str(f),'--export-width=160','--export-height=160'],check=True,capture_output=True)
  mask=Image.open(f).convert('RGBA').getchannel('A')
  big=mask.resize((100,100));mini=mask.resize((16,16));d.rectangle((20,1116,1080,1298),fill='#101010')
  center(im,big.convert('RGB'),100,1200);center(im,pix(mini,4).convert('RGB'),220,1197);center(im,mini.convert('RGB'),280,1197)
  text(d,(328,1145),'A cerclé · proposition rare, hors alphabet actif',23,b=True)
  text(d,(328,1181),'Seulement dans les grands textes ; variation stable par libellé.',18,fg='#C2C2C2')
  text(d,(328,1210),'Jamais sur les valeurs ni les pictogrammes d’état.',18,fg='#C2C2C2')
  text(d,(328,1241),'À valider avant d’autoriser le tirage aléatoire.',18,fg='#FFB33F')
im.save(p/'Zulu-EW-R04-lettres-manuscrites.png')
