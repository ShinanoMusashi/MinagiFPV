'use strict';
(()=>{
const $=s=>document.getElementById(s);
const v=$('screen'), db=window.MINAGI, ix=Object.fromEntries(db.keys.map((k,i)=>[k,i]));
const notes={
 Water:[
  ['先看柱脚，再看水线','四轴在鸟居前轻降。机身先触水，镜头随后穿过水面。水下的柱脚、石块和水草随镜头位置移动。'],
  ['近岸会先触底','用近似下降速度靠近车站。注意岸边的石头和水草。机体落到浅滩后停下，画面继续变暗。'],
  ['机体与镜头分开入水','短距机压低机头，尾随相机沿原方向进入水中。两条高度曲线分开时，机翼已经入水，镜头还在水面上方。']
 ],
 Fleet:[
  ['1,080 mm　·　680 g','教练机从站台投掷。副翼建立坡度，升降舵带出转弯。回正需要反向压杆。'],
  ['700 mm　·　121 g','短距机低空穿过鸟居，再分两档放下襟翼。留意空速、机头和爬升趋势的变化。'],
  ['1,800 mm　·　1,100 g','暮色中切断动力，前桨向后折起，飞机继续滑翔。三档扰流上抬副翼，增加下降率。'],
  ['783 mm　·　600 g','后推桨与固定双垂尾。两片升降副翼同时承担俯仰和横滚，先压坡度再拉杆转向。']
 ]
};
const round=(x,n=2)=>Math.abs(x)<.5*Math.pow(10,-n)?(0).toFixed(n):x.toFixed(n);
const clock=f=>String(Math.floor(f/3600)).padStart(2,'0')+':'+String(Math.floor(f/60)%60).padStart(2,'0')+'.'+String(Math.floor(f%60*100/60)).padStart(2,'0');
let mode='Water', set=db.Water, section=-1, at=0, rate=1, water=true;
function button(parent,label,press){
 const b=document.createElement('button');b.type='button';b.innerHTML=label;
 b.addEventListener('click',press);parent.appendChild(b);return b;
}
function seek(index,stop=true){
 const n=Math.max(0,Math.min(index,set.track.length-1));
 if(stop)v.pause();
 v.currentTime=(n+.25)/60;sync(n);
}
function step(step){seek(at+step);}
function tab(name){
 const change=mode!==name;
 mode=name;water=name==='Water';set=db[name];section=-1;at=0;
 v.pause();
 if(change){
   v.poster='First'+name+'.jpg';v.src=set.src;v.load();v.playbackRate=rate;
 }else if(v.currentTime>0)v.currentTime=0;
 $('file').href=set.src;$('title').textContent=water?'从水面到湖底':'四架固定翼';
 for(const b of document.querySelectorAll('[data-tab]'))b.setAttribute('aria-pressed',b.dataset.tab===name);
 const list=$('list');list.replaceChildren();
 set.chapters.forEach((c,i)=>{
  const b=button(list,`<img src="${name}${i}.jpg" alt=""><span><span class="num">0${i+1} &nbsp; / &nbsp; ${clock(c.start)}</span>${c.name}</span>`,()=>seek(c.start,false));
  b.className='chapter';
 });
 sync(0);
}
function markFrame(frame){
 seek(frame);v.focus({preventScroll:true});
}
function display(c,i){
 section=i;
 const data=set.track.slice(c.start,c.start+c.frames);
 [...$('list').children].forEach((b,j)=>b.setAttribute('aria-current',i===j));
 [$('cue').textContent,$('note').textContent]=notes[mode][i];
 $('events').replaceChildren();
 const on=(name,test)=>{
  const j=data.findIndex(test);
  if(j>=0)button($('events'),name,()=>markFrame(c.start+j));
 };
 if(water){
  on('机身触水',r=>r[ix.phase]===3);on('镜头入水',r=>r[ix.cz]<0);on('触底',r=>r[ix.grounded]===1);
 }else{
  on('起飞',r=>r[ix.air]>2);
  on('压坡转弯',r=>Math.abs(r[ix.roll])>12);
  if(i===2)on('收桨',r=>r[ix.fold]>.85);
  if(i===1||i===2)on(i===1?'全襟翼':'全扰流',r=>r[ix.device]>.98);
 }
 $('scrub').max=c.frames-1;
 const labels=water?['镜头高度 / m','机体高度 / m','湖床高度 / m','机体速度 / m/s']:['空速 / km/h','坡度 / °','油门 / %','电机 / rpm'];
 $('readout').innerHTML=labels.map(s=>'<div><span>'+s+'</span><b></b></div>').join('');
 const lines=water?[['depth','湖床','#819496'],['z','机体','#f7bc78'],['cz','镜头','#7ddbcc']]:
                   [['throttle','油门','#f7bc78'],['air','空速','#7ddbcc']];
 let svg='';
 const x=j=>j*1200/(c.frames-1);
 const graph=(p,color,w,dash='')=>`<path d="${p}" fill="none" stroke="${color}" stroke-width="${w}" stroke-dasharray="${dash}" vector-effect="non-scaling-stroke"/>`;
 const samples=[0,...data.flatMap(r=>lines.map(([k])=>r[ix[k]]))];
 const top=Math.max(...samples)+12, bottom=Math.min(...samples)-12;
 const speedTop=Math.max(1,...data.map(r=>r[ix.air]))*1.08;
 const y=(v,k)=>water?5+90*(top-v)/(top-bottom):95-88*v/(k==='air'?speedTop:1);
 for(let j=0;j<c.frames;j+=60)svg+=graph(`M${x(j)} 0v100`,'#293b40',1);
 if(water)svg+=graph(`M0 ${y(0)}h1200`,'#647a80',1,'4 6');
 for(const [k,,color] of lines){
   const points=data.map((r,j)=>(j===0?'M':'L')+round(x(j),2)+' '+round(y(r[ix[k]],k),2)).join(' ');
   svg+=graph(points,color,k==='cz'||k==='air'?2:1.6,water&&k==='cz'&&i<2?'8 6':'');
 }
 $('chart').innerHTML=svg+'<path id="cursor" d="M0 0v100" stroke="white" stroke-width="1.5" vector-effect="non-scaling-stroke"/>';
 $('legend').innerHTML=lines.map(([,name,color])=>'<i style="background:'+color+'"></i>'+name).join('')+
  (water?(i===2?'　虚线为湖面':'　机头镜头与机体同高，湖面为零'):'　两条曲线分别按 100% 和本段峰值缩放');
}
function sync(n){
 at=Math.max(0,Math.min(set.track.length-1,n));
 const i=set.chapters.reduce((best,c,j)=>at>=c.start?j:best,0);
 const c=set.chapters[i];if(section!==i)display(c,i);
 const r=set.track[at], f=at-c.start;
 const a=water?[round(r[ix.cz]/100),round(r[ix.z]/100),round(r[ix.depth]/100),round(r[ix.speed])]:
           [round(r[ix.air]*3.6,1),round(r[ix.roll],1),round(r[ix.throttle]*100,0),round(r[ix.rpm],0)];
 $('readout').querySelectorAll('b').forEach((b,j)=>b.textContent=a[j]);
 const live=water?(r[ix.grounded]?'已触底':r[ix.cz]<0?'水下':r[ix.phase]===3?'机身已触水':'水面上方'):
                  (i===1?'襟翼 '+round(r[ix.device]*100,0)+'%':i===2?'收桨 '+round(r[ix.fold]*100,0)+'% · 扰流 '+round(r[ix.device]*100,0)+'%':'俯仰 '+round(r[ix.pitch],1)+'°');
 $('status').textContent=live+'  /  '+String(f+1).padStart(3,'0')+' · '+c.frames;
 $('clock').textContent=clock(at)+' / '+clock(set.track.length);
 $('scrub').value=f;
 $('cursor').setAttribute('transform','translate('+(f*1200/(c.frames-1))+' 0)');
 $('prev').disabled=!at;$('next').disabled=at===set.track.length-1;
}
function toggle(){if(v.paused)v.play().catch(()=>{});else v.pause();}
$('play').onclick=toggle;$('prev').onclick=()=>step(-1);$('next').onclick=()=>step(1);
$('scrub').oninput=()=>seek(set.chapters[section].start+Number($('scrub').value));
for(const b of document.querySelectorAll('[data-tab]'))b.onclick=()=>tab(b.dataset.tab);
for(const b of document.querySelectorAll('[data-rate]'))b.onclick=()=>{
 rate=Number(b.dataset.rate);v.playbackRate=rate;
 for(const item of document.querySelectorAll('[data-rate]'))item.setAttribute('aria-pressed',item===b);
};
v.onplay=()=>$('play').textContent='暂停';v.onpause=()=>$('play').textContent='播放';
v.onseeked=()=>sync(Math.floor(v.currentTime*60+.001));
if(v.requestVideoFrameCallback){
 const update=(_,info)=>{if(!v.paused&&!v.seeking)sync(Math.round(info.mediaTime*60));v.requestVideoFrameCallback(update);};
 v.requestVideoFrameCallback(update);
}else v.ontimeupdate=()=>sync(Math.floor(v.currentTime*60));
v.onended=()=>sync(set.track.length-1);
document.addEventListener('keydown',e=>{
 if(e.metaKey||e.ctrlKey||e.altKey)return;
 if(e.key===','||e.key==='.'){step(e.key==='.'?1:-1);e.preventDefault();}
 if(e.code==='Space'&&!/^(VIDEO|BUTTON|INPUT|A)$/.test(e.target.tagName)){toggle();e.preventDefault();}
});
tab(location.hash==='#fleet'?'Fleet':'Water');
})();
