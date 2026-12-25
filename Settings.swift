import SwiftUI
import WebKit

enum CatPrefs {
  static let coat = "cat.localSealPoint"
  static let size = "cat.size"
  static let gap = "cat.gap"
  static let speed = "cat.maxFollowSpeed"
  static let hideCursor = "cat.hideCursor"
}

struct CatSettings: View {
  @AppStorage(CatPrefs.coat) private var orange = true
  @AppStorage(CatPrefs.size) private var size = 100.0
  @AppStorage(CatPrefs.gap) private var gap = 0.0
  @AppStorage(CatPrefs.speed) private var speed = 2000.0
  @AppStorage(CatPrefs.hideCursor) private var hideCursor = false

  var body: some View {
    VStack(spacing: 20) {
      CatPreview(orange: orange, size: size, gap: gap, hideCursor: hideCursor)
        .frame(height: 192)
        .allowsHitTesting(false)
        .background(
          LinearGradient(
            colors: [
              Color(red: 0.96, green: 0.94, blue: 0.89), Color(red: 0.87, green: 0.90, blue: 0.85),
            ], startPoint: .topLeading, endPoint: .bottomTrailing)
        )
        .clipShape(.rect(cornerRadius: 16))
        .accessibilityLabel("Cat and pointer preview")
        .overlay(alignment: .topTrailing) {
          HStack(spacing: 10) {
            avatar(false)
            avatar(true)
          }
          .padding(14)
          .accessibilityElement(children: .contain)
          .accessibilityLabel("Choose a cat")
        }
      Grid(alignment: .leading, horizontalSpacing: 22, verticalSpacing: 16) {
        row(String(localized: "Cat size"), value: $size, range: 50...150)
        row(String(localized: "Pointer gap"), value: $gap, range: 0...60)
        row(String(localized: "Max follow speed"), value: $speed, range: CatFollower.speeds)
          .help(
            "Slide left to let your cat chase the pointer. Slide all the way right for instant tracking."
          )
      }
      Divider()
      HStack {
        Text("Hide system pointer")
        Spacer()
        Toggle("Hide system pointer", isOn: $hideCursor).labelsHidden().toggleStyle(.switch)
      }
    }.padding(22).frame(width: 440)
  }

  private func avatar(_ isOrange: Bool) -> some View {
    let selected = orange == isOrange
    let name = isOrange ? "暹罗" : "黑猫"
    return Button { orange=isOrange } label: {
      Text(name).font(.system(size:13,weight:.semibold))
        .foregroundStyle(isOrange ? Color(red:0.22,green:0.15,blue:0.14) : .white)
        .frame(width:52,height:32)
        .background(isOrange ? Color(red:0.96,green:0.88,blue:0.73) : Color.black)
        .clipShape(Capsule())
        .overlay { Capsule().stroke(selected ? Color(red:0.9,green:0.62,blue:0.1):.white.opacity(0.65),lineWidth:selected ? 2.5:1) }
    }.buttonStyle(.plain).accessibilityLabel(name).accessibilityAddTraits(selected ? .isSelected:[])
  }

  private func row(_ name: String, value: Binding<Double>, range: ClosedRange<Double>) -> some View
  {
    GridRow {
      Text(name)
      Slider(value: value, in: range) { Text(name) }.labelsHidden()
    }
  }
}

private struct CatPreview: NSViewRepresentable {
  let orange: Bool
  let size: Double
  let gap: Double
  let hideCursor: Bool
  func makeCoordinator() -> Bridge { Bridge() }
  func makeNSView(context: Context) -> WKWebView {
    let web = WKWebView()
    web.setValue(false, forKey: "drawsBackground")
    LocalColors.enable(web)
    web.navigationDelegate = context.coordinator
    if let url = LocalColors.player {
      web.loadFileURL(url, allowingReadAccessTo: url.deletingLastPathComponent())
    }
    return web
  }
  func updateNSView(_ web: WKWebView, context: Context) {
    let bridge = context.coordinator
    bridge.js = "preview(\(orange),\(size/100),\(gap),\(hideCursor))"
    if bridge.ready { web.evaluateJavaScript(bridge.js) }
  }
  final class Bridge: NSObject, WKNavigationDelegate {
    var ready = false, js = ""
    func webView(_ webView: WKWebView, didFinish navigation: WKNavigation!) {
      ready = true
      webView.evaluateJavaScript(js)
    }
  }
}
