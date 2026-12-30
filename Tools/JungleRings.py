"""Read ring sprite pixels directly from both full-resolution supplied maps."""
from PIL import Image
import numpy as np
from pathlib import Path
import sys
base=Path(sys.argv[1])
rings=[]
for act,file in enumerate(('Sonic3_level1.png','Sonic3level2.png')):
    im=np.asarray(Image.open(base/file).convert('RGB')).astype('uint32')
    a=(im[:,:,0]<<16)+(im[:,:,1]<<8)+im[:,:,2]
    if not act:
        tile=a[904:920,1112:1128]
        mask=tile!=0x2400db
    y,x=np.where(a==tile[0,6])
    x-=6
    keep=(x>=0)&(x+16<=a.shape[1])&(y+16<=a.shape[0])
    x,y=x[keep],y[keep]
    for j,i in zip(*np.where(mask)):
        ok=a[y+j,x+i]==tile[j,i]
        x,y=x[ok],y[ok]
    pts=sorted(zip(x+8,y+8))
    print(len(pts),pts[:5])
    for u,v in pts:
        if act and (v>1536 or (u<1800 and v>1130)): continue
        rings.append((u+11648 if act else u-160,(880 if act else 952)-v))
Path('Source/Gale/JungleRings.inl').write_text(''.join('{%d,%d},\n'%p for p in rings))
