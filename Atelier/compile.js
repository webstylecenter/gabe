'use strict';
const forgeTypes=['lava','jet','surge','plate','pillar','press','cube','piston'];
// The preview and exported profile use the same vertices, including imported samples.
function segment(o,q){
 const w=q?q.x-o.x:o.w,h=q?q.y-o.y:o.h||0,bend=o.bend||0;
 if(q&&o.samples&&!bend&&JSON.stringify(o.original)===JSON.stringify([[o.x,o.y],[q.x,q.y]]))
  return [[o.x,o.y],...o.samples,[q.x,q.y]];
 // A legacy height profile must stay single-valued. Limit a sloped
 // fillet to a horizontal or vertical tangent, without introducing a pit.
 if(q&&o.t==='ground'&&bend&&w>0&&h){
  const angle=Math.atan2(Math.abs(h),w),len=Math.hypot(w,h);
  const limit=len*.5*Math.tan(Math.min(angle,Math.PI/2-angle)*.5);
  // Beyond a circular tangent, tighten the corner as a superellipse.
  // Sampling in angle preserves the vertical end without folding back in X.
  if(Math.abs(bend)>limit && Math.abs(h)>=w*.75){
   const power=Math.max(.35,1.7/(1+(Math.abs(bend)-limit)/Math.min(w,Math.abs(h))*3));
   const reverse=bend*h>0;
   return Array.from({length:65},(_,i)=>{
    if(!i)return [o.x,o.y];if(i===64)return [q.x,q.y];
    const t=(reverse?64-i:i)*Math.PI/128;
    const u=Math.sin(t)**power,v=1-Math.cos(t)**power;
    return [o.x+w*(reverse?1-u:u),o.y+h*(reverse?1-v:v)]
   })
  }
  const sag=Math.sign(bend)*Math.min(limit,Math.abs(bend));
  const count=Math.max(8,Math.min(6000,Math.ceil(len/3)));
  return Array.from({length:count+1},(_,i)=>i===count?[q.x,q.y]:arcPoint([o.x,o.y,sag],[q.x,q.y],i/count))
 }
 const n=bend?Math.max(4,Math.min(6000,Math.ceil(w/6))):1;
 return Array.from({length:n+1},(_,i)=>[o.x+w*i/n,o.y+h*i/n+4*bend*(i/n)*(1-i/n)]);
}
// Paths retain drawing order. Each node stores the signed normal offset of
// the edge leading to its successor. Split at every turn in X for the engine.
function isBlock(o){return !!o?.nodes&&['platform','wall','solid'].includes(o.t)}
function arcPoint(a,b,t){
 const [x,y,s=0]=a,dx=b[0]-x,dy=b[1]-y,len=Math.hypot(dx,dy);
 if(!s||!len)return [x+t*dx,y+t*dy];
 const half=len*.5,offset=(s*s-half*half)/(2*s),angle=-4*Math.atan(s/half)*t;
 const u=half*(1-Math.cos(angle))+offset*Math.sin(angle);
 const v=offset*(1-Math.cos(angle))-half*Math.sin(angle);
 return [x+(dx*u-dy*v)/len,y+(dy*u+dx*v)/len]
}
function outline(o,cap=false){
 const ps=o.nodes,points=[];
 for(let i=0;i<ps.length;i++){
  const [x,y,bend=0]=ps[i],next=ps[(i+1)%ps.length];
  points.push([o.x+x,o.y+y]);
  if(!bend||(!o.closed&&i===ps.length-1))continue;
  const dx=next[0]-x,dy=next[1]-y,len=Math.hypot(dx,dy);
  if(isBlock(o)){
   const n=2*Math.min(128,Math.max(3,Math.ceil((len+Math.abs(bend)*3)/10)));
   for(let j=1;j<n;j++){
    const [u,v]=arcPoint(ps[i],next,j/n);
    points.push([o.x+u,o.y+v])
   }
   continue
  }
  const n=Math.min(128,Math.ceil(len/6));
  for(let j=1;j<n;j++){
   const u=j/n,d=bend*4*u*(1-u)/len;
   points.push([o.x+x+dx*u-dy*d,o.y+y+dy*u+dx*d]);
  }
 }
 if(cap&&!o.closed&&points.length){
  points.push([points.at(-1)[0],2500],[points[0][0],2500]);
 }
 return points
}
function carve(o,emit){
 if(o.nodes.length<3||o.nodes.length>512)throw Error('Use 3–512 nodes per contour');
 const ps=outline(o,true),edges=[];
 if(ps.length>3000)throw Error('Split this contour into smaller sections');
 for(let i=0;i<ps.length;i++){
  const [x,y]=ps[i],[u,v]=ps[(i+1)%ps.length];
  if(x===u)continue;
  edges.push({l:Math.min(x,u),r:Math.max(x,u),at:a=>y+(a-x)*(v-y)/(u-x)});
 }
 const cuts=[...new Set(ps.map(p=>p[0]))].sort((a,b)=>a-b);
 let count=0;
 for(let j=1;j<cuts.length;j++){
  const l=cuts[j-1],r=cuts[j],mid=(l+r)/2;
  if(r-l<.00001)continue;
  const hits=edges.filter(e=>e.l<mid&&e.r>mid).sort((a,b)=>a.at(mid)-b.at(mid));
  for(let i=0;i+1<hits.length;i+=2){
   const f=hits[i],c=hits[i+1],base=f.at(l),rise=f.at(r)-base;
   const h=c.at(l)-base,h2=c.at(r)-f.at(r);
   if(h<-.001||h2<-.001)throw Error('Contour crosses itself near X '+Math.round(mid));
   if(h+h2<.001)continue;
   emit('cut',l,base,r-l,rise,Math.max(0,h),Math.max(0,h2));count++;
  }
 }
 if(!count)throw Error('Contour has no interior. Add a turn or close a wider shape.')
}
function blockLevels(o,x){
 const levels=[];
 carve(o,(_,left,base,w,rise,h,end)=>{
  if(x>=left-1e-6&&x<=left+w+1e-6)levels.push(base+h+(rise+end-h)*(x-left)/w)
 });
 return levels
}
function startPoint(m){
 const o=m.items.find(q=>q.startBlock);
 if(!o)return null;
 const xs=outline(o).map(q=>q[0]),l=Math.min(...xs),r=Math.max(...xs);
 const x=o.spawnOffset==null?l+(r-l)*.25:Math.min(r,Math.max(l,o.x+o.spawnOffset));
 return [x,Math.max(...blockLevels(o,x))]
}
// Sample the same straight segments as the exported collision surfaces.
function supportLevels(model,x){
 const levels=[];
 const add=(o,p,q)=>{
  const path=segment(p,q);
  for(let i=1;i<path.length;i++){
   const [a,b]=path[i-1],[c,d]=path[i];
   if(x>=a&&x<=c&&c>a){levels.push({o,y:b+(d-b)*(x-a)/(c-a)});return}
  }
 };
 const ground=model.items.filter(q=>q.t==='ground').sort((a,b)=>a.x-b.x);
 if(ground.length){
  const k=ground.findIndex(q=>q.x>x);
  if(k<=0)levels.push({o:null,y:ground[k===0?0:ground.length-1].y});
  else add(null,ground[k-1],ground[k])
 }
 for(const p of model.items){
  if(isBlock(p)){
   // Avoid carving distant blocks for every patrol sample in large caves.
   const dx=x-p.x;
   if(p.nodes.every(([u,,bend])=>!bend&&u<dx-1e-6) ||
      p.nodes.every(([u,,bend])=>!bend&&u>dx+1e-6))continue;
   try{for(const y of blockLevels(p,x))if(!levels.some(l=>l.o===p&&Math.abs(l.y-y)<.01))levels.push({o:p,y})}catch{}
   continue
  }
  if(x<p.x||x>p.x+p.w)continue;
  if(['wall','platform','solid','ramp','bridge','cave'].includes(p.t))add(p,p)
 }
 return levels
}
function crumbleSide(model,o){
 if(o.side===1||o.side===-1)return o.side;
 const distance=(x,y)=>Math.min(Infinity,...supportLevels(model,x).map(q=>Math.abs(q.y-y)));
 const left=distance(o.x-.01,o.y),right=distance(o.x+o.w+.01,o.y+o.h);
 return Math.abs(left-right)<.1?(o.h>0?1:-1):left<right?-1:1
}
function lipDepth(o,u,side){
 return 12+Math.min(84,o.w/16*9)*(side<0?1-u:u)
}
function treeSocket(tree){
 const id=tree.model||0;
 if(!id)return [tree.x+Math.min(tree.w*.28,42),tree.y+tree.h*.63-19];
 const reach=Math.min(46,Math.max(24,tree.w*[0,.30,.32,.29][id]));
 return [tree.x+reach,tree.y+Math.max(41,tree.h*[0,.55,.49,.53][id])-19]
}
function mounted(o,m){
 const tree=o.treeId&&m.items.find(q=>q.t==='tree'&&q.id===o.treeId);
 if(!tree)return o;
 const [x,y]=treeSocket(tree);
 return {...o,x,y}
}
function courseExtent(m){
 if(m.island||!m.freeEnd)return m.finish;
 let end=1024;
 for(const o of m.items){
  if(o.nodes){for(const [x] of outline(o))end=Math.max(end,x+384)}
  else end=Math.max(end,o.x+(o.t==='ground'?0:(o.w||0)+384))
 }
 return Math.min(48000,Math.ceil(end/64)*64)
}

// Entry and exit are offsets from the bottom of the loop. Each straight
// lead meets the running circle at a tangent in the chosen travel direction.
function loopRoutes(o){
 const r=o.w;
 return o.routes??[{ix:-r,iy:0,ox:r,oy:0,dir:1},{ix:r,iy:0,ox:-r,oy:0,dir:-1}]
}
function loopLead(o,route,exit){
 const r=o.w,dx=exit?route.ox:route.ix,dy=(exit?route.oy:route.iy)-r;
 const dist=Math.max(r,Math.hypot(dx,dy)),bearing=Math.atan2(dx,-dy);
 const angle=bearing+(exit?-1:1)*route.dir*Math.acos(r/dist);
 return {angle,length:Math.sqrt(Math.max(0,dist*dist-r*r)),
  end:[o.x+dist*Math.sin(bearing),o.y+r-dist*Math.cos(bearing)],
  join:[o.x+r*Math.sin(angle),o.y+r-r*Math.cos(angle)]}
}
function compile(m){
 m={...m,finish:courseExtent(m)};
 const goals=m.items.filter(o=>o.t==='pole'||o.t==='boss');
 function invalid(o,msg){return Object.assign(Error(msg),{itemIndex:m.items.indexOf(o)})}
 if(goals.length>1)throw invalid(goals[1],'Use a single finish pole or boss');
 let strips=0,group=0;
 const rows=[], pts=m.items.filter(o=>o.t==='ground').sort((a,b)=>a.x-b.x);
 if(!(m.finish>=512&&m.finish<=48000)||(!m.blocks&&pts.length<2))throw Error('Use at least two ground nodes and a length of 512–48000.');
 const line=(t,...v)=>{
  while(v.length<8)v.push(0);
  if(!v.every(n=>Number.isFinite(n)&&Math.abs(n)<=60000)||Math.abs(v[1])>2400||Math.abs(v[3])>3200)throw Error('Invalid position for '+t);
  rows.push(t+' '+v.join(' '));
 };
 const need=(o,ok,msg)=>{if(!ok)throw invalid(o,msg+' (x '+o.x+')')};
 if(m.blocks){
  const blocks=m.items.filter(o=>!o.fragile&&(isBlock(o)||['platform','wall','solid'].includes(o.t)));
  const edges=o=>isBlock(o)?outline(o).map(p=>p[0]):[o.x,o.x+o.w];
  const start=blocks.find(o=>o.startBlock);
  if(blocks.length){
   const left=Math.min(...(start?[start]:blocks).map(o=>Math.min(...edges(o))));
   const right=Math.max(...blocks.map(o=>Math.max(...edges(o))));
   if(right>left)line('viewBounds',left,0,right-left)
  }
  if(pts.length||m.island)throw Error('Block courses cannot contain legacy ground nodes');
  line('blocks',0,0);
  if(!m.items.some(o=>o.t==='start')){
   const spawn=startPoint(m);
   if(!spawn||!Number.isFinite(spawn[1]))throw Error('Set a start block or test spawn');
   if(spawn[1]<=m.deathY)throw invalid(m.items.find(o=>o.startBlock),'Move the start above the death line');
   line('start',...spawn)
  }
 }
 if(![0,1,2,3].includes(m.camera??2))throw Error('Unknown camera');
 line('camera',m.camera??2,0);
 if(m.deathY!=null)line('death',0,m.deathY);
 pts.forEach((p,i)=>{
  line('ground',p.x,p.y);
  const q=pts[i+1];if(!q)return;
  if(p.x===q.x)return;
  const curve=segment(p,q);
  curve.slice(1,-1).forEach(([x,y])=>line('ground',x,y));
  if(p.bend&&p.y!==q.y){
   const left=curve[1],right=curve.at(-2);
   const exit=Math.atan2(q.y-right[1],q.x-right[0]);
   const reverse=Math.atan2(p.y-left[1],left[0]-p.x);
   line('fillet',p.x,p.y,q.x-p.x,q.y-p.y,
    pts[i+2]?.x===q.x||pts[i+2]?.y<=q.y+2?Math.max(0,exit):0,
    pts[i-1]?.x===p.x||pts[i-1]?.y<=p.y+2?Math.max(0,reverse):0);
  }
 });
 let decks=0,parts=0;
 let forgeCount=0;
 const limits={pool:128,cave:256,mega:31,bot:512,fall:96,tube:90,tv:1024,loop:160};
 if(m.environment){
  if(![1,2,3,4,5].includes(m.environment))throw Error('Unknown environment');
  line('environment',m.environment,0)
 }
 if(m.freeEnd&&!m.island&&!goals.length)line('free');
 for(const item of m.items){
  try{
  const o=mounted(item,m);
  const {t,x,y,w=0,h=0,a=0,b=0,c=0,d=0,depth=48}=o;
  if(Object.hasOwn(limits,t))need(o,--limits[t]>=0,'Too many objects of type '+t);
  if(['ground','note'].includes(t))continue;
  if(isBlock(o)){
   need(o,o.closed,'Close the block');
   if(o.fragile){
    need(o,!o.startBlock,'The start block cannot crumble');
    ++group
   }
   carve(o,(_,l,base,width,rise,left,right)=>{
    if(o.fragile){
     const n=Math.ceil(width/16);
     for(let i=0;i<n;i++){
      const lo=left+(right-left)*i/n,hi=left+(right-left)*(i+1)/n;
      line('shard',l+width*i/n,base+rise*i/n+lo,width/n,rise/n+hi-lo,lo,hi,group,Math.floor(Math.abs(l+width*i/n-o.x)/16));
      need(o,++parts<=2900,'Too many breakable pieces')
     }
     return
    }
    if(++strips>10000)throw Error('Too many curved segments');
    line('block',l,base+left,width,rise+right-left,left,right,{wall:30,platform:31,solid:32}[t])
   });
   continue
  }
  if(t==='cork'){
   need(o,w>=128&&w<=2048&&h>=32&&h<=320,'Check corkscrew width and height');
   line(t,x,y,w,h);continue
  }
  if(forgeTypes.includes(t)){
   need(o,++forgeCount<=256&&w>=8&&w<=4096&&h>=0&&h<=3200&&b>=30&&b<=3600&&c>=0,'Check mechanism size, cycle or phase');
   if(t==='surge')need(o,a>=1&&a<=24&&c<w,'Trigger must be inside the chase');
   if(t==='plate'||t==='press')need(o,Number.isInteger(a)&&a>=(t==='plate'?1:0)&&a<=255,'Use a whole channel number');
   if(t==='press'&&a)need(o,m.items.some(p=>p.t==='plate'&&p.a===a),'Add a matching pressure plate');
   line('forge',x,y,w,h,forgeTypes.indexOf(t),a,b,c);continue
  }
  if(t==='kill'){need(o,w>0&&depth>0,'Check death block dimensions');line('kill',x,y,w,depth);continue}
  if(t==='contour'){carve(o,(...row)=>{if(++strips>2048)throw Error('Too many contour segments');line(...row)});continue}
  if(t==='pole'||t==='boss'){need(o,x>=0&&x<=m.finish,'Goal outside level');line(t,x,y,0,0,t==='boss'?a:0,t==='boss'?b:0);continue}
  if(t==='ceilingSpike'||t==='spike'){
   need(o,(!w||w>=4&&w<=4096)&&(!h||h>=4&&h<=2400),'Check spike dimensions');
   const direction=o.direction??(t==='spike'?0:2),interval=o.interval??0,phase=o.phase??0;
   need(o,[0,1,2,3].includes(direction)&&Number.isInteger(interval)&&interval>=0&&interval<=3600&&Number.isInteger(phase)&&phase>=0&&phase<=7200,'Check spike direction, interval and phase');
   if(interval||direction%2)line('teeth',x,y,w||46,h||32,direction,interval,phase);
   else line(direction===2?'ceilingSpike':'spike',x,y,w||46,h||32);
   continue
  }
  if(t==='bot'&&a===2&&h)need(o,h>=1&&h<=2400,'Check jump height');
  if(t==='pool'||t==='logs'){
   need(o,h<=-16&&h>=-3200&&w>=16&&w<=4096,'Check width and drop');
   if(t==='pool')line(t,x,y,w,h);
   else {
    need(o,Number.isInteger(a)&&a>=2&&a<=16,'Choose 2–16 logs');
    for(let i=0;i<a;i++)line('deck',x,y,w,h,17,Math.round(480*i/a));
    decks+=a;parts+=a
   }
   continue
  }
  if(t==='spring'){line(t,x,y,0,0,a,o.angle||0);continue}
  if(['path','start','ring','post','mega','switch','swing','tv','spring','bot'].includes(t)){
   if(t==='bot')need(o,a>=0&&a<=10&&b>=0&&b<=4&&c>=0&&c<=16&&w>=0&&w<=4096,'Check enemy settings');
   line(t,x,y,w,h,a,b,c,d);continue;
  }
  if(['fern','hatch','drawbridge','crates'].includes(t)){
   need(o,Number.isInteger(a)&&a>=0&&a<=(t==='crates'?1:15)&&[0,1].includes(b),'Check mine mechanism settings');
   line(t,x,y,0,0,a,b);
   decks+=t==='crates'?3:t==='fern'?0:1;
   parts+=t==='crates'?3:t==='fern'?1:8;
   continue
  }
  if(t!=='lantern')need(o,w>=1&&w<=4096,'Width must be 1–4096');
  if(t==='lantern'||t==='shaft'){
   need(o,o.layer===-1,'Place lighting in the background');
   if(t==='lantern')need(o,[0,1,2,3].includes(o.mount),'Choose a lantern attachment');
   else need(o,w>=24&&w<=800&&h>=32&&h<=1800,'Check daylight dimensions');
   line('decor',x,y,t==='lantern'?24:w,t==='lantern'?40:h,t==='lantern'?3:4,-1,0,o.mount||0);continue
  }
  if(t==='cave'){
   need(o,w>=16&&o.clearance>=52&&o.clearance<=1200&&Math.abs(o.bend||0)<=1600,'Check cave length, bend and clearance');
   line(t,x,y,w,h,o.clearance,o.bend||0);continue;
  }
  if(['cliff','bush','tree'].includes(t)){
   need(o,h>=8&&h<=2000&&Math.abs(o.layer)===1,'Check scenery layer and height');
   const model=t==='tree'?o.model??0:0;
   need(o,Number.isInteger(model)&&model>=0&&model<=3,'Unknown palm model');
   line('decor',x,y,w,h,['cliff','bush','tree'].indexOf(t),o.layer,t==='tree'&&o.id&&m.items.some(q=>q.treeId===o.id)?1:0,model);continue
  }
  if(t==='ramp'){need(o,w>=16&&h>=0&&a>=1&&a<=20&&depth<=512,'Ramp must rise to the right');line(t,x,y,w,h,a,depth,o.bend||0);continue}
  if(t==='loop'){
   need(o,w>=40&&w<=256,'Radius must be 40–256');
   line(t,x,y,w,h,a,b);
   if(!m.island && o.routes){
    need(o,[1,2].includes(o.routes.length),'Choose one or two routes');
    for(const route of o.routes){
     need(o,[1,-1].includes(route.dir),'Choose a loop direction');
     const start=loopLead(o,route,false),end=loopLead(o,route,true);
     line('lead',x,y,start.angle,end.angle,start.length,end.length,route.dir)
    }
   }
   continue
  }
  if(t==='tube')need(o,w>=96&&Math.abs(a)<=180&&b>=0&&b<=8,'Check tunnel length, amplitude and waves');
  if(t==='pendulum'){
   need(o,b>=16&&b<=512&&w===64,'Use a 64-wide platform and chain length of 16–512');
   line('deck',x,y+b,64,0,6,b,.63);parts+=2;decks++;continue
  }
  if(t==='move')need(o,b>=30&&b<=3600&&Math.abs(a)<=2400,'Check travel time and distance');
  if(t==='fall')need(o,w<=1024,'Waterfall too wide');
  if(['vine','fall','tube','move'].includes(t)){line(t,x,y,w,h,a,b);continue}
  const k=({platform:11,solid:25,wall:0,bridge:1,rope:21,crumble:28,gate:26,brick:9,rock:18,drum:8,flip:23,mist:24,lift:16,deck:a})[t];
  need(o,Number.isInteger(k),'Unknown object '+t);
  if([1,21,28].includes(k))need(o,w>=16&&w%16===0,'Use multiples of 16 for bridges and cliffs');
  if([0,18,25,26].includes(k))need(o,depth>=1&&depth<=2400,'Check thickness');
  line('deck',x,y,w,h,k,[0,18,25,26].includes(k)?depth:t==="crumble"?crumbleSide(m,o):b,o.bend||0);
  parts+=[1,21,28].includes(k)?w/16:k===9?8:1;decks++;
  }catch(error){
   error.itemIndex=m.items.indexOf(item);
   throw error
  }
 }
 if(decks>1400||parts>2900||rows.length>19999)throw Error('Too many objects in one course.');
 const music=m.music||'';
 if(music!=='-'&&music&&(typeof music!=='string'||!/^([^\\/:*?"<>|\x00-\x1f]+)\.mp3$/i.test(music)||/^(13|15|16|17)(?!\d)/.test(music)))throw Error('Choose a level MP3 from Content/Music');
 return ['Atelier1 '+Number(!!m.island)+' '+m.finish,...rows,'end',...(music?['music '+music]:[]),''].join('\n');
}
if(typeof module!=='undefined')module.exports=compile;
