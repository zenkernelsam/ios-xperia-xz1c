// planarize.cpp — ⑥ Flounder 展平 (书页曲面 dewarp)
#include <cstdio>
#include <cstdlib>
// 对应 analysis/03-几何校正.md DocumentPlanarizer/Flounder:
//   形变检测 → 位移网格构建(原版 Eigen) → 网格插值重采样 → 质量分<0.5 拒绝
// 无 ML 近似实现(v1 统计分路线):
//   灰度工作图 → 垂直分条水平梯度剖面 → 邻条互相关求垂直位移 δy(x)
//   → 中值滤波成平滑位移场 → 双线性网格 → 全分辨率重采样
//   质量分 = 相关峰强度 + 场平滑度; <0.5 返回 code1 由上层回退
#include "scanner_core.h"
#include "sc_internal.h"
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>


namespace {
constexpr int kWorkW  = 640;   // 工作图宽
constexpr int kStrips = 16;    // 垂直分条数(网格节点)
constexpr int kMaxShift = 40;  // 工作分辨率下最大位移搜索
}

SC_API int sc_planarize(const SCImage* src, SCImage** out) {
  if (!out) return 3;
  *out = nullptr;
  if (!src || !src->data) return 3;
  if (src->width < 128 || src->height < 128) return 2;   // 原版: <128 不处理

  // ── 1) 工作分辨率灰度 ──
  float sc = (float)kWorkW / src->width;
  int ww = kWorkW, wh = std::max(64, (int)(src->height * sc));
  uint8_t* full = sccore::to_luma(src);
  if (!full) return 3;
  uint8_t* g = sccore::resize_gray(full, src->width, src->height, ww, wh);
  std::free(full);
  if (!g) return 3;

  // ── 2) 每条的水平梯度能量剖面 (文本行信号) ──
  const int stripW = ww / kStrips;
  std::vector<std::vector<float>> prof(kStrips, std::vector<float>(wh, 0.f));
  for (int s = 0; s < kStrips; ++s) {
    int x0 = s * stripW, x1 = (s == kStrips - 1) ? ww - 1 : (s + 1) * stripW;
    for (int y = 1; y < wh - 1; ++y) {
      float e = 0;
      for (int x = x0; x < x1; ++x) {
        int gy = g[(size_t)(y + 1) * ww + x] - g[(size_t)(y - 1) * ww + x];
        e += std::abs(gy);
      }
      prof[s][y] = e / (x1 - x0);
    }
  }

  // ── 3) 每条内容块上/下边线跟踪 (页弯曲→整块文字区随 x 起伏) ──
  //   top[s] = 该条首个高能量行, bot[s] = 末个高能量行;
  //   相对中位线的偏离即垂直位移场采样
  std::vector<float> top(kStrips, -1.f), bot(kStrips, -1.f);
  for (int s = 0; s < kStrips; ++s) {
    float mx = 0;
    for (int y = 4; y < wh - 4; ++y) mx = std::max(mx, prof[s][y]);
    float th = mx * 0.25f;                       // 自适应阈值
    for (int y = 4; y < wh - 4 && top[s] < 0; ++y)
      if (prof[s][y] > th) top[s] = (float)y;
    for (int y = wh - 5; y >= 4 && bot[s] < 0; --y)
      if (prof[s][y] > th) bot[s] = (float)y;
  }
  // 缺边条 → 邻插值
  auto fillMissing = [](std::vector<float>& v) {
    for (int s = 0; s < kStrips; ++s) if (v[s] < 0) {
      int a = s - 1, b = s + 1;
      while (a >= 0 && v[a] < 0) --a;
      while (b < kStrips && v[b] < 0) ++b;
      v[s] = (a >= 0 && b < kStrips) ? (v[a] + v[b]) / 2
             : (a >= 0 ? v[a] : (b < kStrips ? v[b] : 0.f));
    }
  };
  fillMissing(top); fillMissing(bot);

  // 能量质心 (刚性整块位移由质心精确跟随, 补上下边线只跟踪边界的幅度折损)
  std::vector<float> cen(kStrips);
  for (int s = 0; s < kStrips; ++s) {
    double num = 0, den = 0;
    for (int y = 4; y < wh - 4; ++y) { num += prof[s][y] * y; den += prof[s][y]; }
    cen[s] = den > 0 ? (float)(num / den) : (float)wh / 2;
  }

  // 位移 = 三路线索均值: top偏离 + bot偏离 + 质心偏离, 再中值平滑
  auto median = [](std::vector<float> v) {
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
  };
  float mt = median(top), mb = median(bot), mc = median(cen);
  std::vector<float> dy(kStrips);
  for (int s = 0; s < kStrips; ++s)
    dy[s] = ((top[s] - mt) + (bot[s] - mb) + (cen[s] - mc) * 2.f) * 0.25f;
  std::vector<float> fdy = dy;
  for (int round = 0; round < 2; ++round) {   // 两轮中值平滑
    std::vector<float> t = fdy;
    for (int s = 0; s < kStrips; ++s) {
      float w3[3] = {t[std::max(0, s - 1)], t[s],
                     t[std::min(kStrips - 1, s + 1)]};
      std::sort(w3, w3 + 3);
      fdy[s] = w3[1];
    }
  }
  float meanConf = 1.f;  // 边线法无相关分, 见 step5 打分

  // ── 5) 质量分: 相关均值 × 位移幅度合理性 ──
  float maxD = 0, varD = 0, meanD = 0;
  for (int s = 0; s < kStrips; ++s) meanD += fdy[s];
  meanD /= kStrips;
  for (int s = 0; s < kStrips; ++s) {
    maxD = std::max(maxD, std::fabs(fdy[s] - meanD));
    varD += (fdy[s] - meanD) * (fdy[s] - meanD);
  }
  varD /= kStrips;
  // 平滑度: 二次曲线拟合残差 — 尖刺(伪检测)残差大, 缓变噪声曲线残差小
  // dy ≈ a·t² + b·t + c, t∈[0,1]; 最小二乘正规方程
  double s0 = kStrips, s1 = 0, s2 = 0, s3 = 0, s4 = 0;
  double t0_ = 0, t1_ = 0, t2_ = 0;
  for (int s = 0; s < kStrips; ++s) {
    double t = (double)s / (kStrips - 1), y = dy[s];
    s1 += t; s2 += t * t; s3 += t * t * t; s4 += t * t * t * t;
    t0_ += y; t1_ += t * y; t2_ += t * t * y;
  }
  // 3x3 正规方程 [s4 s3 s2; s3 s2 s1; s2 s1 s0] [a b c]ᵀ = [t2 t1 t0]ᵀ
  double M[3][4] = {{s4, s3, s2, t2_}, {s3, s2, s1, t1_}, {s2, s1, s0, t0_}};
  for (int c = 0; c < 3; ++c) {
    int piv = c;
    for (int r = c + 1; r < 3; ++r)
      if (std::fabs(M[r][c]) > std::fabs(M[piv][c])) piv = r;
    if (std::fabs(M[piv][c]) > 1e-12) {
      if (piv != c) for (int j = 0; j < 4; ++j) std::swap(M[piv][j], M[c][j]);
      for (int r = 0; r < 3; ++r) {
        if (r == c) continue;
        double f = M[r][c] / M[c][c];
        for (int j = 0; j < 4; ++j) M[r][j] -= f * M[c][j];
      }
    }
  }
  double qa = M[0][3] / M[0][0], qb = M[1][3] / M[1][1], qc = M[2][3] / M[2][2];
  float maxRes = 0;
  for (int s = 0; s < kStrips; ++s) {
    double t = (double)s / (kStrips - 1);
    float fit = (float)(qa * t * t + qb * t + qc);
    maxRes = std::max(maxRes, std::fabs(dy[s] - fit));
  }
  float maxStep = maxRes;  // 语义复用: 场相对平滑趋势的离群量
  float score = std::clamp(meanConf, 0.f, 1.f) *
                std::clamp(maxD / (wh * 0.03f), 0.f, 1.f);
  if (std::getenv("SC_DEBUG")) {
    printf("[dbg] planarize meanConf=%.3f maxD=%.1f varD=%.1f maxStep=%.1f "
           "score=%.3f\n  dy:", meanConf, maxD, varD, maxStep, score);
    for (int s = 0; s < kStrips; ++s) printf(" %.0f", fdy[s]);
    printf("\n");
  }
  std::free(g);
  // 拒绝: 位移过小(本无需展平) / 场含尖刺离群(伪场)
  if (maxD < 3.f || maxRes > std::max(5.f, maxD * 0.55f)) return 1;

  // ── 5.5 伪影质检门 (替代原版 FlounderArtifactClassificator) ──
  // 原版 v2 用 CoreML 分类器检查展平结果有无重影/折叠伪影.
  // 模型依赖 Apple 私有 VisionFeaturePrint (mlmodelc 内仅 16KB GLM 头,
  // 无特征网络权重) — 不可移植 (见 QUESTIONS.md).
  // 等价判据: 位移场水平斜率 |d(dW)/dx| 过大 ⇒ 相邻列采样重叠源行
  // ⇒ 输出重影/折叠. 条带宽 = ww/(kStrips-1) (工作分辨率像素).
  {
    const float stripW = (float)ww / (kStrips - 1);  // 工作分辨率条带宽
    float maxSlope = 0;
    for (int s = 0; s + 1 < kStrips; ++s)
      maxSlope = std::max(maxSlope, std::fabs(fdy[s + 1] - fdy[s]) / stripW);
    if (std::getenv("SC_DEBUG"))
      printf("[dbg] planarize fold-gate maxSlope=%.3f (limit 0.35)\n", maxSlope);
    if (maxSlope > 0.35f) return 1;  // 场折叠 → 结果必含重影, 拒绝
  }

  // ── 6) 全分辨率位移网格 + 双线性重采样 ──
  SCImage* dst = sc_image_create(src->width, src->height, src->format);
  if (!dst) return 3;
  const int ch = sccore::bpp(src);
  const int sw = src->width, sh = src->height;
  const float inv = 1.f / sc;  // 工作→全分辨率比例

  for (int y = 0; y < sh; ++y) {
    uint8_t* orow = dst->data + (size_t)y * dst->rowBytes;
    // 该行的位移: 网格节点间双线性(水平向插值, 垂直向亦随 y 权重衰减边缘)
    for (int x = 0; x < sw; ++x) {
      float gx = (float)x / sw * (kStrips - 1);
      int g0 = std::clamp((int)gx, 0, kStrips - 2);
      float wx = gx - g0;
      float dW = fdy[g0] * (1 - wx) + fdy[g0 + 1] * wx;
      // 边缘行衰减: 形变在页面上下边缘处渐隐
      float edgeAtt = std::min(1.f, std::min((float)y, (float)(sh - 1 - y)) / (sh * 0.1f));
      float sy = y - dW * inv * edgeAtt;
      sy = std::clamp(sy, 0.f, (float)(sh - 1));
      int y0 = (int)sy, y1 = std::min(y0 + 1, sh - 1);
      float wy = sy - y0;
      const uint8_t* r0 = src->data + (size_t)y0 * src->rowBytes + (size_t)x * ch;
      const uint8_t* r1 = src->data + (size_t)y1 * src->rowBytes + (size_t)x * ch;
      uint8_t* d = orow + (size_t)x * ch;
      for (int c = 0; c < ch; ++c)
        d[c] = (uint8_t)(r0[c] * (1 - wy) + r1[c] * wy + 0.5f);
    }
  }
  *out = dst;
  return 0;
}
