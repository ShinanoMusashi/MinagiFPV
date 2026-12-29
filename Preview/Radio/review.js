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
  svg+=trace(1,20,'#87dac2')+trace(0,43,'#ffbe79');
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
    const target=buttons[seg], rail=$('chapters');
    if(rail.scrollHeight>rail.clientHeight+3){
      const a=target.getBoundingClientRect(), b=rail.getBoundingClientRect();
      if(a.bottom>b.bottom)rail.scrollTop+=a.bottom-b.bottom+4;
      if(a.top<b.top)rail.scrollTop-=b.top-a.top+4;
    }
  }
  $('shotName').textContent=segments[seg].label;
  $('shotTip').textContent=notes[seg];
  $('time').textContent=formatTime(frame);
  $('wind').textContent=s[5].toFixed(1);
  $('thr').textContent=Math.round(s[8]);
  $('speed').textContent=s[0].toFixed(1);
  $('alt').textContent=s[1].toFixed(1);
  $('roll').textContent=s[2].toFixed(1);
  $('amps').textContent=s[3].toFixed(1);
  const state=$('state');
  state.className=s[4]||!s[11]?'crash':'';
  state.textContent=!s[11]?'失联暂停':s[4]?['','失控','坠地','落水'][s[4]]:s[7]?'菜单设置':!s[10]?'油门保护':s[6]?'ACRO':frame<1500?'中位定高':'直接推力';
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
video.addEventListener('play',()=>{document.querySelector('.watermark').hidden=true;$('start').hidden=true;loopId=segmentOf(timeToIndex(video.currentTime))});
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
$('guide').onclick=()=>help(0);
$('close').onclick=()=>$('manual').close();
$('manual').onclick=e=>{if(e.target===$('manual'))$('manual').close()};
document.addEventListener('keydown',e=>{
  if(e.altKey||e.ctrlKey||e.metaKey)return;
  if($('manual').open){if(e.key==='ArrowRight')help(page+1);if(e.key==='ArrowLeft')help(page-1);return;}
  if(e.target.type==='range')return;
  if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();step(e.key==='ArrowRight'?1:-1)}
  if(e.key===' '&&!['BUTTON','INPUT','A'].includes(e.target.tagName)){e.preventDefault();video.paused?play():video.pause()}
});


const notes=[
  '八路输入按 Zorro 的 AETR 排列。此时只读，不接管。',
  '油门放到底。按提示逐轴打满，停一下，回到起始位。',
  '上推为正，向右为正。核对后按 Enter 应用，K 保存。',
  '左杆 CH3 / CH4，右杆 CH2 / CH1。点“正向”可以反转。',
  '中心灵敏度影响微调。最大角速率决定 Acro 满杆转速。',
  '在菜单内拨动 CH5、CH7、CH8 只看读数，不触发动作。',
  '五寸机预设，680 g、34 N。风从 265° 来，阵风随位置变化。',
  '这段旧录像选用中位定高。现版 Normal 默认从底部给油，右杆回中保持倾角。',
  '从同一起点用 CH7 切 Acro。先低油再起飞，松杆保留倾角。',
  '回到起点，改用直接推力和东风。收油后受重力下落。',
  'CH8 复飞。最后模拟断连，系统暂停并交还键鼠。'
];
renderPlot();
display(0);

const plates=[
  ['USB','连接遥控器','插上数据线，Zorro 选 USB Joystick。双击 StartRadio.command，确认四轴后把「飞行输入」从原版键鼠切到遥控器。Tab 继续，I 随时回到这页。'],
  ['ZorroDirect','美国手四轴','左杆上下是 CH3 油门，左右是 CH4 偏航。右杆上下是 CH2 俯仰，左右是 CH1 横滚。按空格切换正反。换模型时可从首页重新校准。'],
  ['USBAux','拨杆和识别','CH5 加速，CH7 最高位为 Sports，中低位为 Normal，CH8 拨到高位触发复飞。点「识别」再拨开关，即可重新指定通道。K 保存。'],
  ['RunUp','地面给油','两档默认都先把油门拉到底，其他轴回中，再平稳推高。THR 是实时油门，HOVER 是预计悬停量。U 随时交还键鼠。'],
  ['Rates','手感与曲线','中心灵敏度管小动作，Expo 调曲线，最大角速率管 Acro 满杆。摇杆死区默认 2%。在「通道映射」可关闭满杆防串轴。'],
  ['Frame','机身参数','初次练习建议从「轻巡航」或「五寸自由飞」开始。改变重量和推力会改变悬停油门。'],
  ['Wind','湖面风场','从静风起步。熟悉悬停后换湖风，再试东风。风向为风吹来的方向，开阔湖面和林下有差异。'],
  ['Lens','飞控与镜头','P 切换 Normal 和 Sports。自稳最大倾角与镜头上仰可分开设置。练习穿门时可以降低镜头上仰。']
];
let page=0;
function help(i){
  page=(i+plates.length)%plates.length;
  const [file,label,description]=plates[page];
  video.pause(); pauseSignal();
  $('guidePhoto').src=file+'.png';
  $('guidePhoto').alt=label;
  $('modeTitle').textContent=label;
  $('helpLine').textContent=description;
  $('cardPage').textContent=(page+1)+' / '+plates.length;
  if(!$('manual').open)$('manual').showModal();
}
plates.forEach(([file,title],i)=>{
  const btn=document.createElement('button');
  btn.innerHTML='<img loading="lazy" alt="" src="'+file+'.png"><span>'+title+'</span>';
  btn.onclick=()=>help(i);
  $('plates').append(btn);
});
$('prevCard').onclick=()=>help(page-1);
$('nextCard').onclick=()=>help(page+1);

const trackSignal=window.zorro, sampleCount=trackSignal.length, sampleSlider=$('samplePos');
let position=0, playing=false, elapsed=0, raf=0;
const svgTrace=(fn,color,width)=>{
  const d=trackSignal.map((s,i)=>(i?'L':'M')+i+','+(72-fn(s)*61).toFixed(2)).join('');
  return '<path d="'+d+'" stroke="'+color+'" fill="none" stroke-width="'+width+'" vector-effect="non-scaling-stroke" stroke-linejoin="round"/>';
};
$('rawplot').innerHTML=[11,41.5,72,102.5,133].map(y=>'<path stroke="#253f42" fill="none" stroke-width="1" d="M0 '+y+'h1720"/>').join('')+
  '<rect x="824" width="68" y="0" height="144" fill="#ff9177" opacity=".105"/>'+
  svgTrace(s=>s[2],'#87dac2',1.75)+svgTrace(s=>s[3],'#ffbe79',1.75)+
  '<path fill="none" vector-effect="non-scaling-stroke" stroke="#ff9177" stroke-width="1.4" d="'+trackSignal.map((s,i)=>Math.abs(s[4]-s[3])>.001?(i>0&&Math.abs(trackSignal[i-1][4]-trackSignal[i-1][3])>.001?'L':'M')+i+','+(72-s[4]*61).toFixed(2):'').join('')+'"/>';
function showRaw(q){
  const i=Math.min(sampleCount-1,Math.max(0,Math.floor(q)));position=i;
  const [a,b,roll,pitch,prior]=trackSignal[i];
  const unit=x=>(x-1024)/(x>1024?1023:1024);
  const coord=(id,x,y)=>{$(id).setAttribute('cx',50*x);$(id).setAttribute('cy',-50*y)};
  coord('rawDot',unit(a),unit(b));coord('pilotDot',roll,pitch);
  $('handle').setAttribute('d','M0 0L'+roll*50+' '+(-50*pitch));
  $('sample').textContent='#'+String(i+970).padStart(4,'0');
  $('needle').style.left=(100*i/(sampleCount-1))+'%';
  sampleSlider.value=i;
  $('xy').textContent=a+' / '+b;
  $('controlled').textContent=(100*roll).toFixed(1)+'% / '+(100*pitch).toFixed(1)+'%';
  $('deadOnly').textContent=(100*prior).toFixed(2)+'%';
  $('edgeGuard').textContent=(100*pitch).toFixed(2)+'%';
  sampleSlider.setAttribute('aria-valuetext','第 '+(i+970)+' 个采样点，横滚 '+a+'，俯仰 '+b);
}
function pauseSignal(){
  if(!playing)return;
  playing=false;
  cancelAnimationFrame(raf);
  $('listen').setAttribute('aria-pressed','false');
  $('listen').textContent='回放推杆';
}
function stepRaw(now){
  if(!playing)return;
  showRaw((now-elapsed)/10);
  if(position>=sampleCount-1){pauseSignal();return;}
  raf=requestAnimationFrame(stepRaw);
}
$('listen').onclick=()=>{
  if(playing){pauseSignal();return;}
  video.pause();
  if(position>=sampleCount-1||position===initialDeflection)showRaw(0);
  elapsed=performance.now()-position*10;
  playing=true;
  $('listen').setAttribute('aria-pressed','true');
  $('listen').textContent='暂停推杆';
  raf=requestAnimationFrame(stepRaw);
};
video.addEventListener('play',pauseSignal);
sampleSlider.oninput=()=>{pauseSignal();showRaw(Number(sampleSlider.value))};
const initialDeflection=trackSignal.reduce((j,s,i)=>Math.abs(s[4]-s[3])>Math.abs(trackSignal[j][4]-trackSignal[j][3])?i:j,0);
$('deflect').onclick=()=>{pauseSignal();showRaw(initialDeflection)};
showRaw(initialDeflection);
