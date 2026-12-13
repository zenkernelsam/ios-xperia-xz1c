/* Render the console layout on the host: ./out/host_test && view out/host.ppm */
#include <stdio.h>
#include <string.h>
#include "console.h"

static uint8_t host_fb[FB_H * FB_STRIDE];

static int test_vec2_screen(void)
{
	uint64_t dump[16];
	memset(dump, 0, sizeof(dump));
	dump[0] = (1ULL << 32) | 4ULL;
	dump[1] = 0x00000000a1d0ffe0ULL; /* SP */
	dump[2] = 0xffffffe000162250ULL; /* LR */
	dump[3] = 0x0000000096000004ULL; /* ESR */
	dump[4] = 0xffffffe000162304ULL; /* ELR */
	dump[5] = 0x0000000017a00000ULL; /* FAR */
	dump[6] = 0x00000000600003c5ULL; /* SPSR */

	char lines[8][24];
	con_format_vec2_lines(4, dump, 0x02, lines);
	const char *want[8] = {
		"VEC2 SLOT=4",
		"ESR=0000000096000004",
		"ELR=FFFFFFE000162304",
		"FAR=0000000017A00000",
		"SPSR=00000000600003C5",
		"LR=FFFFFFE000162250",
		"SP=00000000A1D0FFE0",
		"88E=02",
	};
	for (int i = 0; i < 8; i++) {
		if (strcmp(lines[i], want[i]) != 0) {
			fprintf(stderr, "vec2 line %d mismatch: got '%s' want '%s'\n",
				i, lines[i], want[i]);
			return 1;
		}
	}

	con_render_vec2_screen(4, dump, 0x02);
	/* Top green bar (y=60, x=100): R=0x00, G=0xFF, B=0x00 */
	const uint8_t *gp = host_fb + 60 * FB_STRIDE + 100 * 3;
	if (gp[0] != 0x00 || gp[1] != 0xff || gp[2] != 0x00) {
		fprintf(stderr, "vec2 green bar mismatch: %02x %02x %02x\n", gp[0], gp[1], gp[2]);
		return 1;
	}
	/* Black background (y=1200, x=700): R=0x00, G=0x00, B=0x00 */
	const uint8_t *bp = host_fb + 1200 * FB_STRIDE + 700 * 3;
	if (bp[0] != 0x00 || bp[1] != 0x00 || bp[2] != 0x00) {
		fprintf(stderr, "vec2 black bg mismatch: %02x %02x %02x\n", bp[0], bp[1], bp[2]);
		return 1;
	}
	/* Verify white glyph pixels were rendered in the text area */
	int white_px = 0;
	for (int y = 150; y < 790; y++) {
		for (int x = 16; x < FB_W - 16; x++) {
			const uint8_t *p = host_fb + y * FB_STRIDE + x * 3;
			if (p[0] == 0xff && p[1] == 0xff && p[2] == 0xff)
				white_px++;
		}
	}
	if (white_px < 1000) {
		fprintf(stderr, "vec2 too few white glyph pixels: %d\n", white_px);
		return 1;
	}
	return 0;
}

int main(void)
{
	con_fb = host_fb;
	con_clear(RED);
	con_str("SHIM", "sweet milestone 2");
	con_hex("MMFR0", 0x0000000000101122ULL);
	con_hex2("PSCI", "ver=", 0x10001, "smccc=", 0x10002);
	con_hex2("CPU7", "ret=", 0, "mpidr=", 0x81000700);
	con_clear(BLUE);
	con_str("PANIC", "sync exception");
	con_hex("ESR", 0x96000010);
	if (test_vec2_screen() != 0)
		return 1;
	FILE *f = fopen("out/host.ppm", "wb");
	fprintf(f, "P6 %d %d 255\n", FB_W, FB_H);
	fwrite(host_fb, 1, FB_H * FB_STRIDE, f);
	fclose(f);
	return 0;
}
