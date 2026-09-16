import AVFoundation
import Flutter
import UIKit

@main
@objc class AppDelegate: FlutterAppDelegate, FlutterImplicitEngineDelegate {
  override func application(
    _ application: UIApplication,
    didFinishLaunchingWithOptions launchOptions: [UIApplication.LaunchOptionsKey: Any]?
  ) -> Bool {
    configureAudioSession()
    return super.application(application, didFinishLaunchingWithOptions: launchOptions)
  }

  func didInitializeImplicitFlutterEngine(_ engineBridge: FlutterImplicitEngineBridge) {
    GeneratedPluginRegistrant.register(with: engineBridge.pluginRegistry)
    configureBundlePathChannel(messenger: engineBridge.applicationRegistrar.messenger())
  }

  /// 向上层提供「本 App 所在的 bundle 路径」。
  ///
  /// 为什么不直接用 Dart 侧的 `Platform.resolvedExecutable`：
  /// LiveContainer 是把客体 App 当作库加载进**宿主进程**里运行的，进程的
  /// 可执行文件始终是宿主自己的。于是 `Platform.resolvedExecutable` 有可能
  /// 指向 LiveContainer 而非本 App，拼出来的 `Runner.app/game` 自然不存在。
  /// 而 `Bundle.main` 是 LiveContainer 按 guest 做过虚拟化的那个，以它为准
  /// 才能在 SideStore + LiveContainer 环境下正确定位内置资源。
  private func configureBundlePathChannel(messenger: FlutterBinaryMessenger) {
    let channel = FlutterMethodChannel(
      name: "neetandangel/bundle",
      binaryMessenger: messenger
    )
    channel.setMethodCallHandler { call, result in
      switch call.method {
      case "bundlePath":
        result(Bundle.main.bundlePath)
      case "appVersion":
        // 让日志与设置面板能自报“这是哪一次构建”。
        // 没有它就无法判断一份日志来自修复前还是修复后——现场已经因这个
        // 缺口白白多跑了一轮（拿到日志却无法定性）。
        let short = Bundle.main.infoDictionary?["CFBundleShortVersionString"] as? String ?? "?"
        let build = Bundle.main.infoDictionary?["CFBundleVersion"] as? String ?? "?"
        // build 与版本号通常一致（打包脚本会把两者写成同一个值），
        // 一致时就只报一个，避免界面出现“1.0.1 (build 1.0.1)”这种冗余。
        result(short == build ? short : "\(short) (build \(build))")
      case "memory":
        // 报告本进程的内存占用。
        // 为什么需要：JS 侧拿不到任何内存数字，而“整块 WebView 变黑、
        // 但音频与 JS 照常”很像平台视图/合成图面被内存压力回收——
        // 把数字放进日志才能验证这个猜测，否则只能靠猜。
        var info = task_vm_info_data_t()
        var count = mach_msg_type_number_t(
          MemoryLayout<task_vm_info_data_t>.size / MemoryLayout<integer_t>.size)
        let kr = withUnsafeMutablePointer(to: &info) { pointer -> kern_return_t in
          pointer.withMemoryRebound(to: integer_t.self, capacity: Int(count)) { rebound in
            task_info(mach_task_self_, task_flavor_t(TASK_VM_INFO), rebound, &count)
          }
        }
        result(kr == KERN_SUCCESS
          ? String(format: "%.0f MB", Double(info.phys_footprint) / 1048576.0)
          : "查询失败(\(kr))")
      default:
        result(FlutterMethodNotImplemented)
      }
    }
  }

  /// 把音频会话类别设为 `.playback`。
  ///
  /// 为什么必须在启动时就设（交接文档未覆盖，但真机上会直接翻车）：
  /// iOS 的默认类别 `.soloAmbient` 会遵循侧边静音拨杆——拨杆一开，WKWebView
  /// 里的 BGM、角色语音、过场视频声音**全部静音**，而控制台不会有任何报错，
  /// 极容易被误判成「转码失败」或「MIME 不对」。`.playback` 明确声明这是
  /// 内容型播放，从而忽略静音拨杆。这对一个靠语音驱动的 galgame 是必需项。
  ///
  /// 这里只设置类别、不主动 activate：类别决定行为，激活由 iOS 在首次
  /// 播放时自动完成，避免启动瞬间打断用户正在听的其它音频。
  private func configureAudioSession() {
    do {
      try AVAudioSession.sharedInstance().setCategory(.playback, mode: .default)
    } catch {
      // 配置失败不应阻断启动；最坏情况只是受静音拨杆影响。
      NSLog("[NeetAndAngel] AVAudioSession 配置失败: \(error.localizedDescription)")
    }
  }
}
