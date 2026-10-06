// bench2.cpp — 竖拍 A4 → 流水线输出朝向/宽高比复现
// 复刻 Dart runPipelineJob 步骤序, 打印每步尺寸+旋转判定
#include "scanner_core.h"
#include "sc_internal.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

static bool solve_homography_fwd(const float* sx, const float* sy,
                                 const float* dx, const float* dy, double M[9]) {
  double A[8][9];
  for (int i = 0; i < 4; ++i) {
    A[2*i][0]=sx[i]; A[2*i][1]=sy[i]; A[2*i][2]=1;
    A[2*i][3]=A[2*i][4]=A[2*i][5]=0;
    A[2*i][6]=-sx[i]*dx[i]; A[2*i][7]=-sy[i]*dx[i]; A[2*i][8]=dx[i];
    A[2*i+1][0]=A[2*i+1][1]=A[2*i+1][2]=0;
    A[2*i+1][3]=sx[i]; A[2*i+1][4]=sy[i]; A[2*i+1][5]=1;
    A[2*i+1][6]=-sx[i]*dy[i]; A[2*i+1][7]=-sy[i]*dy[i]; A[2*i+1][8]=dy[i];
  }
  for (int c = 0; c < 8; ++c) {
    int piv = c;
    for (int r = c+1; r < 8; ++r)
      if (std::fabs(A[r][c]) > std::fabs(A[piv][c])) piv = r;
    if (std::fabs(A[piv][c]) < 1e-12) return false;
    if (piv != c) for (int j=c;j<9;++j) std::swap(A[piv][j],A[c][j]);
    for (int r = 0; r < 8; ++r) {
      if (r == c) continue;
      double f = A[r][c]/A[c][c];
      for (int j = c; j < 9; ++j) A[r][j] -= f*A[c][j];
    }
  }
  for (int i = 0; i < 8; ++i) M[i] = A[i][8]/A[i][i];
  M[8] = 1.0;
  return true;
}

static SCImage* make_page(int w, int h) {
  SCImage* p = sc_image_create(w, h, 3);
  std::memset(p->data, 242, (size_t)p->rowBytes * h);
  srand(42);
  for (int y = 60; y < h - 60; y += 34) {
    int x = 60;
    while (x < w - 80) {
      int wl = 30 + rand() % 90;
      uint8_t v = 30 + rand() % 60;
      for (int yy = 0; yy < 16 && y + yy < h - 60; ++yy)
        for (int xx = 0; xx < wl && x + xx < w - 60; ++xx) {
          uint8_t* d = p->data + (size_t)(y + yy) * p->rowBytes + (x + xx) * 3;
          d[0] = d[1] = d[2] = (uint8_t)(v + (yy % 5 < 2 ? -15 : 10));
        }
      x += wl + 14 + rand() % 20;
    }
  }
  return p;
}

static SCImage* make_photo(SCImage* page, float dx[4], float dy[4],
                           int pw, int ph) {
  SCImage* photo = sc_image_create(pw, ph, 3);
  for (int y = 0; y < ph; ++y)
    for (int x = 0; x < pw; ++x) {
      uint8_t* d = photo->data + (size_t)y * photo->rowBytes + x * 3;
      float n = (float)((x * 31 + y * 17) % 19) / 19.f * 20;
      d[0] = (uint8_t)(95 + n); d[1] = (uint8_t)(70 + n); d[2] = (uint8_t)(50 + n);
    }
  float sx[4] = {0, (float)page->width - 1, (float)page->width - 1, 0};
  float sy[4] = {0, 0, (float)page->height - 1, (float)page->height - 1};
  double M[9];
  solve_homography_fwd(dx, dy, sx, sy, M);
  for (int y = 0; y < ph; ++y)
    for (int x = 0; x < pw; ++x) {
      double wgt = M[6]*x + M[7]*y + M[8];
      if (std::fabs(wgt) < 1e-9) continue;
      double mx = (M[0]*x + M[1]*y + M[2]) / wgt;
      double my = (M[3]*x + M[4]*y + M[5]) / wgt;
      if (mx < 0 || my < 0 || mx >= page->width - 1 || my >= page->height - 1)
        continue;
      int x0 = (int)mx, y0 = (int)my;
      double fx = mx - x0, fy = my - y0;
      uint8_t* d = photo->data + (size_t)y * photo->rowBytes + x * 3;
      for (int c = 0; c < 3; ++c) {
        double v =
          page->data[(size_t)y0*page->rowBytes + x0*3 + c] * (1-fx) * (1-fy) +
          page->data[(size_t)y0*page->rowBytes + (x0+1)*3 + c] * fx * (1-fy) +
          page->data[(size_t)(y0+1)*page->rowBytes + x0*3 + c] * (1-fx) * fy +
          page->data[(size_t)(y0+1)*page->rowBytes + x0*3 + c] * fx * fy;
        d[c] = (uint8_t)v;
      }
    }
  return photo;
}

static void write_ppm(const SCImage* img, const char* path) {
  FILE* f = fopen(path, "wb");
  fprintf(f, "P6 %d %d 255\n", img->width, img->height);
  const int ch = sccore::bpp(img);
  for (int y = 0; y < img->height; ++y)
    for (int x = 0; x < img->width; ++x) {
      const uint8_t* p = img->data + (size_t)y*img->rowBytes + (size_t)x*ch;
      if (ch >= 3) { fputc(p[0],f); fputc(p[1],f); fputc(p[2],f); }
      else { fputc(p[0],f); fputc(p[0],f); fputc(p[0],f); }
    }
  fclose(f);
}

int main() {
  // 场景: 竖版相框 2496×3456 (≈解码后 EXIF 转正像素), 竖 A4 透视投影入框
  SCImage* page = make_page(1240, 1754);
  // 四角 dst: 轻微透视 (上窄下宽, 右倾) — 模拟手持竖拍
  float dx[4] = {700, 1850, 1750, 780};
  float dy[4] = {420, 380, 3050, 3100};
  SCImage* photo = make_photo(page, dx, dy, 2496, 3456);
  write_ppm(photo, "/tmp/scn_test/b2_photo.ppm");

  // ── 步骤序 = Dart ScanPipeline ──
  SCQuad q = sc_detect_document_quad(photo);
  printf("detect conf=%.3f quad=(%.3f,%.3f)(%.3f,%.3f)(%.3f,%.3f)(%.3f,%.3f)\n",
         q.confidence,
         q.corners[0].x, q.corners[0].y, q.corners[1].x, q.corners[1].y,
         q.corners[2].x, q.corners[2].y, q.corners[3].x, q.corners[3].y);
  // 真值 quad (归一化) 做对照 — 检测失败时也能走通测量
  SCQuad truth;
  for (int i = 0; i < 4; ++i)
    truth.corners[i] = {dx[i] / photo->width, dy[i] / photo->height};
  truth.confidence = 1.f;
  const SCQuad* use = q.confidence > 0.28 ? &q : &truth;
  printf("using %s quad\n", use == &q ? "detected" : "truth");

  SCImage* w = sc_quad_warp(photo, use, 0, 0, 2, -1);
  printf("warp out %dx%d (AR %.3f, 文档真值 AR %.3f)\n",
         w->width, w->height, (float)w->width / w->height, 1240.f / 1754.f);
  write_ppm(w, "/tmp/scn_test/b2_warp.ppm");

  int rot = sc_detect_rotation(w);
  printf("detect_rotation = %d deg ccw\n", rot);
  SCImage* rr = rot ? sc_rotate(w, rot) : w;
  if (rr != w) printf("after rotate %dx%d (AR %.3f)\n",
                      rr->width, rr->height, (float)rr->width / rr->height);

  SCImage* e = sc_enhance(rr, 2, 0, 0.f, 0.f);
  SCImage* n = sc_noise_crop(e);
  // FillInSizeStep 新语义: aspectImageForSize 单轴拉伸到页 AR
  float ar = (float)n->width / n->height;
  float pageAR = ar > 1 ? 843.f / 598.f : 598.f / 843.f; // A4 自动匹配
  int outW, outH;
  if (pageAR > 1.0001f) { outW = n->width; outH = (int)(n->width / pageAR + .5f); }
  else                  { outH = n->height; outW = (int)(pageAR * n->height + .5f); }
  printf("pre-fill %dx%d AR=%.3f → 拉伸填充 %dx%d (pageAR %.3f)\n",
         n->width, n->height, ar, outW, outH, pageAR);
  SCImage* f = sc_resize(n, outW, outH);
  printf("final %dx%d AR=%.3f\n", f->width, f->height,
         (float)f->width / f->height);
  write_ppm(f, "/tmp/scn_test/b2_final.ppm");

  for (SCImage* i : {page, photo, w, rr != w ? rr : nullptr, e, n, f})
    if (i) sc_image_free(i);

  // ══ 场景2: 横版(16:9)文档 — 用户报告: 拍横版相片 → 输出变 9:16 ══
  printf("\n=== 场景2: 横版文档 ===\n");
  SCImage* pageL = make_page(1754, 1240);           // 横版文字页
  float dxL[4] = {250, 2280, 2240, 290};            // 横向占框
  float dyL[4] = {900, 860, 2450, 2500};
  SCImage* photoL = make_photo(pageL, dxL, dyL, 2496, 3456);
  SCQuad qL;
  for (int i = 0; i < 4; ++i)
    qL.corners[i] = {dxL[i] / photoL->width, dyL[i] / photoL->height};
  qL.confidence = 1.f;
  SCImage* wL = sc_quad_warp(photoL, &qL, 0, 0, 2, -1);
  printf("warp out %dx%d (AR %.3f, 横版)\n", wL->width, wL->height,
         (float)wL->width / wL->height);
  int rotL = sc_detect_rotation(wL);
  printf("detect_rotation = %d deg ccw %s\n", rotL,
         rotL ? "<<< BUG: 横版页被旋转!" : "");
  for (SCImage* i : {pageL, photoL, wL}) sc_image_free(i);
  return 0;
}
