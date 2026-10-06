// capture_prefs.dart — 取景会话默认值持久化 (原版 SPCaptureViewController.sessionDefaults)
// 跨启动保留: 色彩模式 / 闪光灯 / AUTO 开关 / 网格 — 原版在重新进入取景屏时恢复
import 'package:camera/camera.dart';
import 'package:shared_preferences/shared_preferences.dart';

class CapturePrefs {
  static const _kAlgo = 'cap.algo';
  static const _kColor = 'cap.colorMode';
  static const _kFlash = 'cap.flash';
  static const _kGrid = 'cap.grid';
  static const _kAuto = 'cap.auto';

  int algo = 2;
  int colorMode = 2;
  FlashMode flash = FlashMode.off;
  bool grid = false;
  bool auto = true;

  static Future<CapturePrefs> load() async {
    final p = CapturePrefs();
    try {
      final s = await SharedPreferences.getInstance();
      p.algo = s.getInt(_kAlgo) ?? 2;
      p.colorMode = s.getInt(_kColor) ?? 2;
      p.flash = FlashMode.values[s.getInt(_kFlash) ?? 0];
      p.grid = s.getBool(_kGrid) ?? false;
      p.auto = s.getBool(_kAuto) ?? true;
    } catch (_) {}
    return p;
  }

  void save() {
    SharedPreferences.getInstance().then((s) {
      s.setInt(_kAlgo, algo);
      s.setInt(_kColor, colorMode);
      s.setInt(_kFlash, flash.index);
      s.setBool(_kGrid, grid);
      s.setBool(_kAuto, auto);
    }).onError((e, s) {});
  }
}
