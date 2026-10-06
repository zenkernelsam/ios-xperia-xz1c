// detect.cpp — ① 边界检测
// 移植思路(对应 analysis/02-边界检测.md):
//   传统检测器 detectEdges: = Sobel 边缘 → 直线提取 → 四边形拟合
//   HoughTransformDetector = 256px 工作分辨率双轴 Hough → 线合并 → 候选四边形
// 这里统一实现: 降采样 → Sobel → Hough 线检测 → 按两簇正交方向选 4 条最强线
//   → 求交得四角 → 质量评分; 失败回退全图四角(与原版 fallback 一致)
#include "scanner_core.h"
#include "sc_internal.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>


namespace {

constexpr int kWorkRes = 256;  // 原版 Hough 工作分辨率

struct HLine { float theta, rho; int votes; };

// Otsu 阈值分割 → 二值文档掩膜 (亮纸 vs 暗桌面)
[[maybe_unused]] static int otsu_threshold(const uint8_t* g, int w, int h) {
  int hist[256] = {0};
  for (int i = 0; i < w * h; ++i) ++hist[g[i]];
  int total = w * h; double sum = 0;
  for (int i = 0; i < 256; ++i) sum += i * hist[i];
  double sumB = 0, wB = 0, maxVar = 0; int thr = 128;
  for (int t = 0; t < 256; ++t) {
    wB += hist[t];
    if (wB == 0) continue;
    double wF = total - wB;
    if (wF == 0) break;
    sumB += t * hist[t];
    double mB = sumB / wB, mF = (sum - sumB) / wF;
    double v = wB * wF * (mB - mF) * (mB - mF);
    if (v > maxVar) { maxVar = v; thr = t; }
  }
  return thr;
}

// 形态学闭运算: 7x7 多数滤波 ×2 — 淹没文字/纹理内孔
[[maybe_unused]] static void majority_filter(std::vector<uint8_t>& m, int w, int h, int r) {
  std::vector<uint8_t> t((size_t)w * h);
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      int s = 0, n = 0;
      for (int dy = -r; dy <= r; ++dy) {
        int yy = y + dy; if (yy < 0 || yy >= h) continue;
        for (int dx = -r; dx <= r; ++dx) {
          int xx = x + dx; if (xx < 0 || xx >= w) continue;
          s += m[(size_t)yy * w + xx] ? 1 : 0; ++n;
        }
      }
      t[(size_t)y * w + x] = (s * 2 >= n) ? 255 : 0;
    }
  m.swap(t);
}

// 掩膜边界提取: 与某 4 邻不同的掩膜像素 = 边界 (周期纹理被闭运算淹没)
[[maybe_unused]] static void mask_edges(const uint8_t* g, int w, int h, int thr,
                       std::vector<uint8_t>& edge) {
  // 判定"纸"类: 取四角的多数类作为背景类, 纸=另一类
  int c0 = g[0] > thr ? 1 : 0, cN = g[w - 1] > thr ? 1 : 0,
      cS = g[(size_t)(h - 1) * w] > thr ? 1 : 0,
      cE = g[(size_t)(h - 1) * w + w - 1] > thr ? 1 : 0;
  int docClass = (c0 + cN + cS + cE >= 2) ? 0 : 1;  // 背景=多数类

  std::vector<uint8_t> mask((size_t)w * h);
  for (int i = 0; i < w * h; ++i)
    mask[i] = ((g[i] > thr ? 1 : 0) == docClass) ? 255 : 0;
  majority_filter(mask, w, h, 3);   // ~7px 窗, 文字笔画淹没
  majority_filter(mask, w, h, 3);

  edge.assign((size_t)w * h, 0);
  for (int y = 1; y < h - 1; ++y)
    for (int x = 1; x < w - 1; ++x) {
      if (!mask[(size_t)y * w + x]) continue;
      if (!mask[(size_t)y * w + x - 1] || !mask[(size_t)y * w + x + 1] ||
          !mask[(size_t)(y - 1) * w + x] || !mask[(size_t)(y + 1) * w + x])
        edge[(size_t)y * w + x] = 255;
    }
}

// Scharr 边缘幅值图 (原版实时检测 scharr_c1f; [-3 0 3;-10 0 10;-3 0 3]/16)
static void sobel_mag(const uint8_t* g, int w, int h, std::vector<uint8_t>& mag) {
  mag.assign((size_t)w * h, 0);
  for (int y = 1; y < h - 1; ++y) {
    const uint8_t* r0 = g + (size_t)(y - 1) * w;
    const uint8_t* r1 = g + (size_t)y * w;
    const uint8_t* r2 = g + (size_t)(y + 1) * w;
    uint8_t* m = mag.data() + (size_t)y * w;
    for (int x = 1; x < w - 1; ++x) {
      int gx = -3*r0[x-1] - 10*r1[x-1] - 3*r2[x-1]
               +3*r0[x+1] + 10*r1[x+1] + 3*r2[x+1];
      int gy = -3*r0[x-1] - 10*r0[x] - 3*r0[x+1]
               +3*r2[x-1] + 10*r2[x] + 3*r2[x+1];
      int v = (std::abs(gx) + std::abs(gy)) >> 4;
      m[x] = (uint8_t)std::min(v, 255);
    }
  }
}

// coherent_gradient (原版实时检测): 结构张量相干性
// c = sqrt((Jxx-Jyy)²+4Jxy²)/(Jxx+Jyy) — 高=有向真边, 低=噪声/纹理
[[maybe_unused]] static void coherent_edges(const uint8_t* g, int w, int h,
                                            std::vector<uint8_t>& out) {
  out.assign((size_t)w * h, 0);
  // 先算 Scharr 梯度场
  std::vector<float> gx((size_t)w * h), gy((size_t)w * h);
  for (int y = 1; y < h - 1; ++y) {
    const uint8_t* r0 = g + (size_t)(y - 1) * w;
    const uint8_t* r1 = g + (size_t)y * w;
    const uint8_t* r2 = g + (size_t)(y + 1) * w;
    for (int x = 1; x < w - 1; ++x) {
      size_t i = (size_t)y * w + x;
      gx[i] = (float)(-3*r0[x-1] - 10*r1[x-1] - 3*r2[x-1]
                      +3*r0[x+1] + 10*r1[x+1] + 3*r2[x+1]);
      gy[i] = (float)(-3*r0[x-1] - 10*r0[x] - 3*r0[x+1]
                      +3*r2[x-1] + 10*r2[x] + 3*r2[x+1]);
    }
  }
  // 5x5 结构张量累积 → 相干性 × 幅值阈值
  const int R = 2;
  for (int y = R; y < h - R; ++y)
    for (int x = R; x < w - R; ++x) {
      float jxx = 0, jyy = 0, jxy = 0;
      for (int dy = -R; dy <= R; ++dy)
        for (int dx = -R; dx <= R; ++dx) {
          size_t i = (size_t)(y + dy) * w + x + dx;
          jxx += gx[i] * gx[i]; jyy += gy[i] * gy[i]; jxy += gx[i] * gy[i];
        }
      float e = jxx + jyy;
      if (e < 400.f * 25) continue;                 // 能量过低
      float coh = std::sqrt(std::max(0.f,
                (jxx - jyy) * (jxx - jyy) + 4.f * jxy * jxy)) / (e + 1e-6f);
      if (coh > 0.45f) {
        size_t i = (size_t)y * w + x;
        out[i] = (uint8_t)std::min(255.f, std::sqrt(e) * 2.f);
      }
    }
}

// 标准 Hough 直线检测, 返回按票数次序的前 N 条
[[maybe_unused]] static std::vector<HLine> hough_lines(const uint8_t* edge, int w, int h,
                                      uint8_t thresh, int topN) {
  const int nTheta = 180;
  const int maxRho = (int)std::ceil(std::hypot((double)w, (double)h));
  const int nRho = 2 * maxRho + 1;
  std::vector<int> acc((size_t)nTheta * nRho, 0);

  std::vector<float> ct(nTheta), st(nTheta);
  for (int t = 0; t < nTheta; ++t) {
    ct[t] = std::cos(t * (float)M_PI / 180.f);
    st[t] = std::sin(t * (float)M_PI / 180.f);
  }
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x)
      if (edge[(size_t)y * w + x] > thresh)
        for (int t = 0; t < nTheta; ++t) {
          int r = (int)std::lround(x * ct[t] + y * st[t]) + maxRho;
          ++acc[(size_t)t * nRho + r];
        }

  // NMS: 3x3 邻域最大
  std::vector<HLine> lines;
  int minVotes = std::max(30, w / 8);
  for (int t = 0; t < nTheta; ++t)
    for (int r = 0; r < nRho; ++r) {
      int v = acc[(size_t)t * nRho + r];
      if (v < minVotes) continue;
      bool mx = true;
      for (int dt = -2; dt <= 2 && mx; ++dt) {
        int tt = (t + dt + nTheta) % nTheta;
        for (int dr = -2; dr <= 2 && mx; ++dr) {
          int rr = r + dr;
          if (rr < 0 || rr >= nRho) continue;
          if (acc[(size_t)tt * nRho + rr] > v) mx = false;
        }
      }
      if (mx) lines.push_back({(float)t * (float)M_PI / 180.f, (float)(r - maxRho), v});
    }
  std::sort(lines.begin(), lines.end(),
            [](const HLine& a, const HLine& b) { return a.votes > b.votes; });
  if ((int)lines.size() > topN) lines.resize(topN);
  return lines;
}

// 两直线交点
static bool intersect(const HLine& a, const HLine& b, float& x, float& y) {
  float d = std::cos(a.theta) * std::sin(b.theta) - std::cos(b.theta) * std::sin(a.theta);
  if (std::fabs(d) < 1e-5f) return false;
  x = (a.rho * std::sin(b.theta) - b.rho * std::sin(a.theta)) / d;
  y = (b.rho * std::cos(a.theta) - a.rho * std::cos(b.theta)) / d;
  return true;
}

[[maybe_unused]] static float quad_area(const SCPoint* c) {
  float a = 0;
  for (int i = 0; i < 4; ++i) {
    const SCPoint& p = c[i], &q = c[(i + 1) % 4];
    a += p.x * q.y - q.x * p.y;
  }
  return std::fabs(a) * 0.5f;
}

// 从 Hough 线集合构造文档四边形: 自适应两主方向聚类 (任意旋转角)
// θ 语义: ρ=x·cosθ+y·sinθ — θ≈90° 的线是水平边, θ≈0° 是竖直边
[[maybe_unused]] static bool quad_from_lines(const std::vector<HLine>& lines, int w, int h,
                            SCPoint* out, float& score) {
  if (lines.size() < 4) return false;

  // 取最强线为方向锚 A, 再取与其近正交(60~120°)的最强线为锚 B
  float tA = lines[0].theta;
  float tB = -1;
  for (const auto& l : lines) {
    float d = std::fabs(l.theta - tA);
    d = std::min(d, (float)M_PI - d);            // 无向线角度差
    if (d > M_PI / 3.f && d < 2.f * M_PI / 3.f) { tB = l.theta; break; }
  }
  if (tB < 0) return false;

  // 分簇: 距锚 ±25° 内归簇
  auto inCluster = [](float t, float anchor) {
    float d = std::fabs(t - anchor);
    d = std::min(d, (float)M_PI - d);
    return d < 25.f * (float)M_PI / 180.f;
  };
  std::vector<HLine> grpA, grpB;
  for (const auto& l : lines) {
    if (inCluster(l.theta, tA)) grpA.push_back(l);
    else if (inCluster(l.theta, tB)) grpB.push_back(l);
  }
  if (grpA.size() < 2 || grpB.size() < 2) return false;

  // 每簇: 锁最强线为锚边, 再在其对侧选 ρ 差最大的平行线
  // (文档两平行边分居画面中心两侧; 比单纯取 ρ 极值更抗杂线)
  auto extremes = [](const std::vector<HLine>& g) -> std::pair<HLine, HLine> {
    const HLine& first = *std::max_element(g.begin(), g.end(),
        [](const HLine& a, const HLine& b) { return a.votes < b.votes; });
    const HLine& second = *std::max_element(g.begin(), g.end(),
        [&](const HLine& a, const HLine& b) {
          return std::fabs(a.rho - first.rho) < std::fabs(b.rho - first.rho);
        });
    // 返回 (ρ小, ρ大) 序
    return first.rho < second.rho ? std::pair{first, second}
                                  : std::pair{second, first};
  };
  auto [a1, a2] = extremes(grpA);
  auto [b1, b2] = extremes(grpB);

  // 平行边间距需占画面显著比例 (文档应覆盖大部分画面)
  float diag = std::hypot((float)w, (float)h);
  if (std::fabs(a2.rho - a1.rho) < diag * 0.25f) return false;
  if (std::fabs(b2.rho - b1.rho) < diag * 0.25f) return false;

  // 求四角交点
  SCPoint c[4];
  const HLine* aa[2] = {&a1, &a2};
  const HLine* bb[2] = {&b1, &b2};
  int k = 0;
  for (int i = 0; i < 2; ++i)
    for (int j = 0; j < 2; ++j)
      if (!intersect(*aa[i], *bb[j], c[k].x, c[k].y)) return false;
      else ++k;

  // 排序到 TL/TR/BR/BL: 质心角序 (y-分组法对倾斜横版四边形会错分组 →
  // 角点循环错位 → warp 输出旋90°). atan2 升序天然得 TL,TR,BR,BL 循环序,
  // 再旋到 min(x+y)=TL 起点 (与 Dart _rotateForDisplay 同约定)
  {
    float cx = 0, cy = 0;
    for (int i = 0; i < 4; ++i) { cx += c[i].x; cy += c[i].y; }
    cx /= 4; cy /= 4;
    std::sort(c, c + 4, [cx, cy](const SCPoint& p, const SCPoint& q) {
      return std::atan2(p.y - cy, p.x - cx) < std::atan2(q.y - cy, q.x - cx);
    });
    int tl = 0;
    for (int i = 1; i < 4; ++i)
      if (c[i].x + c[i].y < c[tl].x + c[tl].y) tl = i;
    SCPoint r[4];
    for (int i = 0; i < 4; ++i) r[i] = c[(tl + i) % 4];
    std::copy(r, r + 4, c);
  }

  float area = quad_area(c);
  if (area < w * h * 0.15f) return false;

  for (auto& p : c) {
    p.x = std::clamp(p.x, 0.f, (float)(w - 1)) / w;
    p.y = std::clamp(p.y, 0.f, (float)(h - 1)) / h;
  }
  std::copy(c, c + 4, out);
  score = std::min(1.f, area / (w * h) + (a1.votes + a2.votes +
                                        b1.votes + b2.votes) / (4.f * w));
  return true;
}

} // namespace

// ═══════════ 传统检测器 1:1 移植 ═══════════
// +[ImageProcessing detectEdges:test:filepath:] @ 0x1000F2308
//   每角沿反对角线向内扫: sobel>110 强梯度 + 5x5 一致性 → X/Y 向各取首中
//   两候选距≤4px=good; 3好1缺→平行四边形补角; 象限钳制兜底全图
namespace det_orig {

// sub_1000F2130: Sobel Gx = (R0+2R1+R2)-(L0+2L1+L2), clamp(Gx+127,0,255)
inline float sobel_x(int x, int y, const uint8_t* b, int w) {
  const uint8_t* p = b + (size_t)(y - 1) * w + x - 1;
  float v = 0;
  for (int r = 0; r < 3; ++r) {
    int wgt = (r == 1) ? 2 : 1;
    v += wgt * ((float)p[r * w + 2] - (float)p[r * w + 0]);
  }
  return std::clamp(v + 127.f, 0.f, 255.f);
}
// sub_1000F2080: Sobel Gy 同构
inline float sobel_y(int x, int y, const uint8_t* b, int w) {
  const uint8_t* p = b + (size_t)(y - 1) * w + x - 1;
  float v = 0;
  for (int c = 0; c < 3; ++c) {
    int wgt = (c == 1) ? 2 : 1;
    v += wgt * ((float)p[2 * w + c] - (float)p[c]);
  }
  return std::clamp(v + 127.f, 0.f, 255.f);
}
// sub_1000F21B4: 5x5 一致性 — 中心值 v0<55 全窗≤200; v0≥55 全窗≥55
inline bool check5(const uint8_t* b, int w, int h, int x, int y, int dir) {
  float v0 = dir ? sobel_x(x, y, b, w) : sobel_y(x, y, b, w);
  int ya = std::max(3, y - 2), yb = (y + 4 >= h) ? h - 4 : y + 2;
  int xa = std::max(3, x - 2), xb = (x + 4 >= w) ? w - 4 : x + 2;
  for (int yy = ya; yy <= yb; ++yy)
    for (int xx = xa; xx <= xb; ++xx) {
      float v = dir ? sobel_x(xx, yy, b, w) : sobel_y(xx, yy, b, w);
      if (v0 < 55.f ? v > 200.f : v < 55.f) return false;
    }
  return true;
}
} // namespace det_orig

// 四角对角扫描 (detectEdges 主体)
// corner: 0=TL 1=TR 2=BR 3=BL; 每角输出两命中 (Ax,Ay),(Bx,By), -1=无
// thr: 梯度阈值 — 原版强档 110; 弱档 ~45 供低对比场景第二遍
static void corner_scan(const uint8_t* g, int w, int h, int corner,
                        float hit[2][2], float thr = 110.f) {
  hit[0][0] = hit[0][1] = hit[1][0] = hit[1][1] = -1.f;
  const int w3 = w - 3, h3 = h - 3;
  int found = 0;
  for (int d = 3; d <= w3 + h3 - 6 && found < 2; ++d) {
    // 反对角线 x+y=d (由角端向内扫)
    for (int k = 0; k <= d && found < 2; ++k) {
      int x, y;
      switch (corner) {
        case 0:  x = 2 + k;        y = d - k + 1;    break;  // TL ↗
        case 1:  x = w3 + 1 - k;   y = d - k + 1;    break;  // TR ↖
        case 2:  x = w3 + 1 - k;   y = h3 + 1 - d + k; break;  // BR ↙
        default: x = 2 + k;        y = h3 + 1 - d + k; break;  // BL ↘
      }
      if (x < 3 || x >= w - 3 || y < 3 || y >= h - 3) continue;
      // 原版逐角梯度极性: TL(+,+) TR(-,+) BR(-,-) BL(+,-)
      static const int sgn[4][2] = {{1,1},{-1,1},{-1,-1},{1,-1}};
      if (hit[0][0] < 0) {  // X 向首命中
        float s = det_orig::sobel_x(x, y, g, w) - 127.f;
        if (sgn[corner][0] * s > thr &&
            det_orig::check5(g, w, h, x, y, 1)) {
          hit[0][0] = (float)x; hit[0][1] = (float)y; ++found;
        }
      }
      if (hit[1][0] < 0) {  // Y 向首命中
        float s = det_orig::sobel_y(x, y, g, w) - 127.f;
        if (sgn[corner][1] * s > thr &&
            det_orig::check5(g, w, h, x, y, 0)) {
          hit[1][0] = (float)x; hit[1][1] = (float)y; ++found;
        }
      }
    }
  }
}

// luma 级检测主体 (W×H 灰度图, 返回归一化角点) — ROI/整帧共用
static SCQuad detect_in_luma(const uint8_t* g, int W, int H) {
  SCQuad q{};
  q.confidence = 0.f;
  q.corners[0] = {0.f, 0.f}; q.corners[1] = {1.f, 0.f};
  q.corners[2] = {1.f, 1.f}; q.corners[3] = {0.f, 1.f};
  if (!g) return q;

  // 原版全分辨率扫; 大图降采样至 ~1200 保速度, 角点按比例映射回
  float sc = std::min(1.f, 1200.f / std::max(W, H));
  int w = W, h = H;
  const uint8_t* gw = g;
  uint8_t* gw_alloc = nullptr;
  if (sc < 1.f) {
    w = std::max(64, (int)(W * sc));
    h = std::max(64, (int)(H * sc));
    gw_alloc = sccore::resize_gray(g, W, H, w, h);
    if (!gw_alloc) return q;
    gw = gw_alloc;
  }

  // ① 四角对角扫描 — 强档 110 主扫; 任一角两向全缺时弱档 45 补扫
  float hits[4][2][2];
  for (int i = 0; i < 4; ++i) corner_scan(gw, w, h, i, hits[i]);
  {
    bool needWeak = false;
    for (int i = 0; i < 4; ++i)
      if (hits[i][0][0] < 0 && hits[i][1][0] < 0) needWeak = true;
    if (needWeak) {
      float weak[4][2][2];
      for (int i = 0; i < 4; ++i) corner_scan(gw, w, h, i, weak[i], 45.f);
      for (int i = 0; i < 4; ++i)           // 强档优先, 弱档只补全缺角
        if (hits[i][0][0] < 0 && hits[i][1][0] < 0) {
          hits[i][0][0] = weak[i][0][0]; hits[i][0][1] = weak[i][0][1];
          hits[i][1][0] = weak[i][1][0]; hits[i][1][1] = weak[i][1][1];
        }
    }
  }

  // ② 逐角裁决 (dist≤4px=good, 半命中=semiset 用其一点, 全缺=bad)
  SCPoint c[4] = {{0,0},{(float)w,0},{(float)w,(float)h},{0,(float)h}};
  int good = 0, lastBad = -1;
  for (int i = 0; i < 4; ++i) {
    bool ax = hits[i][0][0] >= 0, bx = hits[i][1][0] >= 0;
    if (ax && bx) {
      float dx = hits[i][0][0] - hits[i][1][0],
            dy = hits[i][0][1] - hits[i][1][1];
      if (dx * dx + dy * dy <= 16.f) { ++good; c[i] = {hits[i][0][0], hits[i][0][1]}; }
      else { lastBad = i; c[i] = {hits[i][0][0], hits[i][0][1]}; }   // bad 也用 X 命中
    } else if (ax || bx) {
      lastBad = i;
      c[i] = ax ? SCPoint{hits[i][0][0], hits[i][0][1]}
                : SCPoint{hits[i][1][0], hits[i][1][1]};
    } else lastBad = i;
  }
  // ③ 3好1缺 → 平行四边形补角 P=P_adj1+P_adj2-P_opp (须落图内)
  if (good == 3 && lastBad >= 0) {
    int o = (lastBad + 2) & 3, a = (lastBad + 1) & 3, b = (lastBad + 3) & 3;
    float px = c[a].x + c[b].x - c[o].x, py = c[a].y + c[b].y - c[o].y;
    if (px > 0 && px < w && py > 0 && py < h) { c[lastBad].x = px; c[lastBad].y = py; }
  }
  // ④ 象限钳制 (原版三分区约束)
  const float x23 = w * 2.f / 3.f, x13 = w / 3.f;
  const float y23 = h * 2.f / 3.f, y13 = h / 3.f;
  if (c[0].x > x23 || c[0].y > y23) c[0] = {0, 0};
  if (c[1].x < x13 || c[1].y > y23) c[1] = {(float)w, 0};
  if (c[2].x < x13 || c[2].y < y13) c[2] = {(float)w, (float)h};
  if (c[3].x > x23 || c[3].y < y13) c[3] = {0, (float)h};

  std::free(gw_alloc);

  // ⑤ good<3 → 回退 Otsu 掩膜 + Hough (强梯度扫描在弱对比/杂景上的保险)
  bool houghOk = false; float houghScore = 0.f;
  if (good < 3) {
    float s2 = std::min(1.f, (float)kWorkRes / std::max(W, H));
    int hw = std::max(32, (int)(W * s2));
    int hh = std::max(32, (int)(H * s2));
    uint8_t* gs = sccore::resize_gray(g, W, H, hw, hh);
    if (gs) {
      // 3x3 中值预滤波: 压逐像素噪声, 保纸↔桌慢变边界 (低对比必需)
      {
        std::vector<uint8_t> sm((size_t)hw * hh);
        for (int y = 0; y < hh; ++y)
          for (int x = 0; x < hw; ++x) {
            uint8_t win[9]; int n = 0;
            for (int dy = -1; dy <= 1; ++dy)
              for (int dx = -1; dx <= 1; ++dx) {
                int yy = std::clamp(y + dy, 0, hh - 1),
                    xx = std::clamp(x + dx, 0, hw - 1);
                win[n++] = gs[(size_t)yy * hw + xx];
              }
            std::nth_element(win, win + 4, win + n);
            sm[(size_t)y * hw + x] = win[4];
          }
        std::memcpy(gs, sm.data(), (size_t)hw * hh);
      }
      std::vector<uint8_t> edge;
      mask_edges(gs, hw, hh, otsu_threshold(gs, hw, hh), edge);
      auto lines = hough_lines(edge.data(), hw, hh, 60, 24);
      SCPoint hc[4];
      houghOk = quad_from_lines(lines, hw, hh, hc, houghScore);
      if (!houghOk) {           // 掩膜碎 → coherent_gradient 相干边再试
        coherent_edges(gs, hw, hh, edge);         // Scharr+结构张量相干过滤
        lines = hough_lines(edge.data(), hw, hh, 60, 24);
        houghOk = quad_from_lines(lines, hw, hh, hc, houghScore);
        if (!houghOk) {         // 退化 → Scharr 幅值
          sobel_mag(gs, hw, hh, edge);
          lines = hough_lines(edge.data(), hw, hh, 60, 24);
          houghOk = quad_from_lines(lines, hw, hh, hc, houghScore);
        }
      }
      if (houghOk)
        for (int i = 0; i < 4; ++i) c[i] = {hc[i].x * w, hc[i].y * h};
      std::free(gs);
    }
  }

  for (int i = 0; i < 4; ++i) {
    q.corners[i].x = std::clamp(c[i].x / w, 0.f, 1.f);
    q.corners[i].y = std::clamp(c[i].y / h, 0.f, 1.f);
  }
  // 诚实置信度: 忠实扫描器 0.4+0.15·good; Hough 用其质量分; 全缺 ≤0.4
  q.confidence = houghOk ? std::clamp(houghScore, 0.f, 1.f)
                         : 0.1f + 0.15f * good;
  // 贴边惩罚: ≥2 角钉在画框边缘 → 文档大概率被裁出画外 → 置信度折半
  {
    int glued = 0;
    for (int i = 0; i < 4; ++i) {
      bool gx = q.corners[i].x <= 0.02f || q.corners[i].x >= 0.98f;
      bool gy = q.corners[i].y <= 0.02f || q.corners[i].y >= 0.98f;
      if (gx || gy) ++glued;
    }
    if (glued >= 2) q.confidence *= 0.5f;
    if (std::getenv("SC_DEBUG"))
      printf("[dbg] detect good=%d hough=%d glued=%d conf=%.2f\n",
             good, houghOk, glued, q.confidence);
  }
  return q;
}

SC_API SCQuad sc_detect_document_quad(const SCImage* src) {
  SCQuad q{};
  q.confidence = 0.f;
  q.corners[0] = {0.f, 0.f}; q.corners[1] = {1.f, 0.f};
  q.corners[2] = {1.f, 1.f}; q.corners[3] = {0.f, 1.f};
  if (!src || !src->data) return q;
  uint8_t* g = sccore::to_luma(src);
  if (!g) return q;
  q = detect_in_luma(g, src->width, src->height);
  std::free(g);
  return q;
}

// regionOfInterest 跟踪窗 (SPCaptureController: visibleEdges→ROI):
// 以 hint 四角包围盒外扩 40% 裁窗检测, 角点映射回整帧;
// 窗内检测置信度不足 → 整帧重检 (跟丢自救)
SC_API SCQuad sc_detect_document_quad_roi(const SCImage* src,
                                          const SCQuad* hint) {
  if (!hint || !src || !src->data) return sc_detect_document_quad(src);
  float x0 = 1.f, y0 = 1.f, x1 = 0.f, y1 = 0.f;
  for (int i = 0; i < 4; ++i) {
    x0 = std::min(x0, hint->corners[i].x);
    y0 = std::min(y0, hint->corners[i].y);
    x1 = std::max(x1, hint->corners[i].x);
    y1 = std::max(y1, hint->corners[i].y);
  }
  const float mx = std::max(0.08f, (x1 - x0) * 0.4f);
  const float my = std::max(0.08f, (y1 - y0) * 0.4f);
  x0 = std::max(0.f, x0 - mx); y0 = std::max(0.f, y0 - my);
  x1 = std::min(1.f, x1 + mx); y1 = std::min(1.f, y1 + my);
  const int W = src->width, H = src->height;
  const int px0 = (int)(x0 * W), py0 = (int)(y0 * H);
  const int cw = std::max(64, (int)(x1 * W) - px0);
  const int ch = std::max(64, (int)(y1 * H) - py0);
  if (cw >= W - 8 && ch >= H - 8) return sc_detect_document_quad(src);

  uint8_t* g = sccore::to_luma(src);
  if (!g) return sc_detect_document_quad(src);
  std::vector<uint8_t> crop((size_t)cw * ch);
  const int bpp_ = 1; // luma 单通道
  (void)bpp_;
  for (int y = 0; y < ch; ++y)
    std::memcpy(crop.data() + (size_t)y * cw, g + (size_t)(py0 + y) * W + px0, cw);
  std::free(g);

  SCQuad q = detect_in_luma(crop.data(), cw, ch);
  if (q.confidence < 0.28f) return sc_detect_document_quad(src); // 跟丢 → 整帧
  const float fx = (float)cw / W, fy = (float)ch / H;
  for (int i = 0; i < 4; ++i) {
    q.corners[i].x = x0 + q.corners[i].x * fx;
    q.corners[i].y = y0 + q.corners[i].y * fy;
  }
  return q;
}

// 角点局部吸附: 以 hint 为心开 ~15% 边长窗, 窗内 Sobel→miniHough 求最强
// 两条近正交边交点; |Δ|≤0.075(归一化) 采纳新点, 否则保留 hint —— 原版语义
static bool snap_corner(const uint8_t* edge, int w, int h,
                        float hx, float hy, float& nx, float& ny) {
  const int win = (int)(w * 0.15f);
  const int cx = (int)(hx * w), cy = (int)(hy * h);
  const int x0 = std::max(0, cx - win / 2), x1 = std::min(w, cx + win / 2);
  const int y0 = std::max(0, cy - win / 2), y1 = std::min(h, cy + win / 2);
  const int ww = x1 - x0, wh = y1 - y0;
  if (ww < 16 || wh < 16) return false;

  // 窗内 mini-Hough: 直接在此子区域上跑累加器
  const int nTheta = 180;
  const int maxRho = (int)std::ceil(std::hypot((double)ww, (double)wh));
  const int nRho = 2 * maxRho + 1;
  std::vector<int> acc((size_t)nTheta * nRho, 0);
  std::vector<float> ct(nTheta), st(nTheta);
  for (int t = 0; t < nTheta; ++t) {
    ct[t] = std::cos(t * (float)M_PI / 180.f);
    st[t] = std::sin(t * (float)M_PI / 180.f);
  }
  for (int y = y0; y < y1; ++y)
    for (int x = x0; x < x1; ++x)
      if (edge[(size_t)y * w + x] > 60)
        for (int t = 0; t < nTheta; ++t) {
          int r = (int)std::lround((x - x0) * ct[t] + (y - y0) * st[t]) + maxRho;
          ++acc[(size_t)t * nRho + r];
        }

  // 取最强两条近正交线
  HLine l1{-1, 0, 0}, l2{-1, 0, 0};
  int minV = ww / 6;
  for (int t = 0; t < nTheta; ++t)
    for (int r = 0; r < nRho; ++r) {
      int v = acc[(size_t)t * nRho + r];
      if (v < minV) continue;
      float th = t * (float)M_PI / 180.f;
      float rho = (float)(r - maxRho);
      if (l1.votes == 0) { l1 = {th, rho, v}; continue; }
      float d = std::fabs(th - l1.theta);
      d = std::min(d, (float)M_PI - d);
      if (d > (float)M_PI / 3.f && v > l2.votes) l2 = {th, rho, v};
      if (v > l1.votes) l1 = {th, rho, v};
    }
  if (l1.votes == 0 || l2.votes == 0) return false;

  float ix, iy;
  if (!intersect(l1, l2, ix, iy)) return false;
  nx = (ix + x0) / w;
  ny = (iy + y0) / h;
  return true;
}

SC_API SCQuad sc_snap_quad_to_edges(const SCImage* src, const SCQuad* hint) {
  if (!src || !src->data || !hint) {
    return hint ? *hint : sc_detect_document_quad(src);
  }
  uint8_t* g = sccore::to_luma(src);
  if (!g) return *hint;
  float scale = (float)kWorkRes / std::max(src->width, src->height);
  int dw = std::max(32, (int)(src->width * scale));
  int dh = std::max(32, (int)(src->height * scale));
  uint8_t* gs = sccore::resize_gray(g, src->width, src->height, dw, dh);
  std::free(g);
  if (!gs) return *hint;
  std::vector<uint8_t> edge;
  sobel_mag(gs, dw, dh, edge);
  std::free(gs);

  SCQuad out = *hint;
  out.confidence = hint->confidence;
  constexpr float kGate = 0.075f;  // 原版 ±0.075 归一化门限
  for (int i = 0; i < 4; ++i) {
    float nx, ny;
    if (snap_corner(edge.data(), dw, dh,
                    hint->corners[i].x, hint->corners[i].y, nx, ny) &&
        std::fabs(nx - hint->corners[i].x) <= kGate &&
        std::fabs(ny - hint->corners[i].y) <= kGate) {
      out.corners[i].x = nx;
      out.corners[i].y = ny;
    }
    // 超出门限 → 保留 hint (原版: 不采纳新点)
  }
  return out;
}
