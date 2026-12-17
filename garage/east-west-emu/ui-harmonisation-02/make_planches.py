from pathlib import Path
from PIL import Image,ImageDraw,ImageFont,ImageOps
import argparse,hashlib,json
R=Path(__file__).parent; O=R/'out'; A=R/'assets'; P=R/'planches'
P.mkdir(exist_ok=True)
parser=argparse.ArgumentParser()
parser.add_argument('--loop-source-dir',type=Path,required=True)
parser.add_argument('--logo-source-dir',type=Path,required=True)
args=parser.parse_args()
def font(size,bold=False): return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
def label(d,xy,s,size=21,fg='#EAEAEA',bold=False,anchor=None):d.text(xy,s,font=font(size,bold),fill=fg,anchor=anchor)
def rgba_on(im,bg):
    tile=Image.new('RGBA',im.size,bg);tile.alpha_composite(im.convert('RGBA'));return tile.convert('RGB')
def fit(im,box,resample=Image.Resampling.LANCZOS):
    im=im.copy();im.thumbnail(box,resample);return im
def cent(dst,im,cx,cy):dst.paste(im,(cx-im.width//2,cy-im.height//2))
def scale(im,k):return im.resize((im.width*k,im.height*k),Image.Resampling.NEAREST)
names=['Pedalboard','Tools','LFO','Labos','KIT','POW!']
def miniature(n,black):
    if n=='POW!':
        return rgba_on(Image.open(A/f'Zulu-POW-mini-20px-contour-{"blanc" if black else "noir"}.png'),'black' if black else 'white')
    return Image.open(A/f'Zulu-{n}-mini-20px-{"blanc-sur-noir" if black else "noir-sur-blanc"}.png').convert('RGB')
# Sheet 1: logo balance at native size and 6x, full logo details below.
im=Image.new('RGB',(960,760),'#181818');d=ImageDraw.Draw(im)
label(d,(24,18),'Équilibre des logos',28,bold=True);label(d,(24,56),'Même enveloppe de référence · 20 × 20 px',19,fg='#B5B5B5')
xs=[88+155*i for i in range(6)]
for cx,n in zip(xs,names):label(d,(cx,103),n,19,anchor='mm')
for black,y in [(True,125),(False,320)]:
    bg='black' if black else 'white';d.rectangle((12,y,947,y+177),fill=bg)
    for cx,n in zip(xs,names):
        m=miniature(n,black);cent(im,scale(m,6),cx,y+65);cent(im,m,cx,y+151)
# masters same guide box, actual different silhouettes
label(d,(24,516),'Détails : KIT / POW! rehaussé et contour fin',22,bold=True)
for x,black in [(16,False),(486,True)]:
    bg='black' if black else 'white';d.rectangle((x,555,x+456,742),fill=bg)
    kit=Image.open(O/f'Zulu-KIT-logo-{"blanc-sur-noir" if black else "noir-sur-blanc"}.png').convert('RGB')
    pow=rgba_on(Image.open(O/f'Zulu-POW-logo-contour-{"blanc" if black else "noir"}.png'),bg)
    cent(im,fit(kit,(166,166)),x+95,648);cent(im,fit(pow,(240,166)),x+306,648)
im.save(P/'Zulu-EW-R02-logos-equilibre-KIT-POW.png')
# Sheet 2: original C renderer output with close arrow and new hand variants.
t=Image.open(O/'tiles.ppm').convert('RGB');v=Image.open(O/'variants.ppm').convert('RGB')
# render native four module rows and glyphs; C test fixtures use 240x240 canvas
im=Image.new('RGB',(960,850),'#111111');d=ImageDraw.Draw(im)
label(d,(20,12),'No Input · ancrage rapproché',26,bold=True)
# crop 4 module rows out of tiles PPM, maintain nearest-neighbour
c=t.crop((0,0,240,133));cent(im,scale(c,3),480,245)
# original size exact and caption
cent(im,c,130,495);label(d,(266,460),'Taille native',18)
label(d,(266,489),'Flèche orange en contact léger.',18,fg='#B8B8B8')
label(d,(266,515),'Géométrie des 4 icônes conservée.',18,fg='#B8B8B8')
# separate sheet for letter review, natural full size plus 3x
im=im.crop((0,0,960,575));im.save(P/'Zulu-EW-R02-No-Input-centre.png')
im=Image.new('RGB',(800,860),'#111111');d=ImageDraw.Draw(im)
label(d,(24,15),'Zulu Hand · variantes ajoutées',27,bold=True)
label(d,(24,53),'94 → 116 formes A–Z ; originaux conservés',19,fg='#BDBDBD')
cent(im,scale(v,3),400,460)
im.save(P/'Zulu-EW-R02-Zulu-Hand-variantes.png')
# Sheet 3: crop original and retouch exactly, reference GATED.
im=Image.new('RGB',(1000,846),'#151515');d=ImageDraw.Draw(im)
label(d,(24,14),'LOOP · chiffres 01–16 agrandis',28,bold=True)
for k,n in enumerate(('Audio','MIDI')):
    y=75+k*261
    label(d,(24,y),f'{n.upper()} — AVANT',19,bold=True)
    src=Image.open(args.loop_source_dir/f'Zulu-LOOP-{n}-DA-SEND-contraste.png').convert('RGB')
    dst=Image.open(O/f'Zulu-LOOP-{n}-numeros-agrandis-candidat.png').convert('RGB')
    for j,img in enumerate((src,dst)):
        if j:label(d,(24,y+131),f'{n.upper()} — APRÈS',19,bold=True)
        im.paste(img.crop((0,325,1254,450)).resize((952,95),Image.Resampling.LANCZOS),(24,y+28+131*j))
label(d,(24,610),'GATED · référence taille',20,bold=True)
src=Image.open(args.loop_source_dir/'Zulu-GATED-Audio-DA-SEND-contraste.png').convert('RGB')
im.paste(src.crop((0,325,1254,450)).resize((952,95),Image.Resampling.LANCZOS),(24,642))
label(d,(24,768),'Hors bande des numéros : aucun pixel modifié.',20,fg='#BDBDBD')
im.save(P/'Zulu-EW-R02-LOOP-numeros.png')
# Sheet 4: just background layers, no invented complete synth screen.
im=Image.new('RGB',(970,550),'#161616');d=ImageDraw.Draw(im)
label(d,(24,15),'Fonds · noir uni et logos synthé atténués',25,bold=True)
records={}
for i,n in enumerate(('NOIR UNI','EAST','WEST')):
    cx=165+320*i;label(d,(cx,80),n,19,anchor='mm')
    tile=Image.new('RGB',(240,240),'black')
    if n!='NOIR UNI':
        f=args.logo_source_dir/f'{n}-logo-negatif-NB-valide.png'
        src=ImageOps.invert(Image.open(f).convert('L'))
        src=src.crop(src.point(lambda x:255 if x>100 else 0).getbbox())
        src=fit(src,(208,194));src=src.point(lambda x:round(x*0.10))
        cent(tile,Image.merge('RGB',(src,src,src)),120,120)
        records[n]={'sha256':hashlib.sha256(f.read_bytes()).hexdigest(),'max_rgb':26}
    dt=ImageDraw.Draw(tile);dt.text((12,14),'CUTOFF',font=font(15),fill='white')
    dt.text((12,200),'RES  42%',font=font(15),fill='white')
    dt.line([(11,130),(58,130),(84,132),(112,145),(135,168),(218,168)],fill='#4AD7C9',width=2)
    cent(im,tile,cx,228)
label(d,(24,385),'Démonstration de calque, pas une page synthé refaite.',19,fg='#C2C2C2')
label(d,(24,419),'Critère proposé : logo à 10 % du blanc.',19,fg='#C2C2C2')
label(d,(24,453),'Écrans synthé concernés à choisir avant intégration.',19,fg='#C2C2C2')
im.save(P/'Zulu-EW-R02-fonds-synthes.png')
(R/'background-manifest.json').write_text(json.dumps(records,indent=2))
