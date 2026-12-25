import CryptoKit
import Foundation

/// A single immutable upstream release. Never fetch a floating "latest" build.
/// Keep the complete original app (including notices and signature) private to
/// this user. Only load the six pinned WebKit resources, never its executable.
struct PlayerStore: Sendable {
  static let release = URL(string:
    "https://github.com/0xlau/CatCursor/releases/download/v1.0.2/CatCursor-macOS-universal.zip")!
  static let size = 2_999_087
  static let digest = "745a2b05f890f6485e5ff81a847e73c894a3344e51643e3e9699699b64ce2411"
  static let standard = PlayerStore(
    app: Bundle.main.bundleURL,
    directory: URL.applicationSupportDirectory
      .appendingPathComponent("io.github.jooollyzhao.CatCursorSiamese/Upstream/v1.0.2"))

  let app: URL
  let directory: URL
  var applications: [URL]? = nil
  var cachedApp: URL { directory.appendingPathComponent("Cat Cursor.app") }

  enum Failure: LocalizedError {
    case unavailable, invalidArchive, extraction, signature, resources
    var errorDescription: String? {
      switch self {
      case .unavailable: "未能从 GitHub 获取 Cat Cursor v1.0.2，请检查网络。"
      case .invalidArchive: "下载包的大小或 SHA-256 与上游发布记录不符，已停止安装。"
      case .extraction: "无法解压下载包，请检查剩余磁盘空间。"
      case .signature: "原版应用的签名校验未通过，已停止安装。"
      case .resources: "原版资源校验未通过，已停止加载。"
      }
    }
  }

  func localPlayer() -> URL? {
    LocalColors.upstreamPlayer(near: app, applications: applications) ?? Self.checkedPage(in: cachedApp)
  }

  private static func checkedPage(in url: URL) -> URL? {
    guard let bundle = Bundle(url: url), bundle.bundleIdentifier == catID else { return nil }
    return LocalColors.findPlayer(in: bundle)
  }

  /// Check disk first on every attempt, including after an offline retry.
  func resolve(fetch: @Sendable () async throws -> Data = PlayerStore.fetchRelease) async throws -> URL {
    try Task.checkCancellation()
    if let url = localPlayer() { return url }
    let data = try await fetch()
    try Task.checkCancellation()
    return try install(data)
  }

  static func fetchRelease() async throws -> Data {
    let config = URLSessionConfiguration.ephemeral
    config.timeoutIntervalForRequest = 30
    config.timeoutIntervalForResource = 120
    config.httpShouldSetCookies = false
    config.urlCredentialStorage = nil
    config.urlCache = nil
    let session = URLSession(configuration: config)
    defer { session.invalidateAndCancel() }
    var request = URLRequest(url: release)
    request.setValue("CatCursor-Siamese/1.1", forHTTPHeaderField: "User-Agent")
    let (file, response) = try await session.download(for: request, delegate: ReleaseDownload())
    defer { try? FileManager.default.removeItem(at: file) }
    guard let http = response as? HTTPURLResponse, http.statusCode == 200,
          ReleaseDownload.permits(http.url) else { throw Failure.unavailable }
    guard try file.resourceValues(forKeys: [.fileSizeKey]).fileSize == size else {
      throw Failure.invalidArchive
    }
    return try Data(contentsOf: file)
  }

  func install(_ data: Data) throws -> URL {
    guard data.count == Self.size,
          SHA256.hash(data: data).map({ String(format: "%02x", $0) }).joined() == Self.digest
    else { throw Failure.invalidArchive }

    let fm = FileManager.default
    let stage = directory.appendingPathComponent(".download-" + UUID().uuidString)
    try fm.createDirectory(at: stage, withIntermediateDirectories: true,
                           attributes: [.posixPermissions: 0o700])
    defer { try? fm.removeItem(at: stage) }
    let archive = stage.appendingPathComponent("release.zip")
    try data.write(to: archive, options: .withoutOverwriting)
    let unpacked = stage.appendingPathComponent("unpacked")
    try run("/usr/bin/ditto", ["-x", "-k", archive.path, unpacked.path], .extraction)
    try Task.checkCancellation()
    let candidate = unpacked.appendingPathComponent("Cat Cursor.app")
    try run("/usr/bin/codesign", ["--verify", "--strict", "--deep",
      "-R=anchor apple generic and certificate leaf[subject.OU] = \"ZK7D6M3F8L\"",
      candidate.path], .signature)
    guard Self.checkedPage(in: candidate) != nil else { throw Failure.resources }
    try Task.checkCancellation()

    // Never replace a user installation. Only swap our own versioned cache
    // after the complete download, signature and six resources have passed.
    if let current = Self.checkedPage(in: cachedApp) { return current }
    if fm.fileExists(atPath: cachedApp.path) {
      _ = try fm.replaceItemAt(cachedApp, withItemAt: candidate, options: .usingNewMetadataOnly)
    } else {
      try fm.moveItem(at: candidate, to: cachedApp)
    }
    guard let page = Self.checkedPage(in: cachedApp) else { throw Failure.resources }
    return page
  }

  private func run(_ path: String, _ arguments: [String], _ failure: Failure) throws {
    let process = Process()
    process.executableURL = URL(fileURLWithPath: path)
    process.arguments = arguments
    try process.run()
    process.waitUntilExit()
    guard process.terminationStatus == 0 else { throw failure }
  }
}

private final class ReleaseDownload: NSObject, URLSessionDownloadDelegate {
  static func permits(_ url: URL?) -> Bool {
    guard let url, url.scheme == "https", let host = url.host?.lowercased(),
          url.port == nil || url.port == 443 else { return false }
    return host == "github.com" || host.hasSuffix(".githubusercontent.com")
  }

  func urlSession(_ session: URLSession, task: URLSessionTask,
                  willPerformHTTPRedirection response: HTTPURLResponse, newRequest request: URLRequest,
                  completionHandler: @escaping @Sendable (URLRequest?) -> Void) {
    completionHandler(Self.permits(request.url) ? request : nil)
  }

  func urlSession(_ session: URLSession, downloadTask: URLSessionDownloadTask,
                  didWriteData bytesWritten: Int64, totalBytesWritten: Int64,
                  totalBytesExpectedToWrite: Int64) {
    if totalBytesWritten > PlayerStore.size { downloadTask.cancel() }
  }

  func urlSession(_ session: URLSession, downloadTask: URLSessionDownloadTask,
                  didFinishDownloadingTo location: URL) {}
}
