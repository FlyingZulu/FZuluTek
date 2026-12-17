"""Hint the source backpack to 20 px, with the pan as a strong identity cue.
The large KIT masters and R02 prototype remain untouched. This is native
pixel artwork for the LCD, not a resampling of the large master."""
from PIL import Image,ImageDraw,ImageOps
from pathlib import Path
import hashlib,json
r=Path(__file__).parent;a=r/'assets'
im=Image.new('L',(20,20));d=ImageDraw.Draw(im)
# Body with gently rounded foot; sleeping mat and overhead carrying handle.
d.polygon([(6,4),(12,4),(16,5),(17,8),(17,13),(16,17),(14,19),(10,19),(5,18),(2,17),(1,15),(2,11),(3,7)],fill=255)
d.line([(9,4),(10,2),(11,1),(13,1),(14,2),(14,4)],fill=255,width=1)
d.line([(4,7),(3,6),(3,5),(4,3),(6,3),(8,4)],fill=255,width=1)
d.line([(4,5),(5,4),(6,4)],fill=0,width=1)
# Flap, rolled mat on right, seam and buckle: retain the silhouette of the master.
d.line([(3,8),(5,9),(8,9),(10,8),(12,7),(13,6),(16,6)],fill=0,width=1)
d.ellipse((14,5,18,8),fill=255,outline=255)
d.line([(16,6),(16,7),(17,7)],fill=0,width=1)
d.line([(16,9),(16,12)],fill=0,width=1)
d.line([(6,9),(6,11),(5,12),(5,14)],fill=0,width=1)
d.point((7,11),fill=0)
# The pan, 9 × 9 native pixels: circular rim, a small interior reflection,
# and the handle reaching upward. No written KIT at this tiny size.
d.ellipse((7,10,15,18),outline=0,width=1)
d.line([(11,10),(11,8),(12,7)],fill=0,width=1)
d.line([(12,16),(13,15),(14,13)],fill=0,width=1)
im.save(a/'Zulu-KIT-mini-20px-blanc-sur-noir.png')
ImageOps.invert(im).save(a/'Zulu-KIT-mini-20px-noir-sur-blanc.png')
