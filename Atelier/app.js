'use strict';
const $=id=>document.getElementById(id), map=$('map'),ctx=map.getContext('2d'),mini=$('mini');
const defs={
 lantern:['Mine lantern'],shaft:['Daylight shaft',164,320],
 lava:['Lava pool',224,128],jet:['Fire drop',20,120],surge:['Lava chase',1024,176],plate:['Pressure plate',40],pillar:['Rising pillar',80,160],press:['Spike press',112,128],cube:['Push block',32],piston:['Piston',64,144],cork:['Corkscrew',384,144],
 node:['Add node'],kill:['Death block',96,0,48],three:['3 rings'],
 pool:['Water zone',384,-160],logs:['Falling logs',72,-560],ceilingSpike:['Ceiling spikes'],
 contour:['Contour'],circle:['Circle'],hspring:['Side spring'],dspring:['Diagonal'],pole:['Finish pole'],boss:['Boss'],
 cave:['Cave',320,0],cliff:['Rock face',176,132],bush:['Ferns',92,68],tree:['Tree',128,240],
 ground:['Ground node'],platform:['Platform',144],wall:['Floor / wall',96,0,48],ramp:['Ramp',176,80,24],solid:['Leaf wall',112,0,160],
 loop:['Loop',96],big:['Large loop',152],tube:['Tunnel',384,-64],vine:['Zip line',304,-96],pendulum:['Chain platform',64],fern:['Hanging fern'],hatch:['Split bridge'],drawbridge:['Rising bridge'],crates:['Circling crates'],swing:['Swing'],move:['Moving deck',96,96],lift:['Lift',56,160],bridge:['Bridge',192],rope:['Rope bridge',192],crumble:['Crumble',96],brick:['Weak wall',32],rock:['Boulder',44,0,40],gate:['Dash wall',32,0,128],flip:['Flip step',48],mist:['Mist stone',58],drum:['Spike drum',128],fall:['Waterfall',160],
 ring:['Ring'],mega:['Megaring'],tv:['Monitor'],spring:['Spring'],spike:['Spikes'],post:['Checkpoint'],start:['Test spawn'],note:['AI note'],switch:['Sluice'],path:['Map tunnel'],deck:['Scene prop'],bot:['Enemy']};
const groups={'Build':'node ground contour circle cave pool platform wall ramp solid kill loop big cork tube','Marble':'lava jet pillar press piston cube plate surge','Objects':'ring three mega tv spring hspring dspring spike ceilingSpike post pole boss start note','Mine':'fern hatch drawbridge crates','Mechanisms':'move lift pendulum logs bridge rope crumble brick rock gate vine swing fall flip mist drum switch'};
const kinds=['Crab','Wasp','Fish','Crawler','Ambush','Missile','Electric fish','Fire flower','Monkey','Bat','Spiked caterpillar'];
const bots={kani:['Crab',0],hachi:['Wasp',1],buta:['Bomber',3],mogura:['Mole',4],fish:['Piranha',2],aruma:['Armadillo',3],musi:['Beetle',3],kamere:['Chameleon',4],yado:['Hermit',0],bat:['Bat',9],usa:['Rabbit',3],brobo:['Robot',5],uni:['Urchin',6],imo:['Caterpillar',10],saru:['Coconut',8],hitode:['Starfish',6],kamaki:['Mantis',4],sandcr:['Sand crab',0],kumo:['Spider',3],mole:['Mole',4],mukade:['Centipede',3],pirani:['Piranha',2],fly:['Fly',1],gamera:['Turtle',3],hotal:['Firefly',1],roll:['Roller',3],soraku:['Cloud',1]};
const palette=['','182034','3e507c','7384a4','becbdb','f6fcff','f8d84d','ed9326','a23e26','612534','f44352','b92141','ff9889','75d6d1','3696da','204c88'];
const presets=['1kani','1hachi','1fish','1musi','1kamere','1brobo','2pirani','1uni','2saru','1bat','1imo'];
let sprites={},images={},island,m,sel=null,tool='pick',cam={x:390,y:84,s:1},W,H,drag,space=false,animate=false,stamp=0,dirty=true,timer;
const undo=[],redo=[],key='gale-studio-draft-1',num=x=>Math.round(x*100)/100,clamp=(n,a,b)=>Math.max(a,Math.min(b,n));
const linear=['kill','cave','ramp','platform','wall','vine','tube','bridge','rope','crumble','solid','pendulum','move','lift','gate','brick','rock','flip','mist','drum','deck'];
const slant=['cave','ramp','wall','platform','vine','tube','crumble'];
const isBot=k=>!!sprites[k];
function create(k,x,y){
 if(isBot(k))return {t:'bot',skin:k,x,y,a:bots[k.slice(1)][1],b:0,c:1,d:-1,w:96};
 const [label,w,h,depth]=defs[k],o={t:k,x,y,w:w||0,h:h||0,depth};
 if(k==='contour'||k==='circle')return {x,y,t:'contour',closed:true,nodes:k==='circle'?roundNodes(84):[[-90,0],[-60,45],[100,45],[65,0,18],[0,-36],[-80,-36]]};
 if(k==='hspring'||k==='dspring')return {...create('spring',x,y),angle:k==='hspring'?90:45};
 if(forgeTypes.includes(k))Object.assign(o,{a:k==='plate'?1:k==='surge'?3:0,b:k==='jet'?150:240,c:k==='surge'?160:0});
 if(k==='pendulum')o.b=80;
 if(k==='logs')o.a=10;
 if(k==='boss')o.a=6;
 if(k==='tree')o.rooted=true;
 if(k==='cave')o.clearance=104;
 if(scenic.includes(k))o.layer=activeLayer;
 if(k==='ramp')o.a=8;
 if(k==='big')o.t='loop';
 if(o.t==='loop'&&!m?.island)o.routes=loopRoutes(o);
 if(k==='tv')o.a=6;
 if(k==='lantern')Object.assign(o,{mount:0,layer:-1});
 if(k==='shaft')o.layer=-1;
 if(k==='spring')o.a=12;
 if(k==='tube')Object.assign(o,{a:36,b:2});
 if(k==='fern')Object.assign(o,{a:1,b:0});
 if(k==='hatch'||k==='drawbridge')o.a=1;
 if(k==='crates')o.a=0;
 if(k==='move')Object.assign(o,{a:160,b:240});
 if(k==='note')o.text='';
 return o;
}
// Turn a height profile into independent editable pieces. Subtract the old
// openings before removing the profile so tunnels retain their upper routes.
function convertTerrain(){
 const source=ground(),items=[],cuts=[];
 for(const o of m.items){
  if(o.t==='contour')carve(o,(_,x,y,w,h,a,b)=>cuts.push({x,y,w,h,a,b}));
  if(o.t==='cave'){
   const ps=segment(o);
   for(let i=1;i<ps.length;i++){
    const [x,y]=ps[i-1];
    cuts.push({x,y,w:ps[i][0]-x,h:ps[i][1]-y,a:o.clearance,b:o.clearance})
   }
  }
 }
 const low=Math.min(...source.map(o=>o.y),...cuts.map(q=>q.y))-192;
 const deathY=m.deathY??Math.max(-2400,Math.min(low-80,-480));
 function piece(top,base){
  const [x,y]=top[0],last=top.at(-1),w=last[0]-x;
  if(w<.001)return;
  const nodes=[...top,...base.slice().reverse()].map(([a,b])=>[a-x,b-y]);
  items.push({t:'wall',x,y,w,h:last[1]-y,nodes,closed:true})
 }
 for(let i=1;i<source.length;i++){
  const a=source[i-1],b=source[i];if(a.x===b.x)continue;
  const ps=segment(a,b),under=cuts.filter(q=>q.x<b.x&&q.x+q.w>a.x);
  if(!under.length){
   const bottom=Math.min(...ps.map(p=>p[1]))-144;
   for(let j=0;j<ps.length-1;j+=480){
    const top=ps.slice(j,j+481);
    piece(top,[[top[0][0],bottom],[top.at(-1)[0],bottom]])
   }
   continue
  }
  const xs=[...new Set([...ps.map(p=>p[0]),...under.flatMap(q=>[q.x,q.x+q.w]).filter(x=>x>a.x&&x<b.x)])].sort((a,b)=>a-b);
  for(let j=1;j<xs.length;j++){
   const l=xs[j-1],r=xs[j],mid=(l+r)/2;
   let high=[atLine(ps,l),atLine(ps,r)];
   for(const q of under.filter(q=>mid>=q.x&&mid<q.x+q.w).sort((a,b)=>b.y-a.y)){
    const floor=[l,r].map(x=>q.y+q.h*(x-q.x)/q.w);
    if(floor[0]+floor[1]>=high[0]+high[1])continue;
    const roof=[l,r].map((x,k)=>Math.min(high[k],floor[k]+q.a+(q.b-q.a)*(x-q.x)/q.w));
    if(roof[0]+roof[1]<high[0]+high[1]-.001)piece([[l,high[0]],[r,high[1]]],[[l,roof[0]],[r,roof[1]]]);
    high=floor
   }
   piece([[l,high[0]],[r,high[1]]],[[l,low],[r,low]])
  }
 }
 const next={...m,blocks:true,deathY,items};
 if(!items.length)throw Error('No ground spans to convert');
 if(source[0].x===0)items.unshift(makeBlock({...create('wall',-64,source[0].y),w:64,depth:144}));
 items[0].startBlock=true;
 if(source[0].x===0)items[0].spawnOffset=64;
 if(source.at(-1).x<m.finish)items.push(makeBlock({...create('wall',source.at(-1).x,source.at(-1).y),w:m.finish-source.at(-1).x,depth:144}));
 for(const original of m.items){
  if(['ground','cave','contour'].includes(original.t))continue;
  const o=structuredClone(original);
  if(blockTypes.includes(o.t)&&!o.nodes)makeBlock(o);
  items.push(o)
 }
 for(const tree of items.filter(q=>q.t==='tree'&&q.rooted&&!q.supportId)){
  const level=supportLevels(next,tree.x).sort((a,b)=>Math.abs(a.y-tree.y)-Math.abs(b.y-tree.y))[0];
  rootTree(tree,tree.y,level||null)
 }
 compile(next);replace(next);toast('Converted to blocks · Ctrl+Z restores the original terrain')
}

function marbleVale(){
 const m={name:'Marble Vale',environment:4,blocks:true,camera:2,freeEnd:true,finish:5312,deathY:-320,items:[]};
 const put=(t,x,y,w=0,h=0,a=0,b=240,c=0)=>m.items.push({t,x,y,w,h,a,b,c});
 function floor(x,y,w,depth=320,rise=0){
  m.items.push({t:'wall',x,y,w,depth,closed:true,startBlock:x===-96,nodes:[[0,0],[w,rise],[w,rise-depth],[0,-depth]]})
 }
 function arc(x,y,n=5){for(let i=0;i<n;i++)put('ring',x+24*i,y+Math.round(30*Math.sin(i*Math.PI/(n-1))))}
 floor(-96,0,480);arc(148,35);
 put('lava',384,-50,392,270);
 put('pillar',440,-14,96,116,0,240,12);
 put('jet',562,-50,20,146,0,150,20);
 put('pillar',616,0,96,164,0,288,270);
 arc(448,137);arc(620,192);
 floor(776,80,224);floor(1000,80,320,400,-80);arc(819,117);
 put('post',1256,16);
 floor(1320,0,304);
 put('cube',1496,32,32);floor(1624,-32,40);put('plate',1624,-32,40,0,1);
 floor(1664,0,864);
 floor(1704,266,160,198);
 put('press',1728,46,112,112,1,160);
 arc(1896,28);
 put('press',2072,46,104,144,0,206,64);
 put('press',2312,46,112,144,0,226,60);
 floor(2528,0,816);
 put('post',2580,0);
 for(let i=0;i<3;i++){put('piston',2704+184*i,196,64,140,0,212,[0,47,4][i]);arc(2790+184*i,26,3)}
 put('post',3264,0);
 floor(3344,0,288);
 put('surge',3352,0,1184,196,5.85,240,112);
 floor(3632,0,256,320,56);arc(3712,72);
 floor(3888,56,208);put('lava',4096,0,92,320);arc(4096,98);
 floor(4188,56,270,376,-56);floor(4458,0,470);arc(4510,34);
 put('pole',4736,0);
 return m
}
function blank(){return {name:'My course',blocks:true,deathY:-288,freeEnd:true,finish:1024,items:[makeBlock({...create('wall',-64,0),w:256,depth:80,startBlock:true})]}}
function legacy(){ return {freeEnd:true,name:'My course',finish:4096,items:[create('ground',0,0),create('ground',4096,0)]}}
function demo(){
 const v=legacy();v.name='Playground';
 v.items.push(...[[256,0],[464,88],[640,88],[840,0]].map(([x,y])=>create('ground',x,y)),create('spring',120,0),create('tv',550,103),create('loop',1088,0),create('platform',176,144),create('move',740,128),create('post',1336,0),create('tube',1504,0),create('ground',1504,0),create('ground',1888,-64),create('ground',2112,-64),create('swing',2100,176),create('rope',2260,64));
 for(let i=0;i<6;i++)v.items.push(create('ring',184+i*24,168));
 for(let i=0;i<7;i++)v.items.push(create('ring',276+i*30,32+i*13));
 v.items.push({...create('1kani',448,97),b:3,w:120});
 return v;
}
function toast(s){$('toast').hidden=false;$('toast').textContent=s;clearTimeout(timer);timer=setTimeout(()=>$('toast').hidden=true,4400)}
const seriesKey='gale-studio-series-1',views=new Map();
const palms=[],palmNames=['Gale','Fan palm','Realistic','Animated'];
async function loadPalms(){
 const result=await fetch(api+'/palms');
 if(!result.ok)throw Error('Palm previews unavailable');
 const sources=await result.json();
 await Promise.all(sources.map(async(src,i)=>{
  const image=new Image();image.src=src;await image.decode();palms[i+1]=image
 }));
}
let revision,series,dragTab,api='',musicFiles=[],musicReady=false;
async function refreshMusic(){
 const response=await fetch(api+'/music',{cache:'no-store'});
 if(!response.ok)throw Error('Run Start-Gale-Studio.bat to connect to Content/Music');
 musicFiles=await response.json();musicReady=true
}
function activeEntry(){return series.levels.find(e=>e.id===series.active)}
function saveSeries(){
 activeEntry().level=m;
 try{localStorage.setItem(seriesKey,JSON.stringify(series));$('state').textContent='Draft saved'}
 catch{$('state').textContent='Storage full · Publish or export'}
}
function showTabs(){
 const tabs=$('tabs'),scroll=tabs.scrollLeft;
 tabs.replaceChildren();
 series.levels.forEach(({id,level},i)=>{
  const b=document.createElement('button'),title=document.createElement('span');
  b.draggable=true;b.setAttribute('role','tab');b.setAttribute('aria-selected',String(id===series.active));
  title.textContent=level.name||'Untitled';b.append(String(i+1),title);
  b.title='Drag to reorder · Alt + Left or Right to move';
  b.onclick=()=>openTab(id);
  b.ondragstart=e=>{dragTab=id;e.dataTransfer.setData('text/plain',id);e.dataTransfer.effectAllowed='move'};
  b.ondragover=e=>{if(dragTab){e.preventDefault();b.classList.add('over')}};
  b.ondragleave=()=>b.classList.remove('over');b.ondragend=()=>{dragTab=null};
  b.ondrop=e=>{e.preventDefault();b.classList.remove('over');moveTab(dragTab,i);dragTab=null};
  b.onkeydown=e=>{
   if(!['ArrowLeft','ArrowRight'].includes(e.key))return;
   e.stopPropagation();e.preventDefault();
   const j=clamp(i+(e.key==='ArrowLeft'?-1:1),0,series.levels.length-1);
   if(e.altKey)moveTab(id,j);else openTab(series.levels[j].id);
   tabs.children[j].focus()
  };
  tabs.append(b)
 });
 tabs.scrollLeft=scroll;$('removeTab').disabled=series.levels.length===1;
}
function moveTab(id,to){
 const entries=series.levels,from=entries.findIndex(e=>e.id===id);
 if(from<0||from===to)return;
 entries.splice(to,0,entries.splice(from,1)[0]);saveSeries();showTabs();
 $('tabs').children[to].scrollIntoView({block:'nearest',inline:'nearest'});
 toast('Order saved · Publish all to update Unreal')
}
function openTab(id){
 if(id===series.active)return;
 if(pen)return toast('Finish your contour first');
 views.set(series.active,{cam,undo:undo.splice(0),redo:redo.splice(0)});
 series.active=id;m=activeEntry().level;syncTrees();
 const v=views.get(id);
 cam=v?.cam||{x:320,y:m.environment===5?84:m.blocks?-64:80,s:Math.min(1,W/800)};
 if(v){undo.push(...v.undo);redo.push(...v.redo)}
 drag=null;switchLayer(0);library();choose('pick');showTabs();saveSeries();
 $('tabs').querySelector('[aria-selected=true]').scrollIntoView({block:'nearest',inline:'nearest'})
}
function newTab(level){
 if(pen)return toast('Finish your contour first');
 if(series.levels.length>=128)return toast('Level limit reached');
 const id=crypto.randomUUID();
 series.levels.push({id,level:structuredClone(level)});openTab(id)
}
$('addTab').onclick=()=>newTab(blank());
$('removeTab').onclick=()=>{
 const entries=series.levels,i=entries.indexOf(activeEntry());
 if(pen||entries.length<=1||!confirm('Remove '+m.name+' from this series? Export a copy first to keep it.'))return;
 const [removed]=entries.splice(i,1);openTab(entries[Math.min(i,entries.length-1)].id);views.delete(removed.id)
};
function remember(){undo.push(JSON.stringify(m));if(undo.length>70)undo.shift();redo.length=0}
function changed(refresh=true){
 syncTrees();m.finish=courseExtent(m);
 saveSeries();
 dirty=true;if(refresh){panel();showTabs()}
}
function historyStep(from,to){
 if(!from.length)return;to.push(JSON.stringify(m));m=JSON.parse(from.pop());library();choose("pick");changed()
}
function choose(k){pen=cursor=null;part=nodeIndex=-1;edge=null;wheelLock=null;movingRef(false);tool=k;sel=null;panel();dirty=true;document.querySelectorAll('[data-tool]').forEach(e=>e.classList.toggle('active',e.dataset.tool===k));map.style.cursor=k==='pick'?'default':k==='pan'?'grab':'crosshair';
 $('tip').textContent=k==='node'?'Click a block edge to add a node':k==='contour'?'Click nodes · Click first to close · Enter to open · Backspace to undo':k==='circle'?'Drag from center to set radius':k==='pick'?'Select a floor edge, then scroll over it to bend':k==='pan'?'Drag to pan':(isBot(k)?bots[k.slice(1)][0]:defs[k][0])+'  ·  Click to place'+(k==='ring'?' or drag a row':'')+'  ·  Returns to Select';
}
function replace(v){remember();switchLayer(0);m=structuredClone(v);cam=m.blocks?{x:285,y:-64,s:Math.min(1,W/800)}:{x:380,y:96,s:Math.min(1,W/800)};library();choose('pick');changed()}
function library(){
 $('library').replaceChildren();const q=$('query').value.toLowerCase();
 for(const [title,keys] of Object.entries({...groups,'Sonic 1':Object.keys(sprites).filter(k=>k[0]==='1').join(' '),'Sonic 2':Object.keys(sprites).filter(k=>k[0]==='2').join(' ')})){
  const div=document.createElement('div');div.className='tiles';
  for(const k of (title==='Build'&&activeLayer?(activeLayer<0?'lantern shaft fall cliff tree bush':'bush tree cliff'):activeLayer?'':keys).split(' ')){
   if(k==='fall'&&!activeLayer)continue;
   if(m.blocks&&['ground','contour','circle','cave'].includes(k))continue;
   if(!k||k==='switch'&&!m.island)continue;
   const name=isBot(k)?bots[k.slice(1)][0]:defs[k][0];
   if(!(title+' '+name+' '+k+' '+(isBot(k)?'bot enemy':k==='hspring'?'horizontal spring':k==='dspring'?'diagonal spring':'' )).toLowerCase().includes(q))continue;
   const btn=document.createElement('button'),icon=document.createElement('canvas');icon.width=132;icon.height=68;
   const g=icon.getContext('2d'),o=create(k,0,0);
   let [l,b,r,t]=bounds(o),z=Math.min(105/Math.max(r-l,4),58/Math.max(t-b,4),3);
   g.translate(66-(l+r)*z/2,34+(b+t)*z/2);g.scale(z,-z);draw(g,o,z,true);
   const span=document.createElement('span');span.textContent=name;btn.append(icon,span);btn.dataset.tool=k;btn.title=sprites[k]?.src||name;btn.onclick=()=>choose(k);div.append(btn)
  }
  if(div.childElementCount){const h=document.createElement('h3');h.textContent=title;$('library').append(h,div)}
 }
}
function lampOffset(o){return [[0,18],[0,-40],[26,-20],[-26,-20]][o.mount]}
function bounds(o){
 let {x,y,w=0,h=0,t}=o;
 if(t==='lantern'){
  const [u,v]=lampOffset(o);return [x+Math.min(0,u-13),y+Math.min(0,v-18),x+Math.max(0,u+13),y+Math.max(0,v+18)]
 }
 if(t==='shaft')return [x-w/2,y,x+w/2,y+h];
 if(t==='bot'&&o.a===10){
  const z=patrolHeight(o,o.x);
  return [x-25,z-10,x+25,z+24]
 }
 if(t==='lava')return [x,y-h,x+w,y];
 if(t==='cube')return [x,y-w,x+w,y];
 if(t==='plate')return [x,y,x+w,y+8];
 if(forgeTypes.includes(t))return [x,y-(t==='press'?50:t==='pillar'?48:t==='piston'?h+48:0),x+w,y+h];
 if(t==='three')return [x-8,y-8,x+48,y+8];
 if(o.nodes){const ps=outline(o),xs=ps.map(p=>p[0]),ys=ps.map(p=>p[1]);return [Math.min(...xs),Math.min(...ys),Math.max(...xs),Math.max(...ys)]}
 if(t==='pole'||t==='boss')return [x-46,y,x+46,y+(t==='boss'?127:96)];
 if(t==='spring'&&o.angle===180)return [x-18,y-20,x+18,y+3];
 if(t==='spring')return [x-18,y-8,x+18,y+28];
 if(t==='pool'||t==='logs')return [x,y+h,x+w,y];
 if(spikes(t)){
  const [a,b]=spikePoint(o,-(w||46)/2,0),[c,d]=spikePoint(o,(w||46)/2,h||32);
  return [Math.min(a,c),Math.min(b,d),Math.max(a,c),Math.max(b,d)]
 }
 if(t==='path'){const ys=o.path.map(q=>q[1]-o.path[0][1]+y);return [x,Math.min(...ys),x+w,Math.max(...ys)+58]}
 if(scenic.includes(t))return [x-w/2,y,x+w/2,y+h];
 if(bendable.includes(t)){
  const ys=segment(o).map(p=>p[1]);return [x,Math.min(...ys)-(t==='cave'?0:thick(o)),x+w,Math.max(...ys)+(o.clearance||0)]
 }
 if(t==='cork')return [x,y-8,x+w,y+h+8];
 if(t==='loop'){
  const tips=(o.routes||[]).flatMap(route=>[loopLead(o,route,false).end,loopLead(o,route,true).end]);
  const xs=tips.map(p=>p[0]),ys=tips.map(p=>p[1]);
  return [Math.min(x-w-16,...xs),Math.min(y-16,...ys),Math.max(x+w+16,...xs),Math.max(y+2*w+16,...ys)]
 }
 if(t==='fall')return [x-w/2,y-264,x+w/2,y];
 if(t==='fern')return [x-16,y-(o.b?318:142),x+16,y];
 if(t==='hatch'||t==='drawbridge')return [x,y-16,x+128,y];
 if(t==='crates')return [x-96,y-96,x+96,y+32];
 if(t==='swing')return [x-10,y-162,x+80,y];
 if(t==='vine'||t==='tube')return [x,Math.min(y,y+h)-6,x+w,Math.max(y,y+h)+(t==='tube'?65:6)];
 if(t==='pendulum')return [x,y-18,x+w,y+o.b];
 if(linear.includes(t))return [x,y+Math.min(0,slant.includes(t)?h:0)-thick(o),x+w,y+Math.max(0,slant.includes(t)?h:0)];
 if(['spring','spike','post','note','start','switch'].includes(t))return [x-16,y,x+16,y+(t==='spring'||t==='switch'?16:t==='spike'?32:t==='post'?59:52)];
 const a=t==='mega'?27:t==='ring'?8:t==='ground'?6:18;return [x-a,y-a,x+a,y+a]
}
function thick(o){if(o.t==='crumble')return lipDepth(o,0,-1);return o.depth||({brick:64,flip:16,move:20,lift:20,rope:16,bridge:16,drum:32}[o.t]||24)}
function line(g,ps,color,width=2){g.strokeStyle=color;g.lineWidth=width;g.beginPath();for(const [x,y] of ps)g.lineTo(x,y);g.stroke()}
function poly(g,ps,color){g.fillStyle=color;g.beginPath();for(const [x,y]of ps)g.lineTo(x,y);g.closePath();g.fill()}
function circle(g,x,y,r,color,width=0){g.beginPath();g.arc(x,y,r,0,Math.PI*2);if(width){g.lineWidth=width;g.strokeStyle=color;g.stroke()}else{g.fillStyle=color;g.fill()}}
function text(g,s,x,y,c='#f3faff',size=12){g.save();g.translate(x,y);if(g.getTransform().d<0)g.scale(1,-1);g.font='bold '+size+'px Segoe UI';g.textAlign='center';g.fillStyle=c;g.fillText(s,0,size*.33);g.restore()}
const tube=o=>Array.from({length:81},(_,i)=>{let u=i/80;return [o.x+o.w*u,o.y+o.h*u*u*(3-2*u)+o.a*Math.sin(2*Math.PI*u*o.b)]});
function ground(){return m.items.filter(o=>o.t==='ground').sort((a,b)=>a.x-b.x)}
function floor(x,near=0){return m.blocks?nearestLevel(x,near).y:atLine(terrainPoints(),x)}
const fishJump=o=>o.t==='bot'&&o.a===2&&!o.b;
const spikeDir=o=>o.direction??(o.t==='spike'?0:2);
function spikePoint(o,u,v){
 const dir=spikeDir(o),sign=dir<2?1:-1;
 return dir%2?[o.x+sign*v,o.y+u]:[o.x+u,o.y+sign*v]
}
const spikes=t=>t==='spike'||t==='ceilingSpike';
const jumpPeak=264.84375;
function patrolHeight(o,x,profile){
 if(o.a!==10&&o.b!==3)return o.y;
 const offset=o.a===10?9:16;
 let best=m.blocks?nearestLevel(x,o.y-offset).y+offset:atLine(profile||terrainPoints(),x)+offset;
 for(const p of m.items)if(!p.nodes&&linear.includes(p.t)&&p.t!=='tube'&&p.t!=='vine'&&x>=p.x&&x<=p.x+p.w){
  const y=offset+(slant.includes(p.t)?atLine(segment(p),x):p.y);
  if(Math.abs(y-o.y)<Math.abs(best-o.y))best=y;
 }
 return best;
}
function patrol(o){
 const ps=[],profile=m.blocks?null:terrainPoints();
 for(let i=0;i<=40;i++){
  const x=o.x+o.w*(i/20-1);
  ps.push([x,patrolHeight(o,x,profile)])
 }
 return ps
}
function draw(g,o,s,icon=false){
 let {x,y,t,w=0,h=0}=o;
 const box=(x,y,w,h,c)=>{g.fillStyle=c;g.fillRect(x,y,w,h)};
 const gold='#ffc64d',mint='#55e5c4',blue='#71b6ff',pink='#ff7e93',ink='#101d31',pale='#d4edff';
 if(t==='lantern'){
  const [u,v]=lampOffset(o),cx=x+u,cy=y+v;
  if(!icon){
   const halo=g.createRadialGradient(cx,cy,1,cx,cy,164);
   halo.addColorStop(0,'#ffb54594');halo.addColorStop(.4,'#ff983625');halo.addColorStop(1,'#ff8b1800');
   box(cx-164,cy-164,328,328,halo)
  }
  line(g,[[x,y],[cx,y],[cx,cy]],'#ae8659',4);
  box(cx-10,cy-14,20,28,'#613a25');box(cx-7,cy-10,14,20,'#ffc347');box(cx-4,cy-8,8,16,'#fffacc');
  for(const d of [-1,1])box(cx-12,cy+d*13-2,24,4,'#dc9f51');
  return
 }
 if(t==='shaft'){
  // Soft editor marker for the remote volume. Its anchor is the rock shelf.
  g.save();g.translate(x,y);g.scale(w,h);
  const haze=g.createRadialGradient(0,.27,0,0,.27,.54);
  haze.addColorStop(0,icon?'#cceddc':'#afded574');haze.addColorStop(1,'#82cbd000');
  box(-.5,0,1,1,haze);
  for(let i=0;i<5;i++){
   const v=i/6;
   const glow=g.createRadialGradient(v*.26,v+.14,0,v*.26,v+.14,.36-v*.22);
   glow.addColorStop(0,icon?'#ecfff7d9':'#dcfff652');glow.addColorStop(1,'#ddfff800');
   box(-.5,0,1,1,glow)
  }
  g.restore();return
 }
 function guide(ps){g.setLineDash([6/s,4/s]);line(g,ps,gold,1.8/s);g.setLineDash([]);for(const p of [ps[0],ps.at(-1)])circle(g,...p,4/s,gold)}
 if(forgeTypes.includes(t)){
  const tick=animate&&!icon?stamp*60:0,u=((tick+o.c)%o.b)/o.b,mid=x+w/2;
  if(t==='lava'||t==='surge'){
   const base=t==='lava'?y-h:y;
   box(x,base,w,h,'#eb411669');
   if(t==='surge'&&!icon){
    guide([[x+o.c,y],[x+o.c,y+h]]);
    box(x,base,tick?tick*o.a%w:12,h,'#ff5429');
    text(g,'▶ LAVA',mid,base+h/2,gold,16/s)
   }else{
    box(x,base,w,h,'#bc2917');box(x,base+h-8,w,8,gold);
    for(let i=0;i<w-14;i+=16)box(x+i,base+h*(.48+.38*Math.sin(i+tick*.04)),14,6,'#ff7218')
   }
  }else if(t==='plate'){
   box(x,y,w,7,mint);if(!icon)text(g,'#'+o.a,mid,y+17,mint)
  }else if(t==='cube'){
   box(x,y-w,w,w,'#9bfc73');box(x+3,y-w+3,w-6,w-6,'#1c7154');text(g,'◆',mid,y-w/2,mint,w*.55)
  }else if(t==='jet'){
   if(!icon)guide([[mid,y],[mid,y+h]]);
   const top=y+(tick?Math.max(0,4*u/.6*(1-u/.6)):.55)*h;
   circle(g,mid,top,w/2,'#ff4314');circle(g,mid,top,w*.31,gold)
  }else if(t==='press'){
   const top=y+(tick&&!o.a?h*(Math.min(1,u/.7)-clamp((u-.8)/.085,0,1)**2):0);
   line(g,[[mid,y+h+32],[mid,top]],pale,4);box(x,top-22,w,22,'#8596ae');
   for(let i=0;i+14<=w;i+=16)poly(g,[[x+i,top-22],[x+i+7,top-50],[x+i+14,top-22]],pale);
   if(!icon)text(g,o.a?'#'+o.a:'↓',mid,top-11,ink)
  }else{
   const top=y+h*(tick ? .5-.5*Math.cos(u*2*Math.PI):.5);
   box(x,top-h-48,w,h+48,t==='pillar'?'#956bab':'#3c997f');
   box(x,top-9,w,9,mint);box(x,top-h-48,w,7,gold);
   if(!icon)guide([[mid,y],[mid,y+h]])
  }
  return
 }
 if(t==='cork'){
  const path=Array.from({length:65},(_,i)=>[x+w*i/64,y+h*Math.sin(Math.PI*i/64)**2]);
  line(g,path,ink,16);line(g,path,mint,11);
  line(g,path.slice(16,49),gold,10);
  for(let i=0;i<65;i+=4)circle(g,...path[i],2,ink);
  if(!icon&&animate)circle(g,...path[Math.floor(stamp*60*8/w*64)%65],8,blue);
  return
 }
 if(isBlock(o)){drawBlock(g,o,s,icon);return}
 if(t==='node'){line(g,[[x-14,y-6],[x+14,y+6]],mint,2);circle(g,x,y,4,gold);return}
 if(t==='three'){for(let i=0;i<3;i++)draw(g,create('ring',x+i*20,y),s,true);return}
 if(t==='kill'){
  box(x,y-o.depth,w,o.depth,'#802333ca');
  for(let i=8;i<w;i+=16)line(g,[[x+i-6,y-o.depth*.75],[x+i,y-o.depth*.25]],'#ff795b',4);
  line(g,[[x,y],[x+w,y]],pink,3);return
 }
 if(t==='contour'){drawContour(g,o,s,icon);return}
 if(t==='pole'||t==='boss'){
  box(x-3,y,6,84,pale);box(x-14,y,28,6,blue);
  box(x-46,y+21,92,66,gold);box(x-43,y+24,86,60,ink);
  text(g,'❯❯❯',x,y+54,mint,21);circle(g,x,y+92,4,gold);
  if(t==='boss'){circle(g,x,y+107,20,o.b?'#9362f7':pink);box(x-16,y+102,32,12,ink);text(g,'••',x,y+109,gold,17)}
  return
 }
 if(scenic.includes(t)){
  drawDecor(g,o);
  if(t==='tree'&&o.id&&m.items.some(q=>q.treeId===o.id)){
   const [u,v]=treeSocket(o),id=o.model||0,grip=v+19;
   const start=grip-Math.min(28,h*[.11,.11,.085,.13][id]);
   line(g,[[x,start],[(x+u-12)/2,grip-(grip-start)*.32],[u-12,grip],[u+17,grip]],
    ['#956443','#aa7345','#8e7863','#d88638'][id],6);
   for(const rise of [-6,2,10])line(g,[[u+17,grip],[u+26,grip+5],[u+31,grip+rise]],['#499553','#598638','#96a331','#97c93e'][id],3)
  }
  return
 }
 if(t==='cave'){paintCave(g,icon?{...o,bend:-80}:o,s,icon);return}
 if(t==='bot'){
  const img=images[o.skin]||images[presets[o.a]];
  if(!icon&&fishJump(o)){
   const height=o.h||jumpPeak;
   guide([[x,y],[x,y+height]]);
   if(animate){const tick=Math.floor(stamp*60)%151;y+=height*tick*(7-.046875*(tick-1))/jumpPeak}
  }else if(!icon&&(o.a===10||o.b>=3)){
   const ps=patrol(o);guide(ps);
   if(o.a===10||o.b===3)y=ps[20][1];
   if(animate)[x,y]=ps[Math.round(20+20*Math.sin(stamp*o.c*60/Math.max(1,w)*o.d))];
  }else if(!icon&&o.b===2)text(g,o.d<0?'←':'→',x+o.d*34,y,gold,21);
  g.save();g.translate(x,y);g.scale(-o.d,-1);g.imageSmoothingEnabled=false;
  if(img)g.drawImage(img,-img.width/2,-img.height/2);g.restore();return;
 }
 if(t==='ground'){circle(g,x,y,icon?6:4/s,mint);return}
 if(t==='ring'||t==='mega'||t==='loop'){
  let r=t==='loop'?w:t==='mega'?22:7;
  if(t==='loop'){y+=r;circle(g,x,y,r+8,'#2d6c7d',15);circle(g,x,y,r,mint,4);if(!icon&&o.routes){
    for(const route of [...o.routes].sort((a,b)=>Number(a===activeRoute(o))-Number(b===activeRoute(o))))for(const exit of [false,true]){
     const lead=loopLead(o,route,exit),color=exit?gold:mint;
     line(g,[lead.end,lead.join],ink,9);line(g,[lead.end,lead.join],color,4);
     if(o===sel&&activeRoute(o)===route)text(g,exit?'OUT':'IN',lead.end[0],lead.end[1]+16/s,color,12/s)
    }
   }}
  else{circle(g,x,y,r,'#9b5b16',r*.42);circle(g,x,y,r,gold,r*.29);circle(g,x-r*.6,y+r*.73,r*.2,'#fffada')}
  return
 }
 if(t==='tv'){box(x-16,y-15,32,30,'#95acc3');box(x-13,y-12,26,24,ink);text(g,({2:'1UP',3:'»',4:'◇',5:'★',6:'O',7:'F',8:'ϟ',9:'◉'})[o.a],x,y,gold,13);return}
 if(t==='post'){box(x-8,y,16,6,gold);box(x-3,y+6,6,40,pale);for(let i=0;i<4;i++)box(x-3,y+9+i*9,6,4,pink);
  circle(g,x,y+46,13,gold);circle(g,x,y+46,10,pink);circle(g,x-3,y+49,3,pale);return}
 if(t==='note'||t==='start'){line(g,[[x,y],[x,y+40]],pale,3);circle(g,x,y+40,13,t==='note'?gold:t==='post'?blue:mint);text(g,t==='note'?'?':t==='post'?'●':'▶',x,y+40,ink,18);return}
 if(t==='spring'&&Math.abs(o.angle)===90){
  g.save();g.translate(x,y+10);g.scale(Math.sign(o.angle),1);
  box(-2,-15,4,30,pale);box(2,-8,8,16,blue);box(10,-16,6,32,pink);
  poly(g,[[5,-5],[13,0],[5,5]],gold);g.restore();return
 }
 if(t==='spring'||t==='switch'){g.save();g.translate(x,o.angle===180?y-9:y+9);g.rotate(-(o.angle||0)*Math.PI/180);box(-11,-9,22,10,pale);box(-16,0,32,7,t==='switch'?mint:pink);if(t==='spring')poly(g,[[-5,10],[0,17],[5,10]],gold);g.restore();return}
 if(t==='pool'){
  const shade=g.createLinearGradient(x,y,x,y+h);
  shade.addColorStop(0,'#52e7c84d');shade.addColorStop(1,'#064f9caf');
  box(x,y+h,w,-h,shade);line(g,[[x,y],[x+w,y]],'#81ebff',3/s);
  for(let i=16;i<w;i+=40)circle(g,x+i,y-12-(i%28),3,'#9befff',1/s);
  return
 }
 if(t==='logs'){
  if(icon){w=96;h=-144}
  else if(o===sel||tool==='logs')guide([[x+w/2,y],[x+w/2,y+h]]);
  for(let i=0;i<(icon?3:o.a);i++){
   const u=icon?(i+.45)/3:((animate?stamp/8:0)+1-Math.round(i*480/o.a)/480)%1;
   const top=y+u*h;box(x,top-16,w,16,'#a56535');box(x,top-4,w,4,'#ffc980');
   for(const a of [x+6,x+w-6])box(a-2,top-16,4,16,'#704125')
  }
  return
 }
 if(spikes(t)){
  const width=w||46,n=Math.max(1,Math.round(width/15)),pitch=width/n,start=-width/2;
  const phase=o.interval?(stamp*60+(o.phase||0))%(2*o.interval):0;
  const reach=animate&&o.interval?clamp(Math.min(phase,o.interval-phase)/Math.min(6,o.interval/2),0,1):1;
  for(let j=0;j<n;j++){
   const u=start+j*pitch;
   poly(g,[spikePoint(o,u,0),spikePoint(o,u+pitch,0),spikePoint(o,u+pitch/2,(h||32)*reach)],pink)
  }
  line(g,[spikePoint(o,start,0),spikePoint(o,start+width,0)],pale,3);return
 }
 if(t==='fern'){
  const bottom=y-131-(o.b?176:0);
  line(g,[[x,y],[x,bottom]],'#699233',5);
  for(let k=0;k<11;k++){
   const v=y+(bottom-y)*(k+.5)/12,u=k%2?14:-14;
   poly(g,[[x,v],[x+u,v-14],[x+u*.7,v]],k%2?'#8fbd45':'#548936')
  }
  circle(g,x,bottom,9,'#c6dd54',4);
  if(!icon)text(g,o.b?'↑':'↓ '+o.a,x+30,bottom,pale,14);
  return
 }
 if(t==='hatch'||t==='drawbridge'){
  for(let k=0;k<8;k++)circle(g,x+8+k*16,y-8,7,'#c48541',3);
  if(!icon)text(g,(t==='hatch'?'↙ ↘ ':'↗ ')+o.a,x+64,y+12,pale,14);
  return
 }
 if(t==='crates'){
  for(let j=0;j<3;j++){
   const v=((animate&&!icon?stamp*60:0)+64+128*j)%384;
   const cx=x+(o.a?-1:1)*(v<128?v-64:v<192?64:v<320?256-v:-64);
   const cy=y+(v<128?0:v<192?128-v:v<320?-64:v-384);
   box(cx-31,cy-31,62,62,'#cd8944');box(cx-25,cy-25,50,50,'#723b19');
   for(const u of [-24,24])line(g,[[cx-24,cy-u],[cx+24,cy+u]],'#cd8944',6)
  }
  return
 }
 if(t==='swing'){const a=animate&&!icon?1.13*Math.sin(stamp*1.92):.45;let tip=[x+152*Math.sin(a),y-152*Math.cos(a)];line(g,[[x,y],tip],gold,4);circle(g,...tip,10,mint,4);return}
 if(t==='vine'){line(g,[[x,y],[x+w,y+h]],mint,5);circle(g,x,y,7,gold);circle(g,x+w,y+h,7,gold);return}
 if(t==='tube'||t==='path'){const ps=o.path?o.path.map(([a,b])=>[x+a-o.path[0][0],y+b-o.path[0][1]]):tube(o);line(g,ps,'#915740',18);line(g,ps.map(([x,y])=>[x,y+27]),'#221e33',52);line(g,ps.map(([x,y])=>[x,y+56]),'#c58b58',12);line(g,ps,gold,3);return}
 if(t==='fall'){box(x-w/2,y-264,w,264,'#52beea59');for(let i=0;i<w;i+=17)box(x-w/2+i,y-264,3,264,'#7ae6ff8c');return}
 if(t==='pendulum'){
  const len=icon?28:o.b,angle=animate&&!icon ? .63*Math.cos(stamp*1.92):0;
  const u=x+w/2,v=y+len,px=u+len*Math.sin(angle),py=v-len*Math.cos(angle);
  line(g,[[u,v],[px,py]],gold,3);circle(g,u,v,6,gold);
  box(px-w/2,py-18,w,18,'#5e7399');box(px-w/2,py-4,w,4,mint);return
 }
 if(t==='move'||t==='lift'){
  const dx=t==='move'?o.a:0;
  if(!icon){guide([[x+w/2,y],[x+w/2+dx,y+h]]);if(animate){let f=.5-.5*Math.cos(stamp*377/(t==='move'?o.b:256));x+=dx*f;y+=h*f}}
  h=0
 }
 if(t==='crumble'){
  const side=icon?-1:crumbleSide(m,o);
  if(!icon&&m.environment===5){
   for(let i=0;i<w;i+=16){
    const v=y+h*i/w;
    box(x+i,v-12,15,12,'#996543');
    box(x+i+2,v-8,4,4,'#adb9b9');
    line(g,[[x+i+8,v-12],[x+i+8,v-24-9*(side<0?(w-i)/16-1:i/16)]],'#58341f',12)
   }
   line(g,[[x,y],[x+w,y+h]],'#9bbbbb',3);return
  }
  const at=(u,low)=>[x+w*u,y+h*u-(low?lipDepth(o,u,side):0)];
  for(let i=0;i<w;i+=16){
   const a=i/w,b=Math.min(1,(i+16)/w);
   poly(g,[at(a),at(b),at(b,true),at(a,true)],!icon&&m.environment===4?(i%32?'#8654b7':'#aa76d9'):i%32?'#996042':'#bc8358')
  }
  line(g,[at(0),at(1)],mint,4);return
 }
 const dep=thick(o),color=t==='solid'?'#33674e':t==='wall'?'#426686':t==='move'||t==='lift'?'#287b85':['gate','rock','brick'].includes(t)?'#99505b':['rope','bridge','crumble'].includes(t)?'#9f6339':'#335477';
 const rim=bendable.includes(t)?segment(o):[[x,y],[x+w,y+h]];
 poly(g,[...rim,...rim.slice().reverse().map(([a,b])=>[a,b-dep])],color);
 line(g,rim,t==='wall'?blue:t==='gate'||t==='brick'?pink:mint,4);
 if(['bridge','crumble','rope','brick','gate'].includes(t))for(let j=8;j<w;j+=16)line(g,[[x+j,y+h*j/w-3],[x+j,y+h*j/w-dep]],ink,2);
 if(t==='rope')line(g,[[x,y+14],[x+w/2,y+5],[x+w,y+14]],gold,2);
 if(t==='drum')for(let j=8;j<w;j+=16)poly(g,[[x+j-6,y],[x+j+6,y],[x+j,y+15]],pink);
 if(t==='ramp')text(g,'↗',x+w-14,y+h-14,gold,18);
 if(t==='move'||t==='lift'||t==='flip'||t==='mist'||t==='rock')text(g,({move:'↔',lift:'↕',flip:'↻',mist:'◌',rock:'◆'})[t],x+w/2,y-dep/2,pale,14)
}
const sx=x=>(x-cam.x)*cam.s+W/2,sy=y=>(cam.y-y)*cam.s+H/2;
function point(e){let r=map.getBoundingClientRect();return {x:(e.clientX-r.left-W/2)/cam.s+cam.x,y:cam.y-(e.clientY-r.top-H/2)/cam.s}}
function snap(n){let a=+$('grid').value;return Math.round(n/a)*a}
function zoom(f,p=cam){const z=clamp(cam.s*f,.012,5);cam={x:p.x+(cam.x-p.x)*cam.s/z,y:p.y+(cam.y-p.y)*cam.s/z,s:z};dirty=true}
function fit(){cam={x:m.finish/2,y:100,s:Math.min((W-50)/m.finish,H/640)};dirty=true}
let routeIndex=0;
function activeRoute(o){return o.routes?.[routeIndex]||o.routes?.[0]}
function handles(o){
 if(!o||o.locked)return [];
 const {x,y,w,h,t}=o;
 if(forgeTypes.includes(t))return [[x+w,y],...(['plate','cube'].includes(t)?[]:[[x,y+(t==='lava'?-h:h)]]),...(t==='surge'?[[x+o.c,y+h]]:[])];
 if(t==='cork')return [[x+w,y],[x+w/2,y+h]];
 if(fishJump(o))return [[x,y+(h||jumpPeak)]];
 if(spikes(t))return [spikePoint(o,(w||46)/2,0),spikePoint(o,0,h||32)];
 if(t==='bot'&&(o.a===10||o.b>=3)){const ps=patrol(o);return [ps[0],ps.at(-1)]}
 if(o.nodes)return o.nodes.map(([u,v])=>[x+u,y+v]);
 if(t==='move'||t==='lift')return [[x+w/2+(o.a||0),y+h],[x+w,y]];
 if(t==='logs'||t==='pool')return [[x+w,y],[x,y+h],[x+w,y+h]];
 if(t==='kill')return [[x+w,y],[x,y-o.depth]];
 if(t==='rock')return [[x+w/2,y],[x+w/2,y-thick(o)]];
 if(t==='loop'){
  const route=activeRoute(o);
  return route?[[x,y+2*w],loopLead(o,route,false).end,loopLead(o,route,true).end]:[[x+w,y+w]]
 }
 if(t==='cave')return [[x+w,y+h],[x,y+o.clearance]];
 if(t==='ramp'||t==='wall'||t==='solid')return [[x+w,y+h],[x,y-o.depth]];
 if(t==='pendulum')return [[x+w/2,y+o.b]];
 if(linear.includes(t)&&!['brick','drum','rock','gate','mist','flip'].includes(t))return [[x+w,y+h]];
 return []
}
function layers(){return m.items.filter(o=>!$('solo').checked||layerOf(o)===activeLayer).sort((a,b)=>layerOf(a)-layerOf(b)||order(a)-order(b))}
function order(o){return o.t==='surge'||o.t==='lava'?-4:o.t==='pool'?-3:o.t==='contour'?-2:o.t==='cave'?-1:o.t==='fall'?0:o.t==='path'||o.t==='deck'?1:linear.includes(o.t)||o.t==='loop'?2:o.t==='ground'?3:4}
function paint(){
 if(drag)syncTrees();
 const g=ctx,s=cam.s;
 $('zoom').textContent=Math.round(100*s)+'%';
 g.fillStyle='#0c1522';g.fillRect(0,0,W,H);
 const step=Math.pow(2,Math.ceil(Math.log2(18/s)));
 for(let i=Math.floor((cam.x-W/s/2)/step);sx(i*step)<W;i++){
  const x=sx(i*step);line(g,[[x,0],[x,H]],i%4?'#152334':'#203145',1);
  if(i%4===0)text(g,String(i*step),x,H-14,'#738fa6',10)
 }
 for(let i=Math.floor((cam.y-H/s/2)/step);sy(i*step)>0;i++){
  const y=sy(i*step);line(g,[[0,y],[W,y]],!i?'#43627d':i%4?'#152334':'#203145',1);
  if(i%4===0)text(g,String(i*step),19,y-8,'#738fa6',10)
 }
 g.save();g.translate(sx(0),sy(0));g.scale(s,-s);
 reference(g);
 surfacePreview=terrainPoints();
 const pts=surfacePreview.slice();
 const showGame=!$('solo').checked||!activeLayer;
 for(const o of layers())if(layerOf(o)<0)draw(g,o,s);
 if(showGame&&pts.length){
  pts.unshift([-4000,pts[0][1]]);pts.push([m.finish+4000,pts.at(-1)[1]]);
  g.save();
  for(const cut of m.items)if(cut.t==='contour'){
   g.beginPath();g.rect(-5001,-5001,60000,10002);
   const path=outline(cut,true);g.moveTo(...path[0]);
   for(const p of path)g.lineTo(...p);
   g.closePath();g.clip('evenodd')
  }
  poly(g,[...pts,[m.finish+4000,-5000],[-4000,-5000]],'#183b40b0');line(g,pts,'#47c69c',3/s);g.restore()
 }
 for(let [x,label] of [...(m.blocks?[]:[[0,'START']]),...(!goal()&&!m.freeEnd?[[m.finish,'FINISH']]:[]),...(m.island?[[7168,'FIRE'],[11744,'ACT 2'],[23664,'AIRSHIP']]:[])]){
  line(g,[[x,-3000],[x,3000]],'#b397ed',1/s);text(g,label,x,cam.y+.34*H/s,'#d7c7ff',11/s)
 }
 if(showGame&&m.deathY!=null){const y=m.deathY;g.fillStyle='#ff39451c';g.fillRect(cam.x-W/s,y,W*2/s,-H*3/s);line(g,[[cam.x-W/s,y],[cam.x+W/s,y]],'#ff695d',2/s);text(g,'DEATH  '+y,cam.x-W/s*.5+65/s,y-15/s,'#ff968d',12/s)}
 if(showGame&&m.island)for(const [a,b,y] of [[4420,4950,-226],[8624,9060,-299],[13016,20880,-440]]){g.fillStyle='#2378cc44';g.fillRect(a,-820,b-a,820+y);line(g,[[a,y],[b,y]],'#67c8f9',2/s)}
 for(const o of layers()){
  if(layerOf(o)<0)continue;
  if(!o.nodes&&!o.routes&&Math.abs(o.x-cam.x)>W/s/2+Math.abs(o.w||0)+Math.abs(o.a||0)+350)continue;
  if(o.t==='ground'&&s<.28&&o!==sel)continue;
  draw(g,o,s);
 }
 if(fault?.level===m){
  const [l,b,r,t]=fault.box;
  g.save();
  g.globalAlpha=.55+.4*Math.cos(stamp*6);
  g.fillStyle='#ff253c55';g.strokeStyle='#ff203b';g.lineWidth=4/s;
  g.fillRect(l-6/s,b-6/s,r-l+12/s,t-b+12/s);
  g.strokeRect(l-6/s,b-6/s,r-l+12/s,t-b+12/s);
  if(isBlock(fault.item))poly(g,outline(fault.item),'#ff203bc0');
  g.restore()
 }
 if(pen)drawContour(g,pen,s,false);
 if(edge&&edge===sel){
  const ps=linePoints(edge);line(g,ps,'#ffdc42',4/s);
  if(ps.length)for(const a of [ps[0],ps.at(-1)])circle(g,...a,5/s,'#ffdc42')
 }
 if(sel){
  const [l,b,r,t]=bounds(sel);g.lineWidth=1.5/s;g.strokeStyle='#ffcb70';if(!sel.nodes&&sel.t!=='loop')g.strokeRect(l-4/s,b-4/s,r-l+8/s,t-b+8/s);
  for(const a of handles(sel)){circle(g,...a,7/s,'#121722');circle(g,...a,5/s,'#ffd77c')}
 }
 g.restore();
 const q=mini.getContext('2d'),k=W/m.finish,Y=y=>38-y*.026;
 q.clearRect(0,0,W,62);line(q,pts.map(([x,y])=>[x*k,Y(y)]),'#69cdad',1.8);
 for(const o of m.items){
  if(isBlock(o)){poly(q,outline(o).map(([x,y])=>[x*k,Y(y)]),'#69cdad');continue}
  if(o.t==='cave'){line(q,segment(o).map(([x,y])=>[x*k,Y(y)]),'#5fd3c7',1);continue}
  if(linear.includes(o.t))line(q,[[o.x*k,Y(o.y)],[(o.x+o.w)*k,Y(o.y+o.h)]],'#507f9e',1);
  if(o.t==='note'||o.t==='bot')circle(q,o.x*k,Y(o.y),o.t==='note'?4:2,o.t==='note'?'#ffcd57':'#ef728c')
 }
 q.fillStyle='#84c5ff20';q.strokeStyle='#9acbff';
 const r=[k*(cam.x-W/2/s),1,Math.max(3,k*W/s),59];q.fillRect(...r);q.strokeRect(...r)
}
function resize(){W=map.clientWidth;H=map.clientHeight;let d=devicePixelRatio;map.width=W*d;map.height=H*d;ctx.scale(d,d);mini.width=W*d;mini.height=62*d;mini.getContext('2d').scale(d,d);dirty=true}
function render(time){
 if(fault && (!fault.level.items.includes(fault.item)||JSON.stringify(fault.item)!==fault.original)){fault=null;dirty=true}
 if(dirty||animate||fault?.level===m){stamp=time/1000;paint();dirty=false}requestAnimationFrame(render)}
function hit(p,skipNotes=false){
 for(const o of layers().reverse()){
  let [l,b,r,t]=bounds(o),pad=5/cam.s;
  if(skipNotes&&o.t==='note')continue;
  if(layerOf(o)!==activeLayer||o.locked||p.x<l-pad||p.x>r+pad||p.y<b-pad||p.y>t+pad)continue;
  if(isBlock(o)){if(contourHit(o,p)>=0||insideBlock(o,p))return o;continue}
  if(o.t==='contour'&&contourHit(o,p)<0)continue;
  if(o.t==='surge'&&Math.min(Math.abs(p.x-o.x-o.c),Math.abs(p.y-t),Math.abs(p.y-b),Math.abs(p.x-l),Math.abs(p.x-r))>9/cam.s)continue;
  if(o.t==='pool'&&Math.min(Math.abs(p.y-t),Math.abs(p.y-b),Math.abs(p.x-l),Math.abs(p.x-r))>8/cam.s)continue;
  if(o.t==='cork'&&Math.abs(p.y-o.y-o.h*Math.sin(Math.PI*(p.x-o.x)/o.w)**2)>9+pad)continue;
  if(o.t==='path'&&!o.path.some(([x,y])=>Math.hypot(x-o.path[0][0]+o.x-p.x,y-o.path[0][1]+o.y+25-p.y)<40+pad))continue;
  if(o.t==='loop'&&Math.abs(Math.hypot(p.x-o.x,p.y-o.y-o.w)-o.w)>16+pad){
   const index=o.routes?.findIndex(route=>[false,true].some(exit=>{
    const {end:[a,b],join:[u,v]}=loopLead(o,route,exit),dx=u-a,dy=v-b;
    const t=clamp(((p.x-a)*dx+(p.y-b)*dy)/(dx*dx+dy*dy||1),0,1);
    return Math.hypot(p.x-a-dx*t,p.y-b-dy*t)<6+pad
   }));
   if(index==null||index<0)continue;
   routeIndex=index
  }
  if(o.t==='cave'){let dy=p.y-atLine(segment(o),p.x);if(dy< -pad||dy>o.clearance+pad)continue;return o}
  if(slant.includes(o.t)&&o.t!=='tube'){const dy=atLine(segment(o),p.x)-p.y;const depth=o.t==='crumble'?lipDepth(o,clamp((p.x-o.x)/o.w,0,1),crumbleSide(m,o)):thick(o);if(dy< -pad||dy>depth+pad)continue}
  return o
 }
}
function length16(o,n){return ['bridge','rope','crumble'].includes(o.t)?Math.max(16,16*Math.round(n/16)):Math.max(o.t==='tube'?96:4,n)}
map.oncontextmenu=e=>{e.preventDefault();choose('pick')};
map.onpointerdown=e=>{
 if(e.button===2)return;
 map.setPointerCapture(e.pointerId);
 const p=point(e),x=snap(p.x),y=snap(p.y);
 drag={p,c:{...cam},client:[e.clientX,e.clientY]};
 if(space||e.button===1||tool==='pan'){drag.pan=true;return}
 wheelLock=null;
 if(refMove&&m.reference){drag.reference={...m.reference};remember();return}
 if(tool==='node'){
  drag=null;
  for(const o of layers().reverse()){
   if(!blockTypes.includes(o.t)||o.locked)continue;
   const candidate=isBlock(o)?o:makeBlock({...o}),i=contourHit(candidate,p);
   if(i<0)continue;
   remember();choose('pick');sel=o;Object.assign(o,candidate);insertNode(o,i,p);changed();return
  }
  toast('Click the edge of a floor, leaf wall or platform');return
 }
 if(tool==='contour'){
  drag=null;dirty=true;
  if(!pen)pen={t:'contour',x,y,nodes:[[0,0]],closed:false};
  else if(Math.hypot(p.x-pen.x,p.y-pen.y)*cam.s<9)finishPen(true);
  else if(pen.nodes.length<512)pen.nodes.push([x-pen.x,y-pen.y]);
  return
 }
 let j=handles(sel).findIndex(([x,y])=>Math.hypot(x-p.x,y-p.y)*cam.s<10);
 if(tool==='pick'||j>=0){
  if(j<0){
   sel=hit(p,e.altKey);edge=sel?.nodes||sel?.t==='ground'?null:edgeAt(p);
   if(edge&&(!sel||order(sel)<3)){sel=edge;drag.edge=true}
   else edge=null
  }
  if(sel?.nodes){
   part=contourHit(sel,p);
   j=handles(sel).findIndex(([u,v])=>Math.hypot(u-p.x,v-p.y)*cam.s<9);
   nodeIndex=j
  }
  if(!sel)drag.pan=true;
  else Object.assign(drag,{j,orig:{...sel},handle:handles(sel)[j]});
 }else{
  remember();
  if(tool==='three'){
   const rings=[0,20,40].map(dx=>create('ring',x+dx,y));m.items.push(...rings);drag=null;choose('pick');sel=rings[0];changed();return
  }
  if(tool==='start')m.items=m.items.filter(o=>o.t!=='start');
  if(['boss','pole'].includes(tool)){m.items=m.items.filter(q=>q!==goal());if(!m.island)m.freeEnd=true}
  edge=null;sel=create(tool,x,y);
  if(sel.t==='tree')rootTree(sel,y);
  if(sel.t==='bot'&&sel.a===8){const {tree,dist}=nearestTree(sel);if(dist<90)attach(sel,tree)}
  m.items.push(sel);Object.assign(drag,{new:true,orig:{...sel},j:-1,index:m.items.length});
 }
 panel();dirty=true
};
map.onpointermove=e=>{
 const p=point(e);$('coords').textContent='X '+snap(p.x)+' · Y '+snap(p.y);
 if(pen){cursor=[snap(p.x),snap(p.y)];dirty=true}
 if(!drag)return;
 const dx=e.clientX-drag.client[0],dy=e.clientY-drag.client[1];dirty=true;
 if(drag.reference){
  m.reference.x=drag.reference.x+dx/cam.s;m.reference.y=drag.reference.y-dy/cam.s;drag.moved=true;syncRef();return
 }
 if(drag.edge&&sel.t==='ground')return;
 if(drag.pan){cam.x=drag.c.x-dx/cam.s;cam.y=drag.c.y+dy/cam.s;return}
 if(!drag.moved&&(drag.new?Math.hypot(dx,dy)<4:Math.max(Math.abs(dx),Math.abs(dy))<cam.s/2))return;
 if(!drag.moved&&!drag.new)remember();drag.moved=true;
 const {x,y,t}=drag.orig,px=snap(p.x),py=snap(p.y);
 if(t==='cork'&&(drag.new||drag.j>=0)){
  if(drag.new||drag.j===0)sel.w=clamp(px-x,128,2048);
  if(drag.j===1||drag.new&&py-y>=32)sel.h=clamp(py-y,32,320)
 }
 else if(t==='kill'&&drag.new){sel.x=Math.min(x,px);sel.y=Math.max(y,py);sel.w=Math.max(4,Math.abs(px-x));sel.depth=Math.max(4,Math.abs(py-y))}
 else if((t==='pool'||t==='logs')&&(drag.new||drag.j>=0)){
  if(drag.new){
   sel.y=Math.max(y,py);sel.h=-clamp(Math.abs(py-y),16,3200);
   if(t==='logs')sel.a=clamp(Math.ceil(-sel.h/62.4),2,16);
   if(t==='pool'||Math.abs(px-x)>=16){sel.x=Math.min(x,px);sel.w=clamp(Math.abs(px-x),16,4096)}
  }else{
   if(drag.j!==1)sel.w=clamp(px-x,16,4096);
   if(drag.j!==0)sel.h=clamp(py-y,-3200,-16)
  }
 }
 else if(t==='tree'){
  sel.x=drag.new?px:x+snap(dx/cam.s);rootTree(sel,drag.new?py:y+snap(-dy/cam.s))
 }
 else if(drag.new&&tool==='circle'){sel.nodes=roundNodes(Math.max(24,snap(Math.hypot(px-x,py-y))))}
 else if(sel.nodes&&drag.j>=0){sel.nodes[drag.j].splice(0,2,drag.handle[0]-x+snap(dx/cam.s),drag.handle[1]-y+snap(-dy/cam.s))}
 else if(drag.new&&t==='cave'){
  sel.w=Math.max(16,Math.abs(px-x));sel.x=Math.min(x,px);
  const a=floor(sel.x),b=floor(sel.x+sel.w);
  sel.y=px<x?py:y;sel.h=px<x?y-py:py-y;
  if(Math.abs(sel.y-a)<14/cam.s&&Math.abs(sel.y+sel.h-b)<14/cam.s){
    sel.y=a;sel.h=b-a;sel.bend=-Math.min(240,Math.max(120,sel.w*.23))
  }else sel.bend=0
 }else if(drag.new&&t==='ring'){
  m.items.length=drag.index;
  const n=Math.min(300,Math.round(Math.hypot(px-x,py-y)/24));
  for(let i=1;i<=n;i++)m.items.push(create('ring',Math.round(x+(px-x)*i/n),Math.round(y+(py-y)*i/n)))
 }else if(drag.new&&['ramp','wall','platform','solid','vine','tube','bridge','rope','crumble'].includes(t)){
  sel.x=Math.min(x,px);sel.w=length16(sel,Math.abs(px-x));
  if(t==='solid'||(t==='wall'&&Math.abs(px-x)<14)){sel.w=Math.max(24,sel.w);sel.y=Math.max(y,py);sel.depth=Math.max(8,Math.abs(py-y));sel.h=0}
  else if(slant.includes(t)){sel.y=px<x?py:y;sel.h=px<x?y-py:py-y}
 }else if(drag.j>=0||drag.new&&['bot','move','lift','loop'].includes(t)){
  if(forgeTypes.includes(t)){
   if(drag.j===0)sel.w=clamp(px-x,8,4096);
   if(drag.j===1)sel.h=clamp(t==='lava'?y-py:py-y,8,3200);
   if(t==='surge')sel.c=clamp(drag.j===2?px-x:sel.c,0,sel.w-1)
  }else if(t==='rock'){
   const base=y-thick(drag.orig);
   sel.depth=clamp(drag.j===0?py-base:y-py,1,2400);
   if(drag.j===0)sel.y=base+sel.depth
  }
  else if(fishJump(sel))sel.h=clamp(py-y,1,2400);
  else if(spikes(t)){
   const dir=spikeDir(sel);
   if(drag.j===0)sel.w=clamp(2*(dir%2?py-y:px-x),4,4096);
   else sel.h=clamp((dir%2?px-x:py-y)*(dir<2?1:-1),4,2400)
  }
  else if(t==='pendulum')sel.b=clamp(py-y,16,512);
  else if(t==='bot'){sel.w=Math.max(8,Math.abs(px-x));if(drag.new&&sel.a<9)sel.b=3}
  else if(t==='loop'){
   const route=activeRoute(sel);
   if(route&&drag.j>0){
    const exit=drag.j===2;
    route[exit?'ox':'ix']=px-x;route[exit?'oy':'iy']=py-y
   }else sel.w=clamp(route&&!drag.new?(py-y)/2:Math.abs(px-x),40,256)
  }
  else if((t==='move'||t==='lift')&&drag.j===1)sel.w=clamp(px-x,4,4096);
   else if(t==='move'||t==='lift'){if(t==='move')sel.a=px-x-sel.w/2;sel.h=py-y}
  else if(t==='cave'&&drag.j===1)sel.clearance=clamp(py-y,52,1200);
  else if(drag.j===1)sel.depth=Math.max(4,y-py);
  else {sel.w=length16(sel,px-x);if(slant.includes(t))sel.h=py-y}
 }else if(!drag.new){delete sel.treeId;sel.x=x+snap(dx/cam.s);sel.y=y+snap(-dy/cam.s)}
};
map.onpointerup=map.onpointercancel=()=>{
 const update=drag&&(drag.new||drag.moved),focus=drag?.new&&sel?.t==='note';drag=null;
 if(update&&tool!=='pick'&&sel){
  const o=sel;if(blockTypes.includes(o.t)&&!o.nodes)makeBlock(o);
  choose('pick');sel=o
 }
 if(update){if(sel?.t==='bot'&&(sel.b===3||sel.a===10))sel.y=num(patrolHeight(sel,sel.x));changed();}if(focus)$('detail').querySelector('textarea').focus()
};
map.onwheel=e=>{
 e.preventDefault();const p=point(e);
 if((e.ctrlKey||e.metaKey)&&m.reference){
  const r=m.reference;
  if(wheelLock?.item!==r||performance.now()-wheelLock.time>480)remember();
  wheelLock={item:r,time:performance.now()};
  const width=clamp(r.width*Math.exp(-Math.sign(e.deltaY)*(e.shiftKey?.002:.04)),1,200000),factor=width/r.width;
  r.x=p.x+(r.x-p.x)*factor;r.y=p.y+(r.y-p.y)*factor;r.width=width;changed();return
 }
 const tree=sel?.t==='tree'&&!sel.locked&&!e.ctrlKey&&!e.metaKey&&layerOf(sel)===activeLayer&&
  Math.abs(p.x-sel.x)<=sel.w/2&&p.y>=sel.y&&p.y<=sel.y+sel.h?sel:null;
 if(tree){
  if(wheelLock?.item!==tree||performance.now()-wheelLock.time>480)remember();
  wheelLock={item:tree,time:performance.now()};tree.h=clamp(tree.h-Math.sign(e.deltaY)*(e.shiftKey?1:8),8,2000);changed();return
 }
 if(sel?.nodes&&part>=0&&!e.ctrlKey){
  const keep=wheelLock?.item===sel&&Math.hypot(e.clientX-wheelLock.x,e.clientY-wheelLock.y)<5;
  if(keep||contourHit(sel,p)===part){
   if(!keep||performance.now()-wheelLock.time>480)remember();
   wheelLock={x:e.clientX,y:e.clientY,item:sel,time:performance.now()};
   const a=sel.nodes[part],b=sel.nodes[(part+1)%sel.nodes.length];
   a[2]=clamp((a[2]||0)-Math.sign(e.deltaY)*(b[0]<a[0]?-1:1)*(e.shiftKey?1:6),-1600,1600);
   changed();return
  }
 }
 const repeat=wheelLock&&wheelLock.item===edge&&Math.hypot(e.clientX-wheelLock.x,e.clientY-wheelLock.y)<5;
 if(sel&&edge===sel&&!e.ctrlKey&&(repeat||nearEdge(sel,p))){
  if(!repeat||performance.now()-wheelLock.time>480)remember();
  wheelLock={x:e.clientX,y:e.clientY,item:edge,time:performance.now()};
  edge.bend=clamp((edge.bend||0)-Math.sign(e.deltaY)*(e.shiftKey?1:6),-1600,1600);changed();return
 }
 wheelLock=null;zoom(e.deltaY<0?1.18:1/1.18,p)
};
map.onpointerleave=()=>wheelLock=null;
mini.onpointerdown=e=>{mini.setPointerCapture(e.pointerId);mini.onpointermove(e)};
mini.onpointermove=e=>{if(!e.buttons)return;cam.x=clamp(e.offsetX/W,0,1)*m.finish;cam.y=(38-e.offsetY)/.026;dirty=true};
function remove(){if(!sel)return;if(sel.startBlock&&!m.items.some(o=>o.t==='start'))return toast('Set another floor as the start block first');remember();m.items.splice(m.items.indexOf(sel),1);sel=null;changed()}
function duplicate(){if(!sel||['start','pole','boss'].includes(sel.t))return;remember();sel={...structuredClone(sel),x:sel.x+32};delete sel.id;delete sel.treeId;delete sel.startBlock;m.items.push(sel);changed()}
function noteText(){return m.items.filter(o=>o.t==='note').map((o,i)=>(i+1)+'. '+m.name+' [X '+o.x+', Y '+o.y+'] '+o.text).join('\n')}
function panel(){
 syncRef();
 const view=$('detail'),lev=$('level'),n=$('notes');
 $('name').value=m.name;$('undo').disabled=!undo.length;$('redo').disabled=!redo.length;
 $('status').textContent=m.items.length+' objects';
 function add(par,tag,txt,cls=''){let e=document.createElement(tag);e.className=cls;e.textContent=txt;par.append(e);return e}
 function field(parent,o,k,title,opts=null,min=-2400,max=48000){
  const wrap=add(parent,'label',title),e=add(wrap,opts?'select':'input','');
  if(opts){for(const [i,txt] of Object.entries(opts))e.add(new Option(txt,i))}
  else{e.type='number';e.min=min;e.max=max;e.step='any'}
  e.value=num(o[k]??0);e.onchange=()=>{remember();const old=o[k];o[k]=clamp(Number(e.value),min,max);
   if(o.t==='bot'&&k==='a'&&o.a>=9)o.b=0;
   if(o.t==='rock'&&k==='depth')o.y+=o.depth-old;
   if(o.t==='logs'&&k==='a')o.a=Math.round(o.a);
   if(o.t==='crumble'&&k==='w')o.w=length16(o,o.w);
   if(o.t==='tree'&&k==='x'&&o.rooted)rootTree(o,o.y);
   if(o.t==='bot'&&(o.b===3||o.a===10))o.y=num(patrolHeight(o,o.x));changed()};return e
 }
 function btn(par,txt,fn,cls){add(par,'button',txt,cls).onclick=fn}
 view.replaceChildren();lev.replaceChildren();n.replaceChildren();
 add(view,'h3','Properties');
 if(!sel){add(view,'h2','Build a route');add(view,'p',m.blocks?'Place a floor or platform. Use Add node on an edge, then drag the new point. Click an edge and scroll for a circular arc.':'Choose a tool on the left. Press V to select an object and drag the yellow handles to reshape it.')}
 else{
  const o=sel,t=o.t;
  const f=(...args)=>field(view,o,...args);
  add(view,'h2',edge===o&&t==='ground'?'Ground edge':defs[t]?.[0]||t);
  if(isBlock(o)){
   add(view,'p',(o.startBlock?'Start block · ':'')+o.nodes.length+' nodes · Click an edge and scroll to bend.','small');
   if(!o.startBlock)btn(view,o.fragile?'Crumbling · make stable':'Make crumbling',()=>{
    remember();o.fragile=!o.fragile;changed()
   });
   btn(view,'Add node',()=>choose('node'));
   if(o.nodes.length===4&&o.nodes[0][0]===0&&o.nodes[3][0]===0&&o.nodes[1][0]===o.nodes[2][0]&&o.nodes[1][0]>0){
    const width=field(view,{size:o.nodes[1][0]},'size','Width',null,1,4096);
    width.onchange=()=>{remember();o.w=o.nodes[1][0]=o.nodes[2][0]=clamp(+width.value,1,4096);changed()};
    if(o.nodes[0][1]-o.nodes[3][1]===o.nodes[1][1]-o.nodes[2][1]){
     const depth=field(view,{size:o.nodes[0][1]-o.nodes[3][1]},'size','Thickness',null,1,2400);
     depth.onchange=()=>{remember();o.depth=clamp(+depth.value,1,2400);o.nodes[3][1]=o.nodes[0][1]-o.depth;o.nodes[2][1]=o.nodes[1][1]-o.depth;changed()}
    }
   }
   if(t==='wall'&&m.blocks&&!o.startBlock)btn(view,'Set as start block',()=>{remember();for(const q of m.items)delete q.startBlock;o.startBlock=true;changed()});
  }
  if(o.nodes){
   if(!isBlock(o))add(view,'p',o.nodes.length+' nodes · '+(o.closed?'Closed room':'Open to surface')+'. Select an edge and scroll to bend it.','small');
   if(!isBlock(o))btn(view,o.closed?'Open to surface':'Close contour',()=>{remember();o.closed=!o.closed;part=-1;changed()});
   if(nodeIndex>=0&&o.nodes[nodeIndex]){
    const q=o.nodes[nodeIndex];
    field(view,q,0,'Node ΔX',null,-48000,48000);field(view,q,1,'Node ΔY',null,-4800,4800);
    if(o.nodes.length>3)btn(view,'Remove node',()=>{remember();o.nodes.splice(nodeIndex,1);part=nodeIndex=-1;changed()})
   }
   if(part>=0&&o.nodes[part]){
    field(view,o.nodes[part],2,'Bend',null,-1600,1600);
    btn(view,'Split edge',()=>{
     remember();if(isBlock(o)){insertNode(o,part);changed();return}const a=o.nodes[part],b=o.nodes[(part+1)%o.nodes.length],dx=b[0]-a[0],dy=b[1]-a[1],d=(a[2]||0)/(Math.hypot(dx,dy)||1);
     a[2]=(a[2]||0)/4;
     o.nodes.splice(part+1,0,[a[0]+dx/2-dy*d,a[1]+dy/2+dx*d,a[2]]);nodeIndex=part+1;part=-1;changed()
    })
   }
  }
  if(t==='tree'){
   add(view,'h3','Palm model');
   const choices=add(view,'div','','palmChoices');
   for(const [id,title] of palmNames.entries()){
    const choice=add(choices,'button','');
    choice.setAttribute('aria-pressed',String((o.model??0)===id));
    choice.onclick=()=>{if((o.model??0)===id)return;remember();o.model=id;changed()};
    if(id&&palms[id]){
     const image=add(choice,'img','');image.alt='';image.src=palms[id].src
    }else{
     const icon=add(choice,'canvas','');icon.width=icon.height=144;
     const ctx=icon.getContext('2d');ctx.translate(72,137);ctx.scale(1,-1);
     drawDecor(ctx,{x:0,y:0,t:'tree',w:94,h:130});
     if(id)choice.disabled=true
    }
    add(choice,'span',title)
   }
   const levels=supportLevels(m,o.x).sort((a,b)=>b.y-a.y);
   const select=add(add(view,'label','Support'),'select','');
   if(!levels.length)select.add(new Option('No floor here','-1'));
   levels.forEach(({o:p,y},i)=>select.add(new Option((p?defs[p.t][0]:'Ground')+' · '+num(y),i)));
   select.value=levels.findIndex(q=>q.o?.id===o.supportId&&!!q.o===!!o.supportId&&Math.abs(q.y-o.y)<.06);
   select.onchange=()=>{remember();rootTree(o,o.y,levels[+select.value]||null);changed()};
   add(view,'p','Drag the base near a floor or select a support by height. The trunk extends into the surface.','small');
   if(!o.id||!m.items.some(q=>q.treeId===o.id))btn(view,'Attach monkey',()=>{
    remember();const bot=create('2saru',o.x,o.y);attach(bot,o);m.items.push(bot);switchLayer(0);sel=bot;changed()
   })
  }
  if(t==='bot'&&o.a===8){
   if(o.treeId)btn(view,'Detach monkey',()=>{remember();delete o.treeId;changed()});
   else {
    btn(view,'Add tree under monkey',()=>{
     const tree=create('tree',o.x-32,0);tree.w=32/.28;tree.layer=-1;
     const level=supportLevels(m,tree.x).filter(q=>q.y<=o.y-18).sort((a,b)=>b.y-a.y)[0];
     if(!level||o.y-level.y>1241)return toast('Place a floor below this monkey first');
     remember();tree.h=(o.y-level.y+19)/.63;rootTree(tree,level.y,level);
     m.items.push(tree);attach(o,tree);changed()
    });
    if(nearestTree(o).tree)btn(view,'Attach to nearest tree',()=>{remember();attach(o,nearestTree(o).tree);changed()})
   }
  }
  if(!o.nodes&&(bendable.includes(t)||edge===o)){
   f('bend','Midpoint offset',null,-1600,1600);
   btn(view,'Reset curve',()=>{remember();o.bend=0;changed()});
  }
  if(t==='cave'){
   f('clearance','Clearance',null,52,1200);
   if(o.y+o.clearance<floor(o.x)&&o.y+o.h+o.clearance<floor(o.x+o.w))add(view,'p','Both ends are underground. Connect them to a slope or another passage.','note');
   add(view,'p','Drag between two surface points for an underpass. Link buried sections by matching their endpoints.','small')
  }
  if(scenic.includes(t)){f('w','Width',null,8,4096);f('h','Height',null,8,2000);add(view,'p',o.layer<0?'Background · no collision':'Foreground · no collision')}

  f('x','Position X').disabled=!!o.treeId;f('y','Height Y',null,-2400,2400).disabled=!!(o.treeId||o.rooted);
  if(t==='lantern')f('mount','Attachment',['Floor','Ceiling','Left wall','Right wall']).value=o.mount;
  if(t==='shaft'){add(view,'p','Background only · The base marks a distant fern-covered ledge.','small');f('w','Width',null,24,800);f('h','Height',null,32,1800)}
  if(t==='note'){
   let e=add(view,'textarea','');e.placeholder='What should happen here?';e.value=o.text;e.onfocus=()=>remember();e.oninput=()=>{o.text=e.value;changed(false)};e.onchange=()=>setTimeout(()=>{if(!drag)panel()},100)
  }
  if(spikes(t)){
   f('direction','Direction',['Up','Right','Down','Left']).value=spikeDir(o);
   f('interval','Interval · ticks',null,0,3600);
   if(o.interval)f('phase','Phase · ticks',null,0,7200);
   add(view,'p','0 stays out. 60 ticks = 1 second out, then 1 second hidden.','small');
   f('w','Base width',null,4,4096).value=o.w||46;
   f('h','Height',null,4,2400).value=o.h||32;
  }
  if(t==='bot'){
   const k=o.skin||presets[o.a];
   add(view,'p',sprites[k]?.src||'Gale','small');
   const e=add(view,'select','');e.style.width='100%';
   for(const id in sprites)e.add(new Option('S'+id[0]+' · '+bots[id.slice(1)][0],id));
   e.value=k;e.onchange=()=>{remember();o.skin=e.value;o.a=bots[e.value.slice(1)][1];if(o.a>=9)o.b=0;changed()};
   f('a','3D model',kinds);if(o.a>=9){
    add(view,'p',o.a===9?'Place at roost height. Dives at the player, flies across and returns.':'Follows the nearest floor and turns at ledges. Attack the head to avoid spikes.','small');
    f('c','Speed / tick',null,.05,16);
    if(o.a===10){f('d','Direction',{'-1':'Left',1:'Right'});f('w','Range ±',null,4,4096)}
   }else{
   f('b','Behavior',['Default','Stationary','One way','Ground ↔','Air ↔']);
   if(fishJump(o))f('h','Jump height',null,1,2400).value=o.h||jumpPeak;
   else if(o.b!==1)f('d','Direction',{'-1':'Left',1:'Right'});
   if(o.b>=2)f('c','Speed / tick',null,.05,16);
   if(o.b>=3){f('w','Range ±',null,4,4096);add(view,'p','From X '+(o.x-o.w)+' to '+(o.x+o.w)+'. Drag the yellow handles.')}
   }
   add(view,'p','This sprite is a 2D reference. Gale uses the chosen 3D model.','small');
  }
  if(t==='path')add(view,'p','This moves the entire tunnel. Move rings and ground nodes separately.','small');
  if(t==='cork'){f('w','Width',null,128,2048);f('h','Height',null,32,320);add(view,'p','Run into either end at speed. Both ends sit at the same height.')}
  if(t==='loop'){
   f('w','Radius',null,40,256);
   if(!m.island&&!o.routes)btn(view,'Configure entrances',()=>{remember();o.routes=loopRoutes(o);routeIndex=0;changed()});
   if(o.routes){
    add(view,'p','Each route works both ways. Drag IN and OUT outside the circle. The top handle changes the radius.','small');
    o.routes.forEach((route,i)=>btn(view,(route===activeRoute(o)?'✓ ':'')+'Route '+(i+1),()=>{routeIndex=i;panel();dirty=true}));
    btn(view,o.routes.length===1?'Add second route':'Remove second route',()=>{
     remember();if(o.routes.length===2){o.routes.pop();routeIndex=0}
     else{o.routes.push(loopRoutes({w:o.w})[1]);routeIndex=1}changed()
    });
    const route=activeRoute(o);
    field(view,route,'dir','Travel',{'1':'Counterclockwise','-1':'Clockwise'});
    for(const [key,label] of [['ix','In X'],['iy','In Y'],['ox','Out X'],['oy','Out Y']])field(view,route,key,label,null,-2048,2048);
    add(view,'p','Offsets are relative to the bottom center. Inside points snap to the rim.','small');
    if(o.routes.length===2)btn(view,'Share this exit',()=>{remember();for(const q of o.routes){q.ox=route.ox;q.oy=route.oy}changed()})
   }
  }
  if(forgeTypes.includes(t)){
   f('w',t==='surge'?'Chase distance':'Width',null,8,4096);
   if(!['plate','cube'].includes(t))f('h',t==='lava'?'Depth':t==='surge'?'Height':'Rise',null,8,3200);
   if(['pillar','piston','press','jet'].includes(t)){
    f('b','Cycle / ticks',null,30,3600);
    if(t!=='press'||!o.a)f('c','Phase / ticks',null,0,3600)
   }
   if(t==='surge'){f('a','Speed / tick',null,1,24);f('c','Trigger offset',null,0,o.w-1)}
   if(t==='press'||t==='plate'){
    f('a','Channel',null,t==='press'?0:1,255);
    add(view,'p','Channel 0 cycles automatically. Use the same positive number on a press and a plate. Push a block onto the plate to lift the press.','small')
   }
   if(t==='cube'){
    btn(view,'Rest on floor',()=>{remember();o.y=num(nearestLevel(o.x+o.w/2,o.y-o.w).y+o.w);changed()});
    add(view,'p','Y is the top of the block. Make the socket a little wider than the block.','small')
   }
   if(t==='surge')add(view,'p','The yellow line starts the chase. Lava advances from the left edge and stops at the right edge. Select a border to edit.','small');
   if(t==='press'||t==='pillar'||t==='piston')add(view,'p','Y is the lowest position of the top surface. Times are in ticks at 60 per second.','small')
  }
  if(t==='fern')f('b','Travel',{0:'Lower and switch',1:'Lift up'});
  if(t==='crates')f('a','Direction',{0:'Clockwise',1:'Counterclockwise'});
  if(t==='hatch'||t==='drawbridge'||(t==='fern'&&!o.b)){
   f('a','Channel',null,0,15);
   add(view,'p','Place the fern above the bridge with the same channel. The bridge stays open after release.','small')
  }
  if(t==='ramp')f('a','Launch speed',null,1,20);
  if(!o.nodes&&['kill','cave','ramp','wall','solid','platform','move','lift','fall','rope','bridge','vine','tube','crumble'].includes(t))f('w','Width',null,4,4096);
  if(t==='crumble')btn(view,'Convert to editable crumble',()=>{
   const side=crumbleSide(m,o);
   remember();
   o.nodes=[[0,0],[o.w,o.h],[o.w,o.h-lipDepth(o,1,side)],[0,-lipDepth(o,0,side)]];
   o.t='platform';o.fragile=o.closed=true;delete o.side;changed()
  });
  if(t==='crumble')f('side','Wall side',{0:'Auto · '+(crumbleSide(m,{...o,side:0})<0?'left':'right'),'-1':'Left',1:'Right'});
  if(!o.nodes&&o.depth)f('depth',t==='rock'?'Rock height':'Thickness',null,1,2400);
  if(t==='rock'){
   add(view,'p','Drag the top to resize from the base. Drag the bottom to keep the top fixed.','small');
   btn(view,'Extend to floor',()=>{const base=rockFloor(o);if(base==null)return toast('No floor below this rock');remember();o.depth=num(o.y-base);changed()});
   btn(view,'Rest on floor',()=>{remember();o.y=num(nearestLevel(o.x+o.w/2,o.y-o.depth).y+o.depth);changed()})
  }
  if(!o.nodes&&(slant.includes(t)||t==='move'||t==='lift'))f('h','Rise',null,-2400,2400);
  if(t==='pendulum')f('b','Chain length',null,16,512);
  if(t==='move'){f('a','Travel X');f('b','Cycle / ticks',null,30,3600);add(view,'p','60 ticks per second')}
  if(t==='tube'){f('a','Amplitude',null,-180,180);f('b','Waves',null,0,8)}
  if(t==='spring')f('angle','Direction',{0:'Up',45:'Up right',90:'Right',180:'Down','-45':'Up left','-90':'Left'});
  if(t==='pool'||t==='logs'){
   f('w','Width',null,16,4096);
   const depth=field(view,{depth:-o.h},'depth',t==='pool'?'Depth':'Drop',null,16,3200);
   depth.onchange=()=>{remember();o.h=-clamp(+depth.value,16,3200);changed()};
   if(t==='logs'){
    f('a','Logs',null,2,16);
    if(-o.h/o.a>64)add(view,'p','Increase the log count or shorten the drop for an easier climb.','note')
   }
   add(view,'p',t==='pool'?'Select the border to edit. The top edge is the waterline.':'Logs descend continuously and return to the top every eight seconds.','small')
  }
  if(t==='boss')f('b','Boss type',['Airship','Fire Breather']);
  if(t==='boss')add(view,'p',o.b?'Swoops and fires three descending fireballs.':'Patrols and fires aimed shots.','small');
  if(t==='boss')f('a','Hits to defeat',null,1,24);
  if(t==='spring')f('a','Impulse',null,4,24);
  if(t==='spring'&&Math.abs(o.angle)===90)add(view,'p','Walk over the top. Only the colored face launches the runner.','small');
  if(t==='tv')f('a','Power-up',{2:'Extra life',3:'Speed',4:'Shield',5:'Invincibility',6:'10 rings',7:'Fire',8:'Lightning',9:'Bubble'});
  if(!isBlock(o)&&['bot','wall','platform','tv','tube','spike','loop','spring','post','ring','start','ramp','pole','boss'].includes(t))
   btn(view,'Snap to ground',()=>{remember();o.y=num(floor(o.x,o.y)+({bot:16,tv:15,ring:20}[t]||0));if(t==='tube')o.h=num(floor(o.x+o.w)-o.y);changed()});
  if(t==='switch')add(view,'p','Controls the fixed sluice in Level 2.');
  const row=add(view,'div','','row');if(!['start','pole','boss'].includes(t))btn(row,'Duplicate',duplicate);btn(row,'Delete',remove)
 }
 add(lev,'h3','Course');
 if(!m.blocks&&!m.island)btn(lev,'Convert to blocks',()=>{try{convertTerrain()}catch(e){toast(e.message)}});
 if(m.deathY!=null)field(lev,m,'deathY','Death line Y',null,-2400,2400);
 else btn(lev,'Add death line',()=>{remember();m.deathY=-960;changed()});
 if(!m.blocks&&m.deathY!=null)btn(lev,'Remove death line',()=>{remember();delete m.deathY;changed()});
 const camera=field(lev,m,'camera','Game camera',['Gale · Dynamic','Classic · 224','Wide · 240','Open · 272']);
 camera.value=m.camera??2;camera.setAttribute('aria-label','Game camera');camera.parentElement.className='environment';
 const env=field(lev,m,'environment','Environment',[m.island?'Angel Island · Story':'Sunbreak Coast','Angel Island · Jungle','Angel Island · Scorched','Spring Meadow','Marble Vale','Mystic Cave']);
 env.setAttribute('aria-label','Environment');env.parentElement.className='environment';
 const label=add(lev,'label','Level music','environment'),track=add(label,'select','');
 track.setAttribute('aria-label','Level music');
 const prefix=series.active==='peter-island'?'05':series.active==='angel-island'||m.island?'08':'04';
 const fallback=musicFiles.find(f=>f.startsWith(prefix)&&!/[0-9]/.test(f[2]));
 track.add(new Option('Default · '+(fallback?.slice(0,-4)||prefix),''));
 track.add(new Option('No level music','-'));
 for(const name of musicFiles)track.add(new Option(name.slice(0,-4),name));
 if(m.music&&m.music!=='-'&&!musicFiles.includes(m.music))track.add(new Option('Missing · '+m.music,m.music));
 track.value=m.music||'';
 track.onchange=()=>{remember();if(track.value)m.music=track.value;else delete m.music;changed()};
 btn(lev,'Refresh music',async()=>{
  try{await refreshMusic();panel();toast(musicFiles.length+' tracks in Content/Music')}catch(e){toast(e.message)}
 });
 add(lev,'p','Add MP3 files to Content/Music. Tracks 13, 15, 16 and 17 play automatically during events.','small');
 if(m.environment===5)add(lev,'p','Background · Mine lantern and Daylight shaft. Select a lantern to change its attachment.','small');
 const scene=add(lev,'img','','scene');
 scene.alt='Unreal scenery preview';
 scene.onerror=()=>scene.remove();
 if(api)scene.crossOrigin='anonymous';
 scene.src=api+'/scene'+(m.environment||(m.island?1:0))+'.png';
 scene.title='Sample from Unreal · Publish and press U in Play to see your layout';
 if(m.island)add(lev,'p','Level 2 copy · fixed events and water zones.','small');
 else if(!goal()){
  add(lev,'p',m.freeEnd?'Explore freely or place a finish pole or boss.':'Legacy finish at X '+m.finish,'small');
  if(!m.freeEnd)btn(lev,'Remove fixed finish',()=>{remember();m.freeEnd=true;changed()})
 }
 const row=add(lev,'div','','row');
 btn(row,'Start',()=>{cam={x:304,y:84,s:1};dirty=true});btn(row,'End',()=>{cam={x:goal()?.x??m.finish-180,y:(goal()?.y??floor(m.finish))+64,s:1};dirty=true});
 btn(lev,'Load published level',async()=>{
  try{
   const saved=(await (await fetch(api+'/series')).json())?.levels.find(e=>e.id===series.active)?.level;
   if(!saved)return toast('No published level yet');
   compile(saved);series.conflicts=series.conflicts?.filter(name=>name!==m.name);replace(saved);toast('Published level loaded · Ctrl+Z restores the previous draft')
  }catch(err){toast(err.message)}
 });
 if(localStorage.getItem('gale-studio-legacy-backup'))btn(lev,'Recover previous draft',()=>newTab(JSON.parse(localStorage.getItem('gale-studio-legacy-backup'))));
 btn(lev,'Open Marble Vale',()=>newTab(marbleVale()),'note');
 btn(lev,'Open playground',()=>newTab(demo()),'note');
 add(n,'h3','AI notes');
 const notes=m.items.filter(o=>o.t==='note');
 if(notes.length)btn(n,'Copy for chat',async()=>{await navigator.clipboard.writeText(noteText());toast('Notes copied')});
 else btn(n,'+ Place a note',()=>choose('note'));
 for(const o of notes)btn(n,'?  '+o.x+' · '+(o.text||'Empty'),()=>{choose('pick');sel=o;cam={x:o.x,y:o.y,s:1};panel();dirty=true},'note')
}
let fault=null;
function locateFailure(error){
 const entry=series.levels.find(e=>e.id===error.levelId);
 if(!entry)return;
 const item=entry.level.items[error.itemIndex];
 openTab(entry.id);
 if(!item)return;
 switchLayer(layerOf(item));
 sel=item;
 let box;
 try{box=bounds(item)}catch{}
 if(!box?.every(Number.isFinite))box=[item.x-16,item.y-16,item.x+16,item.y+16];
 const [l,b,r,t]=box;
 cam={x:(l+r)/2,y:(b+t)/2,s:Math.min(3,W*.68/Math.max(1,r-l),H*.66/Math.max(1,t-b))};
 fault={item,box,original:JSON.stringify(item),level:entry.level};
 panel();dirty=true
}
async function publish(){
 if(!palms[3]&&series.levels.some(e=>e.level.items.some(o=>o.t==='tree'&&o.model)))return toast('Restart Gale Studio before publishing palm models');
 if(!musicReady && series.levels.some(e=>e.level.music))return toast('Run Start-Gale-Studio.bat and refresh before publishing music');
 if(pen)return toast('Finish your contour first · Enter to open or click the first node to close');
 try{
  saveSeries();
  for(const entry of series.levels){
   try{compile(entry.level)}catch(e){e.levelId=entry.id;throw e}
  }
  if(series.conflicts?.length&&!confirm('Your draft differs from the published version of '+series.conflicts.join(', ')+'. Overwrite those published changes? Cancel to review with Load published level.'))return;
  const r=await fetch(api+'/publish',{method:'POST',headers:{'Content-Type':'application/json','If-Match':revision},body:JSON.stringify(series)});
  if(r.status===412)return alert(await r.text());
  const msg=await r.text();
  if(!r.ok||msg!=='OK'){
   const levelId=r.headers.get('X-Gale-Level');
   const itemIndex=Number(r.headers.get('X-Gale-Item')??-1);
   throw Object.assign(Error(msg),{levelId,itemIndex})
  }
  revision=r.headers.get('ETag');series.revision=revision;series.conflicts=[];saveSeries();
  fault=null;dirty=true;
  $('state').textContent='Published';toast('Published · Press U in Unreal or use the tab number (1–9, 0 for 10)')
 }catch(e){
  locateFailure(e);
  const label=fault?.item===sel&&sel?' · '+(defs[sel.t]?.[0]||sel.t)+' · X '+sel.x+' Y '+sel.y:'';
  toast('Save failed · '+m.name+label+' · '+e.message)
 }
}
$('publish').onclick=publish;
$('name').onchange=e=>{remember();m.name=e.target.value;changed();showTabs()};
$('query').oninput=library;
$('undo').onclick=()=>historyStep(undo,redo);$('redo').onclick=()=>historyStep(redo,undo);
$('open').onclick=()=>$('file').click();
$('file').onchange=async e=>{
 try{
  const v=JSON.parse(await e.target.files[0].text());compile(v);
  if(!v.items.every(o=>Object.hasOwn(defs,o.t)))throw Error('Unknown item');
  newTab(v)
 }catch(err){toast(err.message)}
 e.target.value=''
};
$('download').onclick=()=>{
 const link=document.createElement('a');link.href=URL.createObjectURL(new Blob([JSON.stringify(m,null,2)],{type:'application/json'}));link.download=m.name+'.json';link.click();setTimeout(()=>URL.revokeObjectURL(link.href),1000)
};
$('island').onclick=()=>newTab(island);$('new').onclick=()=>newTab(blank());
$('help').onclick=()=>$('modal').showModal();
for(const k of ['pick','pan']){$(k).dataset.tool=k;$(k).onclick=()=>choose(k)}
$('anim').onclick=()=>{animate=!animate;$('anim').classList.toggle('active',animate);$('anim').textContent=animate?'Ⅱ Pause':'▶ Motion';dirty=true};
$('less').onclick=()=>zoom(.8);$('more').onclick=()=>zoom(1.25);$('zoom').onclick=()=>zoom(1/cam.s);$('fit').onclick=fit;
onkeydown=e=>{
 if($('modal').open)return;
 if(e.ctrlKey&&e.key==='s'){e.preventDefault();document.activeElement.blur();publish();return}
 if(/INPUT|TEXTAREA|SELECT/.test(e.target.tagName))return;
 if(tool==='contour'&&e.key==='Enter'){e.preventDefault();finishPen(false);return}
 if(pen&&(e.key==='Backspace'||e.ctrlKey&&e.key==='z')){e.preventDefault();pen.nodes.pop();if(!pen.nodes.length)pen=null;dirty=true;return}
 if(e.key===' '){e.preventDefault();space=true}
 if(e.key==='Escape'||e.key==='v')choose('pick');
 if(e.key==='Delete'){
  if(sel?.nodes&&nodeIndex>=0&&sel.nodes.length>3){remember();sel.nodes.splice(nodeIndex,1);nodeIndex=part=-1;changed()}
  else if(!sel?.nodes||nodeIndex<0)remove()
 }
 if(e.ctrlKey&&['d','z','y'].includes(e.key)){e.preventDefault();({d:duplicate,z:$('undo').onclick,y:$('redo').onclick})[e.key]()}
 if(sel&&e.key.startsWith('Arrow')){
  e.preventDefault();remember();const n=e.shiftKey?Math.max(8,+$('grid').value):1;
  const dx=n*((e.key==='ArrowRight')-(e.key==='ArrowLeft')),dy=n*((e.key==='ArrowUp')-(e.key==='ArrowDown'));
  if(sel.nodes&&sel.nodes[nodeIndex]){sel.nodes[nodeIndex][0]+=dx;sel.nodes[nodeIndex][1]+=dy}
  else {sel.x+=dx;sel.y+=dy}
  changed()
 }
};
onkeyup=e=>{if(e.key===' ')space=false};onblur=()=>space=false;
let activeLayer=0,edge=null,wheelLock=null,refMove=false,refImage=null,refKey='';
const scenic=['cliff','bush','tree'],bendable=['platform','ramp','wall','cave'];
const layerOf=o=>o.t==='fall'?-1:o.layer||0;
function switchLayer(layer){
 activeLayer=layer;
 for(const btn of document.querySelectorAll('[data-layer]'))btn.classList.toggle('active',Number(btn.dataset.layer)===layer);
 $('query').value='';library();choose('pick')
}
for(const btn of document.querySelectorAll('[data-layer]'))btn.onclick=()=>switchLayer(+btn.dataset.layer);
$('solo').onchange=()=>dirty=true;
function terrainPoints(){
 const nodes=ground(),path=[];
 nodes.forEach((p,i)=>{if(i)path.push(...segment(nodes[i-1],p).slice(1));else path.push([p.x,p.y])});
 return path
}
function linePoints(o){
 if(o.t!=='ground')return segment(o);
 const pts=ground(),q=pts[pts.indexOf(o)+1];return q?segment(o,q):[]
}
function atLine(ps,x){
 let lo=0,hi=ps.length-1;
 if(!ps.length)return 0;
 if(x<ps[0][0])return ps[0][1];if(x>=ps[hi][0])return ps[hi][1];
 while(hi-lo>1){let i=(lo+hi)>>1;if(ps[i][0]<=x)lo=i;else hi=i}
 const [a,b]=ps[lo],[c,d]=ps[hi];return b+(d-b)*(x-a)/(c-a)
}
function nearEdge(o,p){
 const ps=linePoints(o);
 if(!ps.length||p.x<ps[0][0]||p.x>ps.at(-1)[0])return false;
 return Math.abs(atLine(ps,p.x)-p.y)*cam.s<=9
}
function edgeAt(p){
 if(activeLayer)return null;
 for(const o of m.items.slice().reverse())if(!o.nodes&&bendable.includes(o.t)&&p.x>=o.x&&p.x<=o.x+o.w&&nearEdge(o,p))return o;
 const nodes=ground(),i=nodes.findIndex(q=>q.x>p.x);
 return i>0&&nearEdge(nodes[i-1],p)?nodes[i-1]:null
}
function paintCave(g,o,s,icon){
 const ps=segment(o),roof=ps.map(([x,y])=>[x,y+o.clearance]);
 poly(g,[...ps,...roof.slice().reverse()],refImage?'#10192577':'#101925');
 line(g,ps,'#64dec1',icon?6:3/s);
 if(icon){line(g,roof,'#d99e6e',6);return}
 for(let i=1;i<ps.length;i++){
  const [a,b]=roof[i-1],[x,y]=roof[i],surface=atLine(surfacePreview,(a+x)/2);
  if((y+b)/2<surface)line(g,[roof[i-1],roof[i]],'#bf8860',2/s)
 }
}
function drawDecor(g,o){
 if(o.t==='tree'&&o.model&&palms[o.model]){
  const width=o.w*[0,1.34,2.08,1.44][o.model];
  g.save();g.translate(o.x,o.y);g.scale(1,-1);
  g.drawImage(palms[o.model],-width/2,-1.035*o.h,width,1.07*o.h);g.restore();return
 }
 const {x,y,w,h,t}=o;
 if(t==='cliff'&&m?.environment===4&&o.layer<0){
  g.fillStyle='#372744';g.fillRect(x-w/2,y,w,h);
  for(let row=1;row*20<h;row++)line(g,[[x-w/2,y+20*row],[x+w/2,y+20*row]],'#281b37',1)
 }else if(t==='cliff'){
  for(let i=-3;i<=3;i++)circle(g,x+i*w/7,y+h*.32,Math.min(w/6,h*.5),'#675950');
  poly(g,[[x-w/2,y],[x-w*.4,y+h*.68],[x-w*.14,y+h],[x+w*.25,y+h*.82],[x+w/2,y]],'#887466')
 }else{
  if(t==='tree')line(g,[[x,y],[x,y+h*.82]],'#805941',w*.15);
  for(let i=-6;i<=6;i++){
   const a=x+i*w/12,b=y+h*(1-Math.abs(i)/(t==='tree'?28:12));
   poly(g,[[x-w*.1,y+(t==='tree'?h*.56:0)],[a,b],[x+w*.1,y+(t==='tree'?h*.56:0)]],i%2?'#68b64b':'#2e845e')
  }
 }
}
let surfacePreview=[];
const refDB=new Promise((resolve,reject)=>{
 const r=indexedDB.open('gale-studio-images',1);
 r.onupgradeneeded=()=>r.result.createObjectStore('files');r.onsuccess=()=>resolve(r.result);r.onerror=()=>reject(r.error)
});
async function imageStore(id,blob){
 const db=await refDB;
 return new Promise((ok,fail)=>{
  const store=db.transaction('files',blob?'readwrite':'readonly').objectStore('files');
  const r=blob?store.put(blob,id):store.get(id);r.onsuccess=()=>ok(r.result);r.onerror=()=>fail(r.error)
 })
}
function movingRef(on){refMove=on;$('moveRef').classList.toggle('active',on)}
function syncRef(){
 const r=m.reference;
 $('refSettings').hidden=!r;
 if(refKey!==(r?.id||'')){
  movingRef(false);refImage?.close();refImage=null;refKey=r?.id||'';
  if(r)imageStore(r.id).then(file=>createImageBitmap(file)).then(img=>{
   if(refKey===r.id){refImage=img;dirty=true}else img.close()
  }).catch(()=>toast('Choose the reference again on this device.'))
 }
 if(!r)return;
 $('refName').textContent=r.name;
 for(const [id,k] of Object.entries({refX:'x',refY:'y',refWidth:'width',opacity:'opacity'}))$(id).value=num(r[k]);
 $('alpha').textContent=r.opacity+'%'
}
$('refButton').onclick=()=>{
 $('reference').hidden=!$('reference').hidden;$('refButton').classList.toggle('active',!$('reference').hidden);
 $('right').scrollTop=0;movingRef(false)
};
$('loadRef').onclick=()=>$('refFile').click();
$('refFile').onchange=async e=>{
 const file=e.target.files[0];if(!file)return;
 try{
  const img=await createImageBitmap(file),id=crypto.randomUUID();
  await imageStore(id,file);remember();
  const width=W/cam.s;
  m.reference={id,name:file.name,x:cam.x-width/2,y:cam.y+width*img.height/img.width/2,width,opacity:50};
  img.close();changed()
 }catch(err){toast('Cannot load image · '+err.message)}
 e.target.value=''
};
for(const [id,k] of Object.entries({refX:'x',refY:'y',refWidth:'width',opacity:'opacity'})){
 $(id).onfocus=()=>remember();
 $(id).oninput=e=>{if(!m.reference||!e.target.value)return;m.reference[k]=k==='width'?Math.max(1,+e.target.value):+e.target.value;dirty=true;$('alpha').textContent=m.reference.opacity+'%'};
 $(id).onchange=()=>changed()
}
$('moveRef').onclick=()=>movingRef(!refMove);
$('fitRef').onclick=()=>{remember();Object.assign(m.reference,{x:0,width:m.finish});changed()};
$('removeRef').onclick=()=>{remember();delete m.reference;changed()};
function reference(g){
 let r=m.reference;if(!r||!refImage)return;
 g.save();g.globalAlpha=r.opacity/100;g.scale(1,-1);g.drawImage(refImage,r.x,-r.y,r.width,r.width*refImage.height/refImage.width);g.restore()
}

const blockTypes=['wall','solid','platform'];
function makeBlock(o){
 const w=o.w,h=o.h||0,d=o.depth||20;
 o.nodes=[[0,0,o.bend||0],[w,h],[w,h-d,-(o.bend||0)],[0,-d]];
 o.closed=true;delete o.bend;
 return o
}
function insideBlock(o,p){
 const ps=outline(o);let inside=false;
 for(let i=0,j=ps.length-1;i<ps.length;j=i++){
  const [a,b]=ps[j],[c,d]=ps[i];
  if((b>p.y)!==(d>p.y)&&p.x<a+(p.y-b)*(c-a)/(d-b))inside=!inside
 }
 return inside
}
function drawBlock(g,o,s,icon){
 const mine=!icon&&m.environment===5&&o.t==='wall';
 const ps=outline(o),color=mine?'#89b9c3':o.t==='wall'?'#50e4b7':o.t==='platform'?'#6bd4ff':'#a0d45b';
 poly(g,ps,mine?'#28394bd9':o.fragile?'#9755cfd9':o.t==='wall'?'#22544cce':o.t==='platform'?'#245279dc':'#375526da');
 line(g,[...ps,ps[0]],color,2/s);
 if(o===sel&&part>=0&&part<o.nodes.length)line(g,edgePath(o,part),'#ffdf39',4/s);
 if(o.startBlock&&!icon){
  try{const [x,y]=startPoint(m);text(g,'START',x,y+20/s,color,11/s);circle(g,x,y,4/s,color)}catch{}
 }
}
function insertNode(o,index,p){
 if(o.nodes.length>=512)return toast('Maximum 512 nodes per block');
 const a=o.nodes[index],b=o.nodes[(index+1)%o.nodes.length],dx=b[0]-a[0],dy=b[1]-a[1];
 const length=Math.hypot(dx,dy),bend=a[2]||0;
 if(!length)return;
 let t=.5;
 if(p){
  let lo=0,hi=1;
  const distance=u=>{const [x,y]=arcPoint(a,b,u);return Math.hypot(o.x+x-p.x,o.y+y-p.y)};
  for(let i=0;i<24;i++){
   const l=(2*lo+hi)/3,r=(lo+2*hi)/3;
   if(distance(l)<distance(r))hi=r;else lo=l
  }
  t=clamp((lo+hi)/2,.01,.99)
 }
 const [x,y]=arcPoint(a,b,t),angle=4*Math.atan(2*bend/length);
 const node=[num(x),num(y),Math.hypot(b[0]-x,b[1]-y)*.5*Math.tan(angle*(1-t)/4)];
 a[2]=Math.hypot(x-a[0],y-a[1])*.5*Math.tan(angle*t/4);
 o.nodes.splice(index+1,0,node);
 nodeIndex=index+1;part=-1
}

let pen=null,cursor=null,part=-1,nodeIndex=-1;
function roundNodes(r){
 return Array.from({length:32},(_,i)=>[num(r*Math.cos(i*Math.PI/16)),num(r*Math.sin(i*Math.PI/16))])
}
function edgePath(o,i){
 return outline({...o,closed:false,nodes:[o.nodes[i],o.nodes[(i+1)%o.nodes.length]]})
}
function contourHit(o,p){
 let best=9/cam.s,index=-1;
 for(let i=0;i<o.nodes.length-(o.closed?0:1);i++){
  const path=edgePath(o,i);
  for(let j=1;j<path.length;j++){
   const [x,y]=path[j-1],dx=path[j][0]-x,dy=path[j][1]-y;
   const u=clamp(((p.x-x)*dx+(p.y-y)*dy)/(dx*dx+dy*dy||1),0,1);
   const d=Math.hypot(p.x-x-u*dx,p.y-y-u*dy);
   if(d<best){best=d;index=i}
  }
 }
 return index
}
function finishPen(closed){
 if(!pen||pen.nodes.length<3)return toast('Place at least three nodes');
 pen.closed=closed;
 try{carve(pen,()=>{})}catch(e){return toast(e.message)}
 remember();const shape=pen;m.items.push(shape);choose('pick');sel=shape;changed()
}
function drawContour(g,o,s,icon){
 const path=outline(o);
 g.save();
 if(!icon){
  const ps=surfacePreview;
  if(ps.length){
   g.beginPath();g.moveTo(-5000,-5000);g.lineTo(-5000,ps[0][1]);
   for(const p of ps)g.lineTo(...p);
   g.lineTo(53000,ps.at(-1)[1]);g.lineTo(53000,-5000);g.clip()
  }
 }
 poly(g,outline(o,true),icon?'#426180':refImage?'#16223866':'#132235');g.restore();
 if(o.closed)path.push(path[0]);
 line(g,path,'#ff7468',3/s);
 if(o===sel&&part>=0&&part<o.nodes.length-(o.closed?0:1))line(g,edgePath(o,part),'#ffdf39',4/s);
 if(o===pen&&cursor){g.setLineDash([6/s,4/s]);line(g,[path.at(-1),cursor],'#ffbc88',2/s);g.setLineDash([])}
 if(icon||o===pen)handles(o).forEach(([x,y],i)=>circle(g,x,y,(i?3:6)/s,i?'#ffd3b8':'#ffce44'))
}
function nearestTree(bot){
 let dist=Infinity,tree;
 for(const t of m.items)if(t.t==='tree'){
  const [x,y]=treeSocket(t),d=Math.hypot(x-bot.x,y-bot.y);
  if(d<dist){dist=d;tree=t}
 }
 return {dist,tree}
}
function attach(bot,tree){
 tree.id??=crypto.randomUUID();
 Object.assign(bot,{treeId:tree.id,b:0,a:8,d:-1});
 Object.assign(bot,mounted(bot,m))
}
function nearestLevel(x,y){
 return supportLevels(m,x).sort((a,b)=>Math.abs(a.y-y)-Math.abs(b.y-y))[0]||{o:null,y}
}
function rockFloor(o){
 return supportLevels(m,o.x+o.w/2).map(p=>p.y).filter(y=>y<=o.y-1&&y>=o.y-2400).sort((a,b)=>b-a)[0]
}
function rootTree(tree,y,level=nearestLevel(tree.x,y)){
 delete tree.supportId;delete tree.supportOffset;tree.rooted=!!level;
 if(!level)return;
 if(m.blocks&&!level.o){tree.rooted=false;tree.y=num(y);return}
 tree.y=num(level.y);
 if(level.o){
  tree.supportId=level.o.id??=crypto.randomUUID();
  tree.supportOffset=tree.x-level.o.x
 }
}
function syncTrees(){
 const trees=m.items.filter(q=>q.t==='tree');
 for(const q of trees)if(!q.rooted)rootTree(q,q.y);
 if(trees.some(q=>q.rooted)){
  const ps=terrainPoints();
  for(const q of trees)if(q.rooted){
   if(!q.supportId){if(!m.blocks)q.y=num(atLine(ps,q.x));continue}
   const p=m.items.find(o=>o.id===q.supportId);
   if(!p){rootTree(q,q.y);continue}
   if(isBlock(p)){
    if(!drag&&sel===q)q.supportOffset=q.x-p.x;
    q.x=p.x+q.supportOffset;
    try{
     const y=blockLevels(p,q.x).sort((a,b)=>Math.abs(a-q.y)-Math.abs(b-q.y))[0];
     if(y!=null)q.y=num(y);else rootTree(q,q.y)
    }catch{}
    continue
   }
   if(!drag&&sel===q)q.supportOffset=clamp(q.x-p.x,0,p.w);
   q.x=p.x+clamp(q.supportOffset,0,p.w);
   q.y=num(atLine(segment(p),q.x))
  }
 }
 for(const bot of m.items)if(bot.treeId){
  if(bot.a!==8||bot.b!==0||!trees.some(q=>q.id===bot.treeId))delete bot.treeId;
  else Object.assign(bot,mounted(bot,m))
 }
}
function goal(){return m.items.find(q=>['boss','pole'].includes(q.t))}

(async()=>{
 let saved;
 [sprites,island,saved]=await Promise.all(['sprites.json','island.json','last'].map(async url=>(await fetch('/'+url)).json()));
 for(const [id,{rows}] of Object.entries(sprites)){
  const canvas=document.createElement('canvas');canvas.width=rows[0].length;canvas.height=rows.length;
  const g=canvas.getContext('2d');rows.forEach((row,y)=>[...row].forEach((ch,x)=>{if(ch!=='0'){g.fillStyle='#'+palette[parseInt(ch,16)];g.fillRect(x,y,1,1)}}));images[id]=canvas
 }
 const response=await fetch('/series');
 if(response.status===404)api='http://127.0.0.1:48262';
 try{await loadPalms()}catch{
  const fallback=api;api='http://127.0.0.1:48264';
  try{await loadPalms()}catch{api=fallback;toast('Run Start-Gale-Studio.bat and refresh for palm models')}
 }
 try{await refreshMusic()}catch{
  const previous=api;
  api='http://127.0.0.1:48263';
  try{await refreshMusic()}catch{api=previous;toast('Run Start-Gale-Studio.bat and refresh for music support')}
 }
 // Keep existing tabs on the original origin when a pre-Marble server is open.
 if(!(await fetch(api+'/marble')).ok){
  const companion='http://127.0.0.1:48264';
  if(await fetch(companion+'/marble').then(r=>r.ok).catch(()=>false))api=companion;
  else toast('Run Start-Gale-Studio.bat again for Marble tools and refresh this tab')
 }
 const current=api?await fetch(api+'/series').catch(()=>{
  throw Error('Run Start-Gale-Studio.bat and refresh to connect to the level series')
 }):response;
 if(!current.ok)throw Error('Cannot read published levels');
 revision=current.headers.get('ETag');
 const published=await current.json();
 const draft=JSON.parse(localStorage.getItem(seriesKey));
 series=draft||published||{active:'first',levels:[{id:'first',level:saved||blank()}]};
 // Apply an external revision only to a byte-identical previous publication.
 if(draft && published && (!revision||draft.revision!==revision)){
  series.conflicts=[];
  for(const entry of published.levels){
   const local=draft.levels.find(e=>e.id===entry.id);
   if(!local&&['mcz-1','mcz-2'].includes(entry.id)&&!draft.mineTabs&&draft.levels.length<128){
    draft.levels.push(entry);continue
   }
   if(!local){series.conflicts.push(entry.level.name);continue}
   const body=JSON.stringify(local.level);
   if(body===JSON.stringify(entry.level))continue;
   const digest=await crypto.subtle.digest('SHA-256',new TextEncoder().encode(body));
   const hex=Array.from(new Uint8Array(digest),n=>n.toString(16).padStart(2,'0')).join('');
   if(hex===entry.previousDigest||hex===entry.earlierDigest)local.level=entry.level;
   else {series.conflicts.push(local.level.name);toast('Local edits kept in '+local.level.name+' · Load published level to review the update')}
  }
 }
 if(!draft){
  const legacy=JSON.parse(localStorage.getItem(key));
  if(legacy&&!series.levels.some(e=>JSON.stringify(e.level)===JSON.stringify(legacy))){
   localStorage.setItem('gale-studio-legacy-backup',JSON.stringify(legacy));
   if(!published)activeEntry().level=legacy;
   else toast('Previous local draft available under Level settings')
  }
 }
 // Upgrade saved Studio drafts once, before the next publish.
 for(const {level} of series.levels)for(const o of level.items)if(o.t==='bot'){
  if(o.skin==='1bat'&&o.a===1&&o.b===4){o.a=9;o.b=0}
  if(o.skin==='1imo'&&o.a===3&&o.b===3){o.a=10;o.b=0}
 }
 if(published?.levels.some(e=>e.id==='mcz-1'))series.mineTabs=true;
 series.revision=revision;
 m=activeEntry().level;syncTrees();showTabs();saveSeries();
 resize();cam.s=Math.min(W/800,1);library();choose('pick');new ResizeObserver(resize).observe(map);requestAnimationFrame(render)
})().catch(e=>toast(e.message));
