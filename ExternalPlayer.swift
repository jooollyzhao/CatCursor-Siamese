import AppKit

/// Reuse a compatible installation without modifying or launching it.
extension LocalColors {
  static func upstreamPlayer(near app: URL, applications: [URL]? = nil) -> URL? {
    let roots = [app.deletingLastPathComponent()] + (applications ?? [
      URL(fileURLWithPath: "/Applications", isDirectory: true),
      FileManager.default.homeDirectoryForCurrentUser.appendingPathComponent("Applications")
    ])
    for root in roots {
      let url = root.appendingPathComponent("Cat Cursor.app", isDirectory: true)
      guard let upstream = Bundle(url: url), upstream.bundleIdentifier == catID,
            let page = findPlayer(in: upstream) else { continue }
      return page
    }
    return nil
  }

  @MainActor static func checkPublicBuild() -> Bool {
    func explain(_ title: String, _ detail: String) -> Bool {
      let alert = NSAlert()
      alert.messageText = title
      alert.informativeText = detail
      alert.runModal()
      return false
    }
    guard Bundle.main.url(forResource: "Coat", withExtension: "js") != nil else {
      return explain("暹罗皮肤文件不完整", "请重新下载并解压暹罗皮肤。")
    }
    let active = NSRunningApplication.runningApplications(withBundleIdentifier: catID)
    guard !active.contains(where: { !$0.isTerminated }) else {
      return explain("请先退出 Cat Cursor", "在菜单栏点猫头，选择「退出」，再打开暹罗皮肤。")
    }
    return true
  }
}
