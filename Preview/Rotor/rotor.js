'use strict';
const el=id=>document.getElementById(id);
const sections={
  flight:{
    title:'掠过湖岸',format:'UE 5.9　 /　 31 秒 · 60 FPS',
    file:'Flight.mp4',caption:'从候车室出发，沿铁轨压低高度，到湖面收油悬停。',
    tip:'试飞时按 6 或 7 直接进入低空。按 F 关掉图传滤镜，能更清楚地看见草尖和反光的变化。',
    cues:[[0,'从木门看向湖心'],[4.7,'沿铁轨掠过草尖'],[9.3,'越过浅滩'],[12.6,'收油贴水悬停'],[19.2,'穿过鸟居后拉升'],[24.1,'回望车站']]
  },
  close:{
    title:'风从哪里来',format:'固定机位　 /　 8 秒 · 60 FPS',
    file:'Wake.mp4',caption:'两处各拍 4 秒。先看环境风，再开下洗，最后让草叶和水面自行恢复。',
    tip:'镜头固定，环境风持续。J 只控制气流，电机仍在悬停转速。水纹按湖面坐标传播，远处的倒影仍然清晰。',
    cues:[[0,'轨旁的自然风'],[43/60,'草丛向外分开'],[165/60,'草叶回弹'],[4,'水中的鸟居'],[4+43/60,'近水悬停'],[6.75,'余波消散']]
  },
  audio:{
    title:'听见油门变化',format:'立体声　 /　 14 秒 · 48 kHz',
    file:'Throttle.mp3',caption:'拖动转速图或选择飞行动作，试听同一架飞机在不同负载下的声音。',
    tip:'读数来自游戏里的模拟电机。收油时桨声先降下来，空气掠过镜头的声音会随着飞行速度逐渐减弱。',
    cues:[[0,'悬停'],[2,'垂直拉升'],[3.4,'松杆回稳'],[4.5,'收油下降'],[6,'止降悬停'],[7.6,'向前飞行'],[9.35,'加速'],[11,'刹停与回稳']]
  }
};
const players=Object.keys(sections).map(el);
let mode='flight',current=el(mode),index=-1,animation=null;
const telemetry=window.minagiReadings;
const limits=telemetry.map(r=>r[0]);
const lo=Math.min(...limits)*.86,hi=Math.max(...limits)*1.08;
const ordinate=p=>127*(hi-p)/(hi-lo);
const curve=telemetry.map((r,i)=>(i?'L':'M')+(i*840/(telemetry.length-1)).toFixed(2)+' '+ordinate(r[0]).toFixed(2)).join(' ');
el('trace').setAttribute('d',curve);
el('area').setAttribute('d',curve+' L840 127 L0 127Z');
function formatTime(t) {
  return t.toFixed(1).padStart(4,'0')+'s';
}
function update(){
  const t=current.currentTime, cues=sections[mode].cues;
  if(mode==='close')document.querySelector('.indicator').hidden=current.paused&&t===0;
  let n=0;
  for(let i=1;i<cues.length;i++)if(t+.00001>=cues[i][0])n=i;
  if(n!==index) {
    index=n;
    Array.from(el('chapters').children).forEach((b,k)=>b.setAttribute('aria-current',String(k===index)));
    if(mode==='close'){
      el('which').textContent=t<4?'轨旁':'湖面';
      el('jet').textContent=['气流关','气流开','已停吹'][n%3];
      document.querySelector('.indicator').dataset.live=String(n%3===1);
    }
    if(mode==='audio')el('phase').textContent=cues[n][1];
  }
  if(mode==='audio'){
    const q=Math.min(t/14,1),i=Math.min(telemetry.length-1,Math.round(q*(telemetry.length-1)));
    const [rpm,w,p,v]=telemetry[i];
    el('rpm').textContent=rpm.toLocaleString('en-US');
    el('watts').textContent=w;
    el('up').textContent=(p>0?'+':'')+p.toFixed(1);
    el('speed').textContent=v.toFixed(1);
    el('seek').value=t;
    el('needle').style.left=(100*q)+'%';
    el('needle').firstElementChild.style.top=(ordinate(rpm)/127*100)+'%';
  }
}
function tick(){
  cancelAnimationFrame(animation);
  update();
  if(!current.paused&&!current.ended) animation=requestAnimationFrame(tick);
}
function startAt(t){
  const a=current;
  a.currentTime=t;
  const promise=a.play();
  if(promise)promise.catch(e=>{if(e.name!=='AbortError'&&a===current) el('caption').textContent='请点播放键，或用右侧的保存链接在本机打开。'});
  update();
}
function display(next,save=true) {
  if(!sections[next])next='flight';
  for(const p of players) p.pause();
  mode=next;current=el(mode);index=-1;
  for(const b of document.querySelectorAll('nav button'))b.setAttribute('aria-pressed',String(b.dataset.page===mode));
  el('stage').dataset.mode=mode;
  el('panel').hidden=mode!=='audio';
  el('closePanel').hidden=mode!=='close';
  el('flight').hidden=mode!=='flight';
  const data=sections[mode];
  for(const id of ['caption','title','tip','format'])el(id).textContent=data[id];
  el('download').href=data.file;
  el('download').textContent=mode==='audio'?'保存音频 ↓':'保存视频 ↓';
  const list=el('chapters');list.replaceChildren();
  for(const [t,name] of data.cues) {
    const b=document.createElement('button'), seconds=document.createElement('b');
    seconds.textContent=formatTime(t);
    b.setAttribute('aria-label',name+'，从 '+t.toFixed(2)+' 秒开始');
    b.append(seconds,document.createTextNode(name));
    b.addEventListener('click',()=>startAt(t));
    list.append(b);
  }
  tick();
  if(save && location.hash!=='#'+next)location.hash=next;
}
document.querySelectorAll('nav button').forEach(b=>b.addEventListener('click',()=>display(b.dataset.page)));
players.forEach(p=>{
  for(const e of ['play','pause','seeked','timeupdate','ended'])p.addEventListener(e,()=>{if(current===p)tick();});
});
el('seek').addEventListener('input',e=>{el('audio').currentTime=+e.target.value;update();});
window.addEventListener('hashchange',()=>{const next=location.hash.slice(1)||'flight';if(next!==mode)display(next,false);});
display(location.hash.slice(1)||'flight',false);
