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
     preview(false,1.4,0,false);
     const black=snap();
     preview(true,1.4,0,false);
     const coat=snap();
     let cream=0, ice=0, mismatched=0;
     for(let i=0;i<coat.length;i+=4){
       if(black[i+3]!==coat[i+3])mismatched++;
       if(coat[i]>220&&coat[i+1]>200&&coat[i+2]<204&&coat[i+3]>240)cream++;
       if(coat[i]<170&&coat[i+1]>177&&coat[i+2]>220&&coat[i+3]>180)ice++;
     }
     if(cream<300||ice<12||mismatched>0)throw Error(JSON.stringify({cream,ice,mismatched}));
     document.body.style.background='linear-gradient(135deg,#f5f0e3,#dee6d9)';
     return JSON.stringify({cream,ice,mismatched});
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
