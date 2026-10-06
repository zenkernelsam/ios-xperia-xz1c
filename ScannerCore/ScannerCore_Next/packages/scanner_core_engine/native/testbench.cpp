// testbench.cpp — 桌面验证台 (非 app 代码, 不参与 APK 构建)
// 生成合成"文档照片"(透视畸变页+文本行+亮度渐变阴影) → 跑全流水线 → 存 PPM
#include "scanner_core.h"
#include "sc_internal.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>

static void write_ppm(const SCImage* img, const char* path) {
  FILE* f = fopen(path, "wb");
  if (!f) { printf("cannot write %s\n", path); return; }
  const int ch = sccore::bpp(img);
  fprintf(f, "P6\n%d %d\n255\n", img->width, img->height);
  for (int32_t y = 0; y < img->height; ++y) {
    const uint8_t* row = img->data + (size_t)y * img->rowBytes;
    for (int32_t x = 0; x < img->width; ++x) {
      const uint8_t* p = row + (size_t)x * ch;
      uint8_t rgb[3] = {p[0], ch >= 3 ? p[1] : p[0], ch >= 3 ? p[2] : p[0]};
      fwrite(rgb, 1, 3, f);
    }
  }
  fclose(f);
  printf("wrote %s (%dx%d)\n", path, img->width, img->height);
}

// 前向单应 (dst→src 逆变换) — 合成畸变文档照片
// srcPage(W,H) 透视投到 photo 中指定四角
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

// 生成一页"白纸黑字" (A4 比例)
static SCImage* make_page(int w, int h) {
  SCImage* p = sc_image_create(w, h, 3);
  std::memset(p->data, 242, (size_t)p->rowBytes * h);
  srand(42);
  // 文本行: 随机灰度水平行块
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

// 把 page 透视投射进 photo(桌面底色), 四角 dst[4]; 加亮度渐变阴影
static SCImage* make_photo(SCImage* page, float dx[4], float dy[4],
                           int pw, int ph) {
  SCImage* photo = sc_image_create(pw, ph, 3);
  // 桌面背景: 深木纹色
  for (int y = 0; y < ph; ++y)
    for (int x = 0; x < pw; ++x) {
      uint8_t* d = photo->data + (size_t)y * photo->rowBytes + x * 3;
      float n = (float)((x * 31 + y * 17) % 19) / 19.f * 20;
      d[0] = (uint8_t)(95 + n); d[1] = (uint8_t)(70 + n); d[2] = (uint8_t)(50 + n);
    }
  // photo→page 逆映射
  float sx[4] = {0, (float)page->width - 1, (float)page->width - 1, 0};
  float sy[4] = {0, 0, (float)page->height - 1, (float)page->height - 1};
  double M[9];
  solve_homography_fwd(dx, dy, sx, sy, M); // dst→src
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
          page->data[(size_t)(y0+1)*page->rowBytes + (x0+1)*3 + c] * fx * fy;
        d[c] = (uint8_t)v;
      }
    }
  // 亮度渐变阴影: 左上暗→右下亮 (模拟拍摄阴影)
  for (int y = 0; y < ph; ++y)
    for (int x = 0; x < pw; ++x) {
      float g = 0.55f + 0.5f * ((float)x / pw + (float)y / ph) / 2.f;
      uint8_t* d = photo->data + (size_t)y * photo->rowBytes + x * 3;
      for (int c = 0; c < 3; ++c)
        d[c] = (uint8_t)std::clamp(d[c] * g, 0.f, 255.f);
    }
  return photo;
}

// 低对比/纹理/模糊退化变体 (回归: 真实桌面纸边弱梯度)
static SCImage* make_photo_hard(SCImage* page, float dx[4], float dy[4],
                                int pw, int ph) {
  SCImage* photo = sc_image_create(pw, ph, 3);
  srand(7);
  // 亮灰桌面 + 强噪纹理 — 纸↔桌对比被压到 ~30
  for (int y = 0; y < ph; ++y)
    for (int x = 0; x < pw; ++x) {
      uint8_t* d = photo->data + (size_t)y * photo->rowBytes + x * 3;
      float n = (float)(rand() % 37) + (float)((x * 13 + y * 7) % 23);
      uint8_t v = (uint8_t)(170 + n);
      d[0] = v; d[1] = (uint8_t)(v - 6); d[2] = (uint8_t)(v - 14);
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
      uint8_t* d = photo->data + (size_t)y * photo->rowBytes + x * 3;
      for (int c = 0; c < 3; ++c) {
        int v = page->data[(size_t)y0*page->rowBytes + x0*3 + c];
        d[c] = (uint8_t)std::clamp(200 - (242 - v) * 5 / 4, 0, 255);
      }
    }
  return photo;
}

// P6 PPM 读取 (真图回归输入)
static SCImage* read_ppm(const char* path) {
  FILE* f = fopen(path, "rb");
  if (!f) return nullptr;
  char magic[3] = {0}; int w = 0, h = 0, mv = 0;
  if (fscanf(f, "%2s %d %d %d", magic, &w, &h, &mv) != 4 ||
      magic[0] != 'P' || magic[1] != '6' || w <= 0 || h <= 0) {
    fclose(f); return nullptr;
  }
  fgetc(f); // 单个空白
  SCImage* img = sc_image_create(w, h, 3);
  for (int y = 0; y < h; ++y)
    fread(img->data + (size_t)y * img->rowBytes, 3, w, f);
  fclose(f);
  return img;
}

// 四边形叠加绘制 (红框+角点) — 目检检测质量
static void overlay_quad(SCImage* img, const SCQuad* q) {
  const int ch = sccore::bpp(img), w = img->width, h = img->height;
  auto put = [&](int x, int y) {
    if (x < 0 || y < 0 || x >= w || y >= h) return;
    uint8_t* p = img->data + (size_t)y * img->rowBytes + (size_t)x * ch;
    p[0] = 255; if (ch >= 3) { p[1] = 0; p[2] = 0; }
  };
  SCPoint px[4];
  for (int i = 0; i < 4; ++i)
    px[i] = {q->corners[i].x * w, q->corners[i].y * h};
  for (int e = 0; e < 4; ++e) {
    SCPoint a = px[e], b = px[(e + 1) % 4];
    int n = (int)(std::hypot(b.x - a.x, b.y - a.y) * 1.5) + 1;
    for (int i = 0; i <= n; ++i)
      put((int)(a.x + (b.x - a.x) * i / n), (int)(a.y + (b.y - a.y) * i / n));
  }
  for (int i = 0; i < 4; ++i)
    for (int dy = -4; dy <= 4; ++dy)
      for (int dx = -4; dx <= 4; ++dx)
        put((int)px[i].x + dx, (int)px[i].y + dy);
}

int main(int argc, char** argv) {
  char ver[64]; sc_version(ver, 64);
  printf("engine: %s\n", ver);

  // ── 旋转检测模式: testbench --rotation <in.ppm> ──
  // 真机照片/warp 图实测启发式: 打印每取向分 + 最终判定
  if (argc >= 3 && !strcmp(argv[1], "--rotation")) {
    SCImage* img = read_ppm(argv[2]);
    if (!img) { printf("cannot read %s\n", argv[2]); return 1; }
    printf("input %dx%d (AR %.3f)\n", img->width, img->height,
           (float)img->width / img->height);
    int deg = sc_detect_rotation(img);
    printf("detect_rotation = %d deg ccw\n", deg);
    sc_image_free(img);
    return 0;
  }

  // ── 真图模式: testbench --detect <in.ppm> [out] ──
  if (argc >= 3 && !strcmp(argv[1], "--detect")) {
    SCImage* img = read_ppm(argv[2]);
    if (!img) { printf("cannot read %s\n", argv[2]); return 1; }
    SCQuad q = sc_detect_document_quad(img);
    printf("detect conf=%.3f corners:", q.confidence);
    for (int i = 0; i < 4; ++i)
      printf(" (%.3f,%.3f)", q.corners[i].x, q.corners[i].y);
    printf("\n");
    SCQuad s = sc_snap_quad_to_edges(img, &q);
    printf("snap   conf=%.3f corners:", s.confidence);
    for (int i = 0; i < 4; ++i)
      printf(" (%.3f,%.3f)", s.corners[i].x, s.corners[i].y);
    printf("\n");
    overlay_quad(img, &s);
    write_ppm(img, argc >= 4 ? argv[3] : "/tmp/scn_test/detect_out.ppm");
    // ROI 跟踪窗冒烟: 用检出框外扩做 hint → 结果应与整帧检测一致
    SCQuad rq = sc_detect_document_quad_roi(img, &q);
    printf("roi    conf=%.3f corners:", rq.confidence);
    for (int i = 0; i < 4; ++i)
      printf(" (%.3f,%.3f)", rq.corners[i].x, rq.corners[i].y);
    printf("\n");
    sc_image_free(img);
    return 0;
  }
  // ── 真图全流程: testbench --full <in.ppm> <outprefix> ──
  if (argc >= 4 && !strcmp(argv[1], "--full")) {
    SCImage* img = read_ppm(argv[2]);
    if (!img) { printf("cannot read %s\n", argv[2]); return 1; }
    char path[512];
    SCQuad q = sc_detect_document_quad(img);
    printf("detect conf=%.3f\n", q.confidence);
    SCQuad s = sc_snap_quad_to_edges(img, &q);
    snprintf(path, 512, "%s_00_detect.ppm", argv[3]);
    SCImage* vis = sc_image_clone(img); overlay_quad(vis, &s);
    write_ppm(vis, path); sc_image_free(vis);
    SCImage* warped = sc_quad_warp(img, &s, 0, 0, 1, 1);
    snprintf(path, 512, "%s_01_warped.ppm", argv[3]);
    if (warped) write_ppm(warped, path);
    SCImage* flat = nullptr;
    int pc = sc_planarize(warped ? warped : img, &flat);
    printf("planarize=%d\n", pc);
    SCImage* base = flat ? flat : (warped ? warped : img);
    const char* nm[3] = {"color", "gray", "bw"};
    for (int m = 0; m < 3; ++m) {
      SCImage* e = sc_enhance(base, 2, m, 0.f, 0.f);
      SCImage* cr = e ? sc_noise_crop(e) : nullptr;
      snprintf(path, 512, "%s_02_%s.ppm", argv[3], nm[m]);
      write_ppm(cr ? cr : e, path);
      if (cr) sc_image_free(cr);
      if (e) sc_image_free(e);
    }
    sc_image_free(img); if (warped) sc_image_free(warped); if (flat) sc_image_free(flat);
    return 0;
  }

  SCImage* page = make_page(1240, 1754);   // A4@150dpi
  // 透视四角 (梯形, 模拟斜拍)
  float dx[4] = {230, 1010, 1120, 120};
  float dy[4] = {180, 120, 1050, 980};
  SCImage* photo = make_photo(page, dx, dy, 1280, 1280);
  write_ppm(photo, "/tmp/scn_test/00_photo.ppm");

  // ① 检测
  SCQuad q = sc_detect_document_quad(photo);
  printf("detect conf=%.2f corners:", q.confidence);
  for (int i = 0; i < 4; ++i)
    printf(" (%.3f,%.3f)", q.corners[i].x, q.corners[i].y);
  printf("\n ground truth:");
  for (int i = 0; i < 4; ++i)
    printf(" (%.3f,%.3f)", dx[i]/1280.f, dy[i]/1280.f);
  printf("\n");

  // ② 矫正
  SCImage* warped = sc_quad_warp(photo, &q, 0, 0, 1, 1);
  if (warped) write_ppm(warped, "/tmp/scn_test/01_warped.ppm");

  // ③ 展平
  SCImage* flat = nullptr;
  int pcode = sc_planarize(warped, &flat);
  printf("planarize code=%d\n", pcode);
  if (flat) write_ppm(flat, "/tmp/scn_test/02_planarized.ppm");

  // ④ 阴影去除 (对原图跑, 看光照场校正效果)
  SCImage* noshadow = sc_shadow_remove(photo, 1);
  if (noshadow) write_ppm(noshadow, "/tmp/scn_test/03_noshadow.ppm");

  // ⑤ 增强: color / gray / BW 三档
  SCImage* eColor = sc_enhance(warped, 2, 0, 0.f, 0.f);
  if (eColor) write_ppm(eColor, "/tmp/scn_test/04_color.ppm");
  SCImage* eGray = sc_enhance(warped, 2, 1, 0.f, 0.f);
  if (eGray) write_ppm(eGray, "/tmp/scn_test/05_gray.ppm");
  SCImage* eBW = sc_enhance(warped, 2, 2, 0.f, 0.f);
  if (eBW) write_ppm(eBW, "/tmp/scn_test/06_bw.ppm");

  // ⑥ 噪边裁剪
  SCImage* crop = sc_noise_crop(eColor ? eColor : warped);
  if (crop) write_ppm(crop, "/tmp/scn_test/07_cropped.ppm");

  // ── 用例1b: 低对比+噪纹理 (弱梯度纸边 → 检测健壮性回归) ──
  {
    SCImage* hard = make_photo_hard(page, dx, dy, 1280, 1280);
    write_ppm(hard, "/tmp/scn_test/08_hard.ppm");
    SCQuad qh = sc_detect_document_quad(hard);
    printf("hard detect conf=%.2f corners:", qh.confidence);
    for (int i = 0; i < 4; ++i)
      printf(" (%.3f,%.3f)", qh.corners[i].x, qh.corners[i].y);
    printf("\n");
    sc_image_free(hard);
  }

  // ── 用例2: 弯曲书页 (垂直弓形) → 展平验证 ──
  // page 上采样后逐列加 y += A·sin(πx/W) 位移, 模拟书脊弯曲
  {
    SCImage* flat2 = make_page(1240, 1754);
    const int A = 46;  // 最大弓高
    SCImage* curved = sc_image_create(1240, 1754, 3);
    for (int x = 0; x < 1240; ++x) {
      int dy = (int)(A * std::sin(M_PI * x / 1240.0) *
                     std::sin(M_PI * 0.5)); // 中间隆起
      for (int y = 0; y < 1754; ++y) {
        int sy = y - dy;
        const uint8_t* s = (sy >= 0 && sy < 1754)
            ? flat2->data + (size_t)sy * flat2->rowBytes + x * 3
            : nullptr;
        uint8_t* d = curved->data + (size_t)y * curved->rowBytes + x * 3;
        if (s) memcpy(d, s, 3); else memset(d, 200, 3);
      }
    }
    write_ppm(curved, "/tmp/scn_test/10_curved.ppm");
    SCImage* flat2out = nullptr;
    int pc = sc_planarize(curved, &flat2out);
    printf("curved planarize code=%d\n", pc);
    if (flat2out) write_ppm(flat2out, "/tmp/scn_test/11_dewarped.ppm");
    sc_image_free(flat2); sc_image_free(curved);
    if (flat2out) sc_image_free(flat2out);
  }

  // ── 用例3: 自动旋正 (rotation_detector_v1 近似) ──
  // 文本页转90° → detect 应给出回正角, rotate 后应得 0
  {
    SCImage* upright = make_page(826, 1169); // A4 文本行结构
    printf("rotation upright=%d\n", sc_detect_rotation(upright));
    SCImage* side = sc_rotate(upright, 90);  // 逆时针放倒
    int need = sc_detect_rotation(side);
    printf("rotation side=%d (expect 90/270/180→回正)\n", need);
    SCImage* back = sc_rotate(side, need);
    printf("rotation back=%d (expect 0)\n", sc_detect_rotation(back));
    if (back) write_ppm(back, "/tmp/scn_test/12_upright.ppm");
    sc_image_free(upright); sc_image_free(side);
    if (back) sc_image_free(back);
  }

  // ── 用例4: 擦除修复 (LaMa 近似) — 页中涂黑条 → inpaint 复原 ──
  {
    SCImage* src = make_page(826, 1169);
    std::vector<uint8_t> mask(826 * 1169, 0);
    for (int y = 500; y < 560; ++y)
      for (int x = 200; x < 620; ++x) mask[y * 826 + x] = 255;
    SCImage* fixed = sc_inpaint(src, mask.data(), 826, 1169);
    if (fixed) write_ppm(fixed, "/tmp/scn_test/13_inpaint.ppm");
    sc_image_free(src);
    if (fixed) sc_image_free(fixed);
  }

  // 清理
  for (SCImage* i : {page, photo, warped, flat, noshadow, eColor, eGray, eBW, crop})
    if (i) sc_image_free(i);
  printf("done\n");
  return 0;
}
