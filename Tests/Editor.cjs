// Exercise file conversion and validation independently of browser rendering.
const assert=require('node:assert/strict');
const fs=require('node:fs');
const html=fs.readFileSync('ClassicLevelEditor.html','utf8');
const script=html.split('<script>')[1].split('</script>')[0];
const logic=script.slice(script.indexOf('const templates='),script.indexOf('function size('));
const run=new Function('assert','fs',logic+`
for (const [i,file] of ['Sunbreak','Reef','Blank'].entries()){
  model=parse(templates[i]);
  ground=items('ground');
  assert.equal(problem(),'');
  if(i<2)assert.equal(encode(),fs.readFileSync('Content/Courses/'+file+'.gale','utf8'));
  const saved=encode();
  model=parse(saved);
  assert.equal(encode(),saved);
}
model.objects.push({type:'loop',v:[1900,120]});
assert.equal(problem(),'');
model.objects.at(-1).v[1]=500;
assert.notEqual(problem(),'');
model.objects.at(-1).v=[900,120];
assert.notEqual(problem(),'');
model.objects.at(-1).v=[1900,130];
model.objects.push({type:'boost',v:[1610]});
assert.equal(problem(),'');
assert.throws(()=>parse('name Test\\nground NaN 0'));
console.log(encode().trim());
`);
new Function(script);
run(assert,fs);
