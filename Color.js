(()=>{
 const R=window.CatRig;
 const draw=R.draw;
 R.draw=function(context,pose,options) {
   if(options && options.coat==='orange'){
     R.COATS.seal={...R.COATS.black,fur:window.SealPoint(context,pose),eye:'#84D8FA',lid:'#84D8FA',rim:'#A0775E'};
     return draw.call(this,context,pose,{...options,coat:'seal'});
   }
   return draw.call(this,context,pose,options);
 }
 window.tintAvailable=true;
})();
