const fs=require('node:fs'),path=require('node:path'),http=require('node:http');
const dir=path.join(__dirname,'../Saved/Courses');
fs.mkdirSync(dir,{recursive:true});
const seriesPath=path.join(dir,'Series.json');
const readSeries=()=>fs.existsSync(seriesPath)?fs.readFileSync(seriesPath,'utf8'):'null';
const revision=body=>'"'+require('node:crypto').createHash('sha256').update(body).digest('hex')+'"';
let companion=process.argv.includes('--companion')||process.argv.includes('--api');
let port=process.argv.includes('--api')?48264:companion?48262:48261,host='127.0.0.1:'+port;
const origin='http://127.0.0.1:48261';
const types={'':'text/html','style.css':'text/css','app.js':'text/javascript','compile.js':'text/javascript','sprites.json':'application/json','island.json':'application/json'};
for(let i=0;i<6;i++)types['scene'+i+'.png']='image/png';
const server=http.createServer(async(req,res)=>{
 res.setHeader('Cache-Control','no-store');
 const file=req.url.slice(1);
 if(companion){
  if(req.headers.origin!==origin){res.writeHead(403);return res.end()}
  res.setHeader('Access-Control-Allow-Origin',origin);
  res.setHeader('Access-Control-Allow-Headers','Content-Type, If-Match');
  res.setHeader('Access-Control-Expose-Headers','ETag');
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
   if(file==='series'){
    const body=readSeries();
    res.setHeader('ETag',revision(body));
    return res.end(body)
   }
   const f=path.join(dir,'Atelier.json');
   return res.end(fs.existsSync(f)?fs.readFileSync(f):'null');
  }
  if(req.method==='POST'&&file==='publish'&&req.headers.origin===origin&&req.headers['content-type']==='application/json'){
   let data='';req.setEncoding('utf8');
   for await(const buf of req){data+=buf;if(data.length>16000000)throw Error('File too large')}
   const series=JSON.parse(data);
   if(!series.levels)throw Error('Reload Gale Studio to publish the level tabs');
   // Compare and publish synchronously so concurrent tabs cannot both commit.
   const before=readSeries();
   if(req.headers['if-match']!==revision(before)){
    res.writeHead(412);
    return res.end('Studio has changed. Export your edits and refresh before publishing.')
   }
   const previous=JSON.parse(before);
   for(const entry of series.levels){
    const old=previous?.levels.find(e=>e.id===entry.id);
    delete entry.previousDigest;
    if(old){
     const body=JSON.stringify(old.level);
     entry.previousDigest=body===JSON.stringify(entry.level)?old.previousDigest:revision(body).slice(1,-1)
    }
   }
   // A Studio process can outlive a project update. Match the files served to the editor.
   for(const modulePath of ['./compile.js','./series.cjs'])delete require.cache[require.resolve(modulePath)];
   require('./series.cjs')(dir,series);
   res.setHeader('ETag',revision(readSeries()));
   return res.end('OK');
  }
  res.writeHead(404);res.end();
 }catch(e){
  if(e.levelId)res.setHeader('X-Gale-Level',e.levelId);
  if(Number.isInteger(e.itemIndex))res.setHeader('X-Gale-Item',String(e.itemIndex));
  res.setHeader('Access-Control-Expose-Headers','X-Gale-Level, X-Gale-Item');
  res.writeHead(400);res.end(e.message)
 }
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
