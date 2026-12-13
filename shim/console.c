/*
 * Minimal text console on the ABL splash framebuffer. With the MMU off
 * every access is Device memory, so stay aligned (-mstrict-align).
 * lilac panel consumes RGB888: each pixel is 3 bytes (R,G,B), 720 px
 * per 2160-byte line (qcom,mdss-dsi-bpp=24).
 */
#include "console.h"
#include "font.h"

#define SCALE		3
#define CH_W		(8 * SCALE)
#define CH_H		(16 * SCALE)
#define MARGIN		24
#define LABEL_COLS	8

volatile uint8_t *con_fb = (volatile uint8_t *)FB_BASE;

/* lilac: mirror every line into a RAM log flushed to the appslog partition. */
static char logbuf[60 * 1024] = "LILACLOG\n";
static uint32_t logpos = 9;
static void log_add(const char *s) { while (*s && logpos < sizeof(logbuf) - 1) logbuf[logpos++] = *s++; }
char *con_log(uint32_t *len) { *len = logpos; return logbuf; }
static uint32_t con_bg;
static int row;

static inline void put_px(int x, int y, uint32_t c)
{
	volatile uint8_t *p = con_fb + y * FB_STRIDE + x * 3;
	p[0] = c >> 16;	/* R */
	p[1] = c >> 8;	/* G */
	p[2] = c;	/* B */
}

void con_clear(uint32_t bg)
{
	for (int y = 0; y < FB_H; y++)
		for (int x = 0; x < FB_W; x++)
			put_px(x, y, bg);
	con_bg = bg;
	row = 0;
}

static void put_char(int col, char ch, uint32_t fg)
{
	if (ch < 0x20 || ch > 0x7e)
		ch = '?';
	const unsigned char *g = font8x16[ch - 0x20];
	int x0 = MARGIN + col * CH_W, y0 = MARGIN + row * CH_H;
	if (x0 + CH_W > FB_W || y0 + CH_H > FB_H)
		return;
	for (int gy = 0; gy < 16; gy++)
		for (int gx = 0; gx < 8; gx++) {
			uint32_t c = (g[gy] & (0x80 >> gx)) ? fg : con_bg;
			for (int sy = 0; sy < SCALE; sy++)
				for (int sx = 0; sx < SCALE; sx++)
					put_px(x0 + gx * SCALE + sx,
					       y0 + gy * SCALE + sy, c);
		}
}

static int put_str(int col, const char *s, uint32_t fg)
{
	while (*s)
		put_char(col++, *s++, fg);
	return col;
}

static void fmt_hex(char *buf, uint64_t v, int digits)
{
	static const char hex[] = "0123456789ABCDEF";
	for (int i = 0; i < digits; i++)
		buf[i] = hex[(v >> (4 * (digits - 1 - i))) & 0xf];
	buf[digits] = 0;
}

void con_skip(void)
{
	row++;
}

void con_str(const char *label, const char *s)
{
	log_add(label); log_add(": "); log_add(s); log_add("\n");
	put_str(0, label, YELLOW);
	put_str(LABEL_COLS, s, WHITE);
	row++;
}

void con_hex(const char *label, uint64_t v)
{
	char buf[17];
	fmt_hex(buf, v, 16);
	con_str(label, buf);
}

void con_hex2(const char *label, const char *a, uint32_t va, const char *b, uint32_t vb)
{
	char buf[9];
	log_add(label); log_add(": "); log_add(a);
	fmt_hex(buf, va, 8); log_add(buf);
	if (b) { log_add(" "); log_add(b); fmt_hex(buf, vb, 8); log_add(buf); }
	log_add("\n");
	int col = put_str(0, label, YELLOW);
	col = col < LABEL_COLS ? LABEL_COLS : col + 1;
	col = put_str(col, a, YELLOW);
	fmt_hex(buf, va, 8);
	col = put_str(col, buf, WHITE);
	if (b) {
		col = put_str(col + 1, b, YELLOW);
		fmt_hex(buf, vb, 8);
		put_str(col, buf, WHITE);
	}
	row++;
}

void con_fill_rect(int x, int y, int w, int h, uint32_t c)
{
	int x0 = x < 0 ? 0 : x;
	int y0 = y < 0 ? 0 : y;
	int x1 = x + w > FB_W ? FB_W : x + w;
	int y1 = y + h > FB_H ? FB_H : y + h;
	for (int yy = y0; yy < y1; yy++)
		for (int xx = x0; xx < x1; xx++)
			put_px(xx, yy, c);
}

static void put_big_char(int x0, int y0, char ch, uint32_t fg, uint32_t bg)
{
	const int scale = 4;
	if (ch < 0x20 || ch > 0x7e)
		ch = '?';
	if (x0 < 0 || y0 < 0 || x0 + 8 * scale > FB_W || y0 + 16 * scale > FB_H)
		return;
	const unsigned char *g = font8x16[ch - 0x20];
	for (int gy = 0; gy < 16; gy++)
		for (int gx = 0; gx < 8; gx++) {
			uint32_t c = (g[gy] & (0x80 >> gx)) ? fg : bg;
			for (int sy = 0; sy < scale; sy++)
				for (int sx = 0; sx < scale; sx++)
					put_px(x0 + gx * scale + sx,
					       y0 + gy * scale + sy, c);
		}
}

void con_big_str(int x, int y, const char *s, uint32_t fg, uint32_t bg)
{
	int cx = x;
	while (*s) {
		put_big_char(cx, y, *s++, fg, bg);
		cx += 8 * 4;
	}
}

void con_fb_flush(void)
{
#ifdef __aarch64__
	uintptr_t p = (uintptr_t)con_fb;
	uintptr_t end = p + (uintptr_t)FB_H * FB_STRIDE;
	for (; p < end; p += 64)
		__asm__ volatile("dc cvac, %0" :: "r"(p) : "memory");
	__asm__ volatile("dsb sy; isb" ::: "memory");
#endif
}

static void fmt_kv_hex(char *dst, const char *prefix, uint64_t v, int digits)
{
	int i = 0;
	while (prefix[i]) {
		dst[i] = prefix[i];
		i++;
	}
	fmt_hex(dst + i, v, digits);
}

void con_format_vec2_lines(uint64_t slot, const uint64_t *imem_dump,
			   uint8_t pon88e, char lines[8][24])
{
	int slot_digits = slot > 0xf ? 2 : 1;
	fmt_kv_hex(lines[0], "VEC2 SLOT=", slot, slot_digits);
	fmt_kv_hex(lines[1], "ESR=", imem_dump[3], 16);
	fmt_kv_hex(lines[2], "ELR=", imem_dump[4], 16);
	fmt_kv_hex(lines[3], "FAR=", imem_dump[5], 16);
	fmt_kv_hex(lines[4], "SPSR=", imem_dump[6], 16);
	fmt_kv_hex(lines[5], "LR=", imem_dump[2], 16);
	fmt_kv_hex(lines[6], "SP=", imem_dump[1], 16);
	fmt_kv_hex(lines[7], "88E=", pon88e, 2);
}

void con_render_vec2_screen(uint64_t slot, const uint64_t *imem_dump,
			    uint8_t pon88e)
{
	char lines[8][24];
	/* Top 120px bright green bar (0x00FF00, pure green in RGB & BGR). */
	con_fill_rect(0, 0, FB_W, 120, GREEN);
	/* Black body below bar. */
	con_fill_rect(0, 120, FB_W, FB_H - 120, BLACK);
	con_format_vec2_lines(slot, imem_dump, pon88e, lines);
	for (int i = 0; i < 8; i++)
		con_big_str(16, 150 + i * 80, lines[i], WHITE, BLACK);
	con_fb_flush();
}
