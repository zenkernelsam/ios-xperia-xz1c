// rotation.cpp — 页面朝向检测 (SPImageRotationDetector, rotation_detector_v1_fp16)
// 原版: 454×454 CoreML 4类分类 {0°,90°,180°,270°}。
// 便携近似: 投影剖面文本行结构分 — 正文行产生横向墨迹条带,
// 行和序列的差分能量在"文字水平"取向下最大; 180° 以行首(左)墨迹
// 起始点分布的不对称性区分 (段落首行缩进/标题偏上)。
#include "sc_internal.h"
#include <cmath>
#include <vector>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <algorithm>

namespace sccore {

static void rot90cw(const uint8_t* s, uint8_t* d, int w, int h) {
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x)
      d[(size_t)x * h + (h - 1 - y)] = s[(size_t)y * w + x];
}

// 行剖面规整度: 行和序列的归一化方差 var/mean²
// 文字水平 → 行墨迹带交替 → var 高; 照片/无结构 → var 低 (~0.2)
// 实测: 文字页 1.7-2.0(正) vs 0.7(转90), 照片各取向 ~0.22 无差异
static double profile_var(const std::vector<int>& sums) {
  double mean = 0;
  for (int v : sums) mean += v;
  mean = std::max(1.0, mean / sums.size());
  double var = 0;
  for (int v : sums) { double d = v - mean; var += d * d; }
  var /= sums.size();
  return var / (mean * mean);
}

// 上半密度不对称 (top-bot)/(top+bot): >0 上重 = 正向文字 (标题/页眉偏上)
static double top_asym(const std::vector<uint8_t>& bw, int w, int h) {
  double top = 0, bot = 0;
  for (int y = 0; y < h; ++y) {
    const uint8_t* r = bw.data() + (size_t)y * w;
    int s = 0;
    for (int x = 0; x < w; ++x) s += r[x] ? 1 : 0;
    (y < h / 2 ? top : bot) += s;
  }
  return (top - bot) / std::max(1.0, top + bot);
}

} // namespace sccore

// 返回建议的逆时针旋转角 {0,90,180,270}; 低置信返回 0
// 判定链 (替代旧 diffE/mean — 旧指标在横版文档/照片上误转 90°):
//   ① 墨迹量文本区间 [0.5%,40%] — 照片 Otsu 后 ~50% 直接出局
//   ② var(行和)/var(列和) 比 → 文字轴向: varC>1.4×varR=竖排需±90
//      varR>1.4×varC=横排只需判 0/180; 都不够强=max<0.5 非文本 → 0
//   ③ 方向: 转正后应"上重下轻"(asym>0); |差|<0.05 不分辨 → 0 (保守)
SC_API int32_t sc_detect_rotation(const SCImage* src) {
  using namespace sccore;
  if (!src || !src->data) return 0;
  const int ch = bpp(src);
  const int W = 256, H = 256;
  // 拉伸到 256×256 灰度
  std::vector<uint8_t> g((size_t)W * H);
  for (int y = 0; y < H; ++y) {
    const uint8_t* row = src->data + (size_t)(y * src->height / H) * src->rowBytes;
    for (int x = 0; x < W; ++x) {
      const uint8_t* p = row + (size_t)(x * src->width / W) * ch;
      g[(size_t)y * W + x] = (ch >= 3) ? lum(p[0], p[1], p[2]) : p[0];
    }
  }
  // Otsu 阈值 → 二值 (墨迹=1)
  uint32_t hist[256] = {0};
  for (int i = 0; i < W * H; ++i) ++hist[g[i]];
  int total = W * H, sum = 0;
  for (int i = 0; i < 256; ++i) sum += i * hist[i];
  double sumB = 0, wB = 0, best = 0;
  int thr = 128;
  for (int t = 0; t < 256; ++t) {
    wB += hist[t];
    if (!wB) continue;
    double wF = total - wB;
    if (!wF) break;
    sumB += t * hist[t];
    double mB = sumB / wB, mF = (sum - sumB) / wF;
    double v = wB * wF * (mB - mF) * (mB - mF);
    if (v > best) { best = v; thr = t; }
  }
  std::vector<uint8_t> bw0((size_t)W * H);
  int ink = 0;
  for (int i = 0; i < W * H; ++i) { bw0[i] = g[i] < thr ? 1 : 0; ink += bw0[i]; }
  // 墨迹量须在文本区间: 过少=空白, 过多(~50%)=照片/图形页 → 不旋转
  const double inkF = (double)ink / (W * H);
  if (inkF < 0.005 || inkF > 0.40) return 0;

  // 行/列投影剖面方差 (var/mean²): 文字行方向占优侧 var 高 2.4×+
  std::vector<int> rowsum(H, 0), colsum(W, 0);
  for (int y = 0; y < H; ++y) {
    const uint8_t* r = bw0.data() + (size_t)y * W;
    for (int x = 0; x < W; ++x)
      if (r[x]) { ++rowsum[y]; ++colsum[x]; }
  }
  const double varR = profile_var(rowsum), varC = profile_var(colsum);
  const double varMax = std::max(varR, varC);
  if (getenv("SC_DEBUG_ROT"))
    fprintf(stderr, "[rot] ink=%.1f%% varR=%.3f varC=%.3f\n",
            inkF * 100, varR, varC);
  if (varMax < 0.5) return 0; // 无文字行结构 (照片/渐变/纯色块)

  // ±90 是危险判定 (错判=横版被扭成竖版) → 要求 1.6× 强证据;
  // 0/180 不改 AR → 1.3× 即可
  if (varC > varR * 1.6) {
    // 竖排文字 → 页面躺倒需 ±90. 方向: 两候选转正后挑"上重"者,
    // 不对称差异过小 → 无法分辨正反 → 保守不转
    std::vector<uint8_t> cw((size_t)W * H), ccw((size_t)W * H);
    rot90cw(bw0.data(), cw.data(), W, H);
    for (int y = 0; y < H; ++y)             // ccw90 = cw270
      for (int x = 0; x < W; ++x)
        ccw[(size_t)(W - 1 - x) * H + y] = bw0[(size_t)y * W + x];
    const double aCW = top_asym(cw, H, W);
    const double aCCW = top_asym(ccw, H, W);
    if (std::fabs(aCW - aCCW) < 0.05) return 0;
    return aCW > aCCW ? 270 : 90; // 顺时针转正=ccw270, 逆时针=ccw90
  }
  if (varR > varC * 1.3) {
    // 横排文字 → 只需判 0/180: 下重=倒置 → 180
    const double a = top_asym(bw0, W, H);
    if (a < -0.10) return 180;
    return 0;
  }
  return 0; // 轴向不明 (方格/表格类) → 不动
}

// 90° 步进旋转 (degCcw ∈ {0,90,180,270}, 逆时针)
SC_API SCImage* sc_rotate(const SCImage* src, int32_t degCcw) {
  using namespace sccore;
  if (!src || !src->data) return nullptr;
  int k = ((degCcw / 90) % 4 + 4) % 4;
  if (k == 0) return sc_image_clone(src);
  const int ch = bpp(src);
  const int w = src->width, h = src->height;
  const int ow = (k % 2) ? h : w, oh = (k % 2) ? w : h;
  SCImage* out = sc_image_create(ow, oh, src->format);
  if (!out) return nullptr;
  // ccw90: (x,y)→(y, w-1-x); ccw180: (x,y)→(w-1-x,h-1-y); ccw270(=cw90): (x,y)→(h-1-y, x)
  parallel_rows(src->height, [&](int y) {
    const uint8_t* row = src->data + (size_t)y * src->rowBytes;
    for (int x = 0; x < w; ++x) {
      const uint8_t* p = row + (size_t)x * ch;
      int dx, dy;
      if (k == 1)      { dx = y;     dy = w - 1 - x; }
      else if (k == 2) { dx = w-1-x; dy = h - 1 - y; }
      else             { dx = h-1-y; dy = x;         }
      uint8_t* d = out->data + (size_t)dy * out->rowBytes + (size_t)dx * ch;
      for (int c = 0; c < ch; ++c) d[c] = p[c];
    }
  });
  return out;
}
