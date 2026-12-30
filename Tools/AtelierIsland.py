import json
from pathlib import Path
items=[];paths={};profile=[]
for l in Path('Intermediate/Checks/Island.txt').read_text().splitlines():
 t,*v=l.split()
 x,y,w,h,a,b,c,d=map(float,v)
 if t=='end':continue
 if t=='path':
  paths.setdefault(w,[]).append([x,y]);continue
 if t=='ground':profile.append([x,y]);continue
 o=dict(t=t,x=x,y=y,w=w,h=h,a=a,b=b,c=c,d=d)
 if t=='deck':
  o['t']={11:'platform',1:'bridge',9:'brick',16:'lift',18:'rock',21:'rope',25:'solid',26:'gate',28:'crumble',8:'drum',23:'flip',24:'mist'}.get(a,'deck')
  if a in (25,26,18):o['depth']=b
  if (a==1 and x==34224) or a in (17,19,20,22,27,3):o['locked']=True
 if t=='tv' and b:o['locked']=True
 if t=='loop':o['a']=0
 items.append(o)
for k,p in paths.items():items.append(dict(t='path',x=p[0][0],y=p[0][1],w=p[-1][0]-p[0][0],path=p[::3]+[p[-1]],a=k,locked=k==3))
caps={(o['x']-128,o['y']+2*o['w']) for o in items if o['t']=='loop'}
items=[o for o in items if o['t']!='platform' or (o['x'],o['y']) not in caps]
def points(i,j):
 x,y=profile[i];u,v=profile[j]
 if j<=i+1:return [i]
 err,n=max((abs(b-y-(v-y)*(a-x)/(u-x)),k) for k,(a,b) in enumerate(profile[i+1:j],i+1))
 return points(i,n)+points(n,j) if err>2.5 else [i]
idx=points(0,len(profile)-1)+[len(profile)-1]
for i,j in zip(idx,idx[1:]+[len(profile)]):
 x,y=profile[i]
 items.append(dict(t='ground',x=x,y=y,samples=profile[i+1:j],original=profile[i:j+1:j-i]))
print(len(items),len(idx),len(profile))
Path('Atelier/island.json').write_text(json.dumps(dict(name='Angel Island',island=True,finish=34512,items=items),separators=(',',':')))
