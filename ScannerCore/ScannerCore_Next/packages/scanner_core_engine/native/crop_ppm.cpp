// crop_ppm.cpp — P6 PPM 裁剪 (回归测试: 造部分文档/贴边用例)
// 用法: crop_ppm <in.ppm> <out.ppm> <x0f> <y0f> <x1f> <y1f>  (归一化坐标)
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <algorithm>

int main(int argc, char** argv) {
  if (argc < 7) { fprintf(stderr, "usage: crop_ppm in out x0 y0 x1 y1\n"); return 2; }
  FILE* f = fopen(argv[1], "rb");
  if (!f) { perror("open"); return 1; }
  char magic[8]; int w, h, mx;
  if (fscanf(f, "%7s %d %d %d", magic, &w, &h, &mx) != 4 || strcmp(magic, "P6"))
    { fprintf(stderr, "bad ppm\n"); return 1; }
  fgetc(f);
  std::vector<unsigned char> px((size_t)w * h * 3);
  if (fread(px.data(), 3, (size_t)w * h, f) != (size_t)w * h) { fprintf(stderr, "short\n"); return 1; }
  fclose(f);
  int x0 = std::clamp((int)(atof(argv[3]) * w), 0, w - 1);
  int y0 = std::clamp((int)(atof(argv[4]) * h), 0, h - 1);
  int x1 = std::clamp((int)(atof(argv[5]) * w), x0 + 1, w);
  int y1 = std::clamp((int)(atof(argv[6]) * h), y0 + 1, h);
  int ow = x1 - x0, oh = y1 - y0;
  FILE* o = fopen(argv[2], "wb");
  fprintf(o, "P6\n%d %d\n255\n", ow, oh);
  for (int y = y0; y < y1; ++y)
    fwrite(px.data() + ((size_t)y * w + x0) * 3, 3, ow, o);
  fclose(o);
  printf("%s %dx%d\n", argv[2], ow, oh);
  return 0;
}
