'use strict';
const $ = id => document.getElementById(id);
const video = $('film'), samples = window.minagi.samples, segments = window.minagi.segments;
const total = samples.length, fps = 60;
let frame = 0, loop = false, active = -1, loopId = 0, dragging = false, resume = false;
const bound = n => Math.max(0, Math.min(total-1, Math.round(n)));
const timeToIndex = seconds => bound(Math.floor(seconds*fps+.001));
const formatTime = f => '00:' + (f/fps).toFixed(2).padStart(5, '0');
const segmentOf = f => segments.reduce((j,s,i) => f>=s.from ? i : j, 0);
const buttons = segments.map((s,i) => {
  const el = document.createElement('button');
  el.className = 'chapter';
  const thumb = document.createElement('img'), name = document.createElement('span'), clock = document.createElement('small');
  thumb.src = 'Shots/' + i + '.jpg';
  thumb.alt = '';
  name.textContent = s.label;
  clock.textContent = formatTime(s.from).slice(3)+'s';
  el.append(thumb,name,clock);
  el.addEventListener('click', () => {loopId=i; seek(s.from); play()});
  $('chapters').append(el);
  return el;
});

function renderPlot(){
  const plot = $('plot');
  let svg = '';
  const line = (x1,y1,x2,y2,c,weight=1) =>
      '<line x1="'+x1+'" x2="'+x2+'" y1="'+y1+'" y2="'+y2+'" stroke="'+c+'" stroke-width="'+weight+'" vector-effect="non-scaling-stroke"/>';
  for(const y of [30,64,98]) svg+=line(0,y,total,y,'#23383b');
  for(const s of segments)svg+=line(s.from,0,s.from,105,'#304448',.8);
  for(const h of window.minagi.hits){
    svg+='<rect x="'+h.f+'" width="'+(h.until-h.f)+'" height="105" fill="#fa8c78" opacity=".085"/>';
  }
  function trace(column,max,color) {
    let d='';
    samples.forEach((s,i) => {
      d+=(i?'L':'M')+i+','+(98-Math.min(1, s[column]/max)*90).toFixed(1);
    });
    return '<path d="'+d+'" stroke="'+color+'" fill="none" stroke-width="1.65" stroke-linejoin="round" vector-effect="non-scaling-stroke"/>';
  }
  svg+=trace(1,20,'#87dac2')+trace(0,110,'#ffbe79');
  for(const h of window.minagi.hits){
    svg+=line(h.f,0,h.f,105,'#ff9177',1.5);
    const jump=document.createElement('button');
    jump.append(h.name);
    const num = document.createElement('small');
    num.textContent=formatTime(h.f).slice(3)+'s';
    jump.append(num);
    jump.title='暂停在第 '+h.f+' 帧';
    jump.addEventListener('click',()=>{video.pause();seek(h.f)});
    $('impacts').append(jump);
  }
  plot.innerHTML=svg;
}
function display(f) {
  frame=bound(f);
  const s=samples[frame], seg=segmentOf(frame);
  if(seg!==active){
    active=seg;
    buttons.forEach((b,i)=>b.setAttribute('aria-current',String(i===seg)));
  }
  $('time').textContent=formatTime(frame);
  $('speed').textContent=s[0].toFixed(1);
  $('alt').textContent=s[1].toFixed(1);
  $('roll').textContent=s[2].toFixed(1);
  $('amps').textContent=s[3].toFixed(1);
  const state=$('state');
  state.className=s[4]?'crash':'';
  state.textContent=s[4]?['','失控','坠地','落水'][s[4]]+'  /  '+s[5].toFixed(1)+' km/h':s[7]?'暂停设置':s[6]?'SPORTS':'NORMAL';
  $('position').value=frame;
  $('position').setAttribute('aria-valuetext',formatTime(frame));
  $('indicator').style.left=100*frame/(total-1)+'%';
}
function seek(to) {
  const f=bound(to);
  $('start').hidden=true;
  loopId=segmentOf(f);
  video.currentTime=(f+.125)/fps;
  display(f);
}
async function play() {
  $('start').hidden=true;
  try { await video.play(); } catch {
    if(video.paused)$('start').hidden=false;
  }
}
function synchronize(time){
  if(video.seeking||dragging)return;
  const f=timeToIndex(time);
  if(loop&&!video.paused&&f>=(segments[loopId+1]?.from??total)){
    seek(segments[loopId].from);
  } else if(f!==frame)display(f);
}
function repaint(now,detail){
  if(!video.paused)synchronize(detail.mediaTime);
  video.requestVideoFrameCallback(repaint);
}
if(video.requestVideoFrameCallback) video.requestVideoFrameCallback(repaint);
else video.addEventListener('timeupdate',()=>synchronize(video.currentTime));
video.addEventListener('seeked',()=>{
  if(!dragging){const f=timeToIndex(video.currentTime);loopId=segmentOf(f);display(f)}
});
video.addEventListener('play',()=>{$('start').hidden=true;loopId=segmentOf(timeToIndex(video.currentTime))});
video.addEventListener('pause',()=>{if(!video.seeking&&!dragging)display(timeToIndex(video.currentTime))});
video.addEventListener('ended',()=>{
  if(loop){seek(segments[loopId].from);play()}
  else $('start').hidden=false;
});
$('start').onclick=play;
const slide=$('position');
slide.onpointerdown=()=>{resume=!video.paused;dragging=true;video.pause()};
slide.oninput=()=>seek(Number(slide.value));
function stopDrag(){
  if(!dragging)return;
  dragging=false;
  if(resume)play();
}
window.addEventListener('pointerup',stopDrag);
window.addEventListener('pointercancel',stopDrag);
function step(n){const f=frame+n; video.pause();seek(f)}
$('prior').onclick=()=>step(-1);
$('next').onclick=()=>step(1);
$('loop').onclick=()=>{
  loop=!loop;
  loopId=segmentOf(frame);
  $('loop').setAttribute('aria-pressed',String(loop));
};
document.querySelectorAll('[data-rate]').forEach(b=>b.onclick=()=>{
  video.playbackRate=Number(b.dataset.rate);
  document.querySelectorAll('[data-rate]').forEach(x=>x.setAttribute('aria-pressed',String(x===b)));
});
$('guide').onclick=()=>{video.pause();$('manual').showModal()};
$('close').onclick=()=>$('manual').close();
$('manual').onclick=e=>{if(e.target===$('manual'))$('manual').close()};
document.addEventListener('keydown',e=>{
  if($('manual').open||e.altKey||e.ctrlKey||e.metaKey)return;
  if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();step(e.key==='ArrowRight'?1:-1)}
  if(e.key===' '&&!['BUTTON','INPUT','A'].includes(e.target.tagName)){e.preventDefault();video.paused?play():video.pause()}
});
renderPlot();
display(0);

