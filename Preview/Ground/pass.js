'use strict';
const groundCameras=[
 [301,'候车室 · 长椅之间','对应第一张截图。拖动分界线看地面层次，再对照 Blender 里的旧水泥、枝梗和散落的叶片。'],
 [302,'东站台 · 顺轨望去','对应第二张截图。看树根前方被顶起的水泥板，留意接缝和真实树影之间的区别。'],
 [304,'室内 · 回看椅脚','从半开的门内朝另一端回望。看细裂纹从椅下的碎石边缘延伸到过道。'],
 [305,'门口 · 贴地侧看','低机位检查卷曲的叶片、墙脚与门底的锈迹。'],
 [316,'候车室 · 双椅正面','看两排长椅的木纹、缝隙和椅脚接触面，检查砂粒的尺度。'],
 [321,'门外 · 望向鸟居','穿过门槛再看大板两侧的树影和水泥缺口。正门、鸟居与倒影在同一条轴线上。'],
 [324,'铺板 · 缝隙细节','镜头降至地面上方约 32 厘米。看缺口处的砂砾、潮色和贴着边石生长的小草。'],
 [307,'沿线 · 低空向东','从站前经过屋檐阴影，低角度观察水膜的反光。'],
 [312,'老樟树 · 根部俯看','根部仍有局部隆起。看裂沟、落叶、湿润的边角如何接到地面。'],
 [308,'东站台 · 反向掠过','从绣球花一侧朝候车室飞。对比背光下的路面颗粒和树荫里的明暗层次。'],
 [322,'湖心 · 向西回望','初剪约 25.75 秒的朝向。看山脊下的亮线和它在水中的倒影。']
];
window.localPass={
 shots:groundCameras,
 stills:groundCameras.map(([id,name,note])=>['R'+id,name,id===301?'对应第一张截图。检查图传下老水泥的亮暗过渡、樟叶和门槛边的碎屑。':note]),
 films:[
 ['Pass','贴地穿门','关闭图传和仪表，从门内的裂缝飞向老樟树，再贴水穿过鸟居。可用下方时间点定位。','31 秒　·　60 fps','Clear'],
 ['Radio','同航线 · FPV','使用和游戏相同的图传与仪表。两段录像可在同一时刻切换，便于检查低飞时的细节。','31 秒　·　60 fps','Pilot'],
 ['FirstPass','审片底片 · 第一轮','两位评审检查的第一版修复录像。先看 6 至 14 秒的板缝与积水，再看 25 秒后的回转。终版穿过鸟居后改了路线。','31 秒　·　60 fps','Initial'],
 ['Wipe','返修前后 · 同步分屏','左侧为截图中的原版 UE 02，右侧为返修后的 UE 02.1。两边使用完全相同的飞行输入与镜头参数。看长椅之间、门槛外和树下的三处铺面。','31 秒　·　60 fps','Divide']
 ],
 filmThumbs:['Clear','Pilot','Initial','Divide']
};
const groundMovie=document.getElementById('video');
const markers=Array.from(document.querySelectorAll('#chapters button'));
markers.forEach(item=>item.addEventListener('click',()=>seekFilm(Number(item.dataset.time))));
groundMovie.addEventListener('timeupdate',()=>{
 const spot=markers.filter(it=>Number(it.dataset.time)<=groundMovie.currentTime+.001).pop();
 for(const b of markers)b.setAttribute('aria-current',String(b===spot));
});

// All functions from viewer.js are resolved on click, after both scripts load.
document.querySelectorAll('[data-review]').forEach(button=>button.addEventListener('click',()=>{
 const at=Number(button.dataset.review);
 const seek=(Math.round(at*60)+.5)/60;
 preview.film=0;
 viewTab('film');
 groundMovie.pause();
 seekFilm(seek);
 document.querySelector('header').scrollIntoView({block:'start'});
}));

/* Pairs are full decoded video frames. Only the two adjacent viewports zoom.
   The ridge comparison is a locked camera because the new exit turns sooner. */
const inspectionAreas=[
 [566,325,686],[636,513,520],[126,300,780],
 [107,172,755],[128,488,538],[672,223,254]
];
document.querySelectorAll('[data-review]').forEach((button,idx)=>{
 const fixed=idx===5;
 const [x,y,w]=inspectionAreas[idx];
 const pair=document.createElement('div');
 pair.className='excerpts';
 const frames=fixed?['Old/B322.png','New/B322.png']:['FirstPass','Pass'].map(key=>'Details/'+key+(idx+1)+'.png');
 frames.forEach((src,col)=>{
  const a=document.createElement('a'),im=document.createElement('img'),label=document.createElement('span');
  label.textContent=col?'终版':fixed?'返修前':'初剪';
  a.className='pair';a.href=src;a.target='_blank';a.rel='noopener';
  im.alt=button.textContent.replace('↗','')+label.textContent+'完整画面';
  im.width=1440;im.height=810;im.loading='lazy';im.decoding='async';im.src=src;
  im.style.width=(100*1440/w)+'%';
  im.style.left=(-100*x/w)+'%';
  im.style.top=(-100*y/(w*9/16))+'%';
  a.append(im,label);pair.append(a);
 });
 button.after(pair);
});
