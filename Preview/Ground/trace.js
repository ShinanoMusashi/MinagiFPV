'use strict';
// Match the 31 seconds of controller input to the two sets of uncapped runs.
(function(takes) {
 if(!takes||takes.length!==2||takes.some(row=>row.length!==31))return;
 const section=document.getElementById('trace');
 const graph=section.querySelector('.graph'), plot=graph.querySelector('svg');
 const range=section.querySelector('input');
 const choices=[...section.querySelectorAll('[data-cost]')];
 let mode='max',marker;
 const line=(points,ink,width=1.5,dash='')=>{
   const p=document.createElementNS('http://www.w3.org/2000/svg','polyline');
   p.setAttribute('stroke',ink);
   p.setAttribute('stroke-width',String(width));
   p.setAttribute('vector-effect','non-scaling-stroke');
   if(dash)p.setAttribute('stroke-dasharray',dash);
   p.setAttribute('fill','none');
   p.setAttribute('points',points);
   plot.append(p);
   return p;
 };
 function draw(){
   const top=Math.max(38,5+Math.ceil(Math.max(...takes.flat().map(r=>r[mode]))));
   const y=v=>105*(1-v/top);
   plot.replaceChildren();
   graph.querySelectorAll('b').forEach(tag=>tag.remove());
   for(const ms of [1000/60,1000/30]) {
     line('0,'+y(ms)+' 310,'+y(ms),'#58655e',1,'4 5');
     const tag=document.createElement('b');
     tag.textContent=ms.toFixed(1)+' ms';
     tag.style.bottom=(100*ms/top)+'%';
     graph.append(tag);
   }
   takes.forEach((row,i)=>line(row.map((r,j)=>(j*10+5)+','+y(r[mode])).join(' '),i?'var(--new)':'var(--old)',1.8));
   marker=line('','#eeeade',1);
   for(const button of choices)button.setAttribute('aria-pressed',String(button.dataset.cost===mode));
   show();
 }
 const toTime=i=>String(i).padStart(2,'0');
 function show(){
   const s=Number(range.value);
   const x=5+10*s;
   marker.setAttribute('points',x+',0 '+x+',105');
   const time='00:'+toTime(s)+' – 00:'+toTime(s+1);
   document.getElementById('traceTime').textContent=time;
   const a='返修前 '+takes[0][s][mode].toFixed(2)+' ms';
   const b='返修后 '+takes[1][s][mode].toFixed(2)+' ms';
   document.getElementById('older').textContent=a;
   document.getElementById('newer').textContent=b;
   range.setAttribute('aria-valuetext',[time,a,b].join('，'));
 }
 // The first open goes to the costliest part of the current version.
 range.value=String(takes[1].reduce((slow,r,j,row)=>r.max>row[slow].max?j:slow,0));
 range.addEventListener('input',show);
 for(const b of choices)b.addEventListener('click',()=>{mode=b.dataset.cost;draw()});
 document.getElementById('replay').addEventListener('click',()=>{
   preview.film=1;
   viewTab('film');
   groundMovie.pause();
   const s=Number(range.value);
   seekFilm(mode==='max'?(takes[1][s].peak_frame+.5)/60:s+.5);
   document.querySelector('header').scrollIntoView({block:'start'});
 });
 draw();
 section.hidden=false;
 if(window.pacedSamples?.length===6){
   const regular=document.getElementById('regular');
   const paced=document.getElementById('paced');
   document.getElementById('series').hidden=false;
   for(const btn of [regular,paced])btn.addEventListener('click',()=>{
     const cap=btn===paced;
     regular.setAttribute('aria-pressed',String(!cap));
     paced.setAttribute('aria-pressed',String(cap));
     section.hidden=cap;
     showData(cap?window.pacedSamples:window.samples);
   });
 }
})(window.groundTiming);
