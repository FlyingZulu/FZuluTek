"""One vector silhouette for master and native 20px badge. The R03 master is retained."""
from pathlib import Path
from PIL import Image,ImageOps
import subprocess,tempfile
r=Path(__file__).parent;a=r/'assets';o=r/'out';o.mkdir(exist_ok=True)
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/'tools.png'
 subprocess.run(['inkscape',str(a/'Zulu-Tools-marteau-faucille-candidat.svg'),'--export-filename='+str(p),'--export-width=600','--export-height=600'],check=True,capture_output=True)
 mask=Image.open(p).convert('RGBA').getchannel('A')
 assert mask.size==(600,600)
 mask.save(o/'Zulu-Tools-marteau-faucille-logo-blanc-sur-noir.png')
 ImageOps.invert(mask).save(o/'Zulu-Tools-marteau-faucille-logo-noir-sur-blanc.png')
 mini=mask.resize((20,20),Image.Resampling.LANCZOS).point(lambda x:255 if x>=128 else 0)
 mini.save(a/'Zulu-Tools-mini-20px-blanc-sur-noir.png')
 ImageOps.invert(mini).save(a/'Zulu-Tools-mini-20px-noir-sur-blanc.png')
