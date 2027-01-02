"""Convert supplied Mystic Cave maps and original zone tables to Studio blocks."""
from pathlib import Path
from zipfile import ZipFile
from collections import Counter
import json, re, sys
import numpy as np
from PIL import Image

root = Path(sys.argv[1])
archive = ZipFile(root/'Sonic Source Code/SONIC2.zip')
def read(name):
    return archive.read('SONIC2/'+name)

chunks = np.frombuffer(read('DATA/MAP/MAP0B.BIN'), '>u2').reshape(256,8,8)
# Collision flags mark the outer shell. Fill rock interiors using the atlas,
# leaving timber supports, vines and lamp cables in the background.
atlas = np.asarray(Image.open(root/'Sonic2_MD_Map_MCZ_chunks.png').convert('RGB'))
rock = ((atlas[:,:,0] == 0) & (atlas[:,:,2] == 36)) | (atlas[:,:,1] > atlas[:,:,0])
fill = rock.reshape(16,8,16,16,8,16).mean((2,5)).transpose(0,2,1,3).reshape(256,8,8)
solid = ((chunks >> 12) != 0) | (fill > .78)

def simplify(points):
    out=[]
    for p in points:
        if out and p==out[-1]: continue
        if len(out)>1:
            (a,b),(c,d)=out[-2:]
            if (c-a)*(p[1]-d)==(d-b)*(p[0]-c): out.pop()
        out.append(p)
    return out

def clear_rings(items,runs,base,act):
    # The rail is 38 units closer to the camera than the ring centre.
    # Account for perspective at the screen edges as well as the 9.7 radius.
    rings=[o for o in items if o['t']=='ring']
    if act==1:
        # Keep the five rings in a continuous arc around the upper bend.
        curve={(4161,627):(4190,627),(4161,597):(4190,597),
               (4162,565):(4194,568),(4179,540):(4211,545),(4209,529):(4238,532)}
        for o in rings:
            xy=o['x'],o['y']
            if xy in curve:o['x'],o['y']=curve[xy]
    segments=[(x,x2,base-y,base-y2,base-end) for points,end in runs
              for (x,y),(x2,y2) in zip(points,points[1:])]
    for o in rings:
        x,z=o['x'],o['y']
        near=[s for s in segments if s[0]<x+125 and s[1]>x-125 and
              s[4]<z+125 and max(s[2:4])>z-125]
        neighbours=[q for q in rings if q is not o and abs(q['x']-x)<120 and abs(q['y']-z)<120]
        def free(u,v):
            for a,b,h,k,low in near:
                l,r=max(a,u-28),min(b,u+28)
                if l>=r or low>=v+22:continue
                high=h+(k-h)*((r if k>h else l)-a)/(b-a)
                if high>v-15:return False
            return all((q['x']-u)**2+(q['y']-v)**2>=20**2 for q in neighbours)
        if free(x,z):continue
        for radius in range(1,97):
            options=[(i,j) for i in range(-radius,radius+1) for j in (-radius,radius)]
            options.extend((j,i) for i in range(1-radius,radius) for j in (-radius,radius))
            valid=[(i,j) for i,j in options if free(x+i,z+j)]
            if valid:
                dx,dz=min(valid,key=lambda p:p[0]**2+p[1]**2)
                o.update(x=x+dx,y=z+dz)
                break
        else:raise ValueError(('Ring needs manual placement',x,z))

def convert(act,base):
    name=f'Mystic Cave {act+1}'
    items=[]
    def add(t,x,y,**attrs):
        items.append(dict(t=t,x=x,y=base-y,**attrs))
    image=Image.open(root/f'S2_map_MCZ{act+1}.png')
    width=image.width
    cyan=np.all(np.array(image.getpalette()).reshape(-1,3)==[0,255,255],axis=1)[np.asarray(image)]
    layout=np.frombuffer(read(f'DATA/MAP/ZONE0B{act}.SMP'),'u1').reshape(16,128)[:,:width//128]
    grid=solid[layout].transpose(0,2,1,3).reshape(128,-1)
    # Fill small pockets in the rock shell. Never bridge a playable tunnel.
    for col in grid.T:
        edges=np.flatnonzero(np.diff(np.r_[False,col,False]))
        for a,b in zip(edges[1::2],edges[2::2]):
            if b-a<=2:col[a:b]=True
    runs=[]
    active={}
    floors=[]
    for j,col in enumerate(grid.T):
        x=j*16
        following={}
        for top,bottom in np.flatnonzero(np.diff(np.r_[False,col,False])).reshape(-1,2).tolist():
            y,end=16*top,16*bottom
            # Read the running rail at 8 pixel intervals, including slopes
            # that disappear behind posts, and weld neighbouring endpoints.
            yy,xx=np.where(cyan[max(0,y-3):y+19,x:x+16])
            rail=len(xx)>=5
            heights=[y]*3
            if rail:
                heights=[round(float(np.median(yy[abs(xx-u)==min(abs(xx-u))])))+max(0,y-3) for u in (0,8,15)]
                heights=[min(end-1,v//2*2) for v in heights]
                floors.append((x,heights[0]))
            prev=active.get(end)
            if prev and abs(prev[-1][1]-heights[0])<=16 and x-prev[0][0]<384:
                heights[0]=prev[-1][1]=round((prev[-1][1]+heights[0])/2) if rail else heights[0]
                points=prev
            else:
                points=[[x,heights[0]]]
                runs.append((points,end))
            if rail and abs(heights[1]*2-heights[0]-heights[2])>2:points.append([x+8,heights[1]])
            points.append([x+16,heights[2]])
            following[end]=points
        active=following
    # A shared rail can cross a boundary between different rock depths.
    endpoints={}
    for points,end in runs:
        x,y=points[0]
        for other in endpoints.get(x,[]):
            if abs(other[-1][1]-y)<=30 and (x,y) in floors:
                other[-1][1]=points[0][1]=round((other[-1][1]+y)/2)
                break
        endpoints.setdefault(points[-1][0],[]).append(points)
    for points,end in runs:
        x,y=points[0]
        w=points[-1][0]-x
        nodes=[[u-x,y-v] for u,v in simplify(points)]+[[w,y-end],[0,y-end]]
        start=dict(startBlock=True,spawnOffset=min(w-1,96)) if x==0 and y==base else {}
        add('wall',x,y,w=w,h=y-points[-1][1],depth=end-y,closed=True,nodes=nodes,**start)

    # The snapshot's ring table contains unused groups. Match the top
    # highlight and second row of the ring sprite in the supplied maps.
    pixels=np.asarray(image)
    mask=(pixels==29)&(np.roll(pixels,-1,1)==28)&(np.roll(pixels,-1,0)==28)
    for offset in range(2,6):mask &= np.roll(pixels,-offset,1)==6
    for y,x in np.argwhere(mask).tolist():
        add('ring',x+3,y+8)
    clear_rings(items,runs,base,act)
    placed=set()
    data=read('ZONE0BAC.LIB').decode('latin1').split(f'asettbl0b{act}:')[1].split('asettbl')[0]
    for u,v,flags,k,sub in re.findall(r'(?im)^\s*dc.w\s+\$(\w+),\$(\w+)(.*)\n\s*dc.b\s+(\w+)_act,([^;\s]+)',data):
        x,y=int(u,16),int(v,16)
        a=int(sub[1:3],16) if sub.startswith('$') else 0
        if (x,y,k) in placed:continue
        placed.add((x,y,k))
        if k=='save':add('post',x,y+24)
        if k=='item':add('tv',x,y,a={1:2,4:3,5:4,6:6,7:5}[a])
        if k=='gole':add('boss' if act else 'pole',x,y+24 if act else y+20,a=8)
        if k=='toge':
            direction=2 if 'udrv' in flags else 0
            add('spike',x,y+(-16 if direction else 16),w=[32,32,64,128,16][a>>4],h=30,direction=direction,interval=120*(a&1))
        if k in ('sjump','bjump'):
            side=a&16
            add('spring',x,y+(0 if side else 8),angle=(270 if 'lrrv' in flags else 90) if side else (45 if k=='bjump' else 0),a=12 if a&2 else 16)
        if k=='break2':add('crumble',x-32,y-8,w=64,h=0)
        if k=='pata':add('hatch',x-64,y-8,a=a)
        if k=='buranko':add('lift',x-24,y+120,w=48,h=128)
        if k=='tuta':add('fern',x,y,a=a&15,b=int(bool(a&16)))
        if k=='movedai':
            add('crates',x,y,a=int('lrrv' in flags))
        if k=='sdoor':
            if act==0 and a==5:
                add('drawbridge',x-120,y-8,a=a)
                continue
            add('bridge',x-120 if 'lrrv' in flags else x-8,y-8,w=128,h=0)
        if k=='rdai':add('platform',x-64,y-8,w=128,h=0)
        if k=='tekyu' and (x,y)!=(3376,1008):add('spike',x,y+16,w=32,h=32,interval=110)
        if k.startswith('y_'):
            bug=k=='y_hotal'
            add('bot',x,y,skin='2hotal' if bug else '2mukade',a=1 if bug else 10,b=0,c=1,d=-1,w=80)
    # Assist the high route where Gale lacks the original switch-operated
    # winch. Both springs sit on the approach, clear of the vertical face.
    if act==0:
        add('spring',7704,base-128,a=18,angle=0)
        add('spring',7704,base-288,a=12,angle=0)
        add('lift',7616,base-200,w=56,h=146)
    else:
        add('spring',3296,base-384,a=12,angle=0)
        add('spring',3360,base-196,a=16,angle=0)
        add('lift',3384,base-200,w=56,h=380)
    # Anchor light fixtures to flat rails, avoiding exposed edges.
    # Studio adjustments from the annotated first act.
    if act==0:
        for obj in items:
            if obj['t']=='crumble' and obj['x']==1471:obj.update(x=1473,y=385,side=-1)
            if obj['t']=='crumble' and obj['x']==8002:obj.update(side=1)
            if obj['t']=='bot' and obj['x']==6740:obj.update(x=6617,y=-23)
        # Without the old swinging shortcut the 128-unit step exceeds Gale's jump.
        add('spring',3544,base-64,a=9,angle=0)
        add('spring',1814,base+192,w=0,h=0,a=12)
    surfaces=set(floors)
    lights=[]
    for x,y in sorted(floors):
        if x<144:continue
        if (x+16,y) not in surfaces or (x-16,y) not in surfaces:continue
        if any(abs(x-u)<(176 if x<400 else 320) and abs(y-v)<180 for u,v in lights):continue
        lights.append((x,y))
        j=x//16
        ceiling=np.flatnonzero(grid[:max(0,y//16-1),j])
        gap=y-(int(ceiling[-1])+1)*16 if len(ceiling) else 640
        if x==(4224 if act else 7536) and gap>=176:
            add('shaft',x,y-8,w=218,h=300,layer=-1)
            add('lantern',x+112,y,mount=0,layer=-1)
        elif 92<=gap<=220 and x>200:
            add('lantern',x,y-gap,mount=1,layer=-1)
        else:add('lantern',x,y,mount=0,layer=-1)
    # Light vertical shafts from the actual exposed faces of both walls.
    for j in range(3,grid.shape[1]-3):
        for row in range(36,123,3):
            mount=2 if grid[row,j-1] else 3
            wall=j-1 if mount==2 else j
            lo=j if mount==2 else j-3
            if not grid[row-1:row+3,wall].all() or grid[row-1:row+3,lo:lo+3].any():continue
            x,y=j*16,row*16
            if any(abs(x-u)<240 and abs(y-v)<215 for u,v in lights):continue
            lights.append((x,y))
            add('lantern',x,y,mount=mount,layer=-1)
    print(name,Counter(o['t'] for o in items),[o for o in items if o.get('startBlock')])
    level=dict(name=name,environment=5,blocks=True,camera=1,finish=width,deathY=base-2096,items=items)
    Path('Examples',name+'.json').write_text(json.dumps(level,indent=2)+'\n')

convert(0,1728)
convert(1,1472)
