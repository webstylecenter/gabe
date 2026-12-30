"""Read only raw AIZ layout bytes and coordinate tables in the supplied AIR archive.
No script execution, ROM files or installed game needed to rebuild the data.
"""
import re, struct, sys
from pathlib import Path
from zipfile import ZipFile

with ZipFile(sys.argv[1]) as archive:
    def read(suffix):
        name, = [n for n in archive.namelist() if n.endswith(suffix)]
        return archive.read(name)
    layout = read('zone01_aiz/layout_act2.bin')
    rings = read('levelrings_01_aiz.lemon').decode('utf-8-sig')
    objects = read('levelobjects_01_aiz.lemon').decode('utf-8-sig')

def row(y):
    start = struct.unpack_from('>H',layout,8+4*y)[0]-0x8000
    return layout[start:start+int.from_bytes(layout[:2],'big')]

# AIR shifts X by 0x2f00 and Y by 0x80 at the fire, before act 1 ends.
origin = 0x2f00-0x1300-160
out = ['// Generated from sonic3air_game.zip by Tools/AngelIsland.py']
for x,y in [(39,6),(75,8),(112,2)]:
    assert [row(y+i)[x] for i in range(3)] == [0x5d,0x6d,0x7d]
    lane=row(y+2)
    end=x+1
    while lane[end] in (0x7e,0x5e,0x6e):
        end+=1
    assert lane[end] in (0x39,0x6a)
    out.append('passage(%d,%d,%d,%d);'%(origin+x*128,y*128,end-x-1,lane[end]))
# Only the high bridge / capsule pair. Lower exit leads to the other route.
for obj,field in [('2c','bridgeX'),('83','finish')]:
    rows=re.findall(r'addObject\(0x([\da-f]+), 0x([\da-f]+), OBJECTTABLE1_'+obj+',',objects)
    x,y=max((int(x,16),int(y,16)) for x,y in rows)
    out.append('c.%s=%d;'%(field,origin+x))
out.append('c.trail={')
points=set()
for act,part in enumerate(rings.split('buildRings_AIZ2')):
    for sx,sy in re.findall(r'addRing\(0x([\da-f]+), 0x([\da-f]+)',part):
        x,y=int(sx,16),int(sy,16)
        if not x: continue
        if not act:
            if x<0x1300 or y<400: continue
            points.add((x-0x1300-160,1080-y))
        else:
            if y>1536 or (x<0x1880 and y>1248) or (x>=0x3700 and y>900): continue
            points.add((origin+x,880-y))
out.extend('{%d,%d},'%p for p in sorted(points))
out.append('};')
Path('Source/Gale/AngelData.inl').write_text('\n'.join(out)+'\n')
