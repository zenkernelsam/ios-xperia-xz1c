// NN 热图峰值提取 (纯函数 — 可在任何 isolate 使用, 不依赖 binding)
//
// CornerNet 风格角点热图: 每通道一个角点, argmax + 3x3 抛物线亚像素细化。
// 返回归一化坐标点或 null (峰值过低)。
import 'dart:ui' as ui;

(ui.Offset, double)? nnHeatmapPeak(List<double> m, int w, int h) {
  if (m.length < w * h) return null;
  var bi = 0;
  var bv = -1.0;
  for (var i = 0; i < m.length; i++) {
    if (m[i] > bv) {
      bv = m[i];
      bi = i;
    }
  }
  if (bv <= 0.01) return null;
  final x = bi % w, y = bi ~/ w;
  double dx = 0, dy = 0;
  if (x > 0 && x < w - 1) {
    final l = m[bi - 1], r = m[bi + 1];
    final den = l - 2 * bv + r;
    if (den.abs() > 1e-6) dx = 0.5 * (l - r) / den;
  }
  if (y > 0 && y < h - 1) {
    final u = m[bi - w], dn = m[bi + w];
    final den = u - 2 * bv + dn;
    if (den.abs() > 1e-6) dy = 0.5 * (u - dn) / den;
  }
  return (ui.Offset((x + dx + 0.5) / w, (y + dy + 0.5) / h), bv);
}
