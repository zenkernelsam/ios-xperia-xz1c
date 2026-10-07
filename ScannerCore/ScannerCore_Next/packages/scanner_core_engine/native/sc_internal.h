// sc_internal.h — 引擎内部共享工具声明
#pragma once
#include "scanner_core.h"
#include <stdint.h>
#include <thread>
#include <vector>
#include <algorithm>

namespace sccore {

int bpp(const SCImage*);                                   // scanner_core.cpp
uint8_t* to_luma(const SCImage* src);                      // w*h 灰度平面
uint8_t* resize_gray(const uint8_t* src, int32_t sw, int32_t sh,
                     int32_t dw, int32_t dh);              // 双线性缩放

// BT.601 亮度 (与原版 YCbCr 亮度通路一致)
inline uint8_t lum(uint8_t r, uint8_t g, uint8_t b) {
  return (uint8_t)((77 * r + 150 * g + 29 * b + 128) >> 8);
}

// Otsu 阈值 (w*h 8bit 灰度) — 多模块共用 (detect/denoise 门控)
inline int otsu_threshold(const uint8_t* g, int w, int h) {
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

// 行带并行: 把 [0,h) 切成 ≤8 段跑 std::thread —— 对应原版 GCD 行带并行
template <typename F>
inline void parallel_rows(int h, F&& row_fn) {
  unsigned nt = std::thread::hardware_concurrency();
  if (nt == 0) nt = 4;
  nt = std::min(nt, 8u);
  if (h < 48 || nt == 1) {
    for (int y = 0; y < h; ++y) row_fn(y);
    return;
  }
  int band = (h + (int)nt - 1) / (int)nt;
  std::vector<std::thread> pool;
  for (unsigned t = 0; t < nt; ++t) {
    int y0 = t * band, y1 = std::min(h, y0 + band);
    if (y0 >= y1) break;
    pool.emplace_back([y0, y1, &row_fn] {
      for (int y = y0; y < y1; ++y) row_fn(y);
    });
  }
  for (auto& t : pool) t.join();
}

} // namespace sccore
