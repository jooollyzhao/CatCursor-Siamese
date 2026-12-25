import AppKit
import WebKit
import CryptoKit
let expected = [
    "overlay.html":"556252963abf3ed856a499db1713ace97cdfb7eddb203dcc019357b5e2a46a60",
    "overlay.js":"13bef3a9f03ab924888d996c545e71ce0de8d4b4d873c94311ff7038571a7a15",
    "pose.js":"b35483182ee0a7500bf462888e14556e0f85d6e15a67f2ad2fe0cff1f92a3e16",
    "controller.js":"dff62415fcf5d8f77ba4bd86464c788e30c05db878eef38b3d1f05e8a6b11913",
    "clips.js":"208c51736ae9303e02af87f71cc29fed84919aa267948ff2c815f737facf12df",
    "rig.js":"3ea20b645a5160c0added80770321eb2b2909258c08804394f2b21a07ef77931"
]
let catID="io.github.0xlau.CatCursor"

enum LocalColors {
  static func findPlayer(in bundle: Bundle) -> URL? {
    guard let folder = bundle.resourceURL else { return nil }
    for (name, digest) in expected {
      guard let data = try? Data(contentsOf: folder.appendingPathComponent(name)),
            SHA256.hash(data: data).map({ String(format: "%02x", $0) }).joined() == digest
      else { return nil }
    }
    return folder.appendingPathComponent("overlay.html")
  }
  #if EXTERNAL_PLAYER
  static let player = upstreamPlayer(near: Bundle.main.bundleURL)
  #else
  static let player = findPlayer(in: .main)
  #endif

  @MainActor static func enable(_ view: WKWebView, in bundle: Bundle = .main) {
    guard let scriptURL = bundle.url(forResource: "Coat", withExtension: "js"),
          let script = try? String(contentsOf: scriptURL, encoding: .utf8) else { return }
    let tint = WKUserScript(source: script, injectionTime: .atDocumentEnd, forMainFrameOnly: true)
    view.configuration.userContentController.addUserScript(tint)
  }

  @MainActor static func canStart() -> Bool {
    #if EXTERNAL_PLAYER
    guard checkPublicBuild() else { return false }
    #endif
    guard player != nil, Bundle.main.url(forResource: "Coat", withExtension: "js") != nil else {
      let note = NSAlert()
      note.messageText = "Cat Cursor 的本地资源不完整"
      note.informativeText = "请恢复完整的暹罗版应用。"
      note.runModal()
      return false
    }
    let ownID = Bundle.main.bundleIdentifier ?? catID
    return !NSRunningApplication.runningApplications(withBundleIdentifier: ownID).contains {
      $0.processIdentifier != ProcessInfo.processInfo.processIdentifier && !$0.isTerminated
    }
  }
}
