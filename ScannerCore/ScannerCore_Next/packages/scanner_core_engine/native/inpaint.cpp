// inpaint.cpp — 擦除修复 (InpaintingFilter / LaMa 便携近似)
// 原版: LaMa_Fourier8/FP16 (512² image+mask → 512² RGB) 深度修复。
// 便携版: 分层扩散修复 — 掩膜区按 BFS 波前沿由外向内逐层用已知邻域
// 均值填充 (≈ Telea 快行进式的颜色传播), 尾步 3×3 平滑去台阶。
#include "sc_internal.h"
#include <vector>
#include <queue>
#include <array>
#include <cstring>
#include <cstdint>

namespace {

struct Q { int16_t x, y; };

} // namespace

// mask: w*h uint8 (非0=待修复区); 返回新图或 NULL
SC_API SCImage* sc_inpaint(const SCImage* src, const uint8_t* mask,
                           int32_t maskW, int32_t maskH) {
  using namespace sccore;
  if (!src || !src->data || !mask || maskW <= 0 || maskH <= 0) return nullptr;
  const int ch = bpp(src);
  const int w = src->width, h = src->height;
  SCImage* out = sc_image_clone(src);
  if (!out) return nullptr;

  // 掩膜缩放到图尺寸 (最近邻)
  std::vector<uint8_t> m((size_t)w * h);
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x)
      m[(size_t)y * w + x] =
          mask[(size_t)(y * maskH / h) * maskW + (x * maskW / w)] ? 1 : 0;

  // 8 连通分量逐个处理 — BFS 分层: known=非掩膜, 波前沿逐层推进
  const int dx8[8] = {-1,0,1,-1,1,-1,0,1}, dy8[8] = {-1,-1,-1,0,0,1,1,1};
  std::vector<uint8_t> done = m; // 1=未知(待填)
  std::queue<Q> frontier;
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      if (!done[(size_t)y * w + x]) continue;
      for (int k = 0; k < 8; ++k) {
        int nx = x + dx8[k], ny = y + dy8[k];
        if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
        if (!done[(size_t)ny * w + nx]) { frontier.push({(int16_t)x,(int16_t)y}); break; }
      }
    }
  // 分层填充 — 每层像素 = 已完成邻域均值 (颜色沿波前向内传播)
  while (!frontier.empty()) {
    const size_t n = frontier.size();
    std::vector<std::array<float,4>> layer(n);
    std::vector<Q> pts(n);
    std::vector<int> cnt(n);
    for (size_t i = 0; i < n; ++i) {
      Q q = frontier.front(); frontier.pop();
      pts[i] = q;
      float acc[4] = {0,0,0,0};
      int c = 0;
      for (int k = 0; k < 8; ++k) {
        int nx = q.x + dx8[k], ny = q.y + dy8[k];
        if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
        if (done[(size_t)ny * w + nx]) continue; // 仅已完成(已知)
        const uint8_t* p = out->data + (size_t)ny * out->rowBytes + (size_t)nx * ch;
        for (int cc = 0; cc < ch && cc < 4; ++cc) acc[cc] += p[cc];
        ++c;
      }
      for (int cc = 0; cc < 4; ++cc) layer[i][cc] = acc[cc];
      cnt[i] = c ? c : 1;
    }
    for (size_t i = 0; i < n; ++i) {
      uint8_t* p = out->data + (size_t)pts[i].y * out->rowBytes + (size_t)pts[i].x * ch;
      for (int cc = 0; cc < ch && cc < 4; ++cc)
        p[cc] = (uint8_t)std::min(255.f, layer[i][cc] / cnt[i] + 0.5f);
      done[(size_t)pts[i].y * w + pts[i].x] = 0;
      for (int k = 0; k < 8; ++k) {
        int nx = pts[i].x + dx8[k], ny = pts[i].y + dy8[k];
        if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
        if (done[(size_t)ny * w + nx] == 1) {
          done[(size_t)ny * w + nx] = 2; // 已入队下轮
          frontier.push({(int16_t)nx,(int16_t)ny});
        }
      }
    }
    // 状态2 → 1: 入队点回到"未知", 下轮被填
    for (int y2 = 0; y2 < h; ++y2)
      for (int x2 = 0; x2 < w; ++x2)
        if (done[(size_t)y2 * w + x2] == 2) done[(size_t)y2 * w + x2] = 1;
  }
  // 尾步平滑: 掩膜区 3×3 均值 (去 BFS 层台阶)
  std::vector<uint8_t> tmp((size_t)w * ch);
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      if (!m[(size_t)y * w + x]) continue;
      float acc[4] = {0,0,0,0};
      int c = 0;
      for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx) {
          int nx = x + dx, ny = y + dy;
          if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
          const uint8_t* p = out->data + (size_t)ny * out->rowBytes + (size_t)nx * ch;
          for (int cc = 0; cc < ch && cc < 4; ++cc) acc[cc] += p[cc];
          ++c;
        }
      uint8_t* p = out->data + (size_t)y * out->rowBytes + (size_t)x * ch;
      for (int cc = 0; cc < ch && cc < 4; ++cc)
        p[cc] = (uint8_t)std::min(255.f, acc[cc] / c + 0.5f);
    }
  return out;
}
