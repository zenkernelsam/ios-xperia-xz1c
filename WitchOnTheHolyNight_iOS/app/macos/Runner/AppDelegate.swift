import Cocoa
import FlutterMacOS

@main
class AppDelegate: FlutterAppDelegate {
  override func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool {
    return true
  }

  override func applicationSupportsSecureRestorableState(_ app: NSApplication) -> Bool {
    return true
  }

  // [0026] 不能走默认 terminate → exit()：静态析构会碾过仍存活的
  // 引擎线程（mutex 已析构 → system_error → terminate → abort →
  // 信号 handler 递归 → 进程死循环关不掉）。先 terminateLater 挂起，
  // 请 Dart 跑完 stop() 后由引擎侧 engineForceExit(_exit) 自杀；
  // Dart 若 6 秒没响应（比如已经卡死），同样 _exit——无论如何死得掉。
  private var shutdownRequested = false

  override func applicationShouldTerminate(_ sender: NSApplication) -> NSApplication.TerminateReply {
    if shutdownRequested {
      // 二次进入（理论上不会发生）：直接内核退出，绝不重复等。
      _exit(0)
    }
    shutdownRequested = true

    // 兜底：6 秒后无论 Dart 到哪一步都强杀自己。
    DispatchQueue.global().asyncAfter(deadline: .now() + 6) {
      _exit(0)
    }

    if let controller = NSApp.mainWindow?.contentViewController as? FlutterViewController {
      let channel = FlutterMethodChannel(
        name: "flutter_engine_bridge",
        binaryMessenger: controller.engine.binaryMessenger)
      channel.invokeMethod("requestShutdown", arguments: nil)
    } else {
      // 找不到 Flutter 端（引擎没起来过/已销毁）：马上死。
      _exit(0)
    }
    return .terminateLater
  }
}
