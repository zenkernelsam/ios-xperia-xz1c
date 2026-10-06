// scanner_core.cpp — 公共基础设施: SCImage 生命周期 + 内部工具
#include "scanner_core.h"
#include "sc_internal.h"
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>

static int bytes_per_pixel(int32_t format) {
  switch (format) {
    case 0: case 1: return 4;
    case 3: return 3;
    case 2: default: return 1;
  }
}

SC_API SCImage* sc_image_create(int32_t w, int32_t h, int32_t format) {
  if (w <= 0 || h <= 0) return nullptr;
  auto* img = static_cast<SCImage*>(std::malloc(sizeof(SCImage)));
  if (!img) return nullptr;
  const int bpp = bytes_per_pixel(format);
  img->width = w;
  img->height = h;
  img->rowBytes = w * bpp;
  img->format = format;
  img->data = static_cast<uint8_t*>(std::malloc((size_t)img->rowBytes * h));
  if (!img->data) { std::free(img); return nullptr; }
  return img;
}

SC_API void sc_image_free(SCImage* img) {
  if (!img) return;
  std::free(img->data);
  std::free(img);
}

SC_API uint8_t* sc_image_data(SCImage* img) { return img ? img->data : nullptr; }

SC_API SCImage* sc_image_clone(const SCImage* src) {
  if (!src || !src->data) return nullptr;
  SCImage* dst = sc_image_create(src->width, src->height, src->format);
  if (!dst) return nullptr;
  const int bpp = bytes_per_pixel(src->format);
  if (dst->rowBytes == src->rowBytes) {
    std::memcpy(dst->data, src->data, (size_t)src->rowBytes * src->height);
  } else {
    const int copy = std::min(dst->rowBytes, src->rowBytes);
    for (int32_t y = 0; y < src->height; ++y)
      std::memcpy(dst->data + (size_t)y * dst->rowBytes,
                  src->data + (size_t)y * src->rowBytes, copy);
  }
  (void)bpp;
  return dst;
}

SC_API void sc_version(char* buf, int32_t len) {
  if (!buf || len <= 0) return;
  const char* v = "scanner_core_engine 0.1.0 (ScannerCore-Next)";
  std::strncpy(buf, v, (size_t)len - 1);
  buf[len - 1] = '\0';
}

// ── 内部公用 ────────────────────────────────────────────
namespace sccore {

int bpp(const SCImage* i) { return bytes_per_pixel(i->format); }

// 任意格式 → 灰度平面 (w*h)
uint8_t* to_luma(const SCImage* src) {
  auto* out = static_cast<uint8_t*>(std::malloc((size_t)src->width * src->height));
  if (!out) return nullptr;
  const int ch = bpp(src);
  for (int32_t y = 0; y < src->height; ++y) {
    const uint8_t* row = src->data + (size_t)y * src->rowBytes;
    uint8_t* orow = out + (size_t)y * src->width;
    if (ch == 1) { std::memcpy(orow, row, src->width); continue; }
    for (int32_t x = 0; x < src->width; ++x) {
      const uint8_t* p = row + (size_t)x * ch;
      orow[x] = (ch >= 3) ? lum(p[0], p[1], p[2]) : p[0];
    }
  }
  return out;
}

// 双线性缩放灰度平面
uint8_t* resize_gray(const uint8_t* src, int32_t sw, int32_t sh,
                            int32_t dw, int32_t dh) {
  auto* out = static_cast<uint8_t*>(std::malloc((size_t)dw * dh));
  if (!out) return nullptr;
  const float fx = (float)sw / dw, fy = (float)sh / dh;
  for (int32_t y = 0; y < dh; ++y) {
    float sy = (y + 0.5f) * fy - 0.5f;
    sy = std::clamp(sy, 0.f, (float)(sh - 1));
    int y0 = (int)sy, y1 = std::min(y0 + 1, sh - 1);
    float wy = sy - y0;
    for (int32_t x = 0; x < dw; ++x) {
      float sx = (x + 0.5f) * fx - 0.5f;
      sx = std::clamp(sx, 0.f, (float)(sw - 1));
      int x0 = (int)sx, x1 = std::min(x0 + 1, sw - 1);
      float wx = sx - x0;
      float v00 = src[(size_t)y0 * sw + x0], v01 = src[(size_t)y0 * sw + x1];
      float v10 = src[(size_t)y1 * sw + x0], v11 = src[(size_t)y1 * sw + x1];
      out[(size_t)y * dw + x] = (uint8_t)(v00 * (1 - wx) * (1 - wy) + v01 * wx * (1 - wy) +
                                        v10 * (1 - wx) * wy + v11 * wx * wy + 0.5f);
    }
  }
  return out;
}

} // namespace sccore

// 通用缩放 — 降采样走面积盒均值(保文档边缘), 放大走双线性.
// 用途: 16MP 原图进流水线前压到工作分辨率 (~2560), 全链提速.
SC_API SCImage* sc_resize(const SCImage* src, int32_t dw, int32_t dh) {
  if (!src || !src->data || dw <= 0 || dh <= 0) return nullptr;
  if (dw == src->width && dh == src->height) return sc_image_clone(src);
  SCImage* out = sc_image_create(dw, dh, src->format);
  if (!out) return nullptr;
  const int ch = sccore::bpp(src);
  const int sw = src->width, sh = src->height;
  const double rx = (double)sw / dw, ry = (double)sh / dh;
  const bool down = rx > 1.0 || ry > 1.0;
  sccore::parallel_rows(dh, [&](int32_t y) {
    uint8_t* orow = out->data + (size_t)y * out->rowBytes;
    if (down) {
      // 面积盒均值: dst 像素覆盖的 src 矩形全采样
      int sy0 = (int)(y * ry), sy1 = std::max(sy0 + 1, (int)std::ceil((y + 1) * ry));
      sy0 = std::clamp(sy0, 0, sh - 1); sy1 = std::clamp(sy1, 1, sh);
      for (int32_t x = 0; x < dw; ++x) {
        int sx0 = (int)(x * rx), sx1 = std::max(sx0 + 1, (int)std::ceil((x + 1) * rx));
        sx0 = std::clamp(sx0, 0, sw - 1); sx1 = std::clamp(sx1, 1, sw);
        int acc[4] = {0, 0, 0, 0};
        int cnt = 0;
        for (int yy = sy0; yy < sy1; ++yy) {
          const uint8_t* r = src->data + (size_t)yy * src->rowBytes;
          for (int xx = sx0; xx < sx1; ++xx) {
            const uint8_t* p = r + (size_t)xx * ch;
            for (int c = 0; c < ch && c < 4; ++c) acc[c] += p[c];
          }
          cnt += sx1 - sx0;
        }
        uint8_t* d = orow + (size_t)x * ch;
        for (int c = 0; c < ch; ++c) d[c] = (uint8_t)(acc[c] / std::max(1, cnt));
      }
    } else {
      for (int32_t x = 0; x < dw; ++x) {
        double fy = (y + 0.5) * ry - 0.5, fx = (x + 0.5) * rx - 0.5;
        fy = std::clamp(fy, 0.0, (double)(sh - 1));
        fx = std::clamp(fx, 0.0, (double)(sw - 1));
        int y0 = (int)fy, y1 = std::min(y0 + 1, sh - 1);
        int x0 = (int)fx, x1 = std::min(x0 + 1, sw - 1);
        double wy = fy - y0, wx = fx - x0;
        const uint8_t* p00 = src->data + (size_t)y0 * src->rowBytes + (size_t)x0 * ch;
        const uint8_t* p01 = src->data + (size_t)y0 * src->rowBytes + (size_t)x1 * ch;
        const uint8_t* p10 = src->data + (size_t)y1 * src->rowBytes + (size_t)x0 * ch;
        const uint8_t* p11 = src->data + (size_t)y1 * src->rowBytes + (size_t)x1 * ch;
        uint8_t* d = orow + (size_t)x * ch;
        for (int c = 0; c < ch; ++c) {
          double top = p00[c] + (p01[c] - p00[c]) * wx;
          double bot = p10[c] + (p11[c] - p10[c]) * wx;
          d[c] = (uint8_t)std::clamp(top + (bot - top) * wy + 0.5, 0.0, 255.0);
        }
      }
    }
  });
  return out;
}

SC_API SCImage* sc_yuv420_to_rgba(
    const uint8_t* y, int32_t yRowStride,
    const uint8_t* u, const uint8_t* v, int32_t uvRowStride, int32_t uvPixStride,
    int32_t w, int32_t h) {
  SCImage* out = sc_image_create(w, h, 0);
  if (!out || !y || !u || !v) return out;
  for (int32_t j = 0; j < h; ++j) {
    const uint8_t* yrow = y + (size_t)j * yRowStride;
    const uint8_t* urow = u + (size_t)(j / 2) * uvRowStride;
    const uint8_t* vrow = v + (size_t)(j / 2) * uvRowStride;
    uint8_t* orow = out->data + (size_t)j * out->rowBytes;
    for (int32_t i = 0; i < w; ++i) {
      int Y = yrow[i];
      int U = urow[(i / 2) * uvPixStride] - 128;
      int V = vrow[(i / 2) * uvPixStride] - 128;
      // BT.601 整数化
      int r = Y + (359 * V >> 8);
      int g = Y - (88 * U >> 8) - (183 * V >> 8);
      int b = Y + (454 * U >> 8);
      uint8_t* p = orow + (size_t)i * 4;
      p[0] = (uint8_t)std::clamp(r, 0, 255);
      p[1] = (uint8_t)std::clamp(g, 0, 255);
      p[2] = (uint8_t)std::clamp(b, 0, 255);
      p[3] = 255;
    }
  }
  return out;
}
