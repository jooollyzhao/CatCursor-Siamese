// Run with Node + Playwright. The emulated bridge tests the actual Chromium page, not Windows APIs.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const {chromium}=require('playwright');
const [assets,out]=process.argv.slice(2);
const read=p=>fs.readFileSync(path.resolve(__dirname,'..',p),'utf8');
const scripts=['pose','rig','clips','controller','overlay'].map(n=>fs.readFileSync(path.join(assets,n+'.js'),'utf8'));
const tag=s=>'<script>\n'+s+'\n</script>\n';
const page=read('settings.html').replace('<!-- PLAYER -->',()=>scripts.map(tag).join('')+tag(['../Tint.js','../Color.js','desktop.js'].map(read).join('\n')));
(async()=>{
 const browser=await chromium.launch({headless:true,executablePath:process.env.CHROMIUM_PATH||undefined});
 try{
  const p=await browser.newPage({viewport:{width:446,height:510},deviceScaleFactor:2});
  const errors=[];
  p.on('pageerror',e=>errors.push(e.message));
  await p.addInitScript(()=>{
    const events={},buf=new ArrayBuffer(960*960*4);
    window.verifyFrame=()=>{
      const [tag,seq,state,...rect]=replies.at(-1).split(' '),[left,top,side]=rect.map(Number);
      const canvas=document.querySelector('canvas'),n=canvas.width;
      if(tag!=='done'||!(side>0&&left>=0&&top>=0&&left+side<=n&&top+side<=n))throw Error('Invalid region: '+replies.at(-1));
      const full=new Uint32Array(canvas.getContext('2d').getImageData(0,0,n,n).data.buffer);
      const small=new Uint32Array(buf,0,side*side);
      for(let y=0;y<n;y++){
        const row=y*n,base=(y-top)*side-left;
        for(let x=0;x<n;x++){
          const actual=y>=top&&y<top+side&&x>=left&&x<left+side?small[base+x]:0;
          if(actual!==full[row+x])throw Error('Clipped pixel '+[x,y,seq,state,rect]);
        }
      }
      return side;
    };
    window.replies=[];window.testPixels=new Uint8Array(buf);
    window.chrome=window.chrome||{};window.chrome.webview={addEventListener:(key,fn)=>events[key]=fn,postMessage:x=>window.replies.push(x)};
    window.deliver=s=>events.message({data:s});
    window.connect=()=>events.sharedbufferreceived({getBuffer:()=>buf});
  });
  await p.route('https://local.test/',route=>route.fulfill({contentType:'text/html',body:page}));
  await p.goto('https://local.test/');
  assert.deepEqual(errors,[]);
  assert.deepEqual(await p.evaluate(()=>replies),['ready']);
  await p.evaluate(()=>{deliver('config 1 0 100 0 2000');connect()});
  assert.equal(await p.evaluate(()=>replies.at(-1)),'surface');
  const swatches=[0xf4e0bb,0xdfc2aa,0xb9a38e,0x80695f];
  for(const [i,label] of ['奶油','浅烘','深烘','焦糊'].entries()){
   await p.getByRole('button',{name:label}).click();
   const results=await p.evaluate(({i,body})=>{
      const pixels=document.querySelector('#sample').getContext('2d').getImageData(0,0,804,392).data;
      let fur=0,eye=0;
      for(let j=0;j<pixels.length;j+=4){
        const rgb=(pixels[j]<<16)|(pixels[j+1]<<8)|pixels[j+2];
        if(rgb===body)fur++; if(rgb===0x84D8FA)eye++;
      }
      const last=replies.at(-1);
      deliver('frame 1 480 1234 567 0 1 0 0 0 0 0');
      const side=verifyFrame();
      let alpha=0,opaque=0;
      for(let j=0;j<side*side*4;j+=4){
        if(testPixels[j+3]>0)alpha++;
        if((testPixels[j]<<16|testPixels[j+1]<<8|testPixels[j+2])===body)opaque++;
      }
      return {last,fur,eye,alpha,opaque,reply:replies.at(-1),height:document.body.scrollHeight};
   },{i,body:swatches[i]});
   console.log(label,JSON.stringify(results));
   assert.equal(results.last,'set 1 '+i+' 100 0 2000');assert(results.fur>1000&&results.eye>10&&results.alpha>900&&results.opaque>100&&results.height<=510);
   await p.screenshot({path:path.join(out,'settings-'+i+'.png')});
  }
  await p.getByRole('button',{name:'黑猫'}).click();
  assert.equal(await p.locator('#tones button:disabled').count(),4);
  await p.getByRole('button',{name:'暹罗'}).click();
  assert.equal(await p.getByRole('button',{name:'焦糊'}).getAttribute('aria-pressed'),'true');
  await p.evaluate(()=>{for(const key of ['size','gap','speed']){const i=document.getElementById(key);i.value=i.max;i.dispatchEvent(new Event('input'))}});
  assert.equal(await p.evaluate(()=>replies.at(-1)),'set 1 3 150 60 2500');
  await p.emulateMedia({colorScheme:'dark'});
  await p.screenshot({path:path.join(out,'dark.png')});
  const states=await p.evaluate(()=>{
    let now=5000;Object.defineProperty(performance,'now',{value:()=>now,configurable:true});
    deliver('config 1 1 100 12 1200');
    const states=new Set();
    for(let i=0;i<500;i++){
      now+=1000/60;
      const x=1300+Math.min(i,50)*2;
      deliver(['frame',i+10,i<10?960:480,x,1120,i===58?1:0,i===0?1:0,i>=95&&i<142?1:0,0,0,0,0].join(' '));
      const s=replies.at(-1).split(' ');
      if(s[0]!=='done'||Number(s[1])!==i+10)throw Error(s);
      verifyFrame();states.add(s[2]);
    }
    return [...states];
  });
  console.log('states',states);
  assert(states.includes('walk')&&states.includes('stretch')&&states.includes('pawLeft')&&states.includes('sleep'));
  const replay=await p.evaluate(()=>{
    let t=15000;
    Object.defineProperty(performance,'now',{value:()=>t,configurable:true});
    let frames=0,total=0,processed=0;
    for(const n of [480,600,720,960])for(const size of [50,100,150]){
      deliver('config 1 2 '+size+' 60 2500');
      for(let i=0;i<135;i++){
        t+=1000/120;
        const x=-860+310*Math.sin(i*.06),y=1200+145*Math.sin(i*.12);
        const hit=i===13?2:i===48?4:i===100?1:0;
        deliver(['frame',i+1001,n,x,y,hit,+!i,+(i>72&&i<95),0,(i>50&&i<70?6:0),i===105?2:0,0].join(' '));
        const w=verifyFrame();
        processed+=w*w;total+=n*n;frames++;
      }
    }
    return {frames,total,processed};
  });
  console.log('Fast motion, scales and DPI',replay);
  const extras=await p.evaluate(()=>{
    const states=[];
    for(const [hit,wheel,action] of [[2,0,0],[4,0,0],[0,0,1],[0,0,2],[0,10,0]]){
      deliver(['frame',901,600,900,900,hit,1,0,0,wheel,action,0].join(' '));
      states.push(replies.at(-1));
    }
    return states;
  });
  console.log('other mouse gestures and triggers',extras);
  assert(extras.every(s=>s.startsWith('done 901 ')));
  await p.locator('#pause').click();assert.equal(await p.evaluate(()=>replies.at(-1)),'pause');
  await p.locator('#exit').click();assert.equal(await p.evaluate(()=>replies.at(-1)),'exit');
  assert.deepEqual(errors,[]);
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
