const fs=require('node:fs'),compile=require('../Atelier/compile.js');
const build=(name,m)=>fs.writeFileSync('Intermediate/Checks/'+name+'.track',compile(m));
build('Island',require('../Atelier/island.json'));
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
