'use strict';
const $=q=>document.querySelector(q);
const all=q=>Array.from(document.querySelectorAll(q));
const num=n=>String(n).padStart(2,'0');
const photo=n=>'Frames/'+n+'.jpg';
const skies=['晴天','雨天','雪天'], hours=['早晨','黄昏','夜晚'];
const places=['湖上鸟居','站房外','候车室','寺前石阶'], keys=['Lake','Station','Door','Garden'];
const notes=[
 ['阳光从站台西侧照过来。向下看，近岸还能辨出水草和碎石。','落日在山脊处，暖色从云底延伸到水面。右上方还有一轮很淡的月亮。','月光沿山谷勾出第二道山脊，鸟居在暗水上留下一条红色倒影。','雨滴会扭曲镜头里的远山。越靠近水面，越容易看清倒影被雨圈打散。','保留云底最后一点玫瑰色，水里的山影随雨点断开。','云层遮去大部分月光，湖面只留下很浅的光带。','白雪盖住横梁，远山的树冠和湖边石块也能看见浅浅一层雪。','水面映出偏紫的天光。雪片从红色横梁前经过时最容易辨认。','月亮从云后透出来，近处雪片比远山上的亮点更大。'],
 ['树影落在候车室和旧站台之间，早晨的云天沿用原场景。','低角度的光掠过站牌和门柱，檐下阴影变长。','草丛和樟树根旁有萤火，站台边缘借月光和铁轨分开。','积水集中在门外和树下，檐下木墙和路面保留干湿差异。','暗紫色的天光落在站台积水里，远处的寺灯已经点亮。','水草和铁轨只有细窄的冷色反光，雨夜树下只剩零星萤火。','雪覆在屋面和树冠上，柱面、檐底和门洞仍保留深色。','蓝紫色的雪地托起旧木屋，天边留下一线晚霞。','积雪反射冷蓝月光，比晴夜更容易分辨站台和路基。'],
 ['从半扇门望出去，鸟居仍在门洞中央。','落日刚好擦过门框，斜光落在门槛外的路面。','窗框与门洞保留暗部层次，月光照出门外的旧水泥板。','屋里能看到门外的雨。飞进候车室后，镜头水滴会逐渐消退，雨声也会变轻。','门外灰紫色的水面与室内木色形成冷暖差异。','注意门槛外的月光反射和屋内干燥的地面。','积雪从檐外开始，候车室内部保留原来的旧地板。','傍晚的雪地仍能照亮门框下沿。','雪片在暗处显得更亮。门外的雪停在路面，屋内保持干燥。'],
 ['清晨不点灯。石阶上的明暗随树叶的空隙变化。','暮色里先点亮寺前两盏灯，暖光沿石阶两侧往下收。','冷色月光保留树影，石灯的暖光照出木门与台阶。','雨水让石阶颜色变深，石块的起伏在反光里更明显。','看台阶上的点状暖光，石头朝向不同，反射的强度也不同。','雨中的石阶映着灯火，门顶和周围树冠仍保留月光的蓝色。','寺顶、灯笠和石头向上积雪，木门与檐下仍有暗边。','雪地映亮檐底，两盏石灯映暖近处的台阶。','光穿过格栅照到积雪和石阶，灯笠顶端留在月光里。']
];
const symbols=[
 '<circle cx="12" cy="12" r="4.3"/><path d="M12 2V5M12 19V22M2 12H5M19 12H22M5 5L7 7M17 17L19 19M5 19L7 17M17 7L19 5"/>',
 '<path d="M5 14A4 4 0 0 1 6 6.3A6 6 0 0 1 17.4 8A3.2 3.2 0 1 1 19 14ZM8 17L7 20M17 17L16 20M12.5 17L11 22"/>',
 '<path d="M12 2V22M9 4L12 7L15 4M9 20L12 17L15 20M3.3 7L20.7 17M3.3 17L20.7 7M4 10L8 9.6L6.6 5.8M17.4 18.2L16 14.4L20 14M4 14L8 14.4L6.6 18.2M17.4 5.8L16 9.6L20 10"/>'
];
let camera=0, w=0, t=1, comparing=false;
function tabs(selector,values,handler){
 $(selector).replaceChildren(...values.map((label,i)=>{
  const b=document.createElement('button');b.type='button';b.textContent=label;
  b.addEventListener('click',()=>handler(i));return b;
 }));
}
function mark(selector,k){all(selector+' button').forEach((b,i)=>b.setAttribute('aria-pressed',String(i===k)))}
tabs('#cameras',places,i=>{camera=i;update()});
const grid=$('#choose');
grid.innerHTML='<i></i>'+hours.map(h=>'<div class="time">'+h+'</div>').join('');
for(let i=0;i<3;i++){
 grid.insertAdjacentHTML('beforeend','<div class="symbol" title="'+skies[i]+'"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.55" stroke-linecap="round" stroke-linejoin="round">'+symbols[i]+'</svg></div>');
 for(let j=0;j<3;j++){
  const b=document.createElement('button');
  b.type='button';b.className='cell';b.title=skies[i]+' · '+hours[j];b.setAttribute('aria-label',b.title);
  b.innerHTML='<img alt="" draggable="false">';
  b.onclick=()=>{w=i;t=j;update()};grid.append(b);
 }
}
function update(){
 const i=w*3+t,b=keys[camera],list=all('.cell');
 const title=skies[w]+' · '+hours[t];
 mark('#cameras',camera);
 mark('#choose',i);
 $('#index').textContent=num(i+1)+' / 09';
 $('#sheet').href=(camera?b:'Nine')+'.jpg';
 $('#sheet').dataset.view=places[camera]+' · 纵向晴雨雪，横向早晨、黄昏、夜晚';
 $('#bound').textContent=title;
 $('#note').textContent=notes[camera][i];
 $('#shown').src=photo(b+w+t);
 $('#origin').src=photo(b+'00');
 $('#shown').alt=places[camera]+'，'+title;
 $('#scene').textContent=places[camera]+'　/　'+title;
 list.forEach((cell,n)=>{const src='Thumb/'+b+Math.floor(n/3)+n%3+'.jpg';
  if(cell.firstChild.getAttribute('src')!==src)cell.firstChild.src=src});
 all('.time').forEach((l,n)=>l.classList.toggle('on',n===t));
 all('.symbol').forEach((l,n)=>l.classList.toggle('on',n===w));
 if(!i)comparing=false;
 $('#compare').disabled=!i;
 $('#compare').setAttribute('aria-pressed',String(comparing));
 $('.lineButton span').textContent=!i?'晴天早晨基准':comparing?'收起对照':'与晴天早晨对照';
 $('.split').hidden=!comparing;
}
$('#compare').onclick=()=>{comparing=!comparing;update()};
$('#divider').oninput=e=>$('#viewer').style.setProperty('--left',e.target.value+'%');
document.addEventListener('keydown',e=>{
 if(e.defaultPrevented||e.ctrlKey||e.metaKey||e.altKey||$('#light').open||e.target.matches('input, video, audio'))return;
 if(!['ArrowUp','ArrowDown','ArrowRight','ArrowLeft'].includes(e.key))return;
 const r=$('#viewer').getBoundingClientRect();
 if(r.bottom<Math.min(220,innerHeight/2)||r.top>innerHeight*.7)return;
 e.preventDefault();
 if(e.key==='ArrowUp')w=(w+2)%3;
 if(e.key==='ArrowDown')w=(w+1)%3;
 if(e.key==='ArrowLeft')t=(t+2)%3;
 if(e.key==='ArrowRight')t=(t+1)%3;
 update();
 if(e.target.classList.contains('cell'))all('.cell')[w*3+t].focus({preventScroll:true});
});
update();
const dialog=$('#light');
function openView(src,title){
 $('#loupe').src=src;$('#loupe').alt=title;$('#label').textContent=title;
 $('#original').href=src;dialog.showModal();
}
$('#big').onclick=()=>openView($('#shown').src,$('#shown').alt);
$('.close').onclick=()=>dialog.close();
dialog.onclick=e=>{if(e.target===dialog||e.target.id==='loupe')dialog.close()};
document.addEventListener('click',e=>{
 const a=e.target.closest('a[data-view]');
 if(a && !e.ctrlKey && !e.metaKey && !e.shiftKey){
  e.preventDefault();openView(a.href,a.dataset.view);
 }
});
function element(tag,txt,cls){
 const item=document.createElement(tag);
 if(txt)item.textContent=txt;
 if(cls)item.className=cls;
 return item;
}
function still(src,title,ref=false){
 const a=element('a','','still'+(ref?' ref':''));
 a.href=src;a.dataset.view=title;
 const im=new Image();im.loading='lazy';im.alt=title;im.src=src;
 a.append(im);return a;
}
const details=[
 ['镜头雨滴',['DryLens','关掉镜头雨滴','保留空中的雨、湿润的山色和湖面涟漪。'],['Glass','镜头挂水','看水滴边缘的折射，鸟居和山脊会在水珠里弯曲。雨滴随倾角和速度滑动。']],
 ['水面',['PoolClose','站台积水','低洼处映出树影，雨点在水中撑开一圈一圈的细纹。'],['Ripple','柱脚雨圈','水圈从落点向外扩散，打散靠近鸟居的倒影。下洗气流仍然单独影响水面。']],
 ['积雪',['Roof','候车室屋面','朝天的屋面与轨枕积雪，屋檐下留出原来的暗木。'],['Ice','鸟居笠木','雪沿跟随屋脊起翘，两道横梁落雪，柱身留出朱漆和剥落处。'],['Bough','老樟树','雪落在树冠、朝上的树枝和根部，粗糙树皮仍然可见。'],['Paving','站台路面','把路面的雪压得更薄，露出板缝、叶片和一些潮湿的旧水泥。']],
 ['日月',['Solar','直视太阳','向光源靠近时，局部泛白并出现细小的放射光。菜单里的「阳光眩光」可以单独调低。'],['Stars','月面与星图','月面使用实拍照片。晴夜能看到银河，云层会减弱月亮和星光。']],
 ['夜灯',['Fireflies','老樟树旁','靠近绣球和草带，抬头能看见萤火在树影前错开明灭。雨夜只剩零星光点，雪夜没有萤火。'],['Lamp','寺前灯笼','暖光透过格栅，先照亮石笠下沿，再落到木门和苔石。']],
 ['飞行视角',['Storm','站台雨天','图传滤镜开启时保留镜头雨滴，仪表和航向标识仍清楚。'],['SnowFPV','暮雪中的站台','保留广角视野，用近景雪片的大小和远处的灰度区分距离。']]
];
function group(i){
 mark('#groups',i);$('#details').replaceChildren(...details[i].slice(1).map(([id,title,body])=>{
  const f=element('figure');
  f.append(still(photo(id),title),element('h3',title),element('p',body));return f;
 }));
}
tabs('#groups',details.map(row=>row[0]),group);group(0);
const photos=window.referencePhotos;
let which=0;
function link(url,title){
 const a=element('a',title);a.target='_blank';a.rel='noopener';a.href=url;return a;
}
function reference(i){
 which=(i+photos.length)%photos.length;mark('#strip',which);
 const r=photos[which],src='Reference/'+r.key+'.jpg';
 $('#num').textContent=num(which+1)+' / '+num(photos.length);
 $('#caption').textContent=r.label;$('#explain').textContent=r.caption;
 const f1=element('figure'),f2=element('figure'),cap=element('figcaption');
 cap.append('实拍　',link(r.link,r.author),'　',link(r.licURL,r.licName));
 f1.append(still(src,r.label,true),cap);
 f2.append(still(photo(r.img),'水凪站 · '+r.label),element('figcaption','水凪站　/　UE 5.9 游戏内画面'));
 $('#paired').replaceChildren(f1,f2);
 const row=$('#strip'),selected=row.children[which];
 if(row.scrollWidth>row.clientWidth)row.scrollLeft+=selected.getBoundingClientRect().left-row.getBoundingClientRect().left-row.clientWidth/2+selected.offsetWidth/2;
}
photos.forEach((r,i)=>{
 const b=element('button');b.title=r.label;b.type='button';b.setAttribute('aria-label',r.label);
 const im=new Image();im.alt='';im.loading='lazy';im.src='Reference/'+r.key+'.jpg';b.append(im);
 b.onclick=()=>reference(i);$('#strip').append(b);
});
all('[data-move]').forEach(b=>b.onclick=()=>reference(which+Number(b.dataset.move)));
reference(0);
const clip=$('#clip'),chapters=window.chapters||[];
const ear=$('#rain'), stops=all('#ear button');
ear.addEventListener('play',()=>clip.pause());
clip.addEventListener('play',()=>ear.pause());
function earStep(){
 const t=ear.currentTime;
 stops.forEach((button,i)=>button.setAttribute('aria-current',String(t>=Number(button.dataset.sec)&&(!stops[i+1]||t<Number(stops[i+1].dataset.sec)))));
}
let queue=null;
stops.forEach(button=>button.onclick=()=>{
 queue=Number(button.dataset.sec);
 if(ear.readyState>0){ear.currentTime=queue;queue=null;}
 ear.play().catch(()=>{});
});
ear.onloadedmetadata=()=>{if(queue!==null){ear.currentTime=queue;queue=null;}};
ear.ontimeupdate=ear.onseeked=earStep;earStep();
clip.src='Weather.mp4';
let want=null;
function jump(sec){
 if(clip.readyState>=1){clip.currentTime=sec;want=null;}else want=sec;
 clip.play().catch(()=>{});
}
clip.addEventListener('loadedmetadata',()=>{if(want!==null){clip.currentTime=want;want=null;}});
chapters.forEach(([sec,name])=>{
 const b=element('button');b.type='button';b.append(element('span',num(Math.floor(sec/60))+':'+num(Math.floor(sec%60)),'mono'),name);
 b.onclick=()=>jump(sec+.025);$('#chapters').append(b);
});
function sync(){
 const sec=clip.currentTime;
 all('#chapters button').forEach((b,i)=>b.setAttribute('aria-current',String(sec>=chapters[i][0]&&(!chapters[i+1]||sec<chapters[i+1][0]))));
}
clip.ontimeupdate=sync;clip.onseeked=sync;sync();
const perf=window.weatherTiming;
if(!perf)$('#test').hidden=true;
else{
 $('#equipment').textContent='本机 '+(perf.device||'Mac')+' · Metal · 1440 × 810 · '+(perf.scale?'内部渲染比例 '+perf.scale+'% · ':'')+'帧率上限 60 FPS · '+(perf.liveMixer?'音频开启':'静音测试');
 for(const [k,txt] of [['all','全程'],['sun','晴天'],['rain','雨天'],['snow','雪天'],['switches','连续切换']]){
  const score=perf[k];if(!score)continue;
  const tr=element('tr');
  for(const v of [txt,score.n+'',score.fps.toFixed(2),score.p95_ms.toFixed(2)+' ms',score.max_ms.toFixed(2)+' ms',score.over33+''])tr.append(element('td',v));
  $('#scores').append(tr);
 }
}
