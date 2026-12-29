(() => {
  'use strict';
  const get=id=>document.getElementById(id);
  const readings=window.MinagiField;
  const modes=Array.from(document.querySelectorAll('nav button'));
  const list=[
    [0,'寺前石阶','Forest','树梢先起风，短促的树莺叫声从暮蝉的长音里透出来。'],
    [9,'候车室外','Platform','沿石阶向下，树叶声向身后退去，开始听见湖岸。'],
    [16,'老樟树下','Tree','从枝叶下绕过，留意转弯时两侧沙沙声的位置。'],
    [26,'贴近岸石','Shore','水拍在碎石上，顺着机头转向从左侧移到右侧。'],
    [36,'穿过鸟居','Gate','越过浅滩后，碎浪声变远，只留下很轻的水面声。'],
    [44,'爬升回望','Hill','高度逐渐升到 18 米，试着听水声消失在什么位置。']
  ];
  const bars=['leaves','water','bird','cicada'];
  const clock=s=>String(Math.floor(s/60)).padStart(2,'0')+':'+String(Math.floor(s)%60).padStart(2,'0');
  let mode='flight',routeTime=0,last=-1;
  const chapters=list.map(([when,label])=>{
    const btn=document.createElement('button');
    const at=document.createElement('span');
    at.textContent=clock(when);
    btn.append(at,label);
    btn.addEventListener('click',()=>{
      if(mode==='theme')return;
      routeTime=when;
      get(mode).currentTime=when;
      get(mode).play().catch(()=>{});
      refresh();
    });
    get('chapters').append(btn);
    return btn;
  });
  const columns=Array.from({length:180},()=>{
    const el=document.createElement('i');
    get('wave').append(el);
    return el;
  });
  function refresh(){
    const t=get(mode).currentTime;
    if(mode!=='flight'){
      columns.forEach((el,i)=>el.classList.toggle('played',i<180*t/(mode==='theme'?132:54)));
    }
    if(mode==='theme')return;
    routeTime=t;
    const at=Math.max(0,Math.min(readings.height.length-1,Math.floor(t*10)));
    get('elev').textContent='湖面以上 '+readings.height[at].toFixed(1)+' m';
    for(const k of bars){
      const value=Math.min(1,Math.max(0,(readings[k][at]+68)/39));
      get(k).style.transform='scaleX('+value.toFixed(3)+')';
    }
    const n=list.reduce((i,row,j)=>t>=row[0]?j:i,0);
    if(n===last)return;
    last=n;
    const [,name,photo,hint]=list[n];
    chapters.forEach((el,j)=>el.setAttribute('aria-current',String(n===j)));
    get('place').textContent=name;
    get('hint').textContent=hint;
    if(mode==='nature'){
      get('take').textContent='FIELD RECORDING   /   0'+(n+1);
      get('title').textContent=name;
      get('subtitle').textContent='同航线 · 仅环境声';
      get('photo').src='Views/'+photo+'.jpg';
    }
  }
  function select(next){
    if(mode===next)return;
    const previous=get(mode);
    const keepPlaying=mode!=='theme'&&next!=='theme'&&!previous.paused&&!previous.ended;
    if(mode!=='theme')routeTime=previous.ended?0:previous.currentTime;
    previous.pause();
    const vol=previous.volume;
    mode=next;
    last=-1;
    const current=get(mode);
    current.volume=vol;
    current.muted=previous.muted;
    for(const el of modes){
      const key=el.dataset.mode;
      el.setAttribute('aria-pressed',String(key===mode));
      get(key).hidden=key!==mode;
    }
    get('art').hidden=mode==='flight';
    get('journey').hidden=mode==='theme';
    get('record').hidden=mode!=='theme';
    get('channel').textContent=(mode==='flight'?'FLIGHT':'NATURE')+'   /   00:54';
    if(mode!=='flight')columns.forEach((el,i)=>el.style.height=readings[mode][i]+'%');
    if(mode==='theme'){
      get('photo').src='Views/Lookout.jpg';
      get('title').textContent='雨後の水凪';
      get('take').textContent='MINAGI    /    ORIGINAL SCORE';
      get('subtitle').textContent='After Rain at Minagi';
    }else current.currentTime=routeTime;
    refresh();
    if(keepPlaying)current.play().catch(()=>{});
  }
  let raf=0;
  for(const button of modes){
    const name=button.dataset.mode;
    const player=get(name);
    button.addEventListener('click',()=>select(name));
    for(const evt of ['timeupdate','seeked','loadedmetadata','pause','ended']){
      player.addEventListener(evt,()=>{if(name===mode)refresh();});
    }
    player.addEventListener('play',()=>{
      if(mode!==name){player.pause();return;}
      cancelAnimationFrame(raf);
      let stamp=-500;
      function update(now){
        if(mode!==name||player.paused)return;
        if(now-stamp>=80){refresh();stamp=now;}
        raf=requestAnimationFrame(update);
      }
      raf=requestAnimationFrame(update);
    });
  }
  refresh();
})();
