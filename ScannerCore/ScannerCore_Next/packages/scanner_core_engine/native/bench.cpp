// 逐阶段计时压测 — 复刻 runPipelineJob 步骤序.
// g++ -O2 -std=c++17 -o bench bench.cpp scanner_core.cpp detect.cpp warp.cpp
//     planarize.cpp shadow.cpp enhance.cpp noisecrop.cpp rotation.cpp inpaint.cpp
//     resize.cpp -lpthread
#include "scanner_core.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

static double ms(std::chrono::steady_clock::time_point a,
                 std::chrono::steady_clock::time_point b) {
  return std::chrono::duration<double, std::milli>(b - a).count();
}

static SCImage* read_ppm(const char* path) {
  FILE* f = fopen(path, "rb");
  if (!f) return nullptr;
  char magic[8]; int w, h, mx;
  if (fscanf(f, "%7s %d %d %d", magic, &w, &h, &mx) != 4) { fclose(f); return nullptr; }
  fgetc(f);
  SCImage* img = sc_image_create(w, h, 0);
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      uint8_t* p = sc_image_data(img) + (size_t)y * img->rowBytes + (size_t)x * 4;
      p[0] = fgetc(f); p[1] = fgetc(f); p[2] = fgetc(f); p[3] = 255;
    }
  fclose(f);
  return img;
}

#define T(label, expr) do { \
    auto _a = std::chrono::steady_clock::now(); \
    expr; \
    auto _b = std::chrono::steady_clock::now(); \
    printf("%-14s %8.0f ms\n", label, ms(_a, _b)); \
  } while (0)

int main() {
  SCImage* src = read_ppm("/tmp/scn_test/cap.ppm");
  if (!src) { printf("no ppm\n"); return 1; }
  printf("src %dx%d\n\n=== 旧路径 (16MP 全程) ===\n", src->width, src->height);

  SCQuad q;
  T("detect", q = sc_detect_document_quad(src));
  printf("  conf=%.2f\n", q.confidence);
  SCImage* w1 = nullptr;
  T("warp_bili", w1 = sc_quad_warp(src, &q, 0, 0, 1, -1));
  SCImage* w1b = nullptr;
  T("warp_bicub", w1b = sc_quad_warp(src, &q, 0, 0, 2, -1));
  { FILE* f = fopen("/tmp/scn_test/warp_bicubic.ppm", "wb");
    fprintf(f, "P6 %d %d 255\n", w1b->width, w1b->height);
    for (int y = 0; y < w1b->height; ++y)
      for (int x = 0; x < w1b->width; ++x) {
        uint8_t* p = sc_image_data(w1b) + (size_t)y*w1b->rowBytes + (size_t)x*4;
        fputc(p[0], f); fputc(p[1], f); fputc(p[2], f);
      }
    fclose(f); }
  printf("warp out %dx%d\n", w1->width, w1->height);
  SCImage* p1 = nullptr;
  T("planarize", sc_planarize(w1, &p1));
  SCImage* s1 = nullptr;
  T("shadow", s1 = sc_shadow_remove(p1 ? p1 : w1, 0));
  SCImage* e1 = nullptr;
  T("enhance", e1 = sc_enhance(s1, 2, 0, 0.0f, 0.0f));
  SCImage* n1 = nullptr;
  T("noiseCrop", n1 = sc_noise_crop(e1));
  SCImage* f1 = nullptr;
  T("fitCanvas", f1 = sc_fit_canvas(n1, 1800, 2530));
  printf("out %dx%d\n", f1 ? f1->width : -1, f1 ? f1->height : -1);
  for (SCImage* i : {w1, p1, s1, e1, n1, f1}) sc_image_free(i);

  printf("\n=== 新路径 (先 resize<=2560) ===\n");
  int rw = src->width, rh = src->height;
  if (rw > 2560) { rh = (int)(rh * 2560.0 / rw); rw = 2560; }
  if (rh > 2560) { rw = (int)(rw * 2560.0 / rh); rh = 2560; }
  SCImage* d = nullptr;
  T("resize2560", d = sc_resize(src, rw, rh));
  SCQuad q2;
  T("detect", q2 = sc_detect_document_quad(d));
  printf("  conf=%.2f\n", q2.confidence);
  SCImage* w2 = nullptr;
  T("quad_warp", w2 = sc_quad_warp(d, &q2, 0, 0, 1, -1));
  SCImage* p2 = nullptr;
  T("planarize", sc_planarize(w2, &p2));
  SCImage* s2 = nullptr;
  T("shadow", s2 = sc_shadow_remove(p2 ? p2 : w2, 0));
  SCImage* e2 = nullptr;
  T("enhance", e2 = sc_enhance(s2, 2, 0, 0.0f, 0.0f));
  SCImage* n2 = nullptr;
  T("noiseCrop", n2 = sc_noise_crop(e2));
  SCImage* f2 = nullptr;
  T("fitCanvas", f2 = sc_fit_canvas(n2, 1800, 2530));
  printf("out %dx%d\n", f2 ? f2->width : -1, f2 ? f2->height : -1);
  for (SCImage* i : {d, w2, p2, s2, e2, n2, f2}) sc_image_free(i);
  sc_image_free(src);
  return 0;
}
