// Run the local timeline without a browser. No DOM assets or network access.
const fs=require('node:fs'),path=require('node:path'),vm=require('node:vm'),assert=require('node:assert/strict');
const html=fs.readFileSync(path.join(__dirname,'../index.html'),'utf8');
const timeline=fs.readFileSync(path.join(__dirname,'../Route.js'),'utf8');
const script=html.split('<script>').pop().split('</script>')[0];
class Control {
 constructor(){this.children=[];this.value='1';this.currentTime=0;this.paused=true;this.attributes={};}
 append(child){this.children.push(child)}
 add(option){this.children.push(option)}
 replaceChildren(){this.children=[]}
 setAttribute(name,value){this.attributes[name]=String(value)}
 removeAttribute(name){delete this.attributes[name]}
 addEventListener(){}
 pause(){this.paused=true}
}
const nodes=Object.fromEntries(Array.from(html.matchAll(/ id="([^"]+)"/g),m=>[m[1],new Control()]));
function Option(label,value){this.label=label;this.value=value}
const scope={document:{getElementById:k=>nodes[k],createElement:()=>new Control()},Option,requestAnimationFrame:()=>{},assert};
vm.runInNewContext(timeline+'\n'+script+'\n'+String.raw`
assert.equal(el('chap').children.length,13);
for (const offset of [0,18,0]){
 if(start!==offset){change(offset);v.onloadedmetadata()}
 assert.equal(el('jump').children.length,offset?10:13);
 for(const [num,b] of el('chap').children.entries()){
  const c=track[num+(offset?3:0)];b.onclick();
  assert.equal(el('chapter').textContent,c.name);assert.equal(b.attributes['aria-pressed'],'true');
  assert.equal(v.currentTime,c.start-offset);
  v.currentTime+=c.length-.04;refresh();
  for(const prop of ['speed','alt','pitch','bank'])assert.ok(Number.isFinite(Number(el(prop).textContent)));
  assert.ok(!el('pos').attributes.transform.includes('NaN'));
  assert.ok(!el('sky').textContent.includes('undefined'));
  assert.ok(el('cue').textContent);
 }
}
for(const [a,b,hint] of hints){v.currentTime=(a+b)/2;refresh();assert.equal(el('cue').textContent,hint)}
v.currentTime=99.4;refresh();el('fly').onclick();v.onloadedmetadata();assert.equal(v.currentTime,81.4);
assert.equal(el('line').attributes.d[0],'M');assert.equal(el('mode').textContent,'SPORTS');
el('pair').onclick();v.onloadedmetadata();assert.ok(Math.abs(v.currentTime-43.4)<1e-7);assert.equal(el('chap').children.length,7);
for(const [idx,b] of el('chap').children.entries()){
 b.onclick();assert.equal(toMaster(v.currentTime),pairs[idx].start);
 assert.equal(el('chapter').textContent,pairs[idx].name);
 assert.equal(el('cue').textContent,notes[idx]);
 for(let n=0;n<pairs[idx].length*10;n++){
  v.currentTime=pairs[idx].at+n/10;refresh();
  assert.ok(Math.abs(toLocal(toMaster(v.currentTime),-1)-v.currentTime)<1e-7);
  assert.equal(el('cue').textContent,notes[idx]);
 }
}
v.currentTime=56;el('full').onclick();v.onloadedmetadata();assert.equal(v.currentTime,116);
v.currentTime=105.8;refresh();assert.ok(el('sky').textContent.includes('→'));
el('rate').value='0.25';el('rate').onchange({target:el('rate')});assert.equal(v.playbackRate,0.25);
`,scope);
console.log('Offline timeline tests passed');
