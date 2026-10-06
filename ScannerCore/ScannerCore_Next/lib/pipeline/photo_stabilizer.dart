// photo_stabilizer.dart — SPPhotoStabilizationManager 等效
// CMMotionManager 加速度+陀螺仪 → 稳定判定:
//   averageDistance = |accel − g| 近期均值  (maxAverageDistance = 0.03)
//   angularRate     = 陀螺角速度幅值         (maxRotationRate   = 0.01)
//   双条件满足 → stabilizationCounter++; ≥2 连稳 → stable
//   start 后 >5s 未稳 → 阈值 ×3 放宽 (timeout fallback)
import 'dart:async';
import 'dart:math' as math;

import 'package:sensors_plus/sensors_plus.dart';

class PhotoStabilizer {
  PhotoStabilizer({this.onStable});
  final void Function()? onStable;

  static const _maxAvgDist = 0.03;
  static const _maxRotRate = 0.01;
  static const _histCap = 3;      // accelerationHistory capacity
  static const _needCount = 2;    // stabilizationCounter ≥ 2 → fire
  static const _relaxAfter = 5.0; // 秒

  final _accels = <double>[]; // |a| 幅值历史
  final _grav = <double>[0, -9.81, 0]; // 重力向量 (设备朝向判定)
  double _rotRate = 0;
  int _counter = 0;
  DateTime _start = DateTime.now();
  StreamSubscription? _aSub, _gSub;
  bool _running = false;

  /// SPCameraDeviceOrientationTracker: 重力主轴 → 设备旋转角
  /// (0=竖屏 90=左横屏 180=倒置 270=右横屏)
  int get deviceRotation {
    final x = _grav[0].abs(), y = _grav[1].abs(), z = _grav[2].abs();
    if (z > x && z > y) return 0; // 平放桌面 — 默认竖屏语义
    if (y >= x) return _grav[1] < 0 ? 0 : 180;
    return _grav[0] > 0 ? 90 : 270;
  }

  bool get isStable =>
      _counter >= _needCount ||
      // 超时放宽期内若曾达标也算 stable
      _stableLatched;
  bool _stableLatched = false;

  double get _avgDist {
    if (_accels.isEmpty) return double.infinity;
    final mean = _accels.fold(0.0, (s, a) => s + a) / _accels.length;
    return _accels.fold(0.0, (s, a) => s + (a - mean).abs()) / _accels.length;
  }

  void start() {
    if (_running) return;
    _running = true;
    _counter = 0;
    _stableLatched = false;
    _start = DateTime.now();
    _aSub = accelerometerEventStream().listen((e) {
      feedAccel(e.x, e.y, e.z);
    }, onError: (_) {});
    _gSub = gyroscopeEventStream().listen((e) {
      feedGyro(e.x, e.y, e.z);
    }, onError: (_) {});
  }

  /// 传感样本注入 (测试可用; 流回调同一路径)
  void feedAccel(double x, double y, double z) {
    // accelerometer 含重力分量 — 幅值入稳像历史, 向量入朝向判定
    _accels.add(math.sqrt(x * x + y * y + z * z));
    if (_accels.length > _histCap) _accels.removeAt(0);
    _grav[0] = x;
    _grav[1] = y;
    _grav[2] = z;
    _check();
  }

  void feedGyro(double x, double y, double z) {
    _rotRate = math.sqrt(x * x + y * y + z * z);
    _check();
  }

  void _check() {
    var maxD = _maxAvgDist, maxR = _maxRotRate;
    if (DateTime.now().difference(_start).inMilliseconds >
        _relaxAfter * 1000) {
      maxD *= 3; // timeout fallback: 阈值 ×3
      maxR *= 3;
    }
    if (_rotRate < maxR && _avgDist < maxD) {
      _counter++;
      if (_counter >= _needCount && !_stableLatched) {
        _stableLatched = true;
        onStable?.call();
      }
    } else {
      _counter = 0;
    }
  }

  void stop() {
    _running = false;
    _aSub?.cancel();
    _gSub?.cancel();
    _aSub = _gSub = null;
  }
}
