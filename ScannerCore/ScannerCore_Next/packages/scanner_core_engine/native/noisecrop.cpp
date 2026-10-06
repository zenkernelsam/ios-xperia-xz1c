// noisecrop.cpp — ⑤ 噪边裁剪
// 对应 analysis/07-噪边裁剪与页面尺寸.md (sub_100DAAF40 全解):
//   min<200 跳过; 150px 边带; 50px 侧缩; 行/列亮度均值投影;
//   归一化 /255.1; 后向差分; 跳过前5样本; |Δ|<0.005 判定; 每边上限30px;
//   纯缓冲裁剪, 不重采样不变换
#include "scanner_core.h"
#include "sc_internal.h"
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>


namespace {
constexpr int kBand   = 150;   // 边带宽度
constexpr int kInset  = 50;    // 侧向内缩
constexpr int kSkip   = 5;     // 跳过前5样本
constexpr float kDiff = 0.005f; // 差分阈值
constexpr int kMaxCrop = 30;   // 每边硬上限
}

// 从边向内扫描: 投影差分 |Δ|>=kDiff 的位置即噪声边界, 返回该边裁剪量
static int edge_crop_amount(const std::vector<float>& prof) {
  // prof: 由外向内的投影序列 (索引0=最边缘)
  int crop = 0;
  for (int i = kSkip; i < (int)prof.size() && i < kMaxCrop + kSkip; ++i) {
    float d = std::fabs(prof[i] - prof[i - 1]);
    if (d < kDiff) break;   // 进入平坦区 = 纸面
    crop = i - kSkip + 1;
  }
  return crop > kMaxCrop ? 0 : crop;  // 原版: 超30不裁, 非钳制
}

SC_API SCImage* sc_noise_crop(const SCImage* src) {
  if (!src || !src->data) return nullptr;
  const int w = src->width, h = src->height;
  if (std::min(w, h) < 200) return sc_image_clone(src);   // 原版: min<200 不裁

  const int ch = sccore::bpp(src);
  const int band = std::min(kBand, std::min(w, h) / 2);
  const int inset = std::min(kInset, std::min(w, h) / 4);

  // 四边投影: 每条剖面 = 边带内逐行/列的亮度均值 (侧缩 inset, 归一化/255.1)
  auto luma_at = [&](int x, int y) -> float {
    const uint8_t* p = src->data + (size_t)y * src->rowBytes + (size_t)x * ch;
    return ((ch >= 3) ? sccore::lum(p[0], p[1], p[2]) : (float)p[0]) / 255.1f;
  };
  auto row_mean = [&](int y, int x0, int x1) -> float {
    float s = 0; for (int x = x0; x < x1; ++x) s += luma_at(x, y);
    return s / std::max(1, x1 - x0);
  };
  auto col_mean = [&](int x, int y0, int y1) -> float {
    float s = 0; for (int y = y0; y < y1; ++y) s += luma_at(x, y);
    return s / std::max(1, y1 - y0);
  };

  std::vector<float> pTop(band), pBot(band), pL(band), pR(band);
  for (int i = 0; i < band; ++i) {
    pTop[i] = row_mean(i, inset, w - inset);              // 上→下
    pBot[i] = row_mean(h - 1 - i, inset, w - inset);      // 下→上
    pL[i]   = col_mean(i, inset, h - inset);              // 左→右
    pR[i]   = col_mean(w - 1 - i, inset, h - inset);      // 右→左
  }

  int ct = edge_crop_amount(pTop), cb = edge_crop_amount(pBot);
  int cl = edge_crop_amount(pL),  cr = edge_crop_amount(pR);

  int nw = w - cl - cr, nh = h - ct - cb;
  if (nw < 8 || nh < 8) return sc_image_clone(src);

  SCImage* out = sc_image_create(nw, nh, src->format);
  if (!out) return sc_image_clone(src);
  const int bpp_ = sccore::bpp(src);
  const int copyW = nw * bpp_;
  for (int y = 0; y < nh; ++y)
    std::memcpy(out->data + (size_t)y * out->rowBytes,
                src->data + (size_t)(y + ct) * src->rowBytes + (size_t)cl * bpp_,
                copyW);
  return out;
}

// ── FillImageInSizeStepOperation: aspectImageForSize: 白边 letterbox ──
// 画布 = src 保分辨率扩到 arW:arH; 图像居中, 余量白色填充
SC_API SCImage* sc_fill_canvas(const SCImage* src, int32_t arW, int32_t arH) {
  if (!src || !src->data) return nullptr;
  if (arW <= 0 || arH <= 0) return sc_image_clone(src);
  const int sw = src->width, sh = src->height;
  const double ar = (double)arW / arH;
  int cw = sw, ch = sh;
  const double srcAR = (double)sw / sh;
  if (srcAR < ar) cw = (int)std::lround(sh * ar);       // 太窄 → 左右补白
  else            ch = (int)std::lround(sw / ar);       // 太高 → 上下补白
  if (cw == sw && ch == sh) return sc_image_clone(src);
  SCImage* out = sc_image_create(cw, ch, src->format);
  if (!out) return sc_image_clone(src);
  const int bpp_ = sccore::bpp(src);
  const uint8_t white[4] = {255, 255, 255, 255};
  for (int y = 0; y < ch; ++y) {
    uint8_t* row = out->data + (size_t)y * out->rowBytes;
    for (int x = 0; x < cw; ++x) std::memcpy(row + (size_t)x * bpp_, white, bpp_);
  }
  const int ox = (cw - sw) / 2, oy = (ch - sh) / 2;
  const int copyW = sw * bpp_;
  for (int y = 0; y < sh; ++y) {
    std::memcpy(out->data + (size_t)(y + oy) * out->rowBytes + (size_t)ox * bpp_,
                src->data + (size_t)y * src->rowBytes, copyW);
  }
  return out;
}

// ── FillImageInSize 真身: aspectImageForSize + fill ──
// 原版: detectedSize(pt)×screenScale 画布; 图像 aspect-fit 缩放入内, 余量白边.
// cw/ch 为输出像素尺寸 (pt×3). 双线性缩放.
SC_API SCImage* sc_fit_canvas(const SCImage* src, int32_t cw, int32_t ch) {
  if (!src || !src->data || cw <= 0 || ch <= 0) return nullptr;
  const int sw = src->width, sh = src->height;
  const int bpp_ = sccore::bpp(src);
  const double scale = std::min((double)cw / sw, (double)ch / sh);
  const int dw = std::max(1, (int)std::lround(sw * scale));
  const int dh = std::max(1, (int)std::lround(sh * scale));
  SCImage* out = sc_image_create(cw, ch, src->format);
  if (!out) return nullptr;
  const uint8_t white[4] = {255, 255, 255, 255};
  for (int y = 0; y < ch; ++y) {
    uint8_t* row = out->data + (size_t)y * out->rowBytes;
    for (int x = 0; x < cw; ++x) std::memcpy(row + (size_t)x * bpp_, white, bpp_);
  }
  const int ox = (cw - dw) / 2, oy = (ch - dh) / 2;
  for (int y = 0; y < dh; ++y) {
    const double fy = (y + 0.5) / scale - 0.5;
    const int y0 = (int)std::floor(fy), y1 = y0 + 1;
    const double wy = fy - y0;
    const int cy0 = std::clamp(y0, 0, sh - 1), cy1 = std::clamp(y1, 0, sh - 1);
    const uint8_t* r0 = src->data + (size_t)cy0 * src->rowBytes;
    const uint8_t* r1 = src->data + (size_t)cy1 * src->rowBytes;
    uint8_t* orow = out->data + (size_t)(y + oy) * out->rowBytes;
    for (int x = 0; x < dw; ++x) {
      const double fx = (x + 0.5) / scale - 0.5;
      const int x0 = (int)std::floor(fx), x1 = x0 + 1;
      const double wx = fx - x0;
      const int cx0 = std::clamp(x0, 0, sw - 1), cx1 = std::clamp(x1, 0, sw - 1);
      uint8_t* d = orow + (size_t)(x + ox) * bpp_;
      const uint8_t* p00 = r0 + (size_t)cx0 * bpp_;
      const uint8_t* p01 = r0 + (size_t)cx1 * bpp_;
      const uint8_t* p10 = r1 + (size_t)cx0 * bpp_;
      const uint8_t* p11 = r1 + (size_t)cx1 * bpp_;
      for (int c = 0; c < bpp_; ++c) {
        const double top = p00[c] + (p01[c] - p00[c]) * wx;
        const double bot = p10[c] + (p11[c] - p10[c]) * wx;
        d[c] = (uint8_t)std::clamp(top + (bot - top) * wy + 0.5, 0.0, 255.0);
      }
    }
  }
  return out;
}
