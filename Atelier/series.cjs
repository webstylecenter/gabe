'use strict';
const fs=require('node:fs'),path=require('node:path'),compile=require('./compile.js');

// Compile every tab before changing the playable set. Immutable track files
// let an in-progress game finish loading the previous manifest safely.
function publish(dir,series){
 const {levels,active}=series,ids=new Set();
 if(!Array.isArray(levels)||!levels.length||levels.length>128)throw Error('Use 1–128 levels');
 const files=levels.map(({id,level},index)=>{
  if(typeof id!=='string'||!/^[a-z0-9-]{1,48}$/.test(id)||ids.has(id))throw Error('Invalid level ID');
  ids.add(id);
  try{return compile(level)}catch(e){throw Object.assign(Error('Level '+(index+1)+' · '+e.message),{levelId:id,itemIndex:e.itemIndex})}
 });
 const selected=levels.findIndex(entry=>entry.id===active);
 if(selected<0)throw Error('Select a level');
 const write=(name,body)=>{
  const file=path.join(dir,name);
  fs.writeFileSync(file+'.tmp',body);fs.renameSync(file+'.tmp',file);
 };

 const manifest=[active];
 fs.mkdirSync(path.join(dir,'Levels'),{recursive:true});
 levels.forEach(({id},i)=>{
  const name=id+'_'+require('node:crypto').createHash('sha256').update(files[i]).digest('hex').slice(0,20);
  if(!fs.existsSync(path.join(dir,'Levels',name+'.track')))write('Levels/'+name+'.track',files[i]);
  const level=levels[i].level;
  const draft=level.freeEnd&&!level.island&&!level.items.some(o=>o.t==='pole'||o.t==='boss');
  manifest.push(name+(draft?' draft':' play'));
 });
 const m=levels[selected].level;
 write('Atelier.json',JSON.stringify(m,null,2));
 write('Atelier-notes.txt',m.items.filter(o=>o.t==='note').map(o=>'['+o.x+', '+o.y+'] '+o.text).join('\n'));
 write('Atelier.track',files[selected]);
 write('Series.json',JSON.stringify({active,levels},null,2));
 write('Series.txt',manifest.join('\n')+'\n');
}
module.exports=publish;
