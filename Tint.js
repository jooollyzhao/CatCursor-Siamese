// A coat only. Pattern coordinates are local to the selected pose. The player
// is solely responsible for hit testing, animation, silhouettes and eye outlines.
window.SealPoint=(()=>{
 const R=window.CatRig, project=R.project;
 const tex=document.createElement('canvas');
 const res=2,cx=136,cy=140;
 tex.width=res*272;tex.height=res*218;
 const cg=tex.getContext('2d',{alpha:false});
 const xform=new DOMMatrix([1/res,0,0,1/res,-cx,-cy]);
 // Same gradient positions, opacity and pattern for every coat. The first
 // palette is the original skin. Indices follow SealDepth in Settings.swift.
 const palettes = [
   {cream:'#F4E0BB',coffee:'#412D2A',rim:'#A0775E',tail:'#553530',
    leg:['#B3876B','#604035','#56382D','#674333'],ear:['#342626','#684233','#B98460'],
    face:['#392727','#402B29','#52352F','#885B47','#C19673']},
   {cream:'#DFC2AA',coffee:'#342426',rim:'#896554',tail:'#46302C',
    leg:['#9C7562','#52362F','#472E29','#57382E'],ear:['#291E20','#56382E','#A27055'],
    face:['#2C1F20','#312223','#432D2A','#755041','#B0856C']},
   {cream:'#B9A38E',coffee:'#271F20',rim:'#70574B',tail:'#352825',
    leg:['#806353','#402E28','#372825','#48332B'],ear:['#1C181A','#422F28','#84614D'],
    face:['#1E191B','#251D1E','#322625','#593F35','#93735E']},
   {cream:'#80695F',coffee:'#191618',rim:'#493833',tail:'#241D1E',
    leg:['#594136','#302524','#291F1E','#342724'],ear:['#121113','#302221','#594033'],
    face:['#121113','#181517','#221D1D','#3C2F2B','#624B40']}
 ];
 const value=(v,a=0,b=1)=>Math.min(1,Math.max(0,(v-a)/(b-a)));
 function stamp(s,r,color){
    cg.fillStyle=color;cg.beginPath();cg.arc(s.x,s.y,r,0,2*Math.PI);cg.fill();
 }
 function stroke(a,b,width,col){
    cg.strokeStyle=col;cg.lineWidth=width;cg.beginPath();cg.moveTo(a.x,a.y);cg.lineTo(b.x,b.y);cg.stroke()
 }
 function wash(o,span,colors){
    const grad=cg.createRadialGradient(o.x,o.y,0,o.x,o.y,span);
    for(const [t,c] of colors)grad.addColorStop(t,c);
    stamp(o,span,grad)
 }
 function tint(g,pose){
   const {cream,coffee,rim,leg:legColors,ear,face,tail:tailBase}=palettes[window.sealPointDepth] ?? palettes[0];
   const sk=R.solve(pose),h=project(sk.head),front=project(sk.headAxes.z), up=project(sk.headAxes.y),side=project(sk.headAxes.x);
   cg.setTransform(res,0,0,res,cx*res,cy*res);cg.fillStyle=cream;cg.fillRect(-cx,-cy,272,218);
   cg.lineCap='round';cg.lineJoin='round';
   const parts=[];
   function layer(d,fn){parts.push([d,fn])}
   const back=project(sk.pelvis),chest=project(sk.chest),sp=project(sk.spine);
   for(const [a,b] of [[back,sp],[sp,chest],[chest,project(sk.neck)]])layer((a.depth+b.depth)*.5+12,()=>stroke(a,b,31,cream));
   for(const name of ['legFL','legFR','legBL','legBR']){
      const leg=sk[name],knee=project(leg.knee),ankle=project(leg.paw),tip=project(leg.foot);
      layer((knee.depth+tip.depth)*.5+5,()=>{
         if(Math.hypot(knee.x-ankle.x,knee.y-ankle.y)>4){
             const gradient=cg.createLinearGradient(knee.x,knee.y,ankle.x,ankle.y);
             gradient.addColorStop(0,cream);gradient.addColorStop(.38,legColors[0]);gradient.addColorStop(.8,legColors[1]);gradient.addColorStop(1,coffee);
             stroke(knee,ankle,12.2,gradient)
         }
         wash(tip,10.3,[[0,coffee],[.64,coffee],[.86,legColors[2]+'be'],[1,legColors[3]+'00']])
      })
   }
   const tail=sk.tail.map(project);
   for(let i=1;i<tail.length;i++){
      const a=tail[i-1],b=tail[i];
      layer((a.depth+b.depth)*.5+3,()=>stroke(a,b,10.4-(i/tail.length)*4.95,i===1?tailBase:coffee));
   }
   for(const e of [sk.earL,sk.earR]) {
      const a=project(e.tip),b=project(e.base);
      layer(h.depth+4,()=>{
         const gradient=cg.createLinearGradient(a.x,a.y,b.x,b.y);
         gradient.addColorStop(0,ear[0]);gradient.addColorStop(.52,coffee);gradient.addColorStop(.76,ear[1]);gradient.addColorStop(1,ear[2]);
         stroke(a,b,21,gradient)
      })
   }
   layer(h.depth+15,()=>{
      const r=R.DIM.skull;
      const A=[side,up,front];
      const cov=(x,y)=>A.reduce((sum,ax,i)=>sum+ax[x]*ax[y]*r[i]*r[i],0);
      const a=Math.sqrt(cov('x','x')),b=cov('x','y')/a,c=Math.sqrt(Math.max(.1,cov('y','y')-b*b));
      cg.save();cg.translate(h.x,h.y);cg.transform(a, b, 0, c, 0,0);
      cg.beginPath();cg.arc(0,0,1.035,0,Math.PI*2);cg.fillStyle=cream;cg.fill();
      cg.clip();cg.setTransform(res,0,0,res,cx*res,cy*res);
      const toward=value(front.depth/0.8,-.64,-.15);
      if(toward>.001){
         cg.globalAlpha=toward;
         const shift=18.5+14*value(-front.depth/0.8,.06,.59);
         const mx=h.x+front.x*shift-up.x*1.7,my=h.y+front.y*shift-up.y*1.7;
         cg.translate(mx,my);
         cg.rotate(Math.atan2(up.x,-up.y));
         cg.scale(1.095,.925);
         wash({x:0,y:0},21.3,[[0,face[0]],[.49,face[1]],[.68,face[2]],[.81,face[3]],[.94,face[4]],[1,cream]]);
      }
      cg.restore();
   });
   parts.sort((a,b)=>a[0]-b[0]);for(const p of parts)p[1]();
   const pat=g.createPattern(tex,'repeat');pat.setTransform(xform);
   return {fur:pat,rim}
 }
 return tint
})();
