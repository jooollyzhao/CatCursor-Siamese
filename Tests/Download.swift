import Foundation

/// The test only mutates its own fresh, temporary cache. It never launches the
/// downloaded app or writes to the user's normal Application Support folder.
@main
struct DownloadCheck {
  static func main() async {
    do { try await test() }
    catch {
      print("Dependency check failed: \(error.localizedDescription) (\(error))")
      exit(1)
    }
  }

  static func test() async throws {
    let root = URL(fileURLWithPath: CommandLine.arguments[1], isDirectory: true)
      .standardizedFileURL.resolvingSymlinksInPath()
      .appendingPathComponent(UUID().uuidString)
    let store = PlayerStore(app: root.appendingPathComponent("Skin.app"),
                            directory: root.appendingPathComponent("cache"), applications: [])
    precondition(store.localPlayer() == nil)
    do {
      _ = try await store.resolve { throw URLError(.notConnectedToInternet) }
      fatalError("Expected an offline error")
    } catch let e as URLError where e.code == .notConnectedToInternet {}
    do {
      _ = try store.install(Data(repeating: 0, count: PlayerStore.size))
      fatalError("Accepted an invalid archive")
    } catch PlayerStore.Failure.invalidArchive {}
    precondition(store.localPlayer() == nil)
    print("PASS missing dependency, offline error and damaged ZIP rejection")

    let archive = try await PlayerStore.fetchRelease()
    let first = try await store.resolve { archive }
    guard first.standardizedFileURL.path.hasPrefix(store.cachedApp.standardizedFileURL.path + "/") else {
      print("Unexpected location: \(first.path) for \(store.cachedApp.path)")
      exit(2)
    }
    print("PASS live GitHub release, archive, upstream signature and pinned resources")
    let second = try await store.resolve { fatalError("Offline launch attempted a download") }
    precondition(first == second)
    let installed = PlayerStore(app: root.appendingPathComponent("Skin.app"),
      directory: root.appendingPathComponent("unused"), applications: [store.directory])
    let reused = try await installed.resolve { fatalError("Local reuse attempted a download") }
    precondition(first == reused)
    print("PASS offline launch and reuse of an existing installation")

    // Simulate a broken cache by moving it aside in this test's private directory.
    let displaced = root.appendingPathComponent("displaced.app")
    try FileManager.default.moveItem(at: store.cachedApp, to: displaced)
    try FileManager.default.createDirectory(at: store.cachedApp, withIntermediateDirectories: false)
    precondition(store.localPlayer() == nil)
    let repaired = try await store.resolve { archive }
    precondition(first == repaired && store.localPlayer() == first)
    let paths = try FileManager.default.contentsOfDirectory(atPath: store.directory.path)
    precondition(!paths.contains { $0.hasPrefix(".download-") })
    print("PASS interrupted cache repair and staging cleanup")
    print(store.directory.path)
  }
}
