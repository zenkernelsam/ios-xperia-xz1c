import AVFoundation
import Flutter
import UIKit

@main
@objc class AppDelegate: FlutterAppDelegate, FlutterImplicitEngineDelegate {

  /// 原生视频图层（替代 WKWebView 的 `<video>`，见文件末尾说明）。
  private var videoOverlay: NativeVideoOverlay?
  private var videoChannel: FlutterMethodChannel?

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
    configureVideoChannel(messenger: engineBridge.applicationRegistrar.messenger())
  }

  /// 原生视频播放通道。
  ///
  /// 播放结束只**上报**给 Dart，不在这里替引擎做决定：游戏的推进要回到
  /// 页面里走引擎自己的 `nextOrder()`，原生侧插手会把引擎状态搞乱。
  private func configureVideoChannel(messenger: FlutterBinaryMessenger) {
    let channel = FlutterMethodChannel(name: "neetandangel/video", binaryMessenger: messenger)
    videoChannel = channel
    videoOverlay = NativeVideoOverlay { [weak self] reason, payload in
      self?.videoChannel?.invokeMethod(
        "onEvent", arguments: ["reason": reason, "payload": payload])
    }
    channel.setMethodCallHandler { [weak self] call, result in
      guard let self, let overlay = self.videoOverlay else {
        result(FlutterError(code: "unavailable", message: "视频层未就绪", details: nil))
        return
      }
      switch call.method {
      case "play":
        let args = call.arguments as? [String: Any] ?? [:]
        result(overlay.play(
          path: args["path"] as? String ?? "",
          volume: args["volume"] as? Double,
          muted: args["muted"] as? Bool ?? false,
          loop: args["loop"] as? Bool ?? false))
      case "stop":
        overlay.stop()
        result(nil)
      case "isPlaying":
        result(overlay.isPlaying)
      default:
        result(FlutterMethodNotImplemented)
      }
    }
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

// MARK: - 原生视频播放

/// 用原生播放器播放游戏的过场视频，替代 WKWebView 的 `<video>`。
///
/// 为什么必须换掉 WKWebView 的 `<video>`（有硬证据，不是猜测）：
/// 在 iOS 上它会把视频渲染成一块**恒定黑框**——同等条件下，页面里存在
/// `<video>` 元素时 `takeSnapshot` 抓到的永远是同一张 218 KB 全黑图，而
/// 不存在时是 4.5~5.2 MB 的真实画面；同时音频照常播放（音频是独立通路）。
/// 轻量手段（`translateZ(0)`、`will-change`、自愈重建媒体管线）均已实测无效。
///
/// 为什么把图层加在 UIKit 视图层级上、而不是用 Flutter 的平台视图：
/// iOS 上多个平台视图叠放时，层级不完全由 Flutter 控制，容易出层级与合成
/// 问题。直接作为子视图加在 Flutter 视图之上，层级最确定。
///
/// 注：这里放在 AppDelegate.swift 内、而不是单独一个文件——新建的 Swift 文件
/// 必须显式加入 Xcode 的编译列表才会生效，而改 project.pbxproj 有风险。
final class NativeVideoOverlay {

  /// 播放结束 / 失败时回调给 Dart。reason 为 `"ended"` 或 `"error"`。
  private let onEvent: (String, [String: Any]) -> Void

  private let container = VideoContainerView()
  private var player: AVPlayer?
  private var endObserver: NSObjectProtocol?
  private var failObserver: NSObjectProtocol?
  private weak var hostView: UIView?

  init(onEvent: @escaping (String, [String: Any]) -> Void) {
    self.onEvent = onEvent
    container.backgroundColor = .black
    // 关键：不拦截触摸，让点击透给下面的 WebView——
    // 引擎的 `<movie skip=true>` 靠页面上的点击来跳过视频。
    container.isUserInteractionEnabled = false
    container.isHidden = true
  }

  /// 开始播放。[path] 为绝对路径（Dart 侧已解析好资源根与扩展名）。
  func play(path: String, volume: Double?, muted: Bool, loop: Bool) -> [String: Any] {
    stop()

    guard FileManager.default.fileExists(atPath: path) else {
      return ["ok": false, "error": "文件不存在：\(path)"]
    }
    guard attachIfNeeded() != nil else {
      return ["ok": false, "error": "找不到可挂载的宿主视图"]
    }

    let item = AVPlayerItem(url: URL(fileURLWithPath: path))
    let avPlayer = AVPlayer(playerItem: item)
    avPlayer.isMuted = muted
    if let raw = volume {
      avPlayer.volume = Float(max(0.0, min(1.0, raw)))
    }

    let layer = AVPlayerLayer(player: avPlayer)
    // 16:9 居中留黑边。容器是安全区，而游戏画面也正好是安全区里居中的
    // 16:9，所以两边对得上，不会出现错位。
    layer.videoGravity = .resizeAspect
    layer.frame = container.bounds
    container.layer.addSublayer(layer)
    container.playerLayer = layer
    container.layer.setNeedsLayout()
    container.isHidden = false
    player = avPlayer

    endObserver = NotificationCenter.default.addObserver(
      forName: .AVPlayerItemDidPlayToEndTime, object: item, queue: .main
    ) { [weak self] _ in
      guard let self else { return }
      if loop {
        self.player?.seek(to: .zero)
        self.player?.play()
        return
      }
      // 只上报，不在原生侧替引擎做决定。
      self.onEvent("ended", ["path": path])
    }

    failObserver = NotificationCenter.default.addObserver(
      forName: .AVPlayerItemFailedToPlayToEndTime, object: item, queue: .main
    ) { [weak self] note in
      let error = note.userInfo?[AVPlayerItemFailedToPlayToEndTimeErrorKey] as? Error
      self?.onEvent("error", [
        "path": path,
        "error": error?.localizedDescription ?? "unknown",
      ])
    }

    avPlayer.play()
    return ["ok": true]
  }

  /// 停止并清理。可重复调用。
  func stop() {
    if let observer = endObserver {
      NotificationCenter.default.removeObserver(observer)
    }
    if let observer = failObserver {
      NotificationCenter.default.removeObserver(observer)
    }
    endObserver = nil
    failObserver = nil
    player?.pause()
    container.playerLayer?.removeFromSuperlayer()
    container.playerLayer = nil
    player = nil
    container.isHidden = true
  }

  /// 当前是否正在播放。
  var isPlaying: Bool {
    guard let player else { return false }
    return player.rate != 0 && !container.isHidden
  }

  // MARK: - 挂载

  private func attachIfNeeded() -> UIView? {
    if let host = hostView, container.superview === host {
      return host
    }
    guard let host = Self.keyHostView() else { return nil }

    container.removeFromSuperview()
    host.addSubview(container)
    host.bringSubviewToFront(container)
    container.translatesAutoresizingMaskIntoConstraints = false
    // 对齐安全区：游戏画面在 Flutter 侧也是限制在安全区里的，这样两边一致。
    NSLayoutConstraint.activate([
      container.leadingAnchor.constraint(equalTo: host.safeAreaLayoutGuide.leadingAnchor),
      container.trailingAnchor.constraint(equalTo: host.safeAreaLayoutGuide.trailingAnchor),
      container.topAnchor.constraint(equalTo: host.safeAreaLayoutGuide.topAnchor),
      container.bottomAnchor.constraint(equalTo: host.safeAreaLayoutGuide.bottomAnchor),
    ])
    hostView = host
    return host
  }

  /// 找当前 key window 的根视图。
  ///
  /// 不用 AppDelegate 的 window：本工程用的是隐式引擎模板，拿 key window
  /// 更稳，也顺便兼容 LiveContainer 这种把客 App 当库加载的宿主环境。
  private static func keyHostView() -> UIView? {
    for case let scene as UIWindowScene in UIApplication.shared.connectedScenes {
      let windows = scene.windows
      if let key = windows.first(where: { $0.isKeyWindow }) {
        return key.rootViewController?.view ?? key
      }
      if let first = windows.first {
        return first.rootViewController?.view ?? first
      }
    }
    return nil
  }
}

/// 一个会在布局时同步子图层尺寸的容器。
///
/// 为什么需要它：AVPlayerLayer 不受自动布局驱动，容器尺寸变化（旋转、
/// 安全区变化）时必须手动同步，否则视频会错位或留出不正确的黑边。
private final class VideoContainerView: UIView {
  var playerLayer: CALayer?

  override func layoutSubviews() {
    super.layoutSubviews()
    playerLayer?.frame = bounds
  }
}
