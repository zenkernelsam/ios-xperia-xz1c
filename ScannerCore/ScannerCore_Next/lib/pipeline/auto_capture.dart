// auto_capture.dart — 自动拍摄状态机 (1:1 移植 SPAutoCaptureManager)
// 原版 (raw/-_SPAutoCaptureManager_*.c):
//   config: initialDelayTime=0/重启表[0.5,2.5,0], requiredPossibilityTime=0.7s,
//           failedPossibilityDelayTime=0
//   updatePossibility(bool): state==2 && yes → 60Hz 定时器跑 progress
//                            state==2 && no && timer活 → restartWithDelay(0)
//   iterateAutocapture: progress=(now−start)/0.7 → UI(0,progress) → ≥1 → didFire → takePhoto(auto)
//
// suggestion 枚举 (SPCaptureFrameResult + SPCaptureSuggestionsView):
//   0=无边框(隐藏), 1=可拍(隐藏), 2="Hold straight", 3="Move closer"
//   判定 (sub_1001F4FBC): !edges→0; perspective位→2; !toofar位→1; toofar位→3
//   metrics = 3 | flags; metrics&2 = 边框有效
library;

import 'dart:async';
import 'dart:math' as math;
import 'package:scanner_core_engine/scanner_core_engine.dart';

enum CaptureSuggestion { none, ok, holdStraight, moveCloser, frameDoc }

extension CaptureSuggestionX on CaptureSuggestion {
  String get label => switch (this) {
        CaptureSuggestion.none => '',
        CaptureSuggestion.ok => '',
        CaptureSuggestion.holdStraight => 'Hold straight', // 原文字符串
        CaptureSuggestion.moveCloser => 'Move closer',
        CaptureSuggestion.frameDoc => '将文档完全放入画面', // 文档超出取景范围
      };
}

/// 帧判定结果 (SPCaptureFrameResult 对应物)
typedef CaptureFrameVerdict = ({
  ScQuadNorm? quad,
  bool edgesValid, // metrics & 2
  CaptureSuggestion suggestion,
});

/// 特性位计算 (DocumentBordersDetectorCore 特征位近似版)
/// bit0=edges, bit2=perspectiveBad(Hold straight), bit3=tooFar(Move closer)
/// 原版阈值在 QuadrilateralSegmentDetector/NN 特征漏斗内; 此处为可标定近似。
class CaptureFrameAnalyzer {
  /// 四边形面积占帧比低于此值 → "Move closer"
  static const double tooFarAreaRatio = 0.16;

  /// 最小内角低于此值(度) → 透视过斜 "Hold straight"
  static const double minCornerAngleDeg = 55.0;

  /// 角点距帧边小于此值 → 判定文档超出取景范围 (不可拍, 安全优先)
  static const double edgeMargin = 0.035;

  CaptureFrameVerdict analyze(ScQuadNorm? q) {
    if (q == null || q.points.length != 4) {
      return (quad: null, edgesValid: false, suggestion: CaptureSuggestion.none);
    }
    final pts = q.points;

    // 凸性/非自交: 相邻边叉积必须同号 — 蝴蝶结/退化四边形 = 检测错误
    double sign = 0;
    for (var i = 0; i < 4; i++) {
      final a = pts[i], b = pts[(i + 1) % 4], c = pts[(i + 2) % 4];
      final cross = (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x);
      if (cross.abs() > 1e-4) {
        final s = cross.sign;
        if (sign != 0 && s != sign) {
          return (quad: null, edgesValid: false,
              suggestion: CaptureSuggestion.none);
        }
        sign = s;
      }
    }

    // 贴边: 任一角距帧边 < edgeMargin → 文档大概率未全入画 — 绝不自动拍
    for (final p in pts) {
      if (p.x < edgeMargin || p.x > 1 - edgeMargin ||
          p.y < edgeMargin || p.y > 1 - edgeMargin) {
        return (quad: q, edgesValid: true,
            suggestion: CaptureSuggestion.frameDoc);
      }
    }

    // 鞋带面积 (归一化坐标 → 帧占比)
    double area = 0;
    for (var i = 0; i < 4; i++) {
      final a = pts[i], b = pts[(i + 1) % 4];
      area += a.x * b.y - b.x * a.y;
    }
    area = area.abs() / 2;
    final tooFar = area < tooFarAreaRatio;

    // 最小内角
    double minAngle = 180;
    for (var i = 0; i < 4; i++) {
      final p = pts[i];
      final a = pts[(i + 3) % 4], b = pts[(i + 1) % 4];
      final ax = a.x - p.x, ay = a.y - p.y, bx = b.x - p.x, by = b.y - p.y;
      final la = math.sqrt(ax * ax + ay * ay), lb = math.sqrt(bx * bx + by * by);
      if (la < 1e-6 || lb < 1e-6) continue;
      final cosv = ((ax * bx + ay * by) / (la * lb)).clamp(-1.0, 1.0);
      minAngle = math.min(minAngle, math.acos(cosv) * 180 / math.pi);
    }
    final perspBad = minAngle < minCornerAngleDeg;

    // sub_1001F4FBC 判定序: edges→persp→toofar (frameDoc 前置, 安全优先)
    final suggestion = perspBad
        ? CaptureSuggestion.holdStraight
        : (tooFar ? CaptureSuggestion.moveCloser : CaptureSuggestion.ok);
    return (quad: q, edgesValid: true, suggestion: suggestion);
  }
}

/// SPAutoCaptureManager 移植 — 稳持 0.7s 后自动拍照
class AutoCaptureManager {
  AutoCaptureManager({required this.onFire, required this.onProgress});

  /// progress→1 触发 (autoCaptureManagerDidFire → takePhoto actionSource=0)
  final void Function() onFire;

  /// (0, progress) 更新回调 — 转圈 UI
  final void Function(double progress) onProgress;

  static const requiredPossibilityTime = 0.7; // 秒 — 原版常量
  static const failedPossibilityDelayTime = 0.0;
  static const tickMs = 16; // 0.0166666675 — 原版 60Hz

  int _state = 0; // 0=stopped 1=arming 2=countdown(armed)
  DateTime? _countdownStart;
  Timer? _timer;
  bool _enabled = true;

  bool get enabled => _enabled;
  bool get counting => _state == 2 && _timer != null;

  void setEnabled(bool v) {
    _enabled = v;
    if (!v) _cancelCountdown();
  }

  /// startWithConfig: → restartWithDelay:initialDelay
  /// 原版延迟表 [0.5, 2.5, 0] per captureMode — 开镜后先待命 initialDelay
  /// 期间不武装 (防开镜即拍), 再进 state=2
  void start({double initialDelay = 0.5}) {
    _cancelCountdown();
    if (initialDelay <= 0) {
      _state = 2;
      return;
    }
    _state = 1; // arming
    Timer(Duration(milliseconds: (initialDelay * 1000).round()), () {
      if (_state == 1) _state = 2; // 延迟到 → armed
    });
  }

  void stop() {
    _cancelCountdown();
    _state = 0;
  }

  void _cancelCountdown() {
    _timer?.cancel();
    _timer = null;
    _countdownStart = null;
  }

  /// updatePossibility: (逐帧调用)
  void updatePossibility(bool possible) {
    if (!_enabled || _state != 2) return;
    if (possible) {
      if (_timer != null) return; // 已在倒计时
      _countdownStart = DateTime.now();
      _timer = Timer.periodic(
          const Duration(milliseconds: tickMs), (_) => _iterate());
    } else {
      if (_timer == null) return;
      // restartWithDelay:failedDelay(0) → 立即复位再待命
      _cancelCountdown();
      onProgress(0);
    }
  }

  void _iterate() {
    final t0 = _countdownStart;
    if (t0 == null) return;
    final elapsed = DateTime.now().difference(t0).inMilliseconds / 1000.0;
    final p = (elapsed / requiredPossibilityTime).clamp(0.0, 1.0);
    onProgress(p);
    if (p >= 1.0) {
      _cancelCountdown();
      onFire(); // → takePhotoWithActionSource:0 (auto)
    }
  }
}
