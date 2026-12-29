// Exercise the page locally with a simulated video clock. No network or extra packages.
const fs = require('node:fs'),path = require('node:path'),vm = require('node:vm'),assert = require('node:assert/strict')
const html=fs.readFileSync(path.join(__dirname,'../index.html'),'utf8')
const timeline=fs.readFileSync(path.join(__dirname,'../Route.js'),'utf8')
const script=html.split('<script>').pop().split('</script>')[0]
class Control {
 constructor(){this.children=[];this.value='1';this.currentTime=0;this.paused=true;this.attributes={};this.style={setProperty:(k,x)=>this.style[k]=x}}
 append(child){this.children.push(child)}
 add(option){this.children.push(option)}
 replaceChildren(){this.children=[]}
 setAttribute(name,value){this.attributes[name]=String(value)}
 removeAttribute(name){delete this.attributes[name]}
 addEventListener(){}
 scrollIntoView(){}
 pause(){this.paused=true}
 play(){this.paused=false;return Promise.resolve()}
}
const nodes=Object.fromEntries(Array.from(html.matchAll(/ id="([^"]+)"/g),m=>[m[1],new Control()]))
function Option(label,value){this.label=label;this.value=value}
const scope={document:{getElementById:k=>nodes[k],createElement:()=>new Control()},Option,requestAnimationFrame:()=>{},assert}
vm.runInNewContext(timeline+'\n'+script+'\n'+String.raw`
assert.equal(el('chap').children.length,14)
assert.equal(el('jump').children.length,14)
for(const offset of [0,18,132,0]){
 if(start!==offset){change(offset);v.onloadedmetadata()}
 assert.equal(endTime,offset===0?148:offset===18?114:16)
 assert.equal(timeline.length,offset===0?14:offset===18?10:5)
 for(let i=0;i<timeline.length;i++){
  el('chap').children[i].onclick()
  assert.equal(v.currentTime,timeline[i].at)
  assert.equal(el('chapter').textContent,timeline[i].name)
  assert.ok(el('cue').textContent)
  assert.ok(!el('pos').attributes.transform.includes('NaN'))
  assert.equal(el('chap').children[i].attributes['aria-pressed'],'true')
 }
 for(let j=0;j<=endTime*60;j++){
  v.currentTime=j/60;refresh()
  assert.ok(Number.isFinite(+el('alt').textContent));assert.ok(Number.isFinite(+el('speed').textContent))
  assert.ok(el('mode').textContent);assert.ok(el('sky').textContent)
  const actual=chapterAt(timeline,j/60,'at')
  assert.equal(active,actual)
  if(j<endTime*60)assert.ok(el('cue').textContent)
 }
}
v.currentTime=22.5
el('fly').onclick();v.onloadedmetadata();assert.equal(v.currentTime,4.5)
el('full').onclick();v.onloadedmetadata();assert.equal(v.currentTime,22.5)
el('rate').onchange({target:{value:'.5'}});assert.equal(v.playbackRate,.5)
el('watch').onclick();v.onloadedmetadata();assert.equal(v.currentTime,0)
v.currentTime=8.3
el('full').onclick();v.onloadedmetadata();assert.equal(v.currentTime,140.3)
el('print').onclick();assert.equal(v.currentTime,21.25)
el('slider').oninput({target:{value:67}});assert.equal(el('wall').style['--pos'],'67%')
`, scope)
console.log('Timeline / playback controls / slider verified')
