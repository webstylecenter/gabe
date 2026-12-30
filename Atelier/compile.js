'use strict';
// The preview and exported profile use the same vertices, including imported samples.
function segment(o,q){
 const w=q?q.x-o.x:o.w,h=q?q.y-o.y:o.h||0,bend=o.bend||0;
 if(q&&o.samples&&!bend&&JSON.stringify(o.original)===JSON.stringify([[o.x,o.y],[q.x,q.y]]))
  return [[o.x,o.y],...o.samples,[q.x,q.y]];
 const n=bend?Math.max(4,Math.min(6000,Math.ceil(w/6))):1;
 return Array.from({length:n+1},(_,i)=>[o.x+w*i/n,o.y+h*i/n+4*bend*(i/n)*(1-i/n)]);
}
// Paths retain drawing order. Each node stores the signed normal offset of
// the edge leading to its successor. Split at every turn in X for the engine.
function outline(o,cap=false){
 const ps=o.nodes,points=[];
 for(let i=0;i<ps.length;i++){
  const [x,y,bend=0]=ps[i],next=ps[(i+1)%ps.length];
  points.push([o.x+x,o.y+y]);
  if(!bend||(!o.closed&&i===ps.length-1))continue;
  const dx=next[0]-x,dy=next[1]-y,len=Math.hypot(dx,dy);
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
 return [tree.x+Math.min(tree.w*.28,42),tree.y+tree.h*.63-19]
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
  if(o.t==='contour'){for(const [x] of outline(o))end=Math.max(end,x+384)}
  else end=Math.max(end,o.x+(o.t==='ground'?0:(o.w||0)+384))
 }
 return Math.min(48000,Math.ceil(end/64)*64)
}

function compile(m){
 m={...m,finish:courseExtent(m)};
 const goals=m.items.filter(o=>o.t==='pole'||o.t==='boss');
 if(goals.length>1)throw Error('Use a single finish pole or boss');
 let strips=0;
 const rows=[], pts=m.items.filter(o=>o.t==='ground').sort((a,b)=>a.x-b.x);
 if(!(m.finish>=512&&m.finish<=48000)||pts.length<2)throw Error('Use at least two ground nodes and a length of 512–48000.');
 const line=(t,...v)=>{
  while(v.length<8)v.push(0);
  if(!v.every(n=>Number.isFinite(n)&&Math.abs(n)<=60000)||Math.abs(v[1])>2400||Math.abs(v[3])>3200)throw Error('Invalid position for '+t);
  rows.push(t+' '+v.join(' '));
 };
 const need=(o,ok,msg)=>{if(!ok)throw Error(msg+' (x '+o.x+')')};
 pts.forEach((p,i)=>{
  line('ground',p.x,p.y);
  const q=pts[i+1];if(!q)return;
  if(p.x===q.x)return;
  segment(p,q).slice(1,-1).forEach(([x,y])=>line('ground',x,y));
 });
 let decks=0,parts=0;
 const limits={pool:128,cave:256,mega:31,bot:512,fall:96,tube:90,tv:1024,loop:160};
 if(m.environment){
  if(![1,2].includes(m.environment))throw Error('Unknown environment');
  line('environment',m.environment,0)
 }
 if(m.freeEnd&&!m.island&&!goals.length)line('free');
 for(const item of m.items){
  const o=mounted(item,m);
  const {t,x,y,w=0,h=0,a=0,b=0,c=0,d=0,depth=48}=o;
  if(Object.hasOwn(limits,t))need(o,--limits[t]>=0,'Too many objects of type '+t);
  if(['ground','note'].includes(t))continue;
  if(t==='contour'){carve(o,(...row)=>{if(++strips>2048)throw Error('Too many contour segments');line(...row)});continue}
  if(t==='pole'||t==='boss'){need(o,x>=0&&x<=m.finish,'Goal outside level');line(t,x,y,0,0,t==='boss'?a:0,t==='boss'?b:0);continue}
  if(t==='ceilingSpike'){line(t,x,y);continue}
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
  if(['path','start','ring','post','spike','mega','switch','swing','tv','spring','bot'].includes(t)){
   if(t==='bot')need(o,a>=0&&a<=8&&b>=0&&b<=4&&c>=0&&c<=16&&w>=0&&w<=4096,'Check enemy settings');
   line(t,x,y,w,h,a,b,c,d);continue;
  }
  need(o,w>=1&&w<=4096,'Width must be 1–4096');
  if(t==='cave'){
   need(o,w>=16&&o.clearance>=52&&o.clearance<=1200&&Math.abs(o.bend||0)<=1600,'Check cave length, bend and clearance');
   line(t,x,y,w,h,o.clearance,o.bend||0);continue;
  }
  if(['cliff','bush','tree'].includes(t)){
   need(o,h>=8&&h<=2000&&Math.abs(o.layer)===1,'Check scenery layer and height');
   line('decor',x,y,w,h,['cliff','bush','tree'].indexOf(t),o.layer,t==='tree'&&o.id&&m.items.some(q=>q.treeId===o.id)?1:0);continue
  }
  if(t==='ramp'){need(o,w>=16&&h>=0&&a>=1&&a<=20&&depth<=512,'Ramp must rise to the right');line(t,x,y,w,h,a,depth,o.bend||0);continue}
  if(t==='loop')need(o,w>=40&&w<=256,'Radius must be 40–256');
  if(t==='tube')need(o,w>=96&&Math.abs(a)<=180&&b>=0&&b<=8,'Check tunnel length, amplitude and waves');
  if(t==='move')need(o,b>=30&&b<=3600&&Math.abs(a)<=2400,'Check travel time and distance');
  if(t==='fall')need(o,w<=1024,'Waterfall too wide');
  if(['vine','fall','loop','tube','move'].includes(t)){line(t,x,y,w,h,a,b);continue}
  const k=({platform:11,solid:25,wall:0,bridge:1,rope:21,crumble:28,gate:26,brick:9,rock:18,drum:8,flip:23,mist:24,lift:16,deck:a})[t];
  need(o,Number.isInteger(k),'Unknown object');
  if([1,21,28].includes(k))need(o,w>=16&&w%16===0,'Use multiples of 16 for bridges and cliffs');
  if([0,18,25,26].includes(k))need(o,depth>=1&&depth<=2400,'Check thickness');
  line('deck',x,y,w,h,k,[0,18,25,26].includes(k)?depth:t==="crumble"?crumbleSide(m,o):b,o.bend||0);
  parts+=[1,21,28].includes(k)?w/16:k===9?8:1;decks++;
 }
 if(decks>1400||parts>2900||rows.length>19999)throw Error('Too many objects in one course.');
 return ['Atelier1 '+Number(!!m.island)+' '+m.finish,...rows,'end',''].join('\n');
}
if(typeof module!=='undefined')module.exports=compile;
