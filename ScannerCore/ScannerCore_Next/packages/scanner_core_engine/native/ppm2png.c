// ppm2png — 零依赖 PPM(P6) → PNG 转换 (deflate stored blocks + adler32)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long adler32(const unsigned char* d, size_t n) {
  unsigned long a = 1, b = 0;
  for (size_t i = 0; i < n; ++i) {
    a = (a + d[i]) % 65521;
    b = (b + a) % 65521;
  }
  return (b << 16) | a;
}
static unsigned long crc_table[256];
static void crc_init() {
  for (int i = 0; i < 256; ++i) {
    unsigned long c = i;
    for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320UL ^ (c >> 1) : c >> 1;
    crc_table[i] = c;
  }
}
static unsigned long crc32of(const unsigned char* d, size_t n, unsigned long c) {
  c ^= 0xFFFFFFFFUL;
  for (size_t i = 0; i < n; ++i) c = crc_table[(c ^ d[i]) & 0xFF] ^ (c >> 8);
  return c ^ 0xFFFFFFFFUL;
}
static void be32(unsigned char* p, unsigned long v) {
  p[0] = (v >> 24) & 255; p[1] = (v >> 16) & 255;
  p[2] = (v >> 8) & 255;  p[3] = v & 255;
}
static void chunk(FILE* f, const char* type, const unsigned char* d, size_t n) {
  unsigned char hdr[8];
  be32(hdr, (unsigned long)n);
  memcpy(hdr + 4, type, 4);
  fwrite(hdr, 1, 8, f);
  if (n) fwrite(d, 1, n, f);
  unsigned long c = crc32of((const unsigned char*)type, 4, 0);
  c = crc32of(d, n, c ^ 0xFFFFFFFFUL);  // 续算注意: crc32of 内部已取反, 传反回
  // 简化: 重新一次算 type+data
  unsigned char* all = malloc(4 + n);
  memcpy(all, type, 4); memcpy(all + 4, d, n);
  c = crc32of(all, 4 + n, 0);
  free(all);
  unsigned char c4[4]; be32(c4, c);
  fwrite(c4, 1, 4, f);
}

int main(int argc, char** argv) {
  if (argc < 3) { fprintf(stderr, "usage: ppm2png in.ppm out.png\n"); return 1; }
  FILE* fi = fopen(argv[1], "rb");
  if (!fi) { perror("open"); return 1; }
  char magic[3] = {0}; int w = 0, h = 0, maxv = 0;
  if (fscanf(fi, "%2s %d %d %d%*c", magic, &w, &h, &maxv) != 4 ||
      strcmp(magic, "P6")) { fprintf(stderr, "not P6\n"); return 1; }
  unsigned char* rgb = malloc((size_t)w * h * 3);
  if (fread(rgb, 3, (size_t)w * h, fi) != (size_t)w * h) {
    fprintf(stderr, "short\n"); return 1;
  }
  fclose(fi);

  // 每行前置 filter byte(0) → raw 扫描数据
  size_t raw_n = (size_t)h * (1 + (size_t)w * 3);
  unsigned char* raw = malloc(raw_n);
  for (int y = 0; y < h; ++y) {
    raw[y * (1 + (size_t)w * 3)] = 0;
    memcpy(raw + y * (1 + (size_t)w * 3) + 1, rgb + (size_t)y * w * 3, (size_t)w * 3);
  }
  // zlib stream: 78 01 + stored deflate blocks(≤65535) + adler32
  size_t nblocks = (raw_n + 65534) / 65535;
  size_t z_n = 2 + raw_n + nblocks * 5 + 4;
  unsigned char* z = malloc(z_n);
  size_t zi = 0, off = 0;
  z[zi++] = 0x78; z[zi++] = 0x01;
  while (off < raw_n) {
    unsigned len = (unsigned)((raw_n - off > 65535) ? 65535 : raw_n - off);
    int last = (off + len == raw_n);
    z[zi++] = last ? 1 : 0;
    z[zi++] = len & 255; z[zi++] = (len >> 8) & 255;
    unsigned nl = ~len & 0xFFFF;
    z[zi++] = nl & 255; z[zi++] = (nl >> 8) & 255;
    memcpy(z + zi, raw + off, len); zi += len; off += len;
  }
  unsigned long ad = adler32(raw, raw_n);
  be32(z + zi, ad); zi += 4;

  FILE* fo = fopen(argv[2], "wb");
  if (!fo) { perror("out"); return 1; }
  crc_init();
  static const unsigned char sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  fwrite(sig, 1, 8, fo);
  unsigned char ihdr[13];
  be32(ihdr, w); be32(ihdr + 4, h);
  ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = ihdr[11] = ihdr[12] = 0;
  chunk(fo, "IHDR", ihdr, 13);
  chunk(fo, "IDAT", z, zi);
  chunk(fo, "IEND", NULL, 0);
  fclose(fo);
  printf("%s -> %s (%dx%d)\n", argv[1], argv[2], w, h);
  return 0;
}
