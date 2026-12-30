const fs=require('node:fs'),path=require('node:path'),http=require('node:http'),compile=require('./compile.js');
const dir=path.join(__dirname,'../Saved/Courses');
fs.mkdirSync(dir,{recursive:true});
const host='127.0.0.1:48261';
const types={'':'text/html','style.css':'text/css','app.js':'text/javascript','compile.js':'text/javascript','sprites.json':'application/json','island.json':'application/json'};
for(let i=0;i<3;i++)types['scene'+i+'.png']='image/png';
const write=(name,body)=>{
 const file=path.join(dir,name);
 fs.writeFileSync(file+'.tmp',body);fs.renameSync(file+'.tmp',file);
};
const server=http.createServer(async(req,res)=>{
 res.setHeader('Cache-Control','no-store');
 const file=req.url.slice(1);
 if(req.headers.host!==host){res.writeHead(403);return res.end()}
 try{
  if(req.method==='GET'&&Object.hasOwn(types,file)){
   if(types[file]==='image/png')res.setHeader('Cache-Control','private, max-age=3600');
   res.setHeader('Content-Type',types[file]==='image/png'?types[file]:types[file]+'; charset=utf-8');
   return res.end(fs.readFileSync(path.join(__dirname,file||'index.html')));
  }
  if(req.method==='GET'&&file==='last'){
   const f=path.join(dir,'Atelier.json');
   return res.end(fs.existsSync(f)?fs.readFileSync(f):'null');
  }
  if(req.method==='POST'&&file==='publish'&&req.headers.origin==='http://'+host&&req.headers['content-type']==='application/json'){
   let data='';req.setEncoding('utf8');
   for await(const buf of req){data+=buf;if(data.length>3000000)throw Error('File too large')}
   const m=JSON.parse(data), track=compile(m);
   write('Atelier.json',JSON.stringify(m,null,2));
   write('Atelier-notes.txt',m.items.filter(o=>o.t==='note').map(o=>'['+o.x+', '+o.y+'] '+o.text).join('\n'));
   write('Atelier.track',track);
   return res.end('OK');
  }
  res.writeHead(404);res.end();
 }catch(e){res.writeHead(400);res.end(e.message)}
});
server.on('error',e=>{if(e.code!=='EADDRINUSE')throw e;open()});
function open(){
 if(process.argv.includes('--open'))require('child_process').spawn('explorer.exe',['http://'+host+'/'],{windowsHide:true,stdio:'ignore'}).unref();
}
server.listen(48261,'127.0.0.1',()=>{console.log('Gale Studio   http://'+host+'/    Keep this window open.');open()});
