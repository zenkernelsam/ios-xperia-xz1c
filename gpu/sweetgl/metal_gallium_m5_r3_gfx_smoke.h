/* SPDX-License-Identifier: BSD-2-Clause */
/* M5-r3: Deterministic AIR VS+FS -> NIR -> A540 ir3 & Gallium offscreen 64x64 FBO
 * draw_vbo + pixel readback smoke test (shared by Host llvmpipe and live FD540). */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "MetalGalliumBridge.h"

#ifdef __cplusplus
extern "C" {
#endif

struct pipe_screen;

#define SWEET_M5_R3_GFX_WIDTH        64u
#define SWEET_M5_R3_GFX_HEIGHT       64u
#define SWEET_M5_R3_GFX_SAMPLE_COUNT 5u
#define SWEET_M5_R3_GFX_TOLERANCE    2u

typedef struct SweetM5R3GfxSample {
    uint32_t x;
    uint32_t y;
    uint8_t  expected_rgba[4];
    uint8_t  actual_rgba[4];
    uint8_t  max_err;
    bool     matched;
} SweetM5R3GfxSample;

typedef struct SweetM5R3GfxSmokeResult {
    int      gfx_rc;            /* 0 = PASS, non-zero = FAIL */
    uint32_t vs_us;             /* AIR VS -> NIR -> A540 ir3 compile time (us) */
    uint32_t fs_us;             /* AIR FS -> NIR -> A540 ir3 compile time (us) */
    uint32_t draw_us;           /* Gallium offscreen draw_vbo + flush + readback (us) */
    uint32_t vs_ir3_bytes;      /* Compiled A540 VS ir3 binary size */
    uint32_t fs_ir3_bytes;      /* Compiled A540 FS ir3 binary size */
    uint32_t px_match;          /* Matched sample points [0..5] */
    uint32_t px_total;          /* Total sample points (5: center + 4 corners) */
    uint8_t  clear_check_rgba[4];
    bool     clear_verified;
    uint8_t  center_rgba[4];
    uint8_t  max_channel_err;
    SweetM5R3GfxSample samples[SWEET_M5_R3_GFX_SAMPLE_COUNT];
    char     drv[64];
    char     error[160];
} SweetM5R3GfxSmokeResult;

/* Runs full M5-r3 AIR graphics smoke test over an already-initialized MetalGalliumBridge
 * sharing `screen`. If `restore_hooks` is non-NULL, restores it before returning.
 * Optional `expected_override` (5 x RGBA8) allows negative-assertion tests.
 * Optional `out_full_rgba` (if non-NULL, >= 64*64*4 bytes) receives the full readback image. */
int sweetgl_metal_gallium_run_m5_r3_gfx_smoke(struct pipe_screen *screen,
                                              const SweetMetalGalliumResourceHooks *restore_hooks,
                                              const uint8_t (*expected_override)[4],
                                              uint8_t *out_full_rgba,
                                              SweetM5R3GfxSmokeResult *out_res);

/* Formats a single-line <= 180-byte serial evidence string. Returns bytes written (excluding NUL). */
size_t sweetgl_metal_gallium_format_m5_r3_line(const SweetM5R3GfxSmokeResult *res,
                                               char *buf,
                                               size_t buf_bytes);

#ifdef __cplusplus
}
#endif
