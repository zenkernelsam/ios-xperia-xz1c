// enhance.cpp — ④ 增强链 (忠实移植 raw/ 反编译)
// 分派表 (__SPImageProcessingController_enchanceImage_...):
//   algo=1 photo : contrast 五档增益 {1.1,1.2,1.3,1.4} + brightness
//   algo=2 doc   :
//     colorMode=0 → WB → Enhance(illum) → Unsharp → Denoise → b/c   (ColorDocumentFilter)
//     colorMode≠0 → Tilex 局部色阶 (b/c ÷5), 1=gray 2=BW
//
// Tilex 1:1 (sub_100DAC0C8 采集 + sub_100DAB988 引擎 + sub_100DABC60/DABE70 内核):
//   stat 瓦片 = w/v8 × h/v8, v8 = min(128, 2^floor(log2(minDim))), 原点 (w%v8)/2
//   每瓦片: 128bin 直方图(2级/bin) ×128/npix 归一 → σ=3 高斯平滑(19tap)
//   f0/f2 = 左右 cumsum≥1.0 边界; argmax; 左右脚点(密度降至 (max+1)/2 处)
//   flag: 亮文档 → [f0, leftfoot] + lo 削 0.25; 暗文档 → [rightfoot, f2] + hi 削 0.25
//   DAD908: 加权 3×3 邻域松弛 ≤20 轮; DAC4D4 边框复制
//   输出瓦片原点 offX−64, stat 锚在瓦片右下角
//   窗: hi=f2−a6·span−(b+c), lo=f0+a7·span−(b−c); hi<lo→均值
//   像素: out = clamp((px − lo·255)/span)
#include "scanner_core.h"
#include "sc_internal.h"
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>


namespace {

constexpr float kPhotoGain[5] = {1.0f, 1.1f, 1.2f, 1.3f, 1.4f}; // 原版档位表

inline uint8_t clamp8(float v) { return (uint8_t)std::clamp(v, 0.f, 255.f); }

// E45C: clamp((x-lo)/(hi-lo), 0, 1)  — 原版归一化衰减
inline float falloff(float x, float lo, float hi) {
  float r = (x - lo) / (hi - lo);
  return std::clamp(r, 0.f, 1.f);
}

// ── 灰世界白平衡: 降采样均值 → 单增益 (WhiteBalanceFilter) ──
static void white_balance(SCImage* img, int ch) {
  if (ch < 3) return;
  const int w = img->width, h = img->height;
  const int step = std::max(1, std::min(w, h) / 256);
  // 亮部灰度世界: 只统计 luma>中位 的亮像素 — 纸面定白平衡,
  // 不受深色文字拉偏 (adjustWB(meanColor, dominantColor) 近似)
  const int cap = (w / step + 1) * (h / step + 1);
  std::vector<uint8_t> ys((size_t)cap); int ny = 0;
  double sr = 0, sg = 0, sb = 0; int64_t n = 0;
  for (int y = 0; y < h; y += step) {
    const uint8_t* row = img->data + (size_t)y * img->rowBytes;
    for (int x = 0; x < w; x += step) {
      const uint8_t* p = row + (size_t)x * ch;
      ys[(size_t)ny++] = sccore::lum(p[0], p[1], p[2]);
    }
  }
  if (!ny) return;
  std::nth_element(ys.begin(), ys.begin() + ny / 2, ys.begin() + ny);
  const uint8_t ymed = ys[(size_t)ny / 2];
  for (int y = 0, i = 0; y < h; y += step) {
    const uint8_t* row = img->data + (size_t)y * img->rowBytes;
    for (int x = 0; x < w; x += step, ++i) {
      if (ys[(size_t)i] < ymed) continue;
      const uint8_t* p = row + (size_t)x * ch;
      sr += p[0]; sg += p[1]; sb += p[2]; ++n;
    }
  }
  if (!n) return;
  double m = (sr + sg + sb) / (3.0 * n);
  float g[3] = {(float)(m * n / std::max(sr, 1.0)),
                (float)(m * n / std::max(sg, 1.0)),
                (float)(m * n / std::max(sb, 1.0))};
  for (auto& v : g) v = std::clamp(v, 0.80f, 1.25f); // 轻增益, 防过冲
  sccore::parallel_rows(h, [&](int y) {
    uint8_t* row = img->data + (size_t)y * img->rowBytes;
    for (int x = 0; x < w; ++x) {
      uint8_t* p = row + (size_t)x * ch;
      for (int c = 0; c < 3; ++c) p[c] = clamp8(p[c] * g[c]);
    }
  });
}

// ── 背景估计: 重降采样 + 高斯 (EstimateBackground + σ9 小尺度模糊 + 双线性回升) ──
// 原版 scratch (sub_100CE09DC): 背景纹理 maxDim≥2000→÷3, 1000-1999→÷2, <1000→÷1
// (÷{2,5,7} 那级是 analyze_image 分析纹理, 不是背景场)
static void box_blur_gray(const uint8_t* in, uint8_t* out, int w, int h, int r) {
  std::vector<uint8_t> tmp((size_t)w * h);
  sccore::parallel_rows(h, [&](int y) {
    int sum = 0;
    for (int x = -r; x <= r; ++x) sum += in[(size_t)y * w + std::clamp(x, 0, w - 1)];
    for (int x = 0; x < w; ++x) {
      tmp[(size_t)y * w + x] = (uint8_t)(sum / (2 * r + 1));
      int xa = std::clamp(x - r, 0, w - 1), xb = std::clamp(x + r + 1, 0, w - 1);
      sum += in[(size_t)y * w + xb] - in[(size_t)y * w + xa];
    }
  });
  sccore::parallel_rows(w, [&](int x) {
    int sum = 0;
    for (int y = -r; y <= r; ++y) sum += tmp[(size_t)std::clamp(y, 0, h - 1) * w + x];
    for (int y = 0; y < h; ++y) {
      out[(size_t)y * w + x] = (uint8_t)(sum / (2 * r + 1));
      int ya = std::clamp(y - r, 0, h - 1), yb = std::clamp(y + r + 1, 0, h - 1);
      sum += tmp[(size_t)yb * w + x] - tmp[(size_t)ya * w + x];
    }
  });
}

static std::vector<uint8_t> background_field(const uint8_t* luma, int w, int h,
                                             float* outMean) {
  const int md = std::max(w, h);
  const int ds = md >= 2000 ? 3 : (md >= 1000 ? 2 : 1);   // v60 背景场级
  const int sw = std::max(8, w / ds), sh = std::max(8, h / ds);
  uint8_t* small = sccore::resize_gray(luma, w, h, sw, sh);
  std::vector<uint8_t> a(small, small + (size_t)sw * sh), b((size_t)sw * sh);
  std::free(small);
  // σ≈9 在降采样图上 → 盒模糊 r≈2 三轮 ≈ σ7 @1/ds
  for (int i = 0; i < 3; ++i) { box_blur_gray(a.data(), b.data(), sw, sh, 2); a.swap(b); }
  // 纸面水平 = bg 场 p75 (纸≈场中最亮稳定区域, ~peakColor 语义)
  if (outMean) {
    std::vector<uint8_t> s = a;
    size_t k = s.size() * 3 / 4;
    std::nth_element(s.begin(), s.begin() + k, s.end());
    *outMean = (float)s[k];
  }
  // 双线性回升到全分辨率 (illumination_correction 的 sample texture)
  std::vector<uint8_t> bg((size_t)w * h);
  sccore::parallel_rows(h, [&](int y) {
    float fy = (y + 0.5f) * (float)sh / h - 0.5f;
    fy = std::clamp(fy, 0.f, (float)(sh - 1));
    int y0 = (int)fy, y1 = std::min(y0 + 1, sh - 1); float wy = fy - y0;
    for (int x = 0; x < w; ++x) {
      float fx = (x + 0.5f) * (float)sw / w - 0.5f;
      fx = std::clamp(fx, 0.f, (float)(sw - 1));
      int x0 = (int)fx, x1 = std::min(x0 + 1, sw - 1); float wx = fx - x0;
      float v = a[(size_t)y0 * sw + x0] * (1 - wx) * (1 - wy) +
                a[(size_t)y0 * sw + x1] * wx * (1 - wy) +
                a[(size_t)y1 * sw + x0] * (1 - wx) * wy +
                a[(size_t)y1 * sw + x1] * wx * wy;
      bg[(size_t)y * w + x] = (uint8_t)(v + 0.5f);
    }
  });
  return bg;
}

// ── 照度校正: out = px · (paperLevel / bg) — 纸面拉平到自身白度 ──
// 目标 = bg 场高位均值 (~p75) ≈ 原版 peakColor 纸白色; 不用全局均值
// (全局均值被文字/暗部拉低, 除背景会把纸面打到过亮)
static void illum_correct(SCImage* img, int ch) {
  const int w = img->width, h = img->height;
  std::vector<uint8_t> luma((size_t)w * h);
  sccore::parallel_rows(h, [&](int y) {
    const uint8_t* row = img->data + (size_t)y * img->rowBytes;
    for (int x = 0; x < w; ++x) {
      const uint8_t* p = row + (size_t)x * ch;
      luma[(size_t)y * w + x] = (ch >= 3) ? sccore::lum(p[0], p[1], p[2]) : p[0];
    }
  });
  float meanBG = 220.f;
  auto bg = background_field(luma.data(), w, h, &meanBG);
  sccore::parallel_rows(h, [&](int y) {
    uint8_t* row = img->data + (size_t)y * img->rowBytes;
    for (int x = 0; x < w; ++x) {
      uint8_t* p = row + (size_t)x * ch;
      float b = std::max((float)bg[(size_t)y * w + x], 8.f);
      float gain = meanBG / b;                    // 除背景归一
      gain = std::clamp(gain, 0.5f, 2.2f);        // 防暗角爆冲
      if (ch >= 3)
        for (int c = 0; c < 3; ++c) p[c] = clamp8(p[c] * gain);
      else
        p[0] = clamp8(p[0] * gain);
    }
  });
}

// ── UnsharpMask: out = in + k*(in - blur) ──
// UnsharpMaskFilter (sub_100CE2240): 降采样表 {max<1000:1, <2000:2, ≥2000:3}
// → 小图上 MPS gaussian σ=2 → luma 差 × amount(0x40000000=2.0)
static void unsharp(SCImage* img, int ch, float amount, int radius) {
  const int w = img->width, h = img->height;
  const int mx = std::max(w, h);
  const int ds = mx < 1000 ? 1 : (mx < 2000 ? 2 : 3);
  const int sw = std::max(8, w / ds), sh = std::max(8, h / ds);
  std::vector<uint8_t> luma((size_t)w * h);
  sccore::parallel_rows(h, [&](int y) {
    const uint8_t* row = img->data + (size_t)y * img->rowBytes;
    for (int x = 0; x < w; ++x) {
      const uint8_t* p = row + (size_t)x * ch;
      luma[(size_t)y * w + x] = (ch >= 3) ? sccore::lum(p[0], p[1], p[2]) : p[0];
    }
  });
  // 降采样 → 双边滤波 (contentTex: 保边基底, 边缘两侧 d≈0 → 细晕)
  // 原版 contentTex = Enchance 阶段的 bilateral 背景场复用
  std::vector<uint8_t> small((size_t)sw * sh), sblur((size_t)sw * sh);
  for (int y = 0; y < sh; ++y)
    for (int x = 0; x < sw; ++x)
      small[(size_t)y * sw + x] = luma[(size_t)(y * h / sh) * w + (x * w / sw)];
  {
    const float s2 = 2.f * radius * radius, r2inv = 1.f / (2.f * 30.f * 30.f);
    for (int y = 0; y < sh; ++y)
      for (int x = 0; x < sw; ++x) {
        float acc = 0, wsum = 0, lc = small[(size_t)y * sw + x];
        for (int dy = -2; dy <= 2; ++dy)
          for (int dx = -2; dx <= 2; ++dx) {
            int nx = x + dx, ny = y + dy;
            if (nx < 0 || ny < 0 || nx >= sw || ny >= sh) continue;
            float q = small[(size_t)ny * sw + nx], d = q - lc;
            float wt = std::exp(-(dx * dx + dy * dy) / s2 - d * d * r2inv);
            wsum += wt; acc += wt * q;
          }
        sblur[(size_t)y * sw + x] = (uint8_t)std::clamp(acc / wsum + 0.5f, 0.f, 255.f);
      }
  }
  sccore::parallel_rows(h, [&](int y) {
    uint8_t* row = img->data + (size_t)y * img->rowBytes;
    float fy = std::clamp((y + 0.5f) * sh / h - 0.5f, 0.f, (float)(sh - 1));
    int y0 = (int)fy, y1 = std::min(y0 + 1, sh - 1);
    float wy = fy - y0;
    for (int x = 0; x < w; ++x) {
      uint8_t* p = row + (size_t)x * ch;
      float fx = std::clamp((x + 0.5f) * sw / w - 0.5f, 0.f, (float)(sw - 1));
      int x0 = (int)fx, x1 = std::min(x0 + 1, sw - 1);
      float wx = fx - x0;
      float b = sblur[(size_t)y0 * sw + x0] * (1 - wx) * (1 - wy) +
                sblur[(size_t)y0 * sw + x1] * wx * (1 - wy) +
                sblur[(size_t)y1 * sw + x0] * (1 - wx) * wy +
                sblur[(size_t)y1 * sw + x1] * wx * wy;
      float d = (float)luma[(size_t)y * w + x] - b;
      const float lum8 = luma[(size_t)y * w + x];
      const float ad = std::fabs(d);
      // 原版双重硬门 (sub_100CE2240): mask = (|d|≥6) && (luma<235 || |d|≥20)
      // 平坦区不加噪; 高光区仅强边缘可锐化 → 无晕圈
      if (!((ad >= 6.f) && (lum8 < 235.f || ad >= 20.f))) continue;
      const float dd = d * amount;
      if (ch >= 3)
        for (int c = 0; c < 3; ++c) p[c] = clamp8(p[c] + dd);
      else
        p[0] = clamp8(p[0] + dd);
    }
  });
}

// ── Denoise: DenoiseFilter (sub_100CDF7BC) — 降采样 ÷{<1000:1,<2000:2,≥2000:3}
// → Otsu 二值化 → 15×15 box + 5×5 area-min 纸面掩码 → 双边滤波
// (σs=2.0 σr=otsu/4 自适应) → 掩码加权 50% 混合原图
static void denoise(SCImage* img, int ch) {
  const int w = img->width, h = img->height;
  if (w < 8 || h < 8) return;
  const int mx = std::max(w, h);
  const int ds = mx < 1000 ? 1 : (mx < 2000 ? 2 : 3);
  const int sw = std::max(8, w / ds), sh = std::max(8, h / ds);
  const int C = std::min(ch, 3);

  // 降采样小图 (逐通道)
  std::vector<uint8_t> small((size_t)sw * sh * C);
  for (int y = 0; y < sh; ++y)
    for (int x = 0; x < sw; ++x) {
      const uint8_t* p = img->data + (size_t)(y * h / sh) * img->rowBytes
                                   + (size_t)(x * w / sw) * ch;
      for (int c = 0; c < C; ++c) small[((size_t)y * sw + x) * C + c] = p[c];
    }

  // σr = Otsu阈值/4 (原版 DenoiseFilter: Otsu 分割自适应纸/墨分离强度)
  std::vector<uint8_t> slum((size_t)sw * sh);
  for (size_t i = 0; i < slum.size(); ++i) {
    const uint8_t* q = small.data() + i * C;
    slum[i] = (C >= 3) ? sccore::lum(q[0], q[1], q[2]) : q[0];
  }
  const int otsu = sccore::otsu_threshold(slum.data(), sw, sh);
  const float sr = std::clamp(otsu / 4.f, 12.f, 64.f);
  const float s2 = 2.f * 2.f * 2.f, r2inv = 1.f / (2.f * sr * sr);

  // 原版 DenoiseFilter 掩码链: Otsu 二值化 → 15×15 box blur → 5×5 area-min
  // 产物 = "纸面掩码" (255=干净纸面, 0=墨迹/边缘) — 用作降噪混合权:
  // 纸面全混 50%, 墨迹边缘权重→0 (保细节不被抹). 分离式两遍 O(n) 实现.
  std::vector<uint8_t> mask((size_t)sw * sh);
  for (size_t i = 0; i < mask.size(); ++i)
    mask[i] = slum[i] > otsu ? 255 : 0;
  {
    // 分离式 15×15 box blur: 两遍前缀和区间求和 (边界截断窗口)
    std::vector<uint32_t> acc((size_t)sw * sh);
    // 横向: 每行前缀和 → 行均值 (acc 存 0..255 均值)
    for (int y = 0; y < sh; ++y) {
      std::vector<uint32_t> ps((size_t)sw + 1, 0);
      for (int x = 0; x < sw; ++x) ps[x + 1] = ps[x] + mask[(size_t)y * sw + x];
      for (int x = 0; x < sw; ++x) {
        int xa = std::max(x - 7, 0), xb = std::min(x + 7, sw - 1);
        acc[(size_t)y * sw + x] = (ps[xb + 1] - ps[xa]) / (uint32_t)(xb - xa + 1);
      }
    }
    // 纵向: 每列前缀和 → 最终 15×15 均值写回 mask
    for (int x = 0; x < sw; ++x) {
      std::vector<uint32_t> ps((size_t)sh + 1, 0);
      for (int y = 0; y < sh; ++y) ps[y + 1] = ps[y] + acc[(size_t)y * sw + x];
      for (int y = 0; y < sh; ++y) {
        int ya = std::max(y - 7, 0), yb = std::min(y + 7, sh - 1);
        uint32_t cnt = (uint32_t)(yb - ya + 1);
        mask[(size_t)y * sw + x] =
            (uint8_t)std::min(255u, (ps[yb + 1] - ps[ya]) / cnt);
      }
    }
    // 5×5 area-min (分离式 min 滤波)
    std::vector<uint8_t> tmp((size_t)sw * sh);
    for (int y = 0; y < sh; ++y)
      for (int x = 0; x < sw; ++x) {
        uint8_t m = 255;
        for (int dx = -2; dx <= 2; ++dx) {
          int nx = std::clamp(x + dx, 0, sw - 1);
          m = std::min(m, mask[(size_t)y * sw + nx]);
        }
        tmp[(size_t)y * sw + x] = m;
      }
    for (int y = 0; y < sh; ++y)
      for (int x = 0; x < sw; ++x) {
        uint8_t m = 255;
        for (int dy = -2; dy <= 2; ++dy) {
          int ny = std::clamp(y + dy, 0, sh - 1);
          m = std::min(m, tmp[(size_t)ny * sw + x]);
        }
        mask[(size_t)y * sw + x] = m;
      }
  }

  std::vector<uint8_t> filt((size_t)sw * sh * C);
  for (int y = 0; y < sh; ++y)
    for (int x = 0; x < sw; ++x) {
      float acc[3] = {0, 0, 0}, wsum = 0;
      const uint8_t* ctr = small.data() + ((size_t)y * sw + x) * C;
      float lc = 0.25f * (2 * ctr[0] + 4 * ctr[1] + ctr[2]) / 4.f;
      for (int dy = -2; dy <= 2; ++dy)
        for (int dx = -2; dx <= 2; ++dx) {
          int nx = x + dx, ny = y + dy;
          if (nx < 0 || ny < 0 || nx >= sw || ny >= sh) continue;
          const uint8_t* q = small.data() + ((size_t)ny * sw + nx) * C;
          float lq = 0.25f * (2 * q[0] + 4 * q[1] + q[2]) / 4.f;
          float d = lq - lc;
          float wt = std::exp(-(dx * dx + dy * dy) / s2 - d * d * r2inv);
          wsum += wt;
          for (int c = 0; c < C; ++c) acc[c] += wt * q[c];
        }
      uint8_t* o = filt.data() + ((size_t)y * sw + x) * C;
      for (int c = 0; c < C; ++c) o[c] = (uint8_t)std::clamp(acc[c] / wsum + 0.5f, 0.f, 255.f);
    }

  // 回升 + 掩码加权混合: 纸面 mask≈255 → 50% 混合降噪; 墨迹边缘 mask≈0 →
  // 权重→0 保留原图细节 (原版 50% blend 由掩码空间调制)
  sccore::parallel_rows(h, [&](int y) {
    uint8_t* row = img->data + (size_t)y * img->rowBytes;
    float fy = std::clamp((y + 0.5f) * sh / h - 0.5f, 0.f, (float)(sh - 1));
    int y0 = (int)fy, y1 = std::min(y0 + 1, sh - 1);
    float wy = fy - y0;
    for (int x = 0; x < w; ++x) {
      uint8_t* p = row + (size_t)x * ch;
      float fx = std::clamp((x + 0.5f) * sw / w - 0.5f, 0.f, (float)(sw - 1));
      int x0 = (int)fx, x1 = std::min(x0 + 1, sw - 1);
      float wx = fx - x0;
      // 掩码同样双线性回升
      float mw = mask[(size_t)y0 * sw + x0] * (1 - wx) * (1 - wy) +
                 mask[(size_t)y0 * sw + x1] * wx * (1 - wy) +
                 mask[(size_t)y1 * sw + x0] * (1 - wx) * wy +
                 mask[(size_t)y1 * sw + x1] * wx * wy;
      const float blend = 0.5f * (mw / 255.f);   // 纸面→0.5, 墨迹→0
      for (int c = 0; c < C; ++c) {
        float b = filt[((size_t)y0 * sw + x0) * C + c] * (1 - wx) * (1 - wy) +
                  filt[((size_t)y0 * sw + x1) * C + c] * wx * (1 - wy) +
                  filt[((size_t)y1 * sw + x0) * C + c] * (1 - wx) * wy +
                  filt[((size_t)y1 * sw + x1) * C + c] * wx * wy;
        p[c] = (uint8_t)std::clamp(p[c] * (1.f - blend) + b * blend + 0.5f, 0.f, 255.f);
      }
    }
  });
}

// ═══════════════ Tilex 1:1 移植 ═══════════════
// 36B stat 记录: [f0, w0, f2, w1, f0', f2', argmax, lfoot, rfoot]
struct TStat {
  float f0 = 0, w0 = 0, f2 = 0, w1 = 0;
  float f0b = 0, f2b = 0, argmax = 0, lfoot = 0, rfoot = 0;
};

// 每瓦片直方图统计 (sub_100DAA7B4 + DAAB6C + DAE368 + DAE2F0)
static void tile_hist_stats(const uint8_t* luma, int w,
                            int x0, int y0, int x1, int y1, TStat& st) {
  // 128 bin (2 灰阶/bin), 归一化使均值 bin=1.0
  float hist[128] = {0};
  int npix = 0;
  for (int y = y0; y < y1; ++y)
    for (int x = x0; x < x1; ++x) { ++hist[luma[(size_t)y * w + x] >> 1]; ++npix; }
  if (npix <= 0) npix = 1;
  const float norm = 128.f / npix;
  for (auto& v : hist) v *= norm;
  // σ=3 高斯平滑 (19 tap, exp(-i²/18)), 零延拓卷积
  static const float k[19] = {
    0.00013f, 0.00053f, 0.00195f, 0.00603f, 0.01557f, 0.03359f, 0.06049f,
    0.09083f, 0.11398f, 0.11939f, 0.11398f, 0.09083f, 0.06049f, 0.03359f,
    0.01557f, 0.00603f, 0.00195f, 0.00053f, 0.00013f};
  float sm[128];
  for (int i = 0; i < 128; ++i) {
    float acc = 0;
    for (int j = 0; j < 19; ++j) {
      int idx = i + j - 9;
      if (idx >= 0 && idx < 128) acc += hist[idx] * k[j];
    }
    sm[i] = acc;
  }
  // f0/f2: cumsum≥1.0 左右边界 (sub_100DAE2F0)
  int lo = 0, hi = 127, pk = 0;
  { float acc = sm[0]; while (acc < 1.f && lo < 127) acc += sm[++lo]; }
  { float acc = sm[127]; while (acc < 1.f && hi > 0) acc += sm[--hi]; }
  for (int i = 1; i < 128; ++i) if (sm[i] > sm[pk]) pk = i;
  // 脚点: 自 argmax 两侧首个密度 ≤ (max+1)/2 (sub_100DAE368)
  const float ft = (sm[pk] - 1.f) * 0.5f + 1.f;
  int lf = pk, rf = pk;
  while (lf > 0 && sm[lf] > ft) --lf;
  while (rf < 127 && sm[rf] > ft) ++rf;
  const float inv = 1.f / 128.f;
  st.f0 = lo * inv; st.f2 = hi * inv;
  st.f0b = st.f0; st.f2b = st.f2;
  st.argmax = pk * inv; st.lfoot = lf * inv; st.rfoot = rf * inv;
}

// 邻域聚对: DADE10 加权均值 + 加权std→conf
static std::pair<float, float> wmean8(const float (*pairs)[2], int n) {
  if (n <= 0) return {0.f, 0.f};
  float sw = 0, svw = 0;
  for (int i = 0; i < n; ++i) { sw += pairs[i][1]; svw += pairs[i][0] * pairs[i][1]; }
  const float m = svw / (sw + 1e-6f);
  float var = 0;
  for (int i = 0; i < n; ++i)
    var += (pairs[i][0] - m) * (pairs[i][0] - m) * pairs[i][1];
  const float stdev = std::sqrt(var / (sw + 1e-6f));
  return {m, falloff(stdev, 0.f, 0.5f)};   // conf = E45C(std,0,0.5)
}
// DADF00: 两 (v,w) 对加权混合 → {混合值, conf}
static std::pair<float, float> wmix2(float v1, float w1, float v2, float w2) {
  const float den = w1 + w2 + 1e-6f;
  const float m = (w1 * v1 + w2 * v2) / den;
  const float var = (w2 * (v2 - m) * (v2 - m) + w1 * (v1 - m) * (v1 - m)) / den;
  return {m, falloff(std::sqrt(var), 0.f, 0.5f)};
}

// 主入口: luma 灰度平面 in-place Tilex
static void tilex(uint8_t* luma, int w, int h, float level, float b, float c) {
  // ── 瓦片尺寸 v8 = min(128, 2^floor(log2(minDim))) (sub_100DAC0C8) ──
  const int md = std::min(w, h);
  int v8 = 128;
  if (md <= 128) { v8 = 1; while (v8 * 2 <= md) v8 <<= 1; }
  const int sx = w / v8, sy = h / v8;           // stat 瓦片数
  const int ox = (w % v8) / 2, oy = (h % v8) / 2;
  const int gsw = sx + 2;                        // stat 网格宽(含边框)
  std::vector<TStat> S((size_t)gsw * (sy + 2));
  auto R = [&](int tx, int ty) -> TStat& { return S[(size_t)(ty + 1) * gsw + (tx + 1)]; };

  // ── 1) 逐瓦片统计 ──
  for (int ty = 0; ty < sy; ++ty) {
    for (int tx = 0; tx < sx; ++tx) {
      int x0 = ox + tx * v8, y0 = oy + ty * v8;
      int x1 = std::min(x0 + v8, w), y1 = std::min(y0 + v8, h);
      x0 = std::clamp(x0, 0, w - 1); y0 = std::clamp(y0, 0, h - 1);
      tile_hist_stats(luma, w, x0, y0, x1, y1, R(tx, ty));
    }
  }
  if (sx < 1 || sy < 1) return;

  // ── 2) 全局统计 (sub_100DAD0D0): gMean=mean(f2-f0), 内部 argmax std ──
  float gMean = 0; int gn = 0;
  for (int ty = 0; ty < sy; ++ty)
    for (int tx = 0; tx < sx; ++tx) { gMean += R(tx, ty).f2 - R(tx, ty).f0; ++gn; }
  gMean /= std::max(gn, 1);
  float aMean = 0, aStd = 0; int an = 0;
  for (int ty = 1; ty < sy - 1; ++ty)
    for (int tx = 1; tx < sx - 1; ++tx) { aMean += R(tx, ty).argmax; ++an; }
  if (an > 0) {
    aMean /= an;
    for (int ty = 1; ty < sy - 1; ++ty)
      for (int tx = 1; tx < sx - 1; ++tx) {
        float d = aMean - R(tx, ty).argmax; aStd += d * d;
      }
    aStd = std::sqrt(aStd / an);
  }

  // ── 3) 极性 flag (sub_100DAD5B4 简化忠实版) ──
  float wsum = 0, footW = 0, vote = 0;
  for (int ty = 0; ty < sy; ++ty)
    for (int tx = 0; tx < sx; ++tx) {
      const TStat& t = R(tx, ty);
      float span = t.f2 - t.f0, foot = t.rfoot - t.lfoot;
      float wt = falloff((span - foot) / (gMean + 0.1f), 0.f, 1.f);
      float d1 = t.argmax - t.f0, d2 = t.f2 - t.argmax;
      vote += wt * (d1 > d2 ? 1.f : -1.f);   // 峰偏 f2 → 亮文档
      footW += foot * wt; wsum += wt;
    }
  const bool lightDoc = vote >= 0;           // flag=1
  const float mFootW = footW / (wsum + 0.01f); // 平均峰宽 v16

  // ── 4) 窗口改写 (DAC264 亮 / DAC390 暗) ──
  for (int ty = 0; ty < sy; ++ty)
    for (int tx = 0; tx < sx; ++tx) {
      TStat& t = R(tx, ty);
      float w1 = falloff((t.rfoot - t.lfoot) / mFootW, 1.5f, 0.f);
      float w2 = falloff((t.f2 - t.f0) / gMean, 0.5f, 1.f);
      float ratio = (t.argmax - t.f0) / std::max(t.f2 - t.argmax, 1e-6f);
      float w3 = lightDoc ? std::clamp(ratio, 0.f, 1.f)
                          : std::clamp(1.f / std::max(ratio, 1e-6f), 0.f, 1.f);
      float wt = falloff(w1 * w2 * w3, 0.f, 1.f);
      if (lightDoc) {              // [f0, leftfoot] 暗侧窗
        t.f0 = t.f0b; t.f2 = t.lfoot;
      } else {                     // [rightfoot, f2] 亮侧窗
        t.f0 = t.rfoot; t.f2 = t.f2b;
      }
      t.w0 = t.w1 = wt;
    }

  // ── 5) DAD908 加权松弛 (≤20 轮, 3×3 邻域 wmean, 参考场吸附) ──
  const float thrH = (lightDoc ? 0.25f : 0.05f) * gMean;
  const float thrL = (lightDoc ? 0.05f : 0.25f) * gMean;
  const float range = gMean / 5.f;
  static const int dx8[8] = {0, 1, 1, 1, 0, -1, -1, -1};
  static const int dy8[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
  for (int iter = 0; iter < 20; ++iter) {
    bool changed = false;
    for (int ty = 0; ty < sy; ++ty)
      for (int tx = 0; tx < sx; ++tx) {
        TStat& t = R(tx, ty);
        float pl[8][2], ph[8][2]; int nn = 0;
        for (int d = 0; d < 8; ++d) {
          int nx = tx + dx8[d], ny = ty + dy8[d];
          if (nx < 0 || ny < 0 || nx >= sx || ny >= sy) continue;
          const TStat& q = R(nx, ny);
          pl[nn][0] = q.f0; pl[nn][1] = q.w0;
          ph[nn][0] = q.f2; ph[nn][1] = q.w1;
          ++nn;
        }
        if (!nn) continue;
        auto [mLo, cLo] = wmean8(pl, nn);
        auto [mHi, cHi] = wmean8(ph, nn);
        auto [nf0, cw0] = wmix2(t.f0, t.w0, mLo, cLo / 3.f);
        auto [nf2, cw1] = wmix2(t.f2, t.w1, mHi, cHi / 3.f);
        // 参考场吸附: 亮→{f0b, lfoot}; 暗→{argmax, f2b}
        if (cw1 > 0.5f) {
          float ref = lightDoc ? t.lfoot : t.f2b;
          if (std::fabs(mHi - ref) < range && (ref - mLo) > thrH) { nf2 = ref; cw1 = 1.f; }
        }
        if (cw0 > 0.5f) {
          float ref = lightDoc ? t.f0b : t.argmax;
          if (std::fabs(mLo - ref) < range && (mHi - ref) > thrL) { nf0 = ref; cw0 = 1.f; }
        }
        if (std::fabs(nf0 - t.f0) + std::fabs(nf2 - t.f2) > 0.01f) {
          t.f0 = nf0; t.f2 = nf2; t.w0 = cw0; t.w1 = cw1;
          changed = true;
        }
      }
    if (!changed) break;
  }

  // ── 6) DAC4D4 边框复制 (全部 9 字段, 最近邻) ──
  auto cp = [&](int dx, int dy, int sx_, int sy_) { R(dx, dy) = R(sx_, sy_); };
  for (int tx = 0; tx < sx; ++tx) { cp(tx, -1, tx, 0); cp(tx, sy, tx, sy - 1); }
  for (int ty = 0; ty < sy; ++ty) { cp(-1, ty, 0, ty); cp(sx, ty, sx - 1, ty); }
  cp(-1, -1, 0, 0); cp(sx, -1, sx - 1, 0);
  cp(-1, sy, 0, sy - 1); cp(sx, sy, sx - 1, sy - 1);

  // ── 7) 像素内核 (sub_100DABC60/DABE70): 输出瓦片原点 (ox−64) ──
  // level=1: 亮 → a6=0.24(1-lv)=0, a7=0.5(1-lv)+0.25=0.25 → lo=f0+0.25span 削底
  //          暗 → a6=0.25, a7=0 → hi=f2−0.25span 削顶
  const float a6 = lightDoc ? 0.24f * (1.f - level) : (0.5f * (1.f - level) + 0.25f);
  const float a7 = lightDoc ? (0.5f * (1.f - level) + 0.25f) : 0.24f * (1.f - level);
  const float bc1 = b + c, bc2 = b - c;
  const int gox = ox - v8 / 2, goy = oy - v8 / 2;   // 输出瓦片原点 (−v8/2)
  const int tw = w / v8 + 1, th = h / v8 + 1;       // 输出瓦片数

  sccore::parallel_rows(th, [&](int ty) {
    for (int tx = 0; tx < tw; ++tx) {
      // 该瓦片的 4 邻 stat (ty−1..ty, tx−1..tx), 边框复制环已就位
      const TStat& tl = R(tx - 1, ty - 1), &tr = R(tx, ty - 1);
      const TStat& bl = R(tx - 1, ty), &br = R(tx, ty);
      int px0 = gox + tx * v8, py0 = goy + ty * v8;
      int xa = std::max(0, -px0), ya = std::max(0, -py0);
      int xb = std::min(v8, w - px0), yb = std::min(v8, h - py0);
      if (xa >= xb || ya >= yb) continue;
      for (int j = ya; j < yb; ++j) {
        const float t127 = (float)j / (v8 - 1);        // 行内插值 0..1
        const float f0L = tl.f0 * (1 - t127) + bl.f0 * t127;
        const float f2L = tl.f2 * (1 - t127) + bl.f2 * t127;
        const float f0R = tr.f0 * (1 - t127) + br.f0 * t127;
        const float f2R = tr.f2 * (1 - t127) + br.f2 * t127;
        float hiL = f2L - a6 * (f2L - f0L) - bc1;
        float loL = f0L + a7 * (f2L - f0L) - bc2;
        float hiR = f2R - a6 * (f2R - f0R) - bc1;
        float loR = f0R + a7 * (f2R - f0R) - bc2;
        if (hiL < loL) hiL = loL = (hiL + loL) * 0.5f;
        if (hiR < loR) hiR = loR = (hiR + loR) * 0.5f;
        const float dLo = (loR - loL) / (v8 - 1);      // 每列梯度
        const float dSp = ((hiR - hiL) - (loR - loL)) / (v8 - 1);
        float lo255 = loL * 255.f + dLo * 255.f * xa;
        float span = (hiL - loL) + dSp * xa;
        uint8_t* row = luma + (size_t)(py0 + j) * w + px0 + xa;
        for (int i = xa; i < xb; ++i) {
          int v = (int)((row[i - xa] - lo255) / std::max(span, 1e-4f));
          row[i - xa] = (uint8_t)std::clamp(v, 0, 255);
          lo255 += dLo * 255.f; span += dSp;
        }
      }
    }
  });
}

// ── 黑白化 1:1 ──
// convertImageToBW: FS 误差扩散 (→7 ↙3 ↓5 ↘1)/16; medianFilterBW: 3x3 计数中值
static void bw_convert(uint8_t* luma, int w, int h) {
  std::vector<float> err((size_t)w, 0.f);
  for (int y = 0; y < h; ++y) {
    uint8_t* row = luma + (size_t)y * w;
    std::vector<float> nerr((size_t)w, 0.f);
    float carry = 0.f;
    for (int x = 0; x < w; ++x) {
      float v = (float)row[x] + carry + err[(size_t)x];
      bool on = v >= 128.f;
      float e = v - (on ? 255.f : 0.f);
      row[x] = on ? 255 : 0;
      carry = e * (7.f / 16.f);
      if (x > 0)     nerr[(size_t)x - 1] += e * (3.f / 16.f);
      nerr[(size_t)x] += e * (5.f / 16.f);
      if (x + 1 < w) nerr[(size_t)x + 1] += e * (1.f / 16.f);
    }
    err.swap(nerr);
  }
}
// medianFilterBW:withSize:midLevel: 1:1 (midLevel=195):
// 3×3 窗取 8 邻居和(中心不计), sum>>3 ≥ 195 → 白(0xFF) 否则黑
// (抖动输出 0/255 时等价 ≥7/8 白邻居 → 白; 原版 v17==2 跳过中心像素)
static void bw_median(uint8_t* luma, int w, int h, float midLevel) {
  if (w < 3 || h < 3) return;
  std::vector<uint8_t> src(luma, luma + (size_t)w * h);
  const int thr = (int)midLevel;             // 原版传 195
  sccore::parallel_rows(h - 2, [&](int yy) {
    int y = yy + 1;
    uint8_t* row = luma + (size_t)y * w;
    for (int x = 1; x < w - 1; ++x) {
      int s = 0;                             // 8 邻居和 (不含中心)
      for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx) {
          if (dy == 0 && dx == 0) continue;
          s += src[(size_t)(y + dy) * w + (x + dx)];
        }
      row[x] = ((unsigned)s >> 3) >= (unsigned)thr ? 255 : 0;
    }
  });
}

// 灰度化 (colorMode→gray/BW 前置)
static void to_gray_inplace(SCImage* img, int ch) {
  if (ch < 3) return;
  const int w = img->width, h = img->height;
  sccore::parallel_rows(h, [&](int y) {
    uint8_t* row = img->data + (size_t)y * img->rowBytes;
    for (int x = 0; x < w; ++x) {
      uint8_t* p = row + (size_t)x * ch;
      uint8_t l = sccore::lum(p[0], p[1], p[2]);
      p[0] = p[1] = p[2] = l;
    }
  });
}

} // namespace

// 注: 原版 SPColorModeModel 枚举 (title/sub_1000CDEDC 证实)
//   processingAlgorithm: 0=Photo(color) 1=GrayscalePhoto 2=Document
//   doc 下 colorMode: 0=ColorDocument 1=B&W Document 2=GrayscaleDocument
// 本引擎内部序为 {0=color,1=gray,2=bw} — 与原版 1/2 序位互换, 语义等价
SC_API SCImage* sc_enhance(const SCImage* src, int32_t algo, int32_t colorMode,
                           float brightness, float contrast) {
  if (!src || !src->data) return nullptr;
  // 原版域 ±1.0 (photoBasedAdjust 增益 1+|b| / NEON q·((1−c)+p·c))
  brightness = std::clamp(std::round(brightness * 10.f) / 10.f, -1.f, 1.f);
  contrast   = std::clamp(std::round(contrast * 10.f) / 10.f, -1.f, 1.f);
  const int ch = sccore::bpp(src);

  SCImage* out = sc_image_clone(src);
  if (!out) return nullptr;

  if (algo == 1) {
    // Photo 算法 (enchanceWithPhotoProcessing → photoBasedAdjust):
    // 对比度五档增益 {1.1..1.4} + NEON 亮度式 p·(1+|b|) − (b<0?|b|·255)
    // colorMode!=0 → Grayscale Photo (DB668 调整后 DF948 灰度化)
    int lvl = std::clamp((int)std::lround(contrast * 4.f), 0, 4);
    float gain = kPhotoGain[lvl];
    const float ab = std::fabs(brightness);
    const float mul = 1.f + ab;
    const float sub = (brightness < 0.f) ? ab * 255.f : 0.f;
    const int w = out->width, h = out->height;
    sccore::parallel_rows(h, [&](int y) {
      uint8_t* row = out->data + (size_t)y * out->rowBytes;
      for (int x = 0; x < w; ++x) {
        uint8_t* p = row + (size_t)x * ch;
        for (int c = 0; c < std::min(ch, 3); ++c)
          p[c] = clamp8(((p[c] - 128.f) * gain + 128.f) * mul - sub);
      }
    });
    if (colorMode != 0) to_gray_inplace(out, ch); // Grayscale Photo
    return out;
  }

  if (colorMode == 0) {
    // color: WB → illum → unsharp → denoise → b/c  (ColorDocumentFilter 链)
    white_balance(out, ch);
    illum_correct(out, ch);
    unsharp(out, ch, 0.45f, 2);  // 原版 σ2/amount×contentTex → 门控+钳制等效
    denoise(out, ch);
    // 原版: b/c 先量化到 0.1 档位 (round(b*10)/10)
    const float qb = std::round(brightness * 10.f) / 10.f;
    const float qc = std::round(contrast * 10.f) / 10.f;
    if (qb != 0.f || qc != 0.f) {
      // 原版 NEON 算式 (sub_1000DBA80):
      //   q = p·((1−c)+p·c)  [contrast = p↔p² 二次插值]
      //   out = 255·(q·(1+|b|) − (b<0 ? |b| : 0))
      const float ab = std::fabs(qb);
      const float sub = (qb < 0.f) ? ab * 255.f : 0.f;
      const float mul = 1.f + ab;
      const int w = out->width, h = out->height;
      sccore::parallel_rows(h, [&](int y) {
        uint8_t* row = out->data + (size_t)y * out->rowBytes;
        for (int x = 0; x < w; ++x) {
          uint8_t* p = row + (size_t)x * ch;
          for (int c = 0; c < std::min(ch, 3); ++c) {
            float pn = p[c] / 255.f;
            float q = pn * ((1.f - qc) + pn * qc);
            p[c] = clamp8(q * mul * 255.f - sub);
          }
        }
      });
    }
  } else {
    // gray / BW: Tilex (b/c ÷5, level=1.0) — 单通道灰度面处理 (原版 IP2GrayImage)
    const int w = out->width, h = out->height;
    std::vector<uint8_t> luma((size_t)w * h);
    sccore::parallel_rows(h, [&](int y) {
      const uint8_t* row = out->data + (size_t)y * out->rowBytes;
      for (int x = 0; x < w; ++x) {
        const uint8_t* p = row + (size_t)x * ch;
        luma[(size_t)y * w + x] = (ch >= 3) ? sccore::lum(p[0], p[1], p[2]) : p[0];
      }
    });
    // vImageEndsInContrastStretch_Planar8(src,dst,10,10):
    // 直方图两端各跳过 10 像素后线性拉伸到 [0,255] (convertImageToContrastGrayscale)
    {
      uint32_t hist[256] = {0};
      for (int i = 0; i < w * h; ++i) ++hist[luma[i]];
      int lo = 0, hi = 255;
      uint32_t acc = 0;
      for (; lo < 255 && acc <= 10; ++lo) acc += hist[lo];
      acc = 0;
      for (; hi > 0 && acc <= 10; --hi) acc += hist[hi];
      if (hi > lo) {
        const float k = 255.f / (hi - lo);
        sccore::parallel_rows(h, [&](int y) {
          uint8_t* lr = luma.data() + (size_t)y * w;
          for (int x = 0; x < w; ++x)
            lr[x] = clamp8((lr[x] - lo) * k);
        });
      }
    }
    tilex(luma.data(), w, h, 1.0f, brightness / 5.f, contrast / 5.f);
    if (colorMode == 2) {
      bw_convert(luma.data(), w, h);
      bw_median(luma.data(), w, h, 195.f); // 原版 midLevel=195
    }
    // 写回 (保持原格式)
    sccore::parallel_rows(h, [&](int y) {
      uint8_t* row = out->data + (size_t)y * out->rowBytes;
      const uint8_t* lr = luma.data() + (size_t)y * w;
      for (int x = 0; x < w; ++x) {
        uint8_t* p = row + (size_t)x * ch;
        if (ch >= 3) p[0] = p[1] = p[2] = lr[x];
        else p[0] = lr[x];
      }
    });
  }
  return out;
}
