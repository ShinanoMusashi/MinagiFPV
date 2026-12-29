'use strict';
const localPass=window.localPass;
const shots=localPass?.shots||[
 [187,'西站台望湖','沿着铁轨看向远山。近处的草叶、湖对岸的林地和背后的山雾分成了三层。'],
 [116,'门中的鸟居','从候车室看出去，留意门窗的透光、近山背面的雾和柱脚下的倒影。'],
 [5,'湖上回望','水面低机位。树冠之间露出后山小寺的屋顶，倒影里能看见站房和树的剪影。'],
 [202,'贴岸低飞','沿着护岸看过去，浅滩的卵石逐渐隐没在云和对岸的倒影下面。'],
 [86,'老樟树根','顺着注连绳往下看，树皮、根须、碎裂的水泥和叶隙透下的日光接在一起。'],
 [6,'山路回眸','石阶穿过绣球花和低矮灌木。到树影深处再回看湖面，检查明暗过渡。'],
 [215,'水草与卵石','看水中细叶、碎石周围的暗部和上方的涟漪。倒影会随波纹移动。'],
 [186,'东站台望湖','在站台另一端看西侧山谷。远山的轮廓越远越淡，电线沿着岸线延伸。'],
 [179,'低处看站房','贴近水面回望站牌与候车室，树冠边缘可以透出天空。'],
 [108,'护岸石缝','石块交叠处有深浅不一的苔痕，岸草沿轨道边缘断续生长。'],
 [167,'水上朱门','近看鸟居的倒影。细小的横纹会打散柱子边缘，仍能辨认朱色。'],
 [158,'对岸的山谷','长焦看林坡。用同一片山形检查向阳面、背阴面和远山之间的空气感。'],
 [88,'站台荒草','靠近西侧草坡。低矮阔叶和较高的草穗交错，靠近站房时逐渐稀疏。'],
 [80,'绣球与老樟','从水边看老樟树，树根两边是高低错落的蓝紫色绣球。'],
 [219,'枝干近景','从注连绳向上看，留意树皮纹路在树干分岔处的方向。'],
 [66,'沿轨向东','西端长焦。看远处的林带、枕木和从树冠边缘透出来的天光。'],
 [67,'沿轨向西','从另一端看向树荫下的站台和候车室。'],
 [214,'枕木和道床','从轨道上方俯视，观察旧木表面、碎石和草芽之间的接触阴影。'],
 [201,'浅水折射','从斜上方看清水底。分界线划过时，可以对照水下石头和云影怎样叠在一起。'],
 [153,'东侧林岬','长焦看铁轨和山脚相遇的地方。留意云层投下的阴影和树林的深浅。'],
 [154,'西侧林岬','隔着鸟居看西侧林岬和几道山脊的交叠。'],
 [218,'小寺檐下','从石阶转向檐下。留意树枝、门板和树荫深处的绣球。'],
 [205,'俯瞰湖面','飞到站台上空，俯视湖心。水下细节逐渐让位给云层的倒影。'],
 [207,'飞过山脊','在离水面约 69 米处朝湖心看。这里能看到近岸浅滩和山岬背后的树冠。'],
 [210,'湖湾深处','在湖侧飞行边界回看对岸的山谷。水中的云影和林带随视角展开。'],
 [206,'从湖心看全站','高处看铁路、两侧树林和远山的关系。远处林木在这里采用简化轮廓。']
];
const stills=localPass?.stills||[
 ['02-Door','候车室起飞','默认 2 号起点。按住 W 约 4 秒，直穿半开的门和水上鸟居。'],
 ['01-West','西侧站台','按 1 回到西侧站台。车站在左，鸟居在右。'],
 ['03-Lake','湖面返航','按 3 从湖上回看站房，观察树冠和水面倒影。'],
 ['04-East','东侧站台','按 4 从东侧回望，两侧的电杆沿轨道向后延伸。'],
 ['05-Overlook','上空俯视','按 5 直接升至高处，查看整个站点。'],
 ['06-Line','穿门出站','前进越过站台与铁轨。松开按键会逐渐减速悬停。'],
 ['07-Gate','穿越鸟居','按 Space 可拉升，Ctrl 可下降。贴水时留意右侧的高度。'],
 ['08-Exit','湖上转向','鼠标转向，A 和 D 横移。按 M 可切换平飞和沿视线飞行。'],
 ['09-Bank','侧倾回看','贴岸时可按 F 切换图传效果，按 H 隐藏仪表。'],
 ['10-Data','飞行数据','按 T 显示模拟电机读数。速度、高度和姿态来自游戏中的飞行状态。'],
 ['11-Help','键位速查','按 Tab 暂停并查看帮助。按 R 回到当前起点，Esc 退出。']
];
const films=localPass?.films||[
 ['UnderLeaves','石阶到浅滩','从寺前石阶俯冲，擦过老樟树，再升到树梢上转向湖面。关闭仪表和图传，方便检查植被与浅水。','31 秒　·　60 fps','Grove'],
 ['Compare','两版同步对照','左为首版，右为新版。分界线自动来回移动。切换三段 13 秒录像时，会暂停在同一时刻。','13 秒　·　30 fps','Passage'],
 ['Minagi','穿过鸟居','从候车室出发，穿门、过鸟居、转弯回望车站。保留实际试飞时的仪表与图传。','13 秒　·　30 fps','02-Door'],
 ['Old/Minagi','首版同航线','首版同一段输入和航线。切到新版即可对照同一帧，点播放继续。','13 秒　·　30 fps','Old/02-Door']
];


const by=id=>document.getElementById(id), select=q=>Array.from(document.querySelectorAll(q));
const data={match:shots,film:films,flight:stills};
const preview={match:0,film:0,flight:0},modes={match:'Old',flight:localPass?'Old':'New'};
let tab='match',list=shots,division=localPass?425:337,version=0;
const rail=by('rail'),stage=by('stage'),video=by('video');
const imgIndex=n=>('00'+n).slice(-2);
const handle=by('divider');
const nameOf=k=>'B'+String(k).padStart(3,'0');
function fraction(val){
 division=Math.min(1000,Math.max(0,Math.round(val)));
 handle.value=division;
 handle.setAttribute('aria-valuetext','对照图占 '+Math.round(division/10)+'%');
 stage.style.setProperty('--split',division/10+'%');
 by('before').style.opacity=division<(modes[tab]==='Base'?215:145)?0:1;
 by('after').style.opacity=modes[tab]!=='New'&&division>855?0:1;
}
let dragging=false;
function track(e){
 const box=stage.getBoundingClientRect();
 fraction((e.clientX-box.left)*1000/box.width);
}
handle.addEventListener('input',()=>fraction(Number(handle.value)));
handle.addEventListener('pointerdown',e=>{
 if(e.button!==0)return;
 e.preventDefault();handle.setPointerCapture(e.pointerId);dragging=true;track(e);
});
handle.addEventListener('pointermove',e=>{if(dragging)track(e)});
handle.addEventListener('lostpointercapture',()=>dragging=false);
handle.addEventListener('dblclick',()=>fraction(500));
function reveal(i){
 const target=rail.children[i];
 Array.from(rail.children).forEach((b,n)=>b.setAttribute('aria-current',n===i?'true':'false'));
 const p=rail.getBoundingClientRect(),b=target.getBoundingClientRect();
 const wide=innerWidth>950;
 let offset=wide?b.bottom>p.bottom?b.bottom-p.bottom:b.top<p.top?b.top-p.top:0:
                  b.right>p.right?b.right-p.right:b.left<p.left?b.left-p.left:0;
 if(offset!==0)rail.scrollBy({left:wide?0:offset,top:wide?offset:0,behavior:'instant'});
}
function thumbnails(){
 rail.replaceChildren();
 list.forEach((v,i)=>{
  const item=document.createElement('button'),pic=document.createElement('img'),label=document.createElement('span'),id=document.createElement('small');
  pic.alt='';pic.src='Thumbs/'+(tab==='film'?(localPass?.filmThumbs||['Grove','Passage','Minagi','First'])[i]:tab==='match'?nameOf(v[0]):v[0])+'.jpg';
  pic.width=220;pic.loading=i<8?'eager':'lazy';pic.decoding='async';
  id.textContent=tab==='film'&&localPass?'0'+(i+1)+'  /  31 s':tab==='film'?['02  /  31 s','01 + 02  /  13 s','02  /  13 s','01  /  13 s'][i]:imgIndex(i+1);
  label.append(id,v[1]);item.append(pic,label);
  item.addEventListener('click',()=>focusView(i));rail.append(item);
 });
 rail.scrollTo(0,0);
}
function mediaLoaded(path){
 const img=new Image();img.src=path;
 return img.decode().then(()=>img);
}
function mediaLink(path,text){
 const link=by('original');
 link.href=path;
 link.firstChild.textContent=text;
}
let selectedClip='',clipRequest,objectURL='',pendingSeek=null;
function seekFilm(seconds){
 // A chapter selected during a disk seek or an HTTP fetch replaces the
 // saved timestamp. A later clip switch carries that timestamp forward.
 if(video.readyState<1){pendingSeek=seconds;return}
 pendingSeek=null;
 video.currentTime=Math.max(0,Math.min(seconds,video.duration));
}
video.addEventListener('loadedmetadata',()=>{
 if(pendingSeek!==null)seekFilm(pendingSeek);
});
async function switchFilm(path,poster,keepTime){
 if(selectedClip===path)return;
 // A scrub can leave the native 'ended' flag set until playback resumes.
 const atEnd=video.duration>0&&video.currentTime>=video.duration-1/120;
 const resume=keepTime&&!atEnd?(pendingSeek??video.currentTime):0;
 pendingSeek=resume>0?resume:null;
 selectedClip=path;
 clipRequest?.abort();
 const request=clipRequest=new AbortController();
 video.pause();
 video.preload='auto';
 if(resume>0)video.removeAttribute('poster');
 else video.poster=poster+'.png';
 video.removeAttribute('src');
 video.load();
 if(objectURL){URL.revokeObjectURL(objectURL);objectURL=''}
 // Disk files support native seeking. A static HTTP host may ignore Range or
 // return a 304 on seek. Buffer only the selected clip there for frame matching.
 if(location.protocol==='http:'||location.protocol==='https:'){
  try{
   const response=await fetch(path,{signal:request.signal});
   if(response.ok){
    const blob=await response.blob();
    if(request.signal.aborted)return;
    objectURL=URL.createObjectURL(blob);
   }
  }catch{ /* Fall back to the native player if this host disallows fetch. */ }
 }
 if(request.signal.aborted)return;
 video.src=objectURL||path;
}
function focusView(index){
 const id=++version;
 const prev=preview[tab];
 const i=(index+list.length)%list.length;
 preview[tab]=i;
 const [key,name,note,meta,poster]=list[i];
 const movie=tab==='film', match=tab==='match';
 by('count').innerHTML=imgIndex(i+1)+' <b>/ '+imgIndex(list.length)+'</b>';
 by('name').textContent=name;by('note').textContent=note;
 by('scene').hidden=movie;by('choice').hidden=movie;by('movieinfo').hidden=!movie;
 by('hint').hidden=movie;by('full').hidden=movie;video.hidden=!movie;
 document.body.classList.toggle('wide',!match);
 reveal(i);
 if(localPass)by('chapters').hidden=!movie;
 if(movie){
  by('movieinfo').textContent=meta+'　·　静音';
  video.setAttribute('aria-label',name);
  const path=key+'.mp4';
  mediaLink(path,'打开录像');
  switchFilm(path,poster,localPass||prev>0&&i>0);
  by('caption').textContent='游戏内定步长录制　/　交互帧率见飞行实测';
  return;
 }
 const mode=modes[tab];
 select('[data-mode]').forEach(b=>{
  b.hidden=!match&&b.dataset.mode==='Base';
  b.setAttribute('aria-pressed',String(b.dataset.mode===mode));
 });
 const srcNew=(match?'New/'+nameOf(key):key)+'.png';
 const srcOld=mode+'/'+(match?nameOf(key):key)+'.png';
 const title=mode==='Base'?'Blender 15':localPass?'返修前':'UE 01';
 by('before').textContent=title;
 mediaLink(srcNew,'打开原图');
 by('hint').textContent=mode==='New'?'UE 02　全图':match?'拖动画面比较':'左侧首版　/　右侧新版';
 by('caption').textContent=(mode==='New'?'UE 02':title+'　/　UE 02')+'　·　'+(match?'同机位　无仪表与图传':'游戏内检查画面');
 fraction(division);
 if(localPass){
   by('caption').textContent=(mode==='New'?'UE 02.1':title+'　/　返修后')+'　·　'+(match?'无仪表与图传':'游戏内图传与仪表');
   by('hint').textContent=mode==='New'?'UE 02.1　全图':'拖动画面比较';
 }
 const solo=mode==='New';
 stage.setAttribute('aria-busy','true');
 Promise.all([mediaLoaded(srcNew),solo?null:mediaLoaded(srcOld)]).then(([a,b])=>{
   if(id!==version)return;
   by('result').src=a.src;by('result').alt=name+(localPass?'，UE 返修后':'，UE 第二版');
   if(b){by('source').src=b.src;by('source').alt=name+'，'+title}
   stage.classList.toggle('solo',solo);
   stage.removeAttribute('aria-busy');
 }).catch(()=>{
  if(id!==version)return;
  by('note').textContent='这组画面未能载入。请将整个 Preview 文件夹放在一起。';
  stage.removeAttribute('aria-busy');
 });
}
function viewTab(name){
 if(tab!==name)video.pause();
 tab=name;list=data[tab];
 select('[data-tab]').forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.tab===name)));
 thumbnails();focusView(preview[tab]);
}
function move(byN){focusView(preview[tab]+byN)}
by('prev').onclick=()=>move(-1);by('next').onclick=()=>move(1);
select('[data-tab]').forEach(b=>b.onclick=()=>viewTab(b.dataset.tab));
select('[data-mode]').forEach(b=>b.onclick=()=>{
 modes[tab]=b.dataset.mode;if(division>978||division<22)fraction(500);
 focusView(preview[tab]);
});
by('full').onclick=async()=>{
 if(document.fullscreenElement)return document.exitFullscreen();
 if(stage.classList.contains('enlarge'))return stage.classList.remove('enlarge');
 try{await stage.requestFullscreen()}catch{stage.classList.add('enlarge')}
};
document.addEventListener('keydown',e=>{
 if(e.key==='Escape')stage.classList.remove('enlarge');
 if(e.ctrlKey||e.altKey||e.metaKey||e.target instanceof HTMLInputElement||e.target===video)return;
 if(e.key==='ArrowLeft'||e.key==='ArrowRight'){e.preventDefault();move(e.key==='ArrowLeft'?-1:1)}
});
window.addEventListener('resize',()=>reveal(preview[tab]));
function showData(d){
 if(!d){by('stats').hidden=true;return}
 by('rows').replaceChildren();
 by('framerate').innerHTML='穿门 <b>'+d[1].avg.toFixed(1)+'</b>　穿林 <b>'+d[3].avg.toFixed(1)+'</b> FPS';
 if(localPass)by('framerate').innerHTML='贴地 <b>'+d[1].avg.toFixed(1)+'</b>　穿门 <b>'+d[3].avg.toFixed(1)+'</b>　穿林 <b>'+d[5].avg.toFixed(1)+'</b> FPS';
 const row=(r,i)=>{
  const names=Object.keys(r.runs);
  const links=names.map((n,j)=>'<a href="Data/'+n+'.csv" title="第 '+(j+1)+' 轮逐帧 CSV">'+(j+1)+'</a>').join(' ');
  const tr=document.createElement('tr');
  [localPass?['贴地与树根','穿门与湖岸','山路与树冠'][i>>1]:i<2?'穿门与湖岸':'山路与树冠',localPass?(i%2?'返修后':'返修前'):(i%2?'UE 02':'UE 01'),r.avg.toFixed(1),r.p95.toFixed(2)+' ms',r.p99.toFixed(2)+' ms',r.max.toFixed(1)+' ms',r.over+' / '+r.n,links].forEach(v=>{
    const td=document.createElement('td');td.innerHTML=v;tr.append(td);
  });
  by('rows').append(tr);
 };
 d.forEach(row);
 by('method').textContent='Apple M1 Max　·　UE 5.9 独立游戏窗口　·　1440 × 810　·　仪表与图传开启。每轮预热 240 帧，随后测量 1,860 帧。两版使用相同输入，内部分辨率比例分别为 82% 和 90%。平均帧率按总帧数除以实测总耗时计算。';
 if(localPass){
  const paced=d===window.pacedSamples;
  const trials=Object.keys(d[0].runs).length;
  by('method').textContent=by('method').textContent.replace('分别为 82% 和 90%', '均为 90%')+
    '每条路线各测 '+trials+' 轮。'+(paced?'本组将引擎上限设为 60 FPS。':'本组未设置引擎帧率上限，窗口显示仍会受屏幕刷新节奏影响。');
 }
 by('recap').textContent='帧时越短越好。P95 表示 95% 的帧在该时间内完成。统计包含所有慢帧，未计首次加载、截图和视频编码。点击数据列中的轮次可查看原始记录。';
}
function openScene(){
 const [token,compare]=location.hash.slice(1).split('/');
 const section=token==='film'||token==='flight'?token:'match';
 const index=section==='match'?shots.findIndex(s=>s[0]===Number(token)):Number(compare)-1;
 if(section==='match'&&compare)modes.match=({blender:'Base',new:'New'})[compare]||'Old';
 if(Number.isInteger(index)&&index>=0&&index<data[section].length)preview[section]=index;
 viewTab(section);
}
window.addEventListener('hashchange',openScene);
showData(window.samples);
openScene();
