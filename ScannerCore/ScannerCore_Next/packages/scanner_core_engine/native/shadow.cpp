// shadow.cpp — ③ 阴影去除 (ShadowRemovalFilter 忠实移植)
// 原版结构 (sub_100875A9C / sub_100873B3C / sub_100876008):
//   ARGB → Yp 亮度面; max≥2000 先 ÷2
//   背景场降采样表: max<500→1, <1300→2, <2000→3, <3000→5, <5000→8, ≥5000→5
//   FloodAndEffuseFillingStep 在极小图上重建背景 → 升采样回全尺寸
//   光度学应用: out = 255·px / (0.9·bg)  (vDSP_vdiv + vsmul 255)
// 仅 algorithm==2 && colorMode∈{1,2} 时执行 (原版 gate)
#include "scanner_core.h"
#include "sc_internal.h"
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <queue>
#include <algorithm>

namespace {

// 原版降采样因子表 (sub_100873B3C)
int ds_factor(int mx) {
  if (mx < 500)  return 1;
  if (mx < 1300) return 2;
  if (mx < 2000) return 3;
  if (mx < 3000) return 5;
  if (mx < 5000) return 8;
  return 5;
}

// FloodAndEffuseFillingStep 等价 CPU 实现:
// 高亮像素=已知纸面种子, 以 w=exp(-(Δ/G)²) 相似度沿相似区洪泛;
// 未覆盖区 incremental filling — 迭代取已知邻域均值直到填满.
// (内核参数 G_peak → σ 取亮点聚类方差近似)
void flood_effuse_bg(const std::vector<float>& L, int w, int h,
                     std::vector<float>& bg) {
  const size_t n = (size_t)w * h;
  bg = L;
  std::vector<uint8_t> known(n, 0);

  // 亮点种子: 顶部 40% 亮度 (纸面占多数)
  std::vector<float> srt = L;
  std::nth_element(srt.begin(), srt.begin() + (ptrdiff_t)(n * 0.6), srt.end());
  const float seedT = srt[(size_t)(n * 0.6)];
  float gVar = 0.f; int gCnt = 0; float gMean = 0.f;
  for (size_t i = 0; i < n; ++i) if (L[i] >= seedT) { gMean += L[i]; ++gCnt; }
  gMean /= std::max(1, gCnt);
  for (size_t i = 0; i < n; ++i) if (L[i] >= seedT) { float d = L[i] - gMean; gVar += d * d; }
  gVar /= std::max(1, gCnt);
  const float G = std::max(12.f, std::sqrt(gVar) * 2.f); // G_peak 近似

  // 洪泛: 多源 BFS, 边权 exp(-(ΔL/G)²) ≥ 0.5 → |ΔL| ≤ 0.83G
  std::queue<uint32_t> q;
  for (size_t i = 0; i < n; ++i) if (L[i] >= seedT) { known[i] = 1; q.push((uint32_t)i); }
  const float dLim = 0.83f * G;
  static const int dx[4] = {1,-1,0,0}, dy[4] = {0,0,1,-1};
  while (!q.empty()) {
    uint32_t i = q.front(); q.pop();
    int x = (int)(i % (size_t)w), y = (int)(i / (size_t)w);
    for (int k = 0; k < 4; ++k) {
      int nx = x + dx[k], ny = y + dy[k];
      if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
      size_t j = (size_t)ny * w + nx;
      if (known[j]) continue;
      if (std::fabs(L[j] - bg[i]) <= dLim) {
        bg[j] = bg[i];          // 传播背景值 (effuse)
        known[j] = 1;
        q.push((uint32_t)j);
      }
    }
  }

  // Incremental filling: 反复把未覆盖像素 = 已知4邻均值 (≤64 轮)
  std::vector<float> tmp(n);
  for (int it = 0; it < 64; ++it) {
    bool any = false;
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x) {
        size_t i = (size_t)y * w + x;
        if (known[i]) { tmp[i] = bg[i]; continue; }
        float s = 0; int c = 0;
        for (int k = 0; k < 4; ++k) {
          int nx = x + dx[k], ny = y + dy[k];
          if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
          size_t j = (size_t)ny * w + nx;
          if (known[j]) { s += bg[j]; ++c; }
        }
        if (c > 0) { tmp[i] = s / c; known[i] = 1; any = true; }
        else tmp[i] = bg[i];
      }
    bg.swap(tmp);
    if (!any) break;
  }
  // 兜底 (孤立洞): 全局亮均值
  for (size_t i = 0; i < n; ++i) if (!known[i]) bg[i] = gMean;
}

inline float lumf(const uint8_t* p, int ch) {
  return (ch >= 3) ? sccore::lum(p[0], p[1], p[2]) : (float)p[0];
}

} // namespace

SC_API SCImage* sc_shadow_remove(const SCImage* src, int32_t colorMode) {
  if (!src || !src->data) return nullptr;
  SCImage* out = sc_image_clone(src);
  if (!out) return nullptr;
  if (colorMode == 0) return out;             // 原版 gate: 彩色模式不跑此步

  const int ch = sccore::bpp(src);
  const int w = src->width, h = src->height;
  const int mx = std::max(w, h);
  const int ds = ds_factor(mx);               // 背景场降采样
  const int sw = std::max(8, w / ds), sh = std::max(8, h / ds);

  // 1) 小尺寸 luma 场 (box 均值, ≈vImageScale)
  std::vector<float> L((size_t)sw * sh);
  for (int y = 0; y < sh; ++y) {
    int y0 = y * h / sh, y1 = std::max(y0 + 1, (y + 1) * h / sh);
    for (int x = 0; x < sw; ++x) {
      int x0 = x * w / sw, x1 = std::max(x0 + 1, (x + 1) * w / sw);
      float s = 0; int c = 0;
      for (int yy = y0; yy < y1; ++yy) {
        const uint8_t* row = src->data + (size_t)yy * src->rowBytes;
        for (int xx = x0; xx < x1; ++xx) { s += lumf(row + (size_t)xx * ch, ch); ++c; }
      }
      L[(size_t)y * sw + x] = s / c;
    }
  }

  // 2) flood+effuse 背景重建
  std::vector<float> bg((size_t)sw * sh);
  flood_effuse_bg(L, sw, sh, bg);

  // 3) 光度学应用 (YCbCr 色彩空间, 原版一致):
  //    仅 Y 通道做除法校正 Y' = 255·Y/(0.9·bg), Cb/Cr 原样保留 →
  //    色差分量不受亮度重缩放影响, 彩色文档不产生色偏.
  //    BT.601 全幅: Y=.299R+.587G+.114B  Cb=−.169R−.331G+.5B+128  Cr=.5R−.419G−.081B+128
  sccore::parallel_rows(h, [&](int y) {
    uint8_t* row = out->data + (size_t)y * out->rowBytes;
    float fy = (y + 0.5f) * sh / h - 0.5f;
    fy = std::clamp(fy, 0.f, (float)(sh - 1));
    int y0 = (int)fy, y1 = std::min(y0 + 1, sh - 1);
    float wy = fy - y0;
    for (int x = 0; x < w; ++x) {
      uint8_t* p = row + (size_t)x * ch;
      float fx = (x + 0.5f) * sw / w - 0.5f;
      fx = std::clamp(fx, 0.f, (float)(sw - 1));
      int x0 = (int)fx, x1 = std::min(x0 + 1, sw - 1);
      float wx = fx - x0;
      float b = bg[(size_t)y0 * sw + x0] * (1 - wx) * (1 - wy) +
                bg[(size_t)y0 * sw + x1] * wx * (1 - wy) +
                bg[(size_t)y1 * sw + x0] * (1 - wx) * wy +
                bg[(size_t)y1 * sw + x1] * wx * wy;
      b = std::max(b * 0.9f, 1.f);            // vDSP_vsmul ×0.9
      if (ch >= 3) {
        // RGB → YCbCr (BGRA 格式兼容)
        const int ri = (src->format == 1) ? 2 : 0, bi = 2 - ri;
        const float R = p[ri], G = p[1], B = p[bi];
        const float Y  = 0.299f * R + 0.587f * G + 0.114f * B;
        const float Cb = -0.1687f * R - 0.3313f * G + 0.5f * B + 128.f;
        const float Cr = 0.5f * R - 0.4187f * G - 0.0813f * B + 128.f;
        // Y 除法校正 (色度不动)
        const float Yn = std::clamp(Y * 255.f / b, 0.f, 255.f);
        // YCbCr → RGB
        const float cb = Cb - 128.f, cr = Cr - 128.f;
        p[ri] = (uint8_t)std::clamp(Yn + 1.402f * cr + 0.5f, 0.f, 255.f);
        p[1] = (uint8_t)std::clamp(Yn - 0.3441f * cb - 0.7141f * cr + 0.5f, 0.f, 255.f);
        p[bi] = (uint8_t)std::clamp(Yn + 1.772f * cb + 0.5f, 0.f, 255.f);
      } else {
        p[0] = (uint8_t)std::clamp(p[0] * 255.f / b, 0.f, 255.f);
      }
    }
  });
  return out;
}
