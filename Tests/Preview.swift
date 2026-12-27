import AppKit
import WebKit
@main struct Check {
  @MainActor static func main() {
    let args=CommandLine.arguments
    let built=URL(fileURLWithPath:args[1])
    let installed=URL(fileURLWithPath:args[2], isDirectory:true)
    guard let skin=Bundle(url:built), let folder=skin.resourceURL,
          skin.bundleIdentifier=="io.github.jooollyzhao.CatCursorSiamese" else {exit(2)}
    for name in expected.keys {
      precondition(!FileManager.default.fileExists(atPath:folder.appendingPathComponent(name).path))
    }
    precondition(LocalColors.upstreamPlayer(near:built,applications:[])==nil)
    guard let url=LocalColors.upstreamPlayer(near:built,applications:[installed]) else {exit(3)}
    print("Verified external player, absent player fallback, bundle identity and no bundled engine")
    let app=NSApplication.shared
    app.setActivationPolicy(.accessory)
    let view=WKWebView(frame:CGRect(x:0,y:0,width:352,height:192))
    let checker=Tester()
    LocalColors.enable(view,in:skin)
    view.navigationDelegate=checker
    view.loadFileURL(url,allowingReadAccessTo:url.deletingLastPathComponent())
    DispatchQueue.main.asyncAfter(deadline:.now()+20){print("timeout");exit(4)}
    withExtendedLifetime((checker,view)){app.run()}
  }
}
@MainActor final class Tester:NSObject,WKNavigationDelegate {
 func webView(_ view:WKWebView,didFinish nav:WKNavigation!) {
   let js="""
   (()=>{
     if(!window.tintAvailable)throw Error('tint unavailable');
     const snap=()=>ctx.getImageData(0,0,canvas.width,canvas.height).data;
     function render(siamese){
       preview(siamese,1.4,0,false);
       return snap();
     }
     const black=render(false), original=render(true);
     const colors=[0xF4E0BB,0xDFC2AA,0xB9A38E,0x80695F];
     const counts=colors.map((body,depth)=>{
       window.sealPointDepth=depth;
       const coat=render(true);
       let fur=0,ice=0;
       for(let i=0;i<coat.length;i+=4){
         if(coat[i+3]!==black[i+3])throw Error('Silhouette changed at depth '+depth);
         const rgb=(coat[i]<<16)|(coat[i+1]<<8)|coat[i+2];
         if(rgb===body)fur++;
         if(rgb===0x84D8FA)ice++;
       }
       if(fur<300||ice<12)throw Error(JSON.stringify({depth,fur,ice}));
       if(render(false).some((v,i)=>v!==black[i]))throw Error('Black coat changed');
       return {depth,fur,ice};
     });
     window.sealPointDepth=0;
     if(render(true).some((v,i)=>v!==original[i]))throw Error('Default coat changed');
     document.body.style.background='linear-gradient(135deg,#f5f0e3,#dee6d9)';
     return JSON.stringify(counts);
   })()
   """
   view.evaluateJavaScript(js) { value,error in
     if let error {print(error);exit(5)}
     print(value ?? "no report")
     let config=WKSnapshotConfiguration()
     config.snapshotWidth=NSNumber(value:704)
     view.takeSnapshot(with:config) {img,err in
       guard let img, let raw=img.tiffRepresentation,let png=NSBitmapImageRep(data:raw)?.representation(using:.png,properties:[:]) else {print(err as Any);exit(6)}
       do {try png.write(to:URL(fileURLWithPath:CommandLine.arguments[3]))} catch {print(error);exit(7)}
       exit(0)
     }
   }
 }
}
