// The release renderer owns all poses, colors and interactions. No network or storage in this page.
(()=>{
 const host=window.chrome.webview, send=s=>host.postMessage(s);
 const el=id=>document.getElementById(id);
 const labels=['奶油','浅烘','深烘','焦糊'], swatches=['#F4E0BB','#DFC2AA','#B9A38E','#80695F'];
 const keys=['size','gap','speed'];
 const sample=el('sample'), pen=sample.getContext('2d'), screenCanvas=document.querySelector('canvas');
 let cfg=[1,0,100,0,2000], surface, pixels, lastSize=0;
 function drawSample(){
   const s=cfg[2]/100, gap=cfg[3], w=sample.clientWidth,h=sample.clientHeight;
   if(!w||!h)return;
   sample.width=2*w;sample.height=2*h;pen.scale(2,2);
   const pose=CatClips.clips.idle.pose(.12);pose.root.yaw=-.8;
   // Keep the tail clear of the coat buttons even at 150% size and maximum gap.
   const shift=Math.max(0,w/2+gap/2+49*s-(w-145));
   const x=w/2-30*s-gap/2-shift,y=h/2+38*s;
   CatRig.draw(pen,pose,{x:x+gap+30*s,y:y-10*s,scale:s,coat:cfg[0]?'orange':'black'});
   pen.translate(x,y);pen.beginPath();
   for(const [a,b] of [[0,0],[1,21],[6,16],[10,24],[14,22],[10,14],[18,14]])pen.lineTo(a,b);
   pen.closePath();pen.lineJoin='round';pen.lineWidth=3;pen.strokeStyle='white';pen.stroke();pen.fillStyle='#171717';pen.fill();
 }
 function reflect(){
   window.sealPointDepth=cfg[1];
   el('level').setAttribute('aria-disabled',String(!cfg[0]));
   document.querySelectorAll('#coat button').forEach((b,i)=>b.setAttribute('aria-pressed',i===cfg[0]));
   document.querySelectorAll('#tones button').forEach((b,i)=>{
     b.disabled=!cfg[0];b.setAttribute('aria-pressed',!!cfg[0]&&i===cfg[1]);
   });
   keys.forEach((id,i)=>{
     const v=cfg[i+2],input=el(id);input.value=v;
     input.nextElementSibling.textContent=i===0?v+'%':i===2&&v===2500?'即时':v;
   });
   drawSample();
 }
 function set(i,value) {cfg[i]=value;reflect();send('set '+cfg.join(' '))}
 for(const [i,title] of labels.entries()){
    const b=document.createElement('button'); b.textContent=title;b.style.background=swatches[i];
    b.addEventListener('click',()=>set(1,i));el('tones').append(b);
 }
 document.querySelectorAll('#coat button').forEach((b,i)=>b.onclick=()=>set(0,i));
 keys.forEach((key,i)=>el(key).oninput=e=>set(i+2,Number(e.target.value)));
 el('pause').onclick=()=>send('pause');el('exit').onclick=()=>send('exit');
 window.addEventListener('resize',drawSample);
 window.addEventListener('contextmenu',e=>e.preventDefault());
 // Keep the original canvas, paint transform, effect positions and 3-D rig intact.
 // Only read back the area around the actual draw origin (which trails the pointer).
 const draw=CatRig.draw;
 let anchor=null;
 CatRig.draw=function(context,pose,opts){
   if(context.canvas===screenCanvas)anchor=opts;
   return draw.call(this,context,pose,opts);
 };
 function readRegion(d,n,state){
   // Large / detached effects use the full canvas. Never rescale a rendered frame.
   const compact=anchor && /^(idle|walk|run|pawLeft|pawRight|pawBoth|sit|stretch|lieDown|wake|sleep)$/.test(state);
   const factor=n/480;
   let side=compact?Math.min(n,Math.ceil((220*anchor.scale+8)*factor/4)*4):n;
   const start=(v,offset)=>Math.max(0,Math.min(n-side,Math.round(v*factor-offset*side)));
   let left=compact?start(anchor.x,.50):0, top=compact?start(anchor.y,.66):0;
   let data=d.getImageData(left,top,side,side).data;
   if(side<n){
     // If a silhouette, shadow or text reaches our guard band, use a complete frame.
     const end=(side-1)*side*4+3;
     for(let i=0;i<side;i++){
       const row=i*side*4;
       if(data[row+3]||data[row+side*4-1]||data[4*i+3]||data[4*i+end]){
         left=top=0;side=n;data=d.getImageData(0,0,n,n).data;break;
       }
     }
   }
   if(data.length>pixels.length)throw Error('Frame size');
   pixels.set(data);
   return [left,top,side];
 }
 // One outstanding frame, no cross-process backlog. Native conversion happens in the DIB copy.
 host.addEventListener('sharedbufferreceived',e=>{
   surface=e.getBuffer();pixels=new Uint8Array(surface);send('surface');
 });
 function step(m){
   const [,seq,n,x,y,hit,reset,held,dx,dy,action,edge]=m.map(Number);
   const d=screenCanvas.getContext('2d');
   if(lastSize!==n){
     screenCanvas.width=screenCanvas.height=n;d.setTransform(n/480,0,0,n/480,0,0);lastSize=n;
   }
   anchor=null;
   const state=paint(x,y,hit,!!reset,!!cfg[0],cfg[2]/100,cfg[3],!!held,dx,dy,['','loading','meow'][action],edge);
   const [left,top,side]=readRegion(d,n,state);
   send(['done',seq,state,left,top,side].join(' '));
 }
 host.addEventListener('message',e=>{
   try{
     const m=e.data.split(' ');
     if(m[0]==='config'){cfg=m.slice(1,6).map(Number);reflect()}
     if(m[0]==='pause')el('pause').textContent=m[1]==='1'?'继续跟随':'暂停跟随';
     if(m[0]==='frame')step(m);
   }catch(err){send('failed')}
 });
 reflect();send('ready');
})();
