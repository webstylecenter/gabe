const fs=require('node:fs'),path=require('node:path'),http=require('node:http'),publish=require('./series.cjs');
const dir=path.join(__dirname,'../Saved/Courses');
fs.mkdirSync(dir,{recursive:true});
let companion=process.argv.includes('--companion')||process.argv.includes('--api');
let port=process.argv.includes('--api')?48264:companion?48262:48261,host='127.0.0.1:'+port;
const origin='http://127.0.0.1:48261';
const types={'':'text/html','style.css':'text/css','app.js':'text/javascript','compile.js':'text/javascript','sprites.json':'application/json','island.json':'application/json'};
for(let i=0;i<5;i++)types['scene'+i+'.png']='image/png';
const server=http.createServer(async(req,res)=>{
 res.setHeader('Cache-Control','no-store');
 const file=req.url.slice(1);
 if(companion){
  if(req.headers.origin!==origin){res.writeHead(403);return res.end()}
  res.setHeader('Access-Control-Allow-Origin',origin);
  res.setHeader('Access-Control-Allow-Headers','Content-Type');
  res.setHeader('Access-Control-Allow-Methods','GET,POST');
  if(req.method==='OPTIONS'){res.writeHead(204);return res.end()}
 }
 if(req.headers.host!==host){res.writeHead(403);return res.end()}
 try{
  if(req.method==='GET'&&Object.hasOwn(types,file)){
   if(types[file]==='image/png')res.setHeader('Cache-Control','private, max-age=3600');
   res.setHeader('Content-Type',types[file]==='image/png'?types[file]:types[file]+'; charset=utf-8');
   return res.end(fs.readFileSync(path.join(__dirname,file||'index.html')));
  }
  if(req.method==='GET'&&file==='marble')return res.end('1');
  if(req.method==='GET'&&file==='palms'){
   res.setHeader('Content-Type','application/json');
   return res.end(JSON.stringify([1,2,3].map(id=>'data:image/png;base64,'+
    fs.readFileSync(path.join(__dirname,'Palms',id+'.png')).toString('base64'))))
  }
  if(req.method==='GET'&&file==='music'){
   const folder=path.join(__dirname,'../Content/Music');
   const files=fs.existsSync(folder)?fs.readdirSync(folder,{withFileTypes:true})
     .filter(f=>f.isFile()&&/\.mp3$/i.test(f.name)&&!/^(13|15|16|17)(?!\d)/.test(f.name))
     .map(f=>f.name).sort():[];
   res.setHeader('Content-Type','application/json; charset=utf-8');
   return res.end(JSON.stringify(files))
  }
  if(req.method==='GET'&&(file==='last'||file==='series')){
   const f=path.join(dir,file==='series'?'Series.json':'Atelier.json');
   return res.end(fs.existsSync(f)?fs.readFileSync(f):'null');
  }
  if(req.method==='POST'&&file==='publish'&&req.headers.origin===origin&&req.headers['content-type']==='application/json'){
   let data='';req.setEncoding('utf8');
   for await(const buf of req){data+=buf;if(data.length>16000000)throw Error('File too large')}
   const series=JSON.parse(data);
   if(!series.levels)throw Error('Reload Gale Studio to publish the level tabs');
   publish(dir,series);
   return res.end('OK');
  }
  res.writeHead(404);res.end();
 }catch(e){res.writeHead(400);res.end(e.message)}
});
server.on('error',async e=>{
 if(e.code!=='EADDRINUSE')throw e;
 // An older Studio window may still be serving the static editor.
 if(!companion && (await fetch(origin+'/marble')).status===404){
  companion=true;port=48264;host='127.0.0.1:'+port;
  server.listen(port,'127.0.0.1');
  return;
 }
 open()
});
function open(){
 if(process.argv.includes('--open'))require('child_process').spawn('explorer.exe',[origin+'/'],{windowsHide:true,stdio:'ignore'}).unref();
}
server.listen(port,'127.0.0.1',()=>{console.log('Gale Studio   '+origin+'/    Keep this window open.');open()});
