// WitchOnTheHolyNight iOS · App 启动期原生配置
//
// 作者：Qoder（AI 协作），需求方：ciscohe
// 变更：初版 —— 只做三件真机上必须做的事，其余交给 Flutter 侧。
//
// 1) 音频会话改成 .playback
//    Flutter/AVAudioSession 默认类别会**遵循侧边静音拨杆**：拨杆一开，游戏
//    全部无声且**没有任何报错**（NeetAndAngel 上实测踩到的坑）。VN 全靠语音与
//    BGM，所以这里显式设为 .playback 并激活。
//
// 2) 未捕获异常写进同一份日志文件
//    引擎是 C++，抛到 ObjC/Swift 层的异常会让 App 直接退到桌面 —— 用户在
//    LiveContainer 里只能看到「闪退」，什么线索都没有。这里把异常与调用栈
//    追加进 Documents/WitchOnTheHolyNight-debug.log，和 Dart 侧日志同一个文件，
//    排障时只看一处。
//    注意：这只是 NSException 级（可用于定位 ObjC/Swift 异常与部分 C++ 异常
//    转换来的错误）。SIGSEGV/SIGABRT 这类信号崩溃不会走这里 —— 那需要信号
//    处理（异步信号安全限制多），本项目暂不做，避免引入新的不稳定因素。
//
// 3) 明确不碰的东西（LiveContainer 的硬约束，来自 SchoolBox 的实测经验）
//    · **不使用任何依赖「进程身份」的 API**（如判断 CommandLine.arguments /
//      ProcessInfo.processName）。LiveContainer 让 guest 跑在宿主进程里，
//      这些判断会得到宿主的值；而按宿主身份去创建 background URLSession
//      这类对象会直接抛 ObjC 异常、干掉宿主进程。
//    · **不使用后台 URLSession / App 扩展 / 远程推送**（本工程都不需要）。
//    · 引擎用到的动态库一律静态链接进主二进制（见 tools/build_engine.sh），
//      因为 guest 侧的 dlopen 受限。

import Flutter
import UIKit
import AVFoundation

@main
@objc class AppDelegate: FlutterAppDelegate, FlutterImplicitEngineDelegate {
  override func application(
    _ application: UIApplication,
    didFinishLaunchingWithOptions launchOptions: [UIApplication.LaunchOptionsKey: Any]?
  ) -> Bool {
    installCrashLogger()
    configureAudioSession()
    return super.application(application, didFinishLaunchingWithOptions: launchOptions)
  }

  func didInitializeImplicitFlutterEngine(_ engineBridge: FlutterImplicitEngineBridge) {
    GeneratedPluginRegistrant.register(with: engineBridge.pluginRegistry)
  }

  // MARK: - 音频

  private func configureAudioSession() {
    do {
      let session = AVAudioSession.sharedInstance()
      // .playback：不受静音拨杆影响；.mixWithOthers 不设置，
      // 我们希望独占（进游戏即静音其它 App 的音频，符合 VN 体验）
      try session.setCategory(.playback, mode: .default, options: [])
      try session.setActive(true)
      appendCrashLog("AUDIO category=playback 已激活\n")
    } catch {
      // 失败不致命：只是可能受静音拨杆影响，记下来便于排查「没声音」
      appendCrashLog("AUDIO 会话配置失败：\(error)\n")
    }
  }

  // MARK: - 崩溃日志

  private func installCrashLogger() {
    NSSetUncaughtExceptionHandler { exception in
      let reason = exception.reason ?? "(无 reason)"
      let stack = exception.callStackSymbols.joined(separator: "\n")
      let text = """
      [native] UNCAUGHT \(exception.name.rawValue)
            | reason: \(reason)
            | \(stack)

      """
      AppDelegate.appendCrashLog(text)
    }
  }

  /// 追加到与 Dart 侧同一个日志文件（Documents/WitchOnTheHolyNight-debug.log）。
  ///
  /// 为什么用 FileHandle 追加而不是 `String(contentsOf:).write`：
  /// Flutter 侧在同一个进程里持续写这个文件，读-改-写会互相截断。
  nonisolated private static func appendCrashLog(_ text: String) {
    guard let documents = FileManager.default
      .urls(for: .documentDirectory, in: .userDomainMask).first else { return }
    let url = documents.appendingPathComponent("WitchOnTheHolyNight-debug.log")
    if !FileManager.default.fileExists(atPath: url.path) {
      FileManager.default.createFile(atPath: url.path, contents: nil)
    }
    guard let handle = try? FileHandle(forWritingTo: url) else { return }
    defer { try? handle.close() }
    _ = try? handle.seekToEnd()
    if let data = text.data(using: .utf8) {
      try? handle.write(contentsOf: data)
    }
  }

  nonisolated private func appendCrashLog(_ text: String) {
    AppDelegate.appendCrashLog(text)
  }
}
