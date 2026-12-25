import AppKit

/// The public skin reads a compatible, user-installed Cat Cursor in place.
/// Only six pinned, read-only resources are required. No code is downloaded.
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
    guard player != nil else {
      return explain("需要 Cat Cursor v1.0.2",
        "请把 0xlau 的 Cat Cursor.app 放到「应用程序」或与暹罗皮肤同一目录，保留原文件名，然后重新打开皮肤。")
    }
    let active = NSRunningApplication.runningApplications(withBundleIdentifier: catID)
    guard !active.contains(where: { !$0.isTerminated }) else {
      return explain("请先退出 Cat Cursor", "在菜单栏点猫头，选择「退出」，再打开暹罗皮肤。")
    }
    return true
  }
}
