/* SPDX-License-Identifier: BSD-2-Clause */
/* M5-r3: Real AIR VS+FS -> NIR -> A540 ir3 & Gallium 64x64 offscreen FBO draw_vbo
 * with anti-false-positive inverse-color clear and 5-point pixel readback verification. */
#if !defined(__APPLE__) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "metal_gallium_m5_r3_gfx_smoke.h"
#include "metal_gallium_m5_r3_gfx_air.h"
#include "air_to_nir/air_to_nir_cabi.h"

#include "pipe/p_context.h"
#include "pipe/p_defines.h"
#include "pipe/p_screen.h"
#include "pipe/p_state.h"
#include "util/format/u_format.h"
#include "util/u_inlines.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define M5_R3_LOCAL_RT_HANDLE UINT32_C(0x52330001)
#define M5_R3_LOCAL_VB_HANDLE UINT32_C(0x52330002)

typedef struct M5R3LocalHookState {
    struct pipe_resource *rt_tex;
    enum pipe_format      rt_fmt;
    struct pipe_resource *vbuf;
} M5R3LocalHookState;

static uint64_t monotonic_now_us(void)
{
    struct timespec ts;
    memset(&ts, 0, sizeof(ts));
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0u;
    }
    return (uint64_t)ts.tv_sec * UINT64_C(1000000) + (uint64_t)(ts.tv_nsec / 1000L);
}

static uint8_t abs_diff_u8(uint8_t a, uint8_t b)
{
    return (a >= b) ? (uint8_t)(a - b) : (uint8_t)(b - a);
}

static struct pipe_resource *m5_r3_import_buffer(void *ud,
                                                 struct pipe_screen *screen,
                                                 const SweetShaderBufferBinding *binding,
                                                 uint32_t *out_offset,
                                                 uint32_t *out_size)
{
    (void)screen;
    M5R3LocalHookState *st = (M5R3LocalHookState *)ud;
    if (!st || !st->vbuf || !binding || binding->handle != M5_R3_LOCAL_VB_HANDLE) {
        return NULL;
    }
    struct pipe_resource *ref = NULL;
    pipe_resource_reference(&ref, st->vbuf);
    if (out_offset) {
        *out_offset = (uint32_t)binding->offset;
    }
    if (out_size) {
        *out_size = (uint32_t)binding->bytes;
    }
    return ref;
}

static struct pipe_resource *m5_r3_import_texture(void *ud,
                                                  struct pipe_screen *screen,
                                                  const SweetShaderTextureBinding *binding,
                                                  uint32_t *out_pipe_format)
{
    (void)screen;
    M5R3LocalHookState *st = (M5R3LocalHookState *)ud;
    if (!st || !st->rt_tex || !binding || binding->handle != M5_R3_LOCAL_RT_HANDLE) {
        return NULL;
    }
    struct pipe_resource *ref = NULL;
    pipe_resource_reference(&ref, st->rt_tex);
    if (out_pipe_format) {
        *out_pipe_format = (uint32_t)st->rt_fmt;
    }
    return ref;
}

static void m5_r3_release_resource(void *ud, struct pipe_resource *resource)
{
    (void)ud;
    if (resource) {
        pipe_resource_reference(&resource, NULL);
    }
}

static int m5_r3_query_sequence(void *ud, uint32_t handle, uint32_t *out_seq)
{
    (void)ud;
    (void)handle;
    if (out_seq) {
        *out_seq = 1u;
    }
    return 0;
}

static void m5_r3_default_samples(SweetM5R3GfxSample samples[SWEET_M5_R3_GFX_SAMPLE_COUNT])
{
    /* Formula: u = (x + 0.5) / 64, v = 1 - (y + 0.5) / 64
     * R = 0.125 + 0.75 * u, G = 0.125 + 0.75 * v, B = 0.75 - 0.5 * u, A = 1.0 */
    static const uint32_t coords[SWEET_M5_R3_GFX_SAMPLE_COUNT][2] = {
        { 32u, 32u }, /* Center       */
        {  4u,  4u }, /* Top-Left     */
        { 59u,  4u }, /* Top-Right    */
        {  4u, 59u }, /* Bottom-Left  */
        { 59u, 59u }, /* Bottom-Right */
    };
    static const uint8_t exp_rgba[SWEET_M5_R3_GFX_SAMPLE_COUNT][4] = {
        { 129u, 126u, 127u, 255u },
        {  45u, 210u, 182u, 255u },
        { 210u, 210u,  73u, 255u },
        {  45u,  45u, 182u, 255u },
        { 210u,  45u,  73u, 255u },
    };
    for (uint32_t i = 0u; i < SWEET_M5_R3_GFX_SAMPLE_COUNT; ++i) {
        memset(&samples[i], 0, sizeof(samples[i]));
        samples[i].x = coords[i][0];
        samples[i].y = coords[i][1];
        memcpy(samples[i].expected_rgba, exp_rgba[i], 4u);
    }
}

static int read_tex_rgba8(struct pipe_context *ctx,
                          struct pipe_resource *tex,
                          uint32_t width,
                          uint32_t height,
                          uint8_t *out_rgba)
{
    struct pipe_transfer *xfer = NULL;
    uint8_t *map = (uint8_t *)pipe_texture_map(
        ctx, tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, width, height, &xfer);
    if (!map || !xfer) {
        return -1;
    }
    const uint32_t row_bytes = width * 4u;
    for (uint32_t y = 0u; y < height; ++y) {
        memcpy(out_rgba + (size_t)y * row_bytes, map + (size_t)y * xfer->stride, row_bytes);
    }
    pipe_texture_unmap(ctx, xfer);
    return 0;
}

int sweetgl_metal_gallium_run_m5_r3_gfx_smoke(struct pipe_screen *screen,
                                              const SweetMetalGalliumResourceHooks *restore_hooks,
                                              const uint8_t (*expected_override)[4],
                                              uint8_t *out_full_rgba,
                                              SweetM5R3GfxSmokeResult *out_res)
{
    if (!out_res) {
        return -1;
    }
    memset(out_res, 0, sizeof(*out_res));
    out_res->gfx_rc = -1;
    out_res->px_total = SWEET_M5_R3_GFX_SAMPLE_COUNT;
    m5_r3_default_samples(out_res->samples);
    if (expected_override) {
        for (uint32_t i = 0u; i < SWEET_M5_R3_GFX_SAMPLE_COUNT; ++i) {
            memcpy(out_res->samples[i].expected_rgba, expected_override[i], 4u);
        }
    }

    if (!screen || !sweetgl_metal_gallium_is_initialized()) {
        snprintf(out_res->error, sizeof(out_res->error), "screen/bridge not initialized");
        snprintf(out_res->drv, sizeof(out_res->drv), "none");
        return out_res->gfx_rc;
    }

    SweetMetalGalliumStats st;
    memset(&st, 0, sizeof(st));
    if (sweetgl_metal_gallium_get_stats(&st) == SWEET_MG_OK && st.driver_name[0] != '\0') {
        snprintf(out_res->drv, sizeof(out_res->drv), "%s", st.driver_name);
    } else {
        const char *sname = screen->get_name ? screen->get_name(screen) : "unknown";
        snprintf(out_res->drv, sizeof(out_res->drv), "%s", sname ? sname : "unknown");
    }

    /* Step 1: Compile AIR VS and FS separately to Adreno 540 ir3 for exact vs_us / fs_us timing. */
    NmAirCompiler *compiler = NULL;
    NmAirStatus cst = nm_air_compiler_create(NM_AIR_CHIP_ADRENO_540, &compiler);
    if (cst != NM_AIR_OK || !compiler) {
        snprintf(out_res->error, sizeof(out_res->error), "nm_air_compiler_create failed (%d)", (int)cst);
        out_res->gfx_rc = -2;
        return out_res->gfx_rc;
    }

    NmAirCompileRequest vs_req;
    memset(&vs_req, 0, sizeof(vs_req));
    vs_req.bitcode_bytes = k_m5_r3_gfx_air_bc;
    vs_req.bitcode_size = sizeof(k_m5_r3_gfx_air_bc);
    vs_req.function_name = "m5_r3_vs";
    vs_req.flags = NM_AIR_FLAG_ALLOW_FP16;
    NmAirCompiledShader vs_out;
    memset(&vs_out, 0, sizeof(vs_out));
    uint64_t t0 = monotonic_now_us();
    NmAirStatus vs_st = nm_air_compile(compiler, &vs_req, &vs_out);
    uint64_t t1 = monotonic_now_us();
    out_res->vs_us = (uint32_t)(t1 >= t0 ? (t1 - t0) : 0u);
    out_res->vs_ir3_bytes = (uint32_t)vs_out.ir3_byte_count;
    nm_air_shader_free(&vs_out);

    NmAirCompileRequest fs_req;
    memset(&fs_req, 0, sizeof(fs_req));
    fs_req.bitcode_bytes = k_m5_r3_gfx_air_bc;
    fs_req.bitcode_size = sizeof(k_m5_r3_gfx_air_bc);
    fs_req.function_name = "m5_r3_fs";
    fs_req.flags = NM_AIR_FLAG_ALLOW_FP16;
    NmAirCompiledShader fs_out;
    memset(&fs_out, 0, sizeof(fs_out));
    uint64_t t2 = monotonic_now_us();
    NmAirStatus fs_st = nm_air_compile(compiler, &fs_req, &fs_out);
    uint64_t t3 = monotonic_now_us();
    out_res->fs_us = (uint32_t)(t3 >= t2 ? (t3 - t2) : 0u);
    out_res->fs_ir3_bytes = (uint32_t)fs_out.ir3_byte_count;
    nm_air_shader_free(&fs_out);
    nm_air_compiler_destroy(compiler);

    if (vs_st != NM_AIR_OK || fs_st != NM_AIR_OK ||
        out_res->vs_ir3_bytes == 0u || out_res->fs_ir3_bytes == 0u) {
        snprintf(out_res->error, sizeof(out_res->error),
                 "A540 ir3 compile failed vs=%d(%uB) fs=%d(%uB)",
                 (int)vs_st, out_res->vs_ir3_bytes, (int)fs_st, out_res->fs_ir3_bytes);
        out_res->gfx_rc = -3;
        return out_res->gfx_rc;
    }

    /* Step 2: Create Gallium AIR VS+FS render pipeline via MetalGalliumBridge. */
    SweetRenderPipelineConfig cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.format = 70u; /* MTLPixelFormatRGBA8Unorm -> PIPE_FORMAT_R8G8B8A8_UNORM */
    cfg.color_mask = 1u;
    cfg.write_mask = 0xFu;
    SweetMetalGalliumRenderPipeline *rpipe = NULL;
    char perr[128] = { 0 };
    int prc = sweetgl_metal_air_render_create(
        k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_vs",
        k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_fs",
        &cfg, &rpipe, perr, sizeof(perr));
    if (prc != SWEET_MG_OK || !rpipe) {
        snprintf(out_res->error, sizeof(out_res->error), "render_create=%d (%s)", prc, perr);
        out_res->gfx_rc = -4;
        return out_res->gfx_rc;
    }

    /* Step 3: Allocate offscreen 64x64 PIPE_FORMAT_R8G8B8A8_UNORM texture & dedicated readback ctx. */
    struct pipe_context *io_ctx = screen->context_create(screen, NULL, 0u);
    if (!io_ctx) {
        sweetgl_metal_air_render_destroy(rpipe);
        snprintf(out_res->error, sizeof(out_res->error), "context_create failed");
        out_res->gfx_rc = -5;
        return out_res->gfx_rc;
    }

    struct pipe_resource templ;
    memset(&templ, 0, sizeof(templ));
    templ.target = PIPE_TEXTURE_2D;
    templ.format = PIPE_FORMAT_R8G8B8A8_UNORM;
    templ.width0 = SWEET_M5_R3_GFX_WIDTH;
    templ.height0 = SWEET_M5_R3_GFX_HEIGHT;
    templ.depth0 = 1u;
    templ.array_size = 1u;
    templ.usage = PIPE_USAGE_DEFAULT;
    templ.bind = PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW;

    struct pipe_resource *rt_tex = screen->resource_create(screen, &templ);
    if (!rt_tex) {
        io_ctx->destroy(io_ctx);
        sweetgl_metal_air_render_destroy(rpipe);
        snprintf(out_res->error, sizeof(out_res->error), "resource_create 64x64 failed");
        out_res->gfx_rc = -6;
        return out_res->gfx_rc;
    }

    /* Full-screen triangle vertex buffer: 3 x {float4 pos, float4 color} = 96 bytes. */
    static const float k_fs_tri_verts[24] = {
        /* vid=0: UV=(0,0) */ -1.0f, -1.0f, 0.0f, 1.0f,   0.125f, 0.125f,  0.75f, 1.0f,
        /* vid=1: UV=(2,0) */  3.0f, -1.0f, 0.0f, 1.0f,   1.625f, 0.125f, -0.25f, 1.0f,
        /* vid=2: UV=(0,2) */ -1.0f,  3.0f, 0.0f, 1.0f,   0.125f, 1.625f,  0.75f, 1.0f,
    };
    struct pipe_resource vb_templ;
    memset(&vb_templ, 0, sizeof(vb_templ));
    vb_templ.target = PIPE_BUFFER;
    vb_templ.format = PIPE_FORMAT_R8_UNORM;
    vb_templ.width0 = (uint32_t)sizeof(k_fs_tri_verts);
    vb_templ.height0 = 1u;
    vb_templ.depth0 = 1u;
    vb_templ.array_size = 1u;
    vb_templ.usage = PIPE_USAGE_DEFAULT;
    vb_templ.bind = PIPE_BIND_SHADER_BUFFER | PIPE_BIND_CONSTANT_BUFFER | PIPE_BIND_VERTEX_BUFFER;

    struct pipe_resource *vbuf = screen->resource_create(screen, &vb_templ);
    if (!vbuf) {
        pipe_resource_reference(&rt_tex, NULL);
        io_ctx->destroy(io_ctx);
        sweetgl_metal_air_render_destroy(rpipe);
        snprintf(out_res->error, sizeof(out_res->error), "resource_create vbuf failed");
        out_res->gfx_rc = -6;
        return out_res->gfx_rc;
    }
    pipe_buffer_write(io_ctx, vbuf, 0u, (unsigned)sizeof(k_fs_tri_verts), k_fs_tri_verts);

    uint8_t *rgba_buf = (uint8_t *)calloc(
        (size_t)SWEET_M5_R3_GFX_WIDTH * (size_t)SWEET_M5_R3_GFX_HEIGHT * 4u, 1u);
    if (!rgba_buf) {
        pipe_resource_reference(&vbuf, NULL);
        pipe_resource_reference(&rt_tex, NULL);
        io_ctx->destroy(io_ctx);
        sweetgl_metal_air_render_destroy(rpipe);
        snprintf(out_res->error, sizeof(out_res->error), "oom rgba_buf");
        out_res->gfx_rc = -7;
        return out_res->gfx_rc;
    }

    uint64_t td0 = monotonic_now_us();

    /* Step 4: Pre-clear FBO to anti-false-positive inverse color (0, 255, 0, 0) and verify readback. */
    {
        struct pipe_surface surf_tmpl;
        memset(&surf_tmpl, 0, sizeof(surf_tmpl));
        surf_tmpl.format = PIPE_FORMAT_R8G8B8A8_UNORM;
        struct pipe_surface *surf = io_ctx->create_surface(io_ctx, rt_tex, &surf_tmpl);
        if (surf) {
            struct pipe_framebuffer_state fb;
            memset(&fb, 0, sizeof(fb));
            fb.width = SWEET_M5_R3_GFX_WIDTH;
            fb.height = SWEET_M5_R3_GFX_HEIGHT;
            fb.nr_cbufs = 1u;
            fb.cbufs[0] = surf;
            io_ctx->set_framebuffer_state(io_ctx, &fb);
            union pipe_color_union inv_col;
            memset(&inv_col, 0, sizeof(inv_col));
            inv_col.f[0] = 0.0f;
            inv_col.f[1] = 1.0f;
            inv_col.f[2] = 0.0f;
            inv_col.f[3] = 0.0f;
            io_ctx->clear(io_ctx, PIPE_CLEAR_COLOR0, NULL, &inv_col, 1.0, 0u);
            io_ctx->flush(io_ctx, NULL, 0u);

            struct pipe_framebuffer_state empty_fb;
            memset(&empty_fb, 0, sizeof(empty_fb));
            io_ctx->set_framebuffer_state(io_ctx, &empty_fb);
            pipe_surface_reference(&surf, NULL);

            if (read_tex_rgba8(io_ctx, rt_tex, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, rgba_buf) == 0) {
                const size_t cidx = ((size_t)32u * SWEET_M5_R3_GFX_WIDTH + 32u) * 4u;
                memcpy(out_res->clear_check_rgba, rgba_buf + cidx, 4u);
                out_res->clear_verified = (out_res->clear_check_rgba[0] == 0u &&
                                           out_res->clear_check_rgba[1] == 255u &&
                                           out_res->clear_check_rgba[2] == 0u &&
                                           out_res->clear_check_rgba[3] == 0u);
            }
        }
    }

    /* Step 5: Execute Gallium render pass (inverse clear -> bind VS/FS NIR -> draw_vbo 3 verts -> flush). */
    M5R3LocalHookState hst;
    hst.rt_tex = rt_tex;
    hst.rt_fmt = PIPE_FORMAT_R8G8B8A8_UNORM;
    hst.vbuf = vbuf;
    SweetMetalGalliumResourceHooks local_hooks;
    memset(&local_hooks, 0, sizeof(local_hooks));
    local_hooks.import_buffer = m5_r3_import_buffer;
    local_hooks.import_texture = m5_r3_import_texture;
    local_hooks.release_resource = m5_r3_release_resource;
    local_hooks.query_sequence = m5_r3_query_sequence;
    local_hooks.user_data = &hst;

    sweetgl_metal_gallium_set_resource_hooks(&local_hooks);

    SweetRenderPass pass;
    memset(&pass, 0, sizeof(pass));
    pass.color_mask = 1u;
    pass.target.handle = M5_R3_LOCAL_RT_HANDLE;
    pass.target.width = SWEET_M5_R3_GFX_WIDTH;
    pass.target.height = SWEET_M5_R3_GFX_HEIGHT;
    pass.target.format = 70u;
    pass.load_action = 2u;  /* Clear to inverse color (0,1,0,0) before draw_vbo */
    pass.store_action = 1u; /* Store */
    pass.clear[0] = 0.0;
    pass.clear[1] = 1.0;
    pass.clear[2] = 0.0;
    pass.clear[3] = 0.0;

    SweetRenderDraw draw;
    memset(&draw, 0, sizeof(draw));
    draw.primitive = 3u; /* MTLPrimitiveTypeTriangle */
    draw.first = 0u;
    draw.count = 3u;     /* Full-screen triangle */
    draw.instances = 1u;
    draw.width = (double)SWEET_M5_R3_GFX_WIDTH;
    draw.height = (double)SWEET_M5_R3_GFX_HEIGHT;

    SweetShaderBufferBinding vbind;
    memset(&vbind, 0, sizeof(vbind));
    vbind.handle = M5_R3_LOCAL_VB_HANDLE;
    vbind.index = 0u;
    vbind.offset = 0u;
    vbind.bytes = sizeof(k_fs_tri_verts);

    uint32_t seq = 0u;
    int drc = sweetgl_metal_gallium_draw_render(
        rpipe, &pass, &draw, &vbind, 1u, NULL, 0u, NULL, 0u, &seq);

    /* Immediately restore caller hooks (e.g. KMS hooks on live iOS). */
    sweetgl_metal_gallium_set_resource_hooks(restore_hooks);

    /* Step 6: Read back 64x64 texture via pipe_texture_map and verify center + 4 corners. */
    int rrc = -1;
    if (drc == SWEET_MG_OK) {
        memset(rgba_buf, 0, (size_t)SWEET_M5_R3_GFX_WIDTH * (size_t)SWEET_M5_R3_GFX_HEIGHT * 4u);
        rrc = read_tex_rgba8(io_ctx, rt_tex, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, rgba_buf);
    }
    uint64_t td1 = monotonic_now_us();
    out_res->draw_us = (uint32_t)(td1 >= td0 ? (td1 - td0) : 0u);

    if (drc != SWEET_MG_OK) {
        snprintf(out_res->error, sizeof(out_res->error), "draw_render failed (%d)", drc);
        out_res->gfx_rc = -8;
    } else if (rrc != 0) {
        snprintf(out_res->error, sizeof(out_res->error), "texture_map readback failed");
        out_res->gfx_rc = -9;
    } else {
        if (out_full_rgba) {
            memcpy(out_full_rgba, rgba_buf,
                   (size_t)SWEET_M5_R3_GFX_WIDTH * (size_t)SWEET_M5_R3_GFX_HEIGHT * 4u);
        }
        uint32_t matched = 0u;
        uint8_t global_max_err = 0u;
        for (uint32_t i = 0u; i < SWEET_M5_R3_GFX_SAMPLE_COUNT; ++i) {
            SweetM5R3GfxSample *s = &out_res->samples[i];
            const size_t idx = ((size_t)s->y * SWEET_M5_R3_GFX_WIDTH + (size_t)s->x) * 4u;
            memcpy(s->actual_rgba, rgba_buf + idx, 4u);
            uint8_t merr = 0u;
            for (uint32_t c = 0u; c < 4u; ++c) {
                uint8_t d = abs_diff_u8(s->actual_rgba[c], s->expected_rgba[c]);
                if (d > merr) {
                    merr = d;
                }
            }
            s->max_err = merr;
            s->matched = (merr <= SWEET_M5_R3_GFX_TOLERANCE);
            if (s->matched) {
                matched++;
            }
            if (merr > global_max_err) {
                global_max_err = merr;
            }
        }
        memcpy(out_res->center_rgba, out_res->samples[0].actual_rgba, 4u);
        out_res->px_match = matched;
        out_res->max_channel_err = global_max_err;
        if (out_res->clear_verified && matched == SWEET_M5_R3_GFX_SAMPLE_COUNT) {
            out_res->gfx_rc = 0;
        } else if (!out_res->clear_verified) {
            snprintf(out_res->error, sizeof(out_res->error), "inverse clear verification failed");
            out_res->gfx_rc = -10;
        } else {
            snprintf(out_res->error, sizeof(out_res->error),
                     "pixel mismatch (%u/%u, max_err=%u)", matched, out_res->px_total, global_max_err);
            out_res->gfx_rc = -11;
        }
    }

    /* Step 7: Complete resource teardown (0 leaks). */
    free(rgba_buf);
    pipe_resource_reference(&vbuf, NULL);
    pipe_resource_reference(&rt_tex, NULL);
    io_ctx->destroy(io_ctx);
    sweetgl_metal_air_render_destroy(rpipe);
    return out_res->gfx_rc;
}

size_t sweetgl_metal_gallium_format_m5_r3_line(const SweetM5R3GfxSmokeResult *res,
                                               char *buf,
                                               size_t buf_bytes)
{
    if (!res || !buf || buf_bytes == 0u) {
        return 0u;
    }
    int n = snprintf(buf, buf_bytes,
                     "SWEET GALLIUM M5-R3 GFX gfx_rc=%d vs_us=%u fs_us=%u px_match=%u/%u "
                     "center_rgba=%u,%u,%u,%u drv=%s",
                     res->gfx_rc, res->vs_us, res->fs_us,
                     res->px_match, res->px_total,
                     (unsigned)res->center_rgba[0], (unsigned)res->center_rgba[1],
                     (unsigned)res->center_rgba[2], (unsigned)res->center_rgba[3],
                     res->drv[0] ? res->drv : "none");
    if (n < 0) {
        buf[0] = '\0';
        return 0u;
    }
    return ((size_t)n >= buf_bytes) ? (buf_bytes - 1u) : (size_t)n;
}
