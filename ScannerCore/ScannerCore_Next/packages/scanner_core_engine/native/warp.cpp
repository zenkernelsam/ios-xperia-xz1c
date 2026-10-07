// warp.cpp — ② 透视矫正 quadWarp
// 对应 analysis/03-几何校正.md: 四角单应变换, 反向映射逐像素采样
// interp=0 最近邻(原版 CPU 兜底 sub_100DB278 同款, 无插值)
// interp=1 双线性 (视觉品质优先)
#include "scanner_core.h"
#include "sc_internal.h"
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>


namespace {

// 由四角点解 3x3 单应 (DLT, 8 未知数高斯消元)
// src四角(归一化) -> dst矩形(0,0)(W,0)(W,H)(0,H)
static bool solve_homography(const SCPoint* s, float W, float H, float M[9]) {
  // dst 点: TL(0,0) TR(W,0) BR(W,H) BL(0,H)
  const float dx[4] = {0.f, W, W, 0.f};
  const float dy[4] = {0.f, 0.f, H, H};
  double A[8][9]; // 8 方程
  for (int i = 0; i < 4; ++i) {
    double sx = s[i].x, sy = s[i].y;
    A[2*i][0] = sx;  A[2*i][1] = sy;  A[2*i][2] = 1;
    A[2*i][3] = A[2*i][4] = A[2*i][5] = 0;
    A[2*i][6] = -sx * dx[i]; A[2*i][7] = -sy * dx[i]; A[2*i][8] = dx[i];
    A[2*i+1][0] = A[2*i+1][1] = A[2*i+1][2] = 0;
    A[2*i+1][3] = sx; A[2*i+1][4] = sy; A[2*i+1][5] = 1;
    A[2*i+1][6] = -sx * dy[i]; A[2*i+1][7] = -sy * dy[i]; A[2*i+1][8] = dy[i];
  }
  // 高斯消元带主元
  for (int c = 0; c < 8; ++c) {
    int piv = c;
    for (int r = c + 1; r < 8; ++r)
      if (std::fabs(A[r][c]) > std::fabs(A[piv][c])) piv = r;
    if (std::fabs(A[piv][c]) < 1e-12) return false;
    if (piv != c) for (int j = c; j < 9; ++j) std::swap(A[piv][j], A[c][j]);
    for (int r = 0; r < 8; ++r) {
      if (r == c) continue;
      double f = A[r][c] / A[c][c];
      for (int j = c; j < 9; ++j) A[r][j] -= f * A[c][j];
    }
  }
  for (int i = 0; i < 8; ++i) M[i] = (float)(A[i][8] / A[i][i]);
  M[8] = 1.f;
  return true;
}

// 求逆 3x3
static bool invert3(const float M[9], float N[9]) {
  float a=M[0],b=M[1],c=M[2],d=M[3],e=M[4],f=M[5],g=M[6],h=M[7],i=M[8];
  float det = a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);
  if (std::fabs(det) < 1e-12f) return false;
  float inv = 1.f/det;
  N[0]=(e*i-f*h)*inv; N[1]=(c*h-b*i)*inv; N[2]=(b*f-c*e)*inv;
  N[3]=(f*g-d*i)*inv; N[4]=(a*i-c*g)*inv; N[5]=(c*d-a*f)*inv;
  N[6]=(d*h-e*g)*inv; N[7]=(b*g-a*h)*inv; N[8]=(a*e-b*d)*inv;
  return true;
}

} // namespace

// 四角规范化: 任意输入序 → TL,TR,BR,BL
// BUG-3 根治: min(x+y) 找 TL 对梯形/倾斜四边形会误判 (真实 TL 未必是
// min(x+y)), 导致 warp 输出旋 90°/镜像. 先按质心角序取一致环序
// (对凸四边形必得 TL→TR→BR→BL 或镜像), 再 min(x+y) 定起点.
// 对所有 quad 来源 (检测/吸附/预览hint/用户编辑/书页劈分) 均安全.
static void normalize_quad_order(const SCQuad* in, SCPoint out[4]) {
  SCPoint c[4];
  std::copy(in->corners, in->corners + 4, c);
  float cx = 0, cy = 0;
  for (int i = 0; i < 4; ++i) { cx += c[i].x; cy += c[i].y; }
  cx /= 4; cy /= 4;
  // 质心角序 (y 向下坐标的顺时针 = atan2 升序)
  std::sort(c, c + 4, [cx, cy](const SCPoint& a, const SCPoint& b) {
    return std::atan2(a.y - cy, a.x - cx) < std::atan2(b.y - cy, b.x - cx);
  });
  // 环序首点 = 几何左上 (min x+y)
  int tl = 0;
  for (int i = 1; i < 4; ++i)
    if (c[i].x + c[i].y < c[tl].x + c[tl].y) tl = i;
  for (int i = 0; i < 4; ++i) out[i] = c[(tl + i) % 4];
}

SC_API SCImage* sc_quad_warp(const SCImage* src, const SCQuad* quad,
                             int32_t outW, int32_t outH, int32_t interp,
                             int32_t pageMode) {
  if (!src || !src->data || !quad) return nullptr;
  const int ch = sccore::bpp(src);
  const int sw = src->width, sh = src->height;

  // 输入角序规范化 (BUG-3) — 上游空间/来源差异不再能翻转输出
  SCPoint ord[4];
  normalize_quad_order(quad, ord);

  // 四角转像素坐标
  SCPoint px[4];
  for (int i = 0; i < 4; ++i) {
    px[i].x = ord[i].x * (sw - 1);
    px[i].y = ord[i].y * (sh - 1);
  }
  // 自动输出尺寸: 四边形包围盒 (maxX−minX)×(maxY−minY) & ~7
  // — ip2quadWarpForImage: CIPerspectiveCorrection extent = 变换后四角包围盒
  if (outW <= 0 || outH <= 0) {
    float x0 = px[0].x, x1 = px[0].x, y0 = px[0].y, y1 = px[0].y;
    for (int i = 1; i < 4; ++i) {
      x0 = std::min(x0, px[i].x); x1 = std::max(x1, px[i].x);
      y0 = std::min(y0, px[i].y); y1 = std::max(y1, px[i].y);
    }
    if (outW <= 0) outW = (int32_t)std::lround(x1 - x0);
    if (outH <= 0) outH = (int32_t)std::lround(y1 - y0);
  }
  // 输出按 8 像素对齐 (原版 CPU 兜底行为)
  outW = std::max(8, outW & ~7);
  outH = std::max(8, outH & ~7);

  // pageMode=1: pageSizeForDocumentSize:selectedPageSize: 1:1 移植
  // PageSizes.plist 表 + |pageAR/docAR − 1| < 0.06 (正/反向) 匹配;
  // 无匹配 → 地区回退 (US=612×792 Letter, 否则 598×843 A4);
  // 输出 AR 吸附到页 AR 且保持文档朝向 ((docW>docH)^(pageH>pageW) → 交换)
  static const struct { float w, h; } kPages[] = {
    {598,843},{612,792},{612,1008},{843,1188},
    {422,598},{1224,792},{793,1224},{241,156}};  // plist 顺序: A4,Letter,Legal,A3,A5,Ledger,Tabloid,BizCard
  if (pageMode >= 2 && pageMode < 2 + (int)(sizeof(kPages)/sizeof(kPages[0]))) {
    // 用户手动选定页 (didChangePageSize→setSize): 强制该页 AR, 保朝向
    const auto& p = kPages[pageMode - 2];
    const float ar = (float)outW / outH;
    const float targetAR = ar > 1.f ? std::max(p.w, p.h) / std::min(p.w, p.h)
                                    : std::min(p.w, p.h) / std::max(p.w, p.h);
    outH = std::max(8, (int32_t)(outW / targetAR) & ~7);
  } else if (pageMode == 1) {
    float ar = (float)outW / outH;
    float targetAR = 0.f;
    if (ar <= 2.f && 1.f / ar <= 2.f) {
      for (auto& p : kPages) {
        float par = p.w / p.h;
        if (std::fabs(par / ar - 1.f) < 0.06f ||
            std::fabs(1.f / par / ar - 1.f) < 0.06f) {
          // 匹配页: 保持文档朝向 — 横文档取长/短, 竖文档取短/长
          targetAR = ar > 1.f ? std::max(p.w, p.h) / std::min(p.w, p.h)
                              : std::min(p.w, p.h) / std::max(p.w, p.h);
          break;
        }
      }
      // 无匹配 → 原版 RDGetFittedSize: 等比缩进页框 → AR 保留 = 直通
      // (detectedSize 仅定 PDF 页尺寸, 像素不动)
      if (targetAR != 0.f)
        outH = std::max(8, (int32_t)(outW / targetAR) & ~7);
    }
    // 极端 AR (>2): 原版长边钳 284pt — 像素域等效: 长边 ≤ 2× 短边
    else {
      if (ar > 2.f) outW = std::max(8, (int32_t)(outH * 2.f) & ~7);
      else outH = std::max(8, (int32_t)(outW * 2.f) & ~7);
    }
  }

  SCImage* out = sc_image_create(outW, outH, src->format);
  if (!out) return nullptr;

  // dst->src 逆单应
  float H[9], Hi[9];
  if (!solve_homography(px, (float)outW, (float)outH, H) || !invert3(H, Hi)) {
    sc_image_free(out);
    return sc_image_clone(src);
  }

  const uint8_t* sdata = src->data;
  const int srb = src->rowBytes;
  sccore::parallel_rows((int)outH, [&](int32_t y) {
    uint8_t* orow = out->data + (size_t)y * out->rowBytes;
    for (int32_t x = 0; x < outW; ++x) {
      float w = Hi[6] * x + Hi[7] * y + Hi[8];
      float sx = (Hi[0] * x + Hi[1] * y + Hi[2]) / w;
      float sy = (Hi[3] * x + Hi[4] * y + Hi[5]) / w;
      uint8_t* d = orow + (size_t)x * ch;
      if (interp == 0) {
        // 最近邻 — 原版兜底同款
        int ix = std::clamp((int)(sx + 0.5f), 0, sw - 1);
        int iy = std::clamp((int)(sy + 0.5f), 0, sh - 1);
        std::memcpy(d, sdata + (size_t)iy * srb + (size_t)ix * ch, ch);
      } else if (interp == 2) {
        // 双三次 Catmull-Rom 4×4 — 近似原版 CI Lanczos, 文字边缘更锐
        int ix = (int)std::floor(sx), iy = (int)std::floor(sy);
        float fx = sx - (float)ix, fy = sy - (float)iy;
        auto wk = [](float t, float w[4]) {
          // a=-0.5 核: w0..w3 对应 t+1, t, 1-t, 2-t
          float t2 = t * t, t3 = t2 * t;
          w[0] = -0.5f * t3 + t2 - 0.5f * t;
          w[1] = 1.5f * t3 - 2.5f * t2 + 1.f;
          w[2] = -1.5f * t3 + 2.f * t2 + 0.5f * t;
          w[3] = 0.5f * t3 - 0.5f * t2;
        };
        float wx[4], wy[4];
        wk(fx, wx); wk(fy, wy);
        for (int c = 0; c < ch; ++c) {
          float acc = 0.f;
          for (int j = 0; j < 4; ++j) {
            int yy = std::clamp(iy - 1 + j, 0, sh - 1);
            const uint8_t* row = sdata + (size_t)yy * srb;
            for (int i = 0; i < 4; ++i) {
              int xx = std::clamp(ix - 1 + i, 0, sw - 1);
              acc += wy[j] * wx[i] * row[(size_t)xx * ch + c];
            }
          }
          d[c] = (uint8_t)std::clamp(acc + 0.5f, 0.f, 255.f);
        }
      } else {
        // 双线性
        sx = std::clamp(sx, 0.f, (float)(sw - 1));
        sy = std::clamp(sy, 0.f, (float)(sh - 1));
        int x0 = (int)sx, y0 = (int)sy;
        int x1 = std::min(x0 + 1, sw - 1), y1 = std::min(y0 + 1, sh - 1);
        float wx = sx - x0, wy = sy - y0;
        const uint8_t* p00 = sdata + (size_t)y0 * srb + (size_t)x0 * ch;
        const uint8_t* p01 = sdata + (size_t)y0 * srb + (size_t)x1 * ch;
        const uint8_t* p10 = sdata + (size_t)y1 * srb + (size_t)x0 * ch;
        const uint8_t* p11 = sdata + (size_t)y1 * srb + (size_t)x1 * ch;
        for (int c = 0; c < ch; ++c)
          d[c] = (uint8_t)(p00[c] * (1-wx) * (1-wy) + p01[c] * wx * (1-wy) +
                           p10[c] * (1-wx) * wy + p11[c] * wx * wy + 0.5f);
      }
    }
  });
  return out;
}
