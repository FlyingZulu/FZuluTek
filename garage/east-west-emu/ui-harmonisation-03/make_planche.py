from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import sys
r=Path(__file__).parent;p=Path(sys.argv[1]);o=r/'out'
def font(px,bold=False):return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans'+('-Bold' if bold else '')+'.ttf',px)
def txt(d,xy,s,size=21,fg='#ECECEC',b=False,anchor=None):d.text(xy,s,font=font(size,b),fill=fg,anchor=anchor)
def pix(im,k):return im.resize((im.width*k,im.height*k),Image.Resampling.NEAREST)
def center(dst,im,x,y):dst.paste(im,(x-im.width//2,y-im.height//2))
def mini(dir,n,pol):return Image.open(dir/'assets'/f'Zulu-{n}-mini-20px-{pol}.png').convert('RGB')
im=Image.new('RGB',(960,1080),'#171717');d=ImageDraw.Draw(im)
txt(d,(24,14),'EAST/WEST — trois retouches ciblées',29,b=True)
txt(d,(24,65),'KIT · poêle plus reconnaissable',24,b=True)
for j,pol in enumerate(['noir-sur-blanc','blanc-sur-noir']):
  x=24+j*465;bg='white' if j==0 else 'black';fg='black' if j==0 else 'white'
  d.rectangle((x,104,x+447,303),fill=bg)
  for k,dir in enumerate((p,r)):
    cx=x+112+223*k
    txt(d,(cx,122),'AVANT' if k==0 else 'APRÈS',18,fg=fg,anchor='mm',b=k==1)
    a=mini(dir,'KIT',pol);center(im,pix(a,6),cx,205);center(im,a,cx,280)
txt(d,(24,321),'Même taille : 20 × 20 px, avec un cercle de poêle 9 × 9 px.',18,fg='#BDBDBD')
txt(d,(24,364),'No Input · orange plus contrasté sur blanc',24,b=True)
t0=Image.open(p/'out/tiles.ppm').convert('RGB');t1=Image.open(o/'tiles.ppm').convert('RGB')
for j,t in enumerate((t0,t1)):
    y=401+j*100
    txt(d,(24,y+31),'AVANT' if not j else 'APRÈS',18,b=bool(j))
    for k in range(4):
        x=8+58*k
        tile=t.crop((x,102,x+32,126));center(im,pix(tile,3),220+k*190,y+39);center(im,tile,295+k*190,y+40)
txt(d,(24,602),'Position et géométrie inchangées. Le fond noir reste identique.',18,fg='#BDBDBD')
txt(d,(24,645),'Zulu Hand · A, deux variantes supplémentaires',24,b=True)
v=Image.open(o/'A-variants.ppm').convert('RGB')
# cells from native C output, centered by consistent 39px stride
for k in range(6):
    cx=122+142*k
    txt(d,(cx,689),str(k+1),17,fg='#BDBDBD' if k<4 else '#FFB33F',anchor='mm',b=k>=4)
    for j,(yy,hh) in enumerate(((45,9),(75,12),(105,16))):
        x=9+39*k
        g=v.crop((x-2,yy-3,x+17,yy+hh+3))
        center(im,pix(g,3),cx,735+j*57)
for j,hh in enumerate((9,12,16)):txt(d,(24,735+j*57),f'{hh} px',16,fg='#BDBDBD',anchor='lm')
txt(d,(122,892),'4 anciens A intacts',18,fg='#BDBDBD')
txt(d,(690,892),'Nouveaux : carré et boucle',17,fg='#FFB33F',anchor='mm')
center(im,pix(v.crop((0,143,240,215)),2),480,1000)
im.save(r/'planches'/'Zulu-EW-R03-retouches-KIT-No-Input-A.png')
