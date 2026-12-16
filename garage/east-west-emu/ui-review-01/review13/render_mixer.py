import json, random
from icons import logo
from pathlib import Path
ROOT=Path(__file__).parent
# Candidate atlas extracted from the prior study, refined to FILTER/CUTOFF reference.
# User confirms visual direction, not yet the final glyph shapes.
G=json.loads((ROOT/'Zulu-Hand-v06-candidate.json').read_text())['glyphs']
PROBI=json.loads((ROOT/'dprobi-glyphs.json').read_text())
PAL=['#20c5d3','#8dce40','#e4b238','#d64eaa']; DEEP=['#00899d','#529422','#c18a00','#ad287a']
# Numeric atlas: real segmented primitives, same weight and proportions for all alphanumerics.
SEG={'0':'abcdef','1':'bc','2':'abdeg','3':'abcdg','4':'bcfg','5':'acdfg','6':'acdefg','7':'abc','8':'abcdefg','9':'abcdfg','I':'il','K':'efmn','T':'ail','L':'def','D':'bcdel','P':'abefg','R':'abefgn','A':'abcefg','U':'bcdef','O':'abcdef','S':'acdfg','B':'cdefg','M':'bcefjk','H':'bcefg','F':'aefg'}
# All dimensions in native pixels; source is vector only to allow exact high-res previews.
class UI:
 def __init__(self):self.e=[];self.halo=0
 def add(self,s):self.e.append(s)
 def rect(self,x,y,w,h,fill,**kw):
  if self.halo:kw.update(stroke=fill,stroke_width=self.halo)
  self.add(f'<rect x="{x:.3f}" y="{y:.3f}" width="{max(0,w):.3f}" height="{max(0,h):.3f}" fill="{fill}" '+ ' '.join(f'{k.replace("_","-")}="{v}"' for k,v in kw.items())+'/>')
 def line(self,x,y,x2,y2,c,w=1):self.add(f'<path d="M{x} {y}L{x2} {y2}" fill="none" stroke="{c}" stroke-width="{w+self.halo}"/>')
 def hand(self,s,x,y,h,c,bold=False):
  # Alternate stable shapes by word and occurrence; no frame-dependent randomness.
  scale=h/16;sx=scale*.83;seed=sum((i+1)*ord(ch) for i,ch in enumerate(s))
  glyphs=[];seen={}
  for ch in s:
   variants=G.get(ch,G[' ']);idx=(seed+ord(ch)+seen.get(ch,0))%len(variants)
   seen[ch]=seen.get(ch,0)+1;glyphs.append(variants[idx])
  adv=[(v[0]+1.6)*sx for v in glyphs];x-=sum(adv)/2
  for (w,d,retrace,ys,dy),dx in zip(glyphs,adv):
   transform=f'translate({x:.3f} {y+dy*scale:.3f}) scale({sx:.4f} {scale*ys:.4f})'
   if d:self.add(f'<path d="{d}" transform="{transform}" fill="none" stroke="{c}" stroke-width="{2.04 if bold else 1.68}" stroke-linecap="round" stroke-linejoin="round"/>')
   if retrace:self.add(f'<path d="{retrace}" transform="{transform} translate(.55 .16)" fill="none" stroke="{c}" stroke-width="{1.40 if bold else 1.25}" stroke-linecap="round" stroke-linejoin="round"/>')
   x+=dx
 def digit(self,s,x,y,h,c,bold=False):
  w=h*.57;gap=h*.15;t=h*(.145 if bold else .125);x-=((w+gap)*len(s)-gap)/2
  # Squared, near-contiguous segments like the reference FILTER/CUTOFF; no large gaps.
  for ch in s:
   if ch=='1':
    self.rect(x+w-t,y,t,h,c);self.rect(x+w-2.6*t,y,t*1.6,t,c)
   elif ch=='I':
    self.rect(x+w/2-t/2,y,t,h,c);self.rect(x+w*.2,y,w*.6,t,c);self.rect(x+w*.2,y+h-t,w*.6,t,c)
   elif ch=='T':
    self.rect(x,y,w,t,c);self.rect(x+w/2-t/2,y,t,h,c)
   elif ch=='K':
    self.rect(x,y,t,h,c);self.line(x+t/2,y+h/2,x+w-t/2,y+t/2,c,t);self.line(x+t/2,y+h/2,x+w-t/2,y+h-t/2,c,t)
   elif ch in SEG:
    e=.12; h2=h/2; xx=t*.35
    boxes={'a':(xx,0,w-2*xx,t),'b':(w-t,t+e,t,h2-1.5*t-2*e),'c':(w-t,h2+t/2+e,t,h2-1.5*t-2*e),'d':(xx,h-t,w-2*xx,t),'e':(0,h2+t/2+e,t,h2-1.5*t-2*e),'f':(0,t+e,t,h2-1.5*t-2*e),'g':(xx,h2-t/2,w-2*xx,t),'i':(w/2-t/2,t+e,t,h2-1.5*t-2*e),'l':(w/2-t/2,h2+t/2+e,t,h2-1.5*t-2*e)}
    g={'m':(t*.7,h2,w-t*.5,t),'n':(t*.7,h2,w-t*.5,h-t),'j':(t,t,w/2,h2),'k':(w-t,t,w/2,h2)}
    for k in SEG[ch]:
     if k in boxes:
      a,b,d,e=boxes[k];self.rect(x+a,y+b,d,e,c)
     else:
      a,b,d,e=g[k];self.line(x+a,y+b,x+d,y+e,c,t)
   elif ch=='%':
    self.line(x,y+h-t,x+w,y+t,c,t*.85);self.rect(x,y+1,t*1.35,t*1.35,c);self.rect(x+w-t,y+h-t*1.7,t*1.35,t*1.35,c)
   elif ch=='…':
    for i in range(3):self.rect(x+i*w/2.8,y+h-t,t*.85,t,c)
   elif ch=='—':self.rect(x,y+h/2,w,t,c)
   x+=w+gap
 def die(self,x,y,scale,local=False):
  self.add(f'<g transform="translate({x} {y}) scale({scale})">')
  self.add('<path d="M110 19 186 63 110 107 34 63Z" fill="#fff"/><path d="M34 63 110 107 110 192 34 148Z" fill="#fff"/><path d="M110 107 186 63 186 148 110 192Z" fill="'+('#20c5d3' if local else '#fff')+'"/><path d="M110 19 186 63V148L110 192 34 148V63Z M34 63 110 107 186 63 M110 107V192" stroke="#111" stroke-width="7.5" stroke-linejoin="round" fill="none"/>')
  for idx,t in zip([5,2,3],['matrix(1 0 0 1 110 62)','matrix(1 .26 0 1 72 127)','matrix(1 -.26 0 1 148 127)']):self.add(f'<path d="{PROBI[idx]["path"]}" transform="{t}" fill="#000" fill-rule="evenodd"/>')
  self.add('</g>')
 def output(self): return '<svg xmlns="http://www.w3.org/2000/svg" width="240" height="240" viewBox="0 0 240 240">'+''.join(self.e)+'</svg>'
def screen(mode,fw):
 u=UI();u.rect(0,0,240,240,'#0b0c0d');r=random.Random(18)
 for y in range(40,240):
  c=r.randrange(12,21);u.line(0,y+.5,240,y+.5,f'#{c:02x}{c:02x}{c:02x}',.35)
 u.rect(0,0,240,39,'#030405');u.digit('124',15,4,10.5,'#fff');u.hand('D DORIAN',64,5,9,'#eee');u.digit('KIT 01',120,5,9,'#eee');u.rect(159,5,10,10,'#eee',rx='5');u.line(163,6,163,12,'#111',1.3);u.rect(160.8,11,2.7,2.5,'#111',rx='1');u.line(163,6,166,7,'#111',1.4)
 u.add('<circle cx="182" cy="10" r="5" fill="none" stroke="#bbb" stroke-width=".9"/>');u.line(182,10,184.8,6.6,'#eee',1.4);u.die(191,-1,.10,True)
 u.rect(229,3,7,15,'#eee',rx='1');u.rect(230,4,5,13,'#040506');u.rect(231,8,3,8,'#eee');u.rect(231,1.8,3,1.5,'#eee');u.line(3,20,237,20,'#666',.8)
 logo(u,'MIX',4,22,25,15,'#eee');u.line(51,25,51,35,'#555',1);u.hand('ZU',65,24,11,'#df65b1');u.hand('LU',225,24,11,'#e6c63c');u.rect(79,29,133,2.5,'#919191',rx='1');u.rect(140,25.8,4,9,'#eee',rx='.7')
 # Four dynamic input indicators; values are scenario fixtures, not meters from audio.
 xs=[45,85,125,165];vs=[78,52,64,40];head=[('#66b94b','#080808'),('#142d1b','#eee'),('#e39c37','#080808'),('#d94c43','#080808')]
 for i,n in enumerate([fw,'MODS','BIM!','LOOP']):
  u.rect(xs[i]+.5,43,39,20,head[i][0]);logo(u,n,xs[i]+2,45,36,16,head[i][1]) if n!='BIM!' else u.hand(n,xs[i]+20,47,12,head[i][1],True)
 u.rect(3,64,202,173,'#050607');u.hand('MASTER',222,47,9,'#eee')
 if mode==0:
  for x,v,c in zip(xs,vs,PAL):u.rect(x,237-173*v/100,40,173*v/100,c)
  u.rect(3,64,202,28.8,'#f3f3f3')
 else:
  u.rect(45,64,40,173,'#f3f3f3')
  for row,v in [(0,78),(3,64),(5,12)]:u.rect(45,64+row*28.8,40*v/100,28.8,'#050607')
 # Contrast-aware grid, thick enough to read at native size. Every cell edge guaranteed visible.
 for j in range(7):
  y=min(237,64+j*28.8);u.line(3,y,205,y,'#55595a',1 if j not in (0,6) else 1.4)
 for x in [3,45,85,125,165,205]:u.line(x,64,x,237,'#55595a',1.4 if x in (3,45,205) else 1)
 # Clip all black duplicate glyphs to the actual filled column height.
 u.add('<defs><clipPath id="filled">'+''.join(f'<rect x="{x}" y="{237-173*v/100}" width="40" height="{173*v/100}"/>' for x,v in zip(xs,vs))+'</clipPath></defs>')
 # The fine black stroke is rendered under the bright glyphs and clipped to white only.
 if mode==1:
  horizontal_values={0:78,3:64,5:12}
  u.add('<defs><clipPath id="white-zone">'+''.join(f'<rect x="{45+40*horizontal_values.get(j,0)/100}" y="{64+j*28.8}" width="{40*(1-horizontal_values.get(j,0)/100)}" height="28.8"/>' for j in range(6))+'</clipPath></defs>')
 data=[['78%','52%','64%','40%'],['OFF']*4,['LP','HP','LP','LP'],['64%','28%','36%','72%'],['ALL','OFF','03…','07'],['12%','24%','36%','—']]
 for j,title in enumerate(['VOL','MUTE','FILTER','CUT','POW!','LOOP SEND']):
  y=64+j*28.8+8.8
  logo(u,['VOL','MUTE','FILTER','CUT','POW!','LOOP'][j],9,64+j*28.8+3.4,30,22,'#000' if mode==0 and j==0 else '#eee')
  for i,s in enumerate(data[j]):
   # User correction: all cell values, including alphabetic states, use the common Casio-style atlas.
   fn=u.digit
   selected=(mode==0 and j==0) or (mode==1 and i==0)
   color=PAL[i] if mode==1 and i==0 else ('#000' if selected else '#eee')
   if mode==1 and i==0:
    u.add('<g clip-path="url(#white-zone)">');u.halo=.85;fn(s,xs[i]+20,y,12.2,'#050607',True);u.halo=0;u.add('</g>')
   fn(s,xs[i]+20,y,12.2,color,selected)
   if mode==0 and j!=0:
    u.add('<g clip-path="url(#filled)">');fn(s,xs[i]+20,y,12.2,'#000',True);u.add('</g>')
 # Progressive calibrated-design stereo strip: 18 green, 4 amber, exactly 2 red.
 meter=['#236749','#286e49','#2d7749','#347d46','#3c8849','#42934a','#4a9e49','#55a349','#64ad49','#70b348','#80b946','#90be43','#a0c240','#a8c340','#aec33d','#b4c33b','#bac439','#c0c439','#d9be37','#e59a32','#e68130','#e66b30','#dc5039','#d23b35']
 for x,level in [(211,22),(224,20)]:
  u.rect(x-1,64,11,141,'#040506');y=196
  for j,c in enumerate(meter):
   h=1.35+j*.21
   if j in (6,12,18,22):y-=1.1 if j<18 else 2.1
   y-=h;u.rect(x,y,9,h,c if j<=level else '#282828');y-=1.2
  u.hand('L' if x==211 else 'R',x+4.5,198,6,'#eee')
 u.die(203,204,.18)
 return u.output()
if __name__=='__main__':
 (ROOT/'MIX-EAST-horizontal.svg').write_text(screen(0,'EAST'))
 (ROOT/'MIX-WEST-vertical.svg').write_text(screen(1,'WEST'))
 
