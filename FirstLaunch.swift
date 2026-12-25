import AppKit

/// Only the public build uses this panel. A normal offline launch never shows it.
@MainActor
final class FirstLaunch: NSObject {
  private var load: Task<URL, Error>?
  private var cancelled = false

  func resolve(store: PlayerStore = .standard) async -> URL? {
    if let local = store.localPlayer() { return local }
    let panel = progressPanel()
    while !cancelled {
      panel.center()
      panel.makeKeyAndOrderFront(nil)
      NSApp.activate()
      let attempt = Task { try await store.resolve() }
      load = attempt
      let result = await attempt.result
      load = nil
      panel.orderOut(nil)
      if cancelled { return nil }
      switch result {
      case .success(let url):
        return url
      case .failure(let error):
        let note = NSAlert()
        note.messageText = "暂时没能准备好小猫"
        note.informativeText = error.localizedDescription
          + "\n\n可以重试，或将已下载的 Cat Cursor v1.0.2 放到「应用程序」后重试。"
        note.addButton(withTitle: "重试")
        note.addButton(withTitle: "退出")
        guard note.runModal() == .alertFirstButtonReturn else { return nil }
      }
    }
    return nil
  }

  @objc private func cancel() {
    cancelled = true
    load?.cancel()
  }

  private func progressPanel() -> NSPanel {
    let panel = NSPanel(contentRect: NSRect(x: 0, y: 0, width: 412, height: 164),
                        styleMask: [.titled], backing: .buffered, defer: false)
    panel.title = "Cat Cursor Siamese"
    panel.isReleasedWhenClosed = false
    panel.hidesOnDeactivate = false
    let title = NSTextField(labelWithString: "正在准备暹罗猫…")
    title.font = .systemFont(ofSize: 16, weight: .semibold)
    title.frame = NSRect(x: 22, y: 119, width: 364, height: 23)
    let info = NSTextField(wrappingLabelWithString:
      "正在从 GitHub 获取 0xlau 的 Cat Cursor v1.0.2（约 3 MB）。\n校验完成后即可离线使用。")
    info.font = .systemFont(ofSize: 12)
    info.textColor = .secondaryLabelColor
    info.frame = NSRect(x: 22, y: 71, width: 370, height: 40)
    let progress = NSProgressIndicator(frame: NSRect(x: 22, y: 56, width: 368, height: 10))
    progress.style = .bar
    progress.isIndeterminate = true
    progress.startAnimation(nil)
    let cancel = NSButton(title: "取消", target: self, action: #selector(cancel))
    cancel.keyEquivalent = "\u{1b}"
    cancel.frame = NSRect(x: 306, y: 11, width: 92, height: 32)
    for view: NSView in [title, info, progress, cancel] { panel.contentView?.addSubview(view) }
    return panel
  }
}
