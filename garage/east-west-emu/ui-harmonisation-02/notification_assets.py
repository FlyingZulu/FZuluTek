"""Generate exact derived artwork from the two user-approved image sources."""
from pathlib import Path
from PIL import Image,ImageOps,ImageFilter,ImageChops,ImageDraw
from scipy.ndimage import binary_fill_holes
import numpy as np,hashlib,json,argparse
ROOT=Path(__file__).parent
A=ROOT/'assets'; OUT=ROOT/'out'
parser=argparse.ArgumentParser();parser.add_argument('--pow',type=Path,required=True);parser.add_argument('--kit',type=Path,required=True)
args=parser.parse_args();MASTER=args.pow;KIT=args.kit
A.mkdir(exist_ok=True);OUT.mkdir(exist_ok=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
# Source negative KIT drawing, exact lower right crop; no redraw or typography.
kit=Image.open(KIT).convert('L').crop((1035,540,1536,1024))
ink=ImageOps.invert(kit); bbox=ink.point(lambda x:255 if x>100 else 0).getbbox()
ink=ink.crop(bbox); # suppress only near-white photographic background from source
ink=ink.point(lambda x:0 if x<12 else x)
def centered_mask(mask,w,h,pad=1):
    m=mask.copy();m.thumbnail((w-2*pad,h-2*pad),Image.Resampling.LANCZOS)
    r=Image.new('L',(w,h),0);r.paste(m,((w-m.width)//2,(h-m.height)//2));return r
kitbig=centered_mask(ink,600,600,12)
kitwhite=ImageOps.invert(kitbig)
kitwhite.save(OUT/'Zulu-KIT-logo-noir-sur-blanc.png')
kitbig.save(OUT/'Zulu-KIT-logo-blanc-sur-noir.png')
# Thin outline follows the exact outer burst silhouette. Preserve all letter cutouts.
p=Image.open(MASTER).convert('L'); box=p.point(lambda x:255 if x>128 else 0).getbbox(); p=p.crop(box)
outer=Image.fromarray(np.uint8(binary_fill_holes(np.array(p)>128))*255)
# normalize body width to 600; +30% optical height for the master derivative.
nativeh=round(600*p.height/p.width); tallh=round(nativeh*1.30)
def pow_tile(w,h,border,pad):
    # Both polarity variants share the same alpha and geometry.
    gray=p.resize((w,h),Image.Resampling.LANCZOS)
    silhouette=outer.resize((w,h),Image.Resampling.LANCZOS)
    orig=Image.new('L',(w+2*pad,h+2*pad),0);orig.paste(silhouette,(pad,pad))
    # Outer stroke, white fill with existing internal black lettering.
    expanded=orig.filter(ImageFilter.MaxFilter(2*border+1))
    canvas=Image.new('L',orig.size,0);canvas.paste(gray,(pad,pad))
    rgba=Image.merge('RGBA',(canvas,canvas,canvas,expanded))
    neg=Image.merge('RGBA',(ImageOps.invert(canvas),ImageOps.invert(canvas),ImageOps.invert(canvas),expanded))
    return rgba,neg
pos,neg=pow_tile(600,tallh,12,16)
pos.save(OUT/'Zulu-POW-logo-contour-noir.png');neg.save(OUT/'Zulu-POW-logo-contour-blanc.png')
# Native badge candidates: draw at oversampled optical height then downsample.
# 20x20 square reference; 18 px outer width, 16 px outer height leaves a margin.
raw,rawneg=pow_tile(18*32,15*32,15,20)
def fit_rgba(im,w,h):
    im=im.resize((w,h),Image.Resampling.LANCZOS)
    b=Image.new('RGBA',(20,20),(0,0,0,0));b.alpha_composite(im,((20-w)//2,(20-h)//2));return b
mini=fit_rgba(raw,20,16); minineg=fit_rgba(rawneg,20,16)
# Pixel hinting ONLY at native 20 px: keep the original outer burst silhouette,
# widen its central body just enough to separate the 5 px word from the contour.
# The large source derivative is untouched; both native polarities share geometry.
outer20=mini.getchannel('A').point(lambda x:255 if x>100 else 0)
inner20=outer20.filter(ImageFilter.MinFilter(3))
ImageDraw.Draw(inner20).rectangle((2,6,18,12),fill=255)
outer20=ImageChops.lighter(outer20,inner20.filter(ImageFilter.MaxFilter(3)))
gray20=inner20.copy();draw=ImageDraw.Draw(gray20)
for y,row in enumerate(('111 111 10001 1','101 101 10001 1','111 101 10101 1','100 101 10101 0','100 111 01010 1')):
    for x,c in enumerate(row):
        if c=='1':draw.point((x+3,y+7),fill=0)
grayneg=ImageOps.invert(gray20)
mini=Image.merge('RGBA',(gray20,gray20,gray20,outer20))
minineg=Image.merge('RGBA',(grayneg,grayneg,grayneg,outer20))
mini.save(A/'Zulu-POW-mini-20px-contour-noir.png')
minineg.save(A/'Zulu-POW-mini-20px-contour-blanc.png')
kitmask=centered_mask(ink,20,20,pad=0).point(lambda x:255 if x>155 else 0)
kitnegative=ImageOps.invert(kitmask)
kitnegative.save(A/'Zulu-KIT-mini-20px-noir-sur-blanc.png');kitmask.save(A/'Zulu-KIT-mini-20px-blanc-sur-noir.png')
# Full derivatives are reference assets, not replacements of the source.
manifest={'source_sha256':{KIT.name:sha(KIT),MASTER.name:sha(MASTER)},'kit_crop':[1035,540,1536,1024],'kit_content_bbox':bbox,'pow_source_size':list(p.size),'pow_master_height_ratio':1.30,'pow_miniature_reference':[20,20],'pow_miniature_occupied_nominal':[20,16],'pow_miniature_hinting':'5 px word; center body expanded locally for 1 px breathing room; master untouched','kit_miniature_hinting':'threshold 155 for LCD legibility','status':'candidat visuel mini et contour, maîtres source acceptés par Flying Zulu','derived_sha256':{x.name:sha(x) for x in [OUT/'Zulu-KIT-logo-noir-sur-blanc.png',OUT/'Zulu-KIT-logo-blanc-sur-noir.png',OUT/'Zulu-POW-logo-contour-noir.png',OUT/'Zulu-POW-logo-contour-blanc.png', *A.glob('Zulu-POW-mini*'),*A.glob('Zulu-KIT-mini*')]}}
(ROOT/'notification-manifest.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n')
print(manifest)
