// one_euro.dart — One Euro Filter (DocumentBordersDetectorCore.OneEuroFilter 移植)
// 原版四边形时间平滑器: 位置低通 + 速度自适应截止
//   fc = mincutoff + beta·|dx/dt|(经 dcutoff 低通)
// 低速 → 强平滑消抖; 高速 → 截止升高即时跟随 — 优于定值 EMA
library;

class _LowPass {
  _LowPass();
  double? _y;
  double filter(double x, double alpha) {
    final y = _y;
    final v = y == null ? x : y + alpha * (x - y);
    _y = v;
    return v;
  }

  void reset() => _y = null;
}

/// 标量 One Euro Filter
class OneEuroFilter {
  OneEuroFilter({this.mincutoff = 1.0, this.beta = 0.05, this.dcutoff = 1.0});
  final double mincutoff; // Hz — 静止时截止频率 (越小越稳)
  final double beta;      // 速度→截止斜率 (越大跟随越快)
  final double dcutoff;   // Hz — 速度估计低通截止
  final _xF = _LowPass();
  final _dxF = _LowPass();
  double? _xPrev;

  static double _alpha(double cutoff, double dt) =>
      1.0 / (1.0 + 1.0 / (6.283185307 * cutoff * dt));

  /// dt 秒. 首样本直通, 之后按速度自适应截止低通.
  double next(double x, double dt) {
    if (dt <= 0) dt = 1e-3;
    final prev = _xPrev;
    _xPrev = x;
    if (prev == null) return _xF.filter(x, _alpha(mincutoff, dt));
    final dx = (x - prev) / dt;
    final edx = _dxF.filter(dx, _alpha(dcutoff, dt));
    final cutoff = mincutoff + beta * edx.abs();
    return _xF.filter(x, _alpha(cutoff, dt));
  }

  void reset() {
    _xF.reset(); _dxF.reset(); _xPrev = null;
  }
}

/// 四边形逐角点 (x,y) 8 通道 One Euro Filter — QuadEdgesFeatureFunnel 真身
class OneEuroQuadFilter {
  OneEuroQuadFilter({double mincutoff = 1.0, double beta = 0.05})
      : _f = List.generate(8, (_) => OneEuroFilter(
            mincutoff: mincutoff, beta: beta, dcutoff: 1.0));
  final List<OneEuroFilter> _f;
  DateTime? _last;

  /// 输入 4×(x,y) 归一化角点 → 平滑后同形
  List<({double x, double y})> filter(List<({double x, double y})> pts) {
    final now = DateTime.now();
    final dt = _last == null
        ? 1 / 30.0
        : now.difference(_last!).inMicroseconds / 1e6;
    _last = now;
    return [
      for (int i = 0; i < 4; ++i)
        (
          x: _f[i * 2].next(pts[i].x, dt),
          y: _f[i * 2 + 1].next(pts[i].y, dt),
        )
    ];
  }

  void reset() {
    for (final f in _f) { f.reset(); }
    _last = null;
  }
}
