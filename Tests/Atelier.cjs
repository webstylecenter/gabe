const fs=require('node:fs'),compile=require('../Atelier/compile.js');
const build=(name,m)=>fs.writeFileSync('Intermediate/Checks/'+name+'.track',compile(m));
build('Island',require('../Atelier/island.json'));
// Mirror both a hand-drawn bank and a sampled arc with a slightly folded lip.
build('Banks',{freeEnd:true,blocks:true,deathY:-500,items:[
 {t:'start',x:100,y:0},
 ...[1,-1].flatMap(dir=>[
  [[0,0],[100,0],[133,3],[166,17],[194,42],[210,76],[219,117],[219,176],[300,176],[300,-80],[0,-80]],
  [[0,0],[100,0,-30],[201,113],[200.55,178],[300,178],[300,-80],[0,-80]]
 ].map((nodes,index)=>({t:'wall',closed:true,x:(dir===1?0:700)+index*800,y:0,
   nodes:nodes.map(([x,y,b=0])=>[x*dir,y,b*dir])})))
]});
const feedback={blocks:true,freeEnd:true,deathY:-500,items:[
 {t:'start',x:48,y:0},
 {t:'wall',x:0,y:0,w:800,h:0,depth:48},
 {t:'platform',x:192,y:64,closed:true,fragile:true,nodes:[[0,0],[64,0],[96,-8],[96,-32],[0,-32]]},
 {t:'spike',x:480,y:16,direction:1,w:22,h:26,interval:90,phase:30}
]};
build('Feedback',feedback);
require('node:assert').throws(()=>compile({...feedback,items:[...feedback.items,{t:'unknown',x:480,y:16}]}),e=>e.itemIndex===4);
const items=[];
function put(t,x,y,w=0,h=0,a=0,b=0,c=0,d=1,depth=48){items.push({t,x,y,w,h,a,b,c,d,depth})}
for(const [x,y] of [[0,0],[300,0],[500,80],[640,0],[3000,0]])put('ground',x,y);
put('bot',120,16,96,0,1,1);
put('bot',280,80,40,0,0,2,2);
put('bot',400,56,50,0,0,3,2);
put('bot',550,200,50,0,0,4,2);
put('wall',704,128,24,0,0,0,0,1,128);
put('ramp',800,0,128,64,8);
put('move',2120,64,96,80,120,120);
put('loop',1204,0,152);
put('tube',1600,0,384,0,24,2);
build('Sandbox',{finish:3000,items});
build('StudioTest',{finish:3000,items:[
 ...[[0,0],[1000,50],[1400,-50],[1800,0],[3000,0]].map(([x,bend])=>({t:'ground',x,y:0,bend})),
 {t:'cave',x:48,y:0,w:704,h:0,clearance:104,bend:-160},
 {t:'platform',x:2100,y:100,w:200,bend:32},
 {t:'cliff',x:400,y:0,w:160,h:120,layer:-1},
 {t:'bush',x:120,y:-40,w:100,h:56,layer:1}
]});
build('ContourTest',{freeEnd:true,items:[
 ...[[0,0],[1200,0],[1200,96],[2200,96]].map(([x,y])=>({t:'ground',x,y})),
 {t:'contour',x:0,y:0,nodes:[[640,0],[640,-72],[120,-72],[120,-192],[896,-192]]},
 {t:'contour',closed:true,x:1000,y:-140,nodes:[[0,72],[72,0],[0,-72],[-72,0]]},
 {t:'spring',x:40,y:0,a:12,angle:90},{t:'spring',x:320,y:0,a:12,angle:-45},
 {t:'lift',x:1320,y:96,w:176,h:120},{t:'boss',x:1900,y:96,a:1},
 {t:'tree',id:'a',x:128,y:0,h:200,w:100,layer:-1},
 {t:'bot',treeId:'a',x:0,y:0,a:8,b:0,c:1,d:-1,w:96}
]});
build('Supports',{freeEnd:true,items:[
 {t:'ground',x:0,y:0},{t:'ground',x:1600,y:0},
 {t:'wall',x:200,y:184,w:240,h:0},{t:'wall',x:800,y:224,w:240,h:0},
 {t:'crumble',x:440,y:184,w:112,h:-16},{t:'crumble',x:688,y:208,w:112,h:16},
 {t:'rock',x:248,y:280,w:44,depth:96}
]});
build('Devices',{environment:1,freeEnd:true,items:[
 {t:'ground',x:0,y:-376},{t:'ground',x:1600,y:-376},
 {t:'pool',x:100,y:-232,w:752,h:-152},{t:'logs',x:400,y:272,w:80,h:-624,a:10},
 {t:'ceilingSpike',x:1000,y:-276},{t:'boss',x:1400,y:-376,a:2,b:1}
]});
const block=(t,x,y,w,height,bend=0)=>({t,x,y,closed:true,nodes:[[0,0,bend],[w,0],[w,-height],[0,-height]]});
build('Blocks',{blocks:true,deathY:-256,freeEnd:true,items:[
 {...block('wall',-64,0,256,64),startBlock:true},
 block('platform',8,64,96,16),block('solid',160,96,32,32),
 block('wall',192,0,240,64,40),block('wall',600,-112,128,64),
 {t:'kill',x:496,y:-32,w:48,depth:96},
 {t:'wall',x:800,y:0,closed:true,nodes:[[0,0],[192,0],[192,-20],[32,-20],[32,-100],[192,-100],[192,-144],[0,-144]]}
]});
build('Pinned',{freeEnd:true,items:[
 {t:'ground',x:0,y:-256},{t:'ground',x:1600,y:-256},
 {t:'wall',x:200,y:-48,closed:true,nodes:[[2,0],[57,0],[58,-146],[4,-146]]},
 {t:'wall',x:400,y:64,closed:true,nodes:[[0,0],[48,0],[56,-256],[0,-256]]},
 {t:'wall',x:600,y:64,closed:true,nodes:[[0,0],[144,0,-24],[224,80],[224,136],[320,136],[320,-80],[0,-80]]},
 {t:'spike',x:1100,y:-256,w:72,h:64},{t:'ceilingSpike',x:1100,y:0,w:60,h:80},
 {t:'bot',x:1300,y:-100,a:2,h:100,w:96,b:0,c:1,d:-1}
]});
build('Spiral',{finish:1500,camera:2,items:[
 {t:'ground',x:0,y:-160},{t:'ground',x:232,y:-248,bend:-24},
 {t:'ground',x:304,y:-197},{t:'ground',x:1500,y:-197},
 {t:'cork',x:600,y:-197,w:352,h:144}
]});
build('Routes',{finish:1700,items:[
 {t:'ground',x:0,y:0},{t:'ground',x:700,y:0},
 {t:'ground',x:900,y:-279,bend:-30},{t:'ground',x:966,y:-168},
 {t:'ground',x:966,y:-24},{t:'ground',x:1700,y:-24},
 {t:'loop',x:400,y:0,w:80,routes:[
  {ix:-100,iy:0,ox:100,oy:0,dir:1},{ix:100,iy:0,ox:-100,oy:0,dir:-1}]}
]});
build('Edges',{finish:1500,items:[
 {t:'ground',x:0,y:-256},{t:'ground',x:1500,y:-256},
 {t:'wall',x:200,y:0,closed:true,nodes:[[0,0],[232.65,-2.45,-18],[316.59,47.73],[401.91,47.74],[403.58,-177.7],[0,-178]]},
 {t:'spring',x:900,y:-250,a:19,angle:90},{t:'spring',x:1100,y:-250,a:19,angle:-90}
]});

{
 const assert=require('node:assert/strict');
 const sample={finish:768,items:[{t:'ground',x:0,y:0},{t:'ground',x:768,y:0}]};
 const base=compile(sample);
 for(const music of ['04. Emerald Hill Zone Act 1.mp3','Night Ride.MP3','-']){
  assert.equal(compile({...sample,music}),base+'music '+music+'\n');
 }
 for(const music of ['../test.mp3','track.mp3\nend','13. Boss.mp3','15. Power.mp3','16. Finish.mp3','17. Life.mp3']){
  assert.throws(()=>compile({...sample,music}),/level MP3/);
 }
}

{
 const sample=require('../Examples/Palm Grove.json');
 build('PalmGrove',sample);
 const tree=sample.items.find(o=>o.t==='tree');
 delete tree.model;
 require('node:assert/strict').match(compile(sample),/decor 231 0 108 144 2 -1 0 0/);
 tree.model=4;
 require('node:assert/strict').throws(()=>compile(sample),/Unknown palm model/);
}

{
 const assert=require('node:assert/strict'),level=require('../Examples/MarbleVale.json');
 build('Marble',level);
 const track=compile(level);
 assert.match(track,/environment 4 /);
 assert.equal(track.match(/^forge /gm).length,14);
 const trap=level.items.find(o=>o.t==='press');
 trap.a=8;
 assert.throws(()=>compile(level),/matching pressure plate/);
 trap.a=0;
 const chase=level.items.find(o=>o.t==='surge');
 chase.c=chase.w;
 assert.throws(()=>compile(level),/Trigger/);
}

for(const act of [1,2]){
 const mine=require('../Examples/Mystic Cave '+act+'.json');
 const assert=require('node:assert/strict');
 assert.equal(mine.environment,5);
 assert.equal(mine.items.filter(o=>o.t==='ring').length,act===1?173:198);
 for(let mount=0;mount<4;mount++)assert.ok(mine.items.some(o=>o.t==='lantern'&&o.mount===mount));
 const shafts=mine.items.filter(o=>o.t==='shaft');
 assert.equal(shafts.length,1);
 assert.ok(shafts[0].layer===-1 && shafts[0].x>1000);
 assert.ok(!mine.items.some(o=>o.t==='bush'));
 build('MCZ'+act,mine);
}
build('MZ1',require('../Examples/S1E3 Marble Zone.json'));
build('MZ2',require('../Examples/S1E4 Marble Zone 2.json'));
