/* SPDX-License-Identifier: BSD-2-Clause */
/* M5 zero-copy sweet_drm KMS handle views for MetalGalliumBridge (Adreno 540). */
#include "metal_gallium_kms.h"
#include "metal_gallium_m5_r3_gfx_smoke.h"
#include "metal_gallium_m5_r3_gfx_air.h"
#include "metal_gallium_m6_r3_air.h"
#include "metal_gallium_m7_r1_air.h"
#include "metal_gallium_m7_r2_air.h"
#include "metal_gallium_m9_r1_mtlb.h"
#include "metal_gallium_m10_r1_air.h"
#include "metal_gallium_m10_r2_air.h"
#include "metal_gallium_m11_r1_air.h"
#include "metal_gallium_m12_r1_air.h"
#include "metal_gallium_m13_r1_air.h"
#include "metal_gallium_m13_r2_air.h"
#include "metal_gallium_m14_r1_air.h"
#include "metal_gallium_m14_r2_air.h"
#include "metal_gallium_m15_r1_air.h"
#include "metal_gallium_m15_r2_air.h"
#include "../metal/MetalGalliumRuntime.h"
#include "../metal/MetalGalliumConfig.h"
#include "MetalBackingAPI.h"
#include "sweetgl.h"
#include "compiler/glsl_types.h"
#include "pipe/p_context.h"
#include "pipe/p_defines.h"
#include "pipe/p_screen.h"
#include "pipe/p_state.h"
#include "frontend/winsys_handle.h"
#include "util/u_inlines.h"
#include "drm-uapi/drm_fourcc.h"
#include "sweet_drm.h"
#include "gallium_m5_smoke_air.h"
#include <dlfcn.h>
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static pthread_mutex_t g_kms_ready_lock = PTHREAD_MUTEX_INITIALIZER;
static bool g_kms_glsl_types_ready = false;

static enum pipe_format kms_texture_format(uint32_t mtl_format, uint32_t *out_bpp)
{
    switch (mtl_format) {
    case 10u:  *out_bpp = 1u;  return PIPE_FORMAT_R8_UNORM;
    case 12u:  *out_bpp = 1u;  return PIPE_FORMAT_R8_SNORM;
    case 20u:  *out_bpp = 2u;  return PIPE_FORMAT_R16_UNORM;
    case 25u:  *out_bpp = 2u;  return PIPE_FORMAT_R16_FLOAT;
    case 30u:  *out_bpp = 2u;  return PIPE_FORMAT_R8G8_UNORM;
    case 53u:  *out_bpp = 4u;  return PIPE_FORMAT_R32_UINT;
    case 55u:  *out_bpp = 4u;  return PIPE_FORMAT_R32_FLOAT;
    case 60u:  *out_bpp = 4u;  return PIPE_FORMAT_R16G16_UNORM;
    case 65u:  *out_bpp = 4u;  return PIPE_FORMAT_R16G16_FLOAT;
    case 70u:  *out_bpp = 4u;  return PIPE_FORMAT_R8G8B8A8_UNORM;
    case 71u:  *out_bpp = 4u;  return PIPE_FORMAT_R8G8B8A8_SRGB;
    case 72u:  *out_bpp = 4u;  return PIPE_FORMAT_R8G8B8A8_SNORM;
    case 73u:  *out_bpp = 4u;  return PIPE_FORMAT_R8G8B8A8_UINT;
    case 80u:  *out_bpp = 4u;  return PIPE_FORMAT_B8G8R8A8_UNORM;
    case 81u:  *out_bpp = 4u;  return PIPE_FORMAT_B8G8R8A8_SRGB;
    case 90u:  *out_bpp = 4u;  return PIPE_FORMAT_R10G10B10A2_UNORM;
    case 103u: *out_bpp = 8u;  return PIPE_FORMAT_R32G32_UINT;
    case 110u: *out_bpp = 8u;  return PIPE_FORMAT_R16G16B16A16_UNORM;
    case 115u: *out_bpp = 8u;  return PIPE_FORMAT_R16G16B16A16_FLOAT;
    case 125u: *out_bpp = 16u; return PIPE_FORMAT_R32G32B32A32_FLOAT;
    case 250u: *out_bpp = 2u;  return PIPE_FORMAT_Z16_UNORM;
    case 252u: *out_bpp = 4u;  return PIPE_FORMAT_Z32_FLOAT;
    case 253u: *out_bpp = 1u;  return PIPE_FORMAT_S8_UINT;
    case 255u: *out_bpp = 4u;  return PIPE_FORMAT_Z24_UNORM_S8_UINT;
    case 260u: *out_bpp = 8u;  return PIPE_FORMAT_Z32_FLOAT_S8X24_UINT;
    default:   *out_bpp = 0u;  return PIPE_FORMAT_NONE;
    }
}

static bool kms_is_ds_pipe_format(enum pipe_format fmt)
{
    return fmt == PIPE_FORMAT_Z16_UNORM || fmt == PIPE_FORMAT_Z32_FLOAT || fmt == PIPE_FORMAT_S8_UINT ||
           fmt == PIPE_FORMAT_Z24_UNORM_S8_UINT || fmt == PIPE_FORMAT_Z32_FLOAT_S8X24_UINT;
}

static struct pipe_resource *kms_import_buffer(void *user_data,
                                               struct pipe_screen *screen,
                                               const SweetShaderBufferBinding *binding,
                                               uint32_t *out_offset,
                                               uint32_t *out_size)
{
    (void)user_data;
    SweetMetalBacking backing = {0};
    if (!screen || !screen->resource_from_handle || !binding || !out_offset || !out_size)
        return NULL;
    if (sweet_drm_metal_buffer_view(binding->handle, &backing) != 0)
        return NULL;
    const uint32_t align_mask = (binding->index == SWEET_MG_INDEX_BUFFER_BIND_TAG) ? 1u : 3u;
    if (!binding->bytes || binding->offset > backing.logical_bytes ||
        binding->bytes > backing.logical_bytes - binding->offset ||
        (binding->offset & align_mask) != 0u || (binding->bytes & align_mask) != 0u ||
        backing.allocated_bytes == 0u || backing.allocated_bytes > UINT32_MAX ||
        binding->offset > UINT32_MAX || binding->bytes > UINT32_MAX)
        return NULL;
    struct pipe_resource templ = {
        .target = PIPE_BUFFER, .format = PIPE_FORMAT_R8_UNORM,
        .width0 = (uint32_t)backing.allocated_bytes, .height0 = 1u, .depth0 = 1u, .array_size = 1u,
        .bind = PIPE_BIND_SHADER_BUFFER | PIPE_BIND_CONSTANT_BUFFER | PIPE_BIND_VERTEX_BUFFER | PIPE_BIND_INDEX_BUFFER | PIPE_BIND_SHARED,
        .usage = PIPE_USAGE_DEFAULT,
    };
    struct winsys_handle wh = {
        .type = WINSYS_HANDLE_TYPE_KMS, .handle = binding->handle,
        .stride = (unsigned)backing.allocated_bytes, .offset = 0u,
        .format = PIPE_FORMAT_R8_UNORM, .modifier = DRM_FORMAT_MOD_LINEAR,
    };
    struct pipe_resource *res = screen->resource_from_handle(
        screen, &templ, &wh, PIPE_HANDLE_USAGE_FRAMEBUFFER_WRITE);
    if (!res)
        return NULL;
    if (sweet_drm_metal_buffer_view_keep(binding->handle) != 0) {
        pipe_resource_reference(&res, NULL);
        return NULL;
    }
    *out_offset = (uint32_t)binding->offset;
    *out_size = (uint32_t)binding->bytes;
    return res;
}

static struct pipe_resource *kms_import_texture(void *user_data,
                                                struct pipe_screen *screen,
                                                const SweetShaderTextureBinding *binding,
                                                uint32_t *out_pipe_format)
{
    (void)user_data;
    SweetMetalBacking backing = {0};
    uint32_t bpp = 0u;
    if (!screen || !screen->resource_from_handle || !binding || !out_pipe_format)
        return NULL;
    enum pipe_format fmt = kms_texture_format(binding->format, &bpp);
    if (fmt == PIPE_FORMAT_NONE || !bpp || !binding->width || !binding->height ||
        binding->width > 16384u || binding->height > 16384u ||
        (binding->offset & 63u) != 0u || (binding->pitch & 63u) != 0u ||
        binding->offset > UINT32_MAX || (uint64_t)binding->pitch < (uint64_t)binding->width * bpp)
        return NULL;
    if (sweet_drm_metal_buffer_view(binding->handle, &backing) != 0)
        return NULL;
    uint64_t span = (uint64_t)binding->height * (uint64_t)binding->pitch;
    if (binding->offset > backing.logical_bytes || span > backing.logical_bytes - binding->offset)
        return NULL;
    struct pipe_resource templ = {
        .target = PIPE_TEXTURE_2D, .format = fmt,
        .width0 = binding->width, .height0 = binding->height, .depth0 = 1u, .array_size = 1u,
        .bind = kms_is_ds_pipe_format(fmt) ? (PIPE_BIND_DEPTH_STENCIL | PIPE_BIND_SHARED) : (PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW | PIPE_BIND_SHARED),
        .usage = PIPE_USAGE_DEFAULT,
    };
    struct winsys_handle wh = {
        .type = WINSYS_HANDLE_TYPE_KMS, .handle = binding->handle,
        .stride = binding->pitch, .offset = (unsigned)binding->offset,
        .format = fmt, .modifier = DRM_FORMAT_MOD_LINEAR,
    };
    struct pipe_resource *res = screen->resource_from_handle(
        screen, &templ, &wh, PIPE_HANDLE_USAGE_FRAMEBUFFER_WRITE);
    if (!res)
        return NULL;
    if (sweet_drm_metal_buffer_view_keep(binding->handle) != 0) {
        pipe_resource_reference(&res, NULL);
        return NULL;
    }
    *out_pipe_format = (uint32_t)fmt;
    return res;
}

static void kms_release_resource(void *user_data, struct pipe_resource *resource)
{
    (void)user_data;
    pipe_resource_reference(&resource, NULL);
}

static int kms_query_sequence(void *user_data, uint32_t handle, uint32_t *out_sequence)
{
    (void)user_data;
    return sweet_drm_metal_buffer_sequence(handle, out_sequence);
}

static const SweetMetalGalliumResourceHooks g_kms_hooks = {
    .import_buffer = kms_import_buffer,
    .import_texture = kms_import_texture,
    .release_resource = kms_release_resource,
    .query_sequence = kms_query_sequence,
    .user_data = NULL,
};

const SweetMetalGalliumResourceHooks *sweetgl_metal_gallium_kms_hooks(void)
{
    return &g_kms_hooks;
}

int sweetgl_metal_gallium_ensure_ready(void)
{
    pthread_mutex_lock(&g_kms_ready_lock);
    if (sweetgl_metal_gallium_is_initialized()) {
        pthread_mutex_unlock(&g_kms_ready_lock);
        return SWEET_MG_OK;
    }
    if (!sweetgl_init()) {
        pthread_mutex_unlock(&g_kms_ready_lock);
        return SWEET_MG_ERR_NOT_INITIALIZED;
    }
    struct pipe_screen *screen = sweetgl_screen();
    if (!screen) {
        pthread_mutex_unlock(&g_kms_ready_lock);
        return SWEET_MG_ERR_NOT_INITIALIZED;
    }
    /* Pure-Metal processes (e.g. SpringBoard Stage 3) enter Gallium before any
     * GLES context runs _mesa_initialize()->glsl_type_singleton_init_or_ref().
     * Freedreno fd5_context_create()->fd_prog_init()->tgsi_to_nir()->
     * nir_lower_uniforms_to_ubo()->glsl_array_type() requires glsl_type_cache
     * to be initialized prior to screen->context_create(), otherwise
     * linear_zalloc_child(NULL, 48) faults at far=0x4. */
    if (!g_kms_glsl_types_ready) {
        glsl_type_singleton_init_or_ref();
        g_kms_glsl_types_ready = true;
    }
    int rc = sweetgl_metal_gallium_init_from_screen(screen);
    if (rc == SWEET_MG_OK) {
        rc = sweetgl_metal_gallium_set_resource_hooks(&g_kms_hooks);
    }
    pthread_mutex_unlock(&g_kms_ready_lock);
    return rc;
}

static pthread_mutex_t g_kms_clear_lock = PTHREAD_MUTEX_INITIALIZER;
static struct pipe_context *g_kms_clear_ctx = NULL;

static bool kms_is_uint_pipe_format(enum pipe_format fmt)
{
    return fmt == PIPE_FORMAT_R32_UINT ||
           fmt == PIPE_FORMAT_R8G8B8A8_UINT ||
           fmt == PIPE_FORMAT_R32G32_UINT;
}

int sweetgl_metal_gallium_clear_render(const SweetRenderPass *pass,
                                       const SweetRenderDepthPass *depth,
                                       const SweetRenderStencilPass *stencil,
                                       uint32_t samples,
                                       uint32_t *sequence)
{
    if (sequence)
        *sequence = 0u;
    if (!pass)
        return SWEET_MG_ERR_INVALID_ARG;
    if (samples > 1u)
        return SWEET_MG_FALLBACK_GLES;
    uint32_t color_mask = sweet_render_pass_mask(pass);
    if (!color_mask || (color_mask & ~0xFFu) != 0u)
        return SWEET_MG_ERR_INVALID_ARG;

    /* Pre-validate attachment formats before mutating any GPU state. */
    for (unsigned i = 0u; i < 8u; ++i) {
        if (!(color_mask & (1u << i)))
            continue;
        SweetRenderColorAttachment att = sweet_render_attachment(pass, i);
        if (att.load_action == 2u) {
            if (!sweet_metal_rt_color_target_format_supported(att.target.format))
                return SWEET_MG_FALLBACK_GLES;
        }
    }
    if (depth && depth->load_action == 2u &&
        !sweet_metal_rt_depth_format_supported(depth->target.format))
        return SWEET_MG_FALLBACK_GLES;
    if (stencil && stencil->load_action == 2u &&
        !sweet_metal_rt_stencil_format_supported(stencil->target.format))
        return SWEET_MG_FALLBACK_GLES;

    if (sweetgl_metal_gallium_ensure_ready() != SWEET_MG_OK)
        return SWEET_MG_FALLBACK_GLES;
    struct pipe_screen *screen = sweetgl_screen();
    if (!screen || !screen->context_create)
        return SWEET_MG_FALLBACK_GLES;

    pthread_mutex_lock(&g_kms_clear_lock);
    if (!g_kms_clear_ctx)
        g_kms_clear_ctx = screen->context_create(screen, NULL, 0u);
    struct pipe_context *ctx = g_kms_clear_ctx;
    if (!ctx || !ctx->create_surface || !ctx->surface_destroy ||
        !ctx->clear_render_target || !ctx->clear_depth_stencil || !ctx->flush) {
        pthread_mutex_unlock(&g_kms_clear_lock);
        return SWEET_MG_FALLBACK_GLES;
    }

    int rc = SWEET_MG_OK;
    uint32_t last_handle = 0u;

    for (unsigned i = 0u; i < 8u && rc == SWEET_MG_OK; ++i) {
        if (!(color_mask & (1u << i)))
            continue;
        SweetRenderColorAttachment att = sweet_render_attachment(pass, i);
        if (att.load_action != 2u)
            continue;
        uint32_t pfmt = 0u;
        struct pipe_resource *res = kms_import_texture(NULL, screen, &att.target, &pfmt);
        if (!res) {
            rc = SWEET_MG_FALLBACK_GLES;
            break;
        }
        struct pipe_surface tmpl;
        memset(&tmpl, 0, sizeof(tmpl));
        tmpl.format = (enum pipe_format)pfmt;
        tmpl.u.tex.level = 0u;
        tmpl.u.tex.first_layer = 0u;
        tmpl.u.tex.last_layer = 0u;
        struct pipe_surface *surf = ctx->create_surface(ctx, res, &tmpl);
        if (!surf) {
            pipe_resource_reference(&res, NULL);
            rc = SWEET_MG_FALLBACK_GLES;
            break;
        }
        union pipe_color_union col;
        memset(&col, 0, sizeof(col));
        if (kms_is_uint_pipe_format((enum pipe_format)pfmt)) {
            for (unsigned c = 0u; c < 4u; ++c)
                col.ui[c] = (uint32_t)att.clear[c];
        } else {
            for (unsigned c = 0u; c < 4u; ++c)
                col.f[c] = (float)att.clear[c];
        }
        ctx->clear_render_target(ctx, surf, &col, 0u, 0u,
                                 att.target.width, att.target.height, false);
        pipe_surface_reference(&surf, NULL);
        pipe_resource_reference(&res, NULL);
        last_handle = att.target.handle;
    }

    bool clear_d = (depth && depth->load_action == 2u);
    bool clear_s = (stencil && stencil->load_action == 2u);
    if (rc == SWEET_MG_OK && (clear_d || clear_s)) {
        bool same_ds = (clear_d && clear_s && depth->target.handle == stencil->target.handle);
        if (clear_d) {
            uint32_t pfmt = 0u;
            struct pipe_resource *res = kms_import_texture(NULL, screen, &depth->target, &pfmt);
            if (!res) {
                rc = SWEET_MG_FALLBACK_GLES;
            } else {
                struct pipe_surface tmpl;
                memset(&tmpl, 0, sizeof(tmpl));
                tmpl.format = (enum pipe_format)pfmt;
                struct pipe_surface *surf = ctx->create_surface(ctx, res, &tmpl);
                if (!surf) {
                    rc = SWEET_MG_FALLBACK_GLES;
                } else {
                    unsigned flags = PIPE_CLEAR_DEPTH | (same_ds ? PIPE_CLEAR_STENCIL : 0u);
                    ctx->clear_depth_stencil(ctx, surf, flags,
                                             depth->clear_depth,
                                             same_ds ? (stencil->clear_stencil & 0xFFu) : 0u,
                                             0u, 0u, depth->target.width, depth->target.height, false);
                    pipe_surface_reference(&surf, NULL);
                    last_handle = depth->target.handle;
                }
                pipe_resource_reference(&res, NULL);
            }
        }
        if (rc == SWEET_MG_OK && clear_s && !same_ds) {
            uint32_t pfmt = 0u;
            struct pipe_resource *res = kms_import_texture(NULL, screen, &stencil->target, &pfmt);
            if (!res) {
                rc = SWEET_MG_FALLBACK_GLES;
            } else {
                struct pipe_surface tmpl;
                memset(&tmpl, 0, sizeof(tmpl));
                tmpl.format = (enum pipe_format)pfmt;
                struct pipe_surface *surf = ctx->create_surface(ctx, res, &tmpl);
                if (!surf) {
                    rc = SWEET_MG_FALLBACK_GLES;
                } else {
                    ctx->clear_depth_stencil(ctx, surf, PIPE_CLEAR_STENCIL,
                                             1.0, stencil->clear_stencil & 0xFFu,
                                             0u, 0u, stencil->target.width, stencil->target.height, false);
                    pipe_surface_reference(&surf, NULL);
                    last_handle = stencil->target.handle;
                }
                pipe_resource_reference(&res, NULL);
            }
        }
    }

    if (rc == SWEET_MG_OK) {
        struct pipe_fence_handle *fence = NULL;
        ctx->flush(ctx, &fence, 0u);
        if (fence) {
            if (screen->fence_finish)
                (void)screen->fence_finish(screen, NULL, fence, OS_TIMEOUT_INFINITE);
            if (screen->fence_reference)
                screen->fence_reference(screen, &fence, NULL);
        }
        if (sequence) {
            uint32_t seq = 0u;
            if (last_handle && kms_query_sequence(NULL, last_handle, &seq) == 0 && seq != 0u)
                *sequence = seq;
            else
                *sequence = 1u;
        }
    }
    pthread_mutex_unlock(&g_kms_clear_lock);
    return rc;
}

extern uint32_t sweetgl_selftest_state(void);

static uint64_t gallium_now_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000ull + (uint64_t)(ts.tv_nsec / 1000);
}

typedef struct M6RtLocalHookState {
    struct pipe_resource *rt_tex;
    struct pipe_resource *rt_bgra;
    struct pipe_resource *rt1_tex;
    struct pipe_resource *z_tex;
    struct pipe_resource *ds_tex;
    struct pipe_resource *msaa4_tex;
    struct pipe_resource *vbuf;
    struct pipe_resource *tex_rgba;
    struct pipe_resource *mip_tex;
    struct pipe_resource *ib16;
    struct pipe_resource *qvb;
    struct pipe_resource *vdesc_vb;
    struct pipe_resource *blit_dst;
    struct pipe_resource *blit_buf;
    struct pipe_resource *arr_tex;
    struct pipe_resource *cube_tex;
    struct pipe_resource *cube_2d;
    struct pipe_resource *arr_buf;
    struct pipe_resource *rt_rgba16f;
    struct pipe_resource *rt_r32f;
    struct pipe_resource *rt_r32f_dst;
    struct pipe_resource *rt_r16f;
    struct pipe_resource *rt_rg16f;
    struct pipe_resource *rt_rgba32f;
    struct pipe_resource *ind_vb;
    struct pipe_resource *ind_ib;
    struct pipe_resource *ind_args;
    struct pipe_resource *tex3d_src;
    struct pipe_resource *tex3d_dst;
    struct pipe_resource *tex3d_up;
    struct pipe_resource *tex3d_rd;
    struct pipe_resource *rt16_rgba;
    struct pipe_resource *z16_f32;
    struct pipe_resource *sync_src;
    struct pipe_resource *sync_dst;
    struct pipe_resource *vis_buf;
    struct pipe_resource *t_rgb10;
    struct pipe_resource *t_r32a;
    struct pipe_resource *t_r32b;
    struct pipe_resource *t_rg32;
    struct pipe_resource *t_u8a;
    struct pipe_resource *t_u8b;
    struct pipe_resource *m12_sb;
    struct pipe_resource *m12_db;
    struct pipe_resource *m12_vb0;
    struct pipe_resource *m12_vb1;
    struct pipe_resource *m12_vb2;
    struct pipe_resource *t_astc4;
    struct pipe_resource *t_astc8;
    struct pipe_resource *t_astc_srgb;
    struct pipe_resource *t_etc2;
    struct pipe_resource *t_eac;
    struct {
        uint32_t handle;
        struct pipe_resource *res;
        uint32_t fmt;
    } m13_slots[24];
    uint32_t m13_count;
} M6RtLocalHookState;

static void m13_slot_add(M6RtLocalHookState *st, uint32_t handle, struct pipe_resource *res, uint32_t fmt)
{
    if (!st || !res || st->m13_count >= 24u) return;
    st->m13_slots[st->m13_count].handle = handle;
    st->m13_slots[st->m13_count].res = res;
    st->m13_slots[st->m13_count].fmt = fmt;
    st->m13_count++;
}

static int m13_abs_i32(int v)
{
    return v < 0 ? -v : v;
}

SWEET_METAL_GALLIUM_API void sweetgl_metal_gallium_log_sys_line(const char *line)
{
    if (line && line[0] != '\0') {
        sweet_drm_log("%s", line);
    }
}

#define M6_RT_LOCAL_RT_HANDLE      UINT32_C(0x4D360001)
#define M6_RT_LOCAL_VB_HANDLE      UINT32_C(0x4D360002)
#define M6_RT_LOCAL_Z_HANDLE       UINT32_C(0x4D360003)
#define M6_RT_LOCAL_TEX_HANDLE     UINT32_C(0x4D360004)
#define M6_RT_LOCAL_IB_HANDLE      UINT32_C(0x4D360005)
#define M6_RT_LOCAL_QVB_HANDLE     UINT32_C(0x4D360006)
#define M6_RT_LOCAL_RT_BGRA_HANDLE UINT32_C(0x4D360007)
#define M6_RT_LOCAL_RT1_HANDLE     UINT32_C(0x4D360008)
#define M6_RT_LOCAL_VDESC_HANDLE   UINT32_C(0x4D360009)
#define M6_RT_LOCAL_BLIT_DST_HDL   UINT32_C(0x4D36000A)
#define M6_RT_LOCAL_BLIT_BUF_HDL   UINT32_C(0x4D36000B)
#define M6_RT_LOCAL_DS_HANDLE      UINT32_C(0x4D36000C)
#define M6_RT_LOCAL_MSAA4_HANDLE   UINT32_C(0x4D36000D)
#define M6_RT_LOCAL_MIP_TEX_HANDLE UINT32_C(0x4D36000E)
#define M6_RT_LOCAL_ARR_TEX_HANDLE UINT32_C(0x4D36000F)
#define M6_RT_LOCAL_CUBE_TEX_HDL   UINT32_C(0x4D360010)
#define M6_RT_LOCAL_CUBE_2D_HDL    UINT32_C(0x4D360011)
#define M6_RT_LOCAL_ARR_BUF_HDL    UINT32_C(0x4D360012)
#define M6_RT_LOCAL_RGBA16F_HDL    UINT32_C(0x4D360013)
#define M6_RT_LOCAL_R32F_HDL       UINT32_C(0x4D360014)
#define M6_RT_LOCAL_R32F_DST_HDL   UINT32_C(0x4D360015)
#define M6_RT_LOCAL_R16F_HDL       UINT32_C(0x4D360016)
#define M6_RT_LOCAL_RG16F_HDL      UINT32_C(0x4D360017)
#define M6_RT_LOCAL_RGBA32F_HDL    UINT32_C(0x4D360018)
#define M6_RT_LOCAL_IND_VB_HDL     UINT32_C(0x4D360019)
#define M6_RT_LOCAL_IND_IB_HDL     UINT32_C(0x4D36001A)
#define M6_RT_LOCAL_IND_ARGS_HDL   UINT32_C(0x4D36001B)
#define M6_RT_LOCAL_TEX3D_SRC_HDL  UINT32_C(0x4D36001C)
#define M6_RT_LOCAL_TEX3D_DST_HDL  UINT32_C(0x4D36001D)
#define M6_RT_LOCAL_TEX3D_UP_HDL   UINT32_C(0x4D36001E)
#define M6_RT_LOCAL_TEX3D_RD_HDL   UINT32_C(0x4D36001F)
#define M6_RT_LOCAL_RT16_RGBA_HDL  UINT32_C(0x4D360020)
#define M6_RT_LOCAL_Z16_F32_HDL    UINT32_C(0x4D360021)
#define M6_RT_LOCAL_SYNC_SRC_HDL   UINT32_C(0x4D360022)
#define M6_RT_LOCAL_SYNC_DST_HDL   UINT32_C(0x4D360023)
#define M6_RT_LOCAL_VIS_BUF_HDL    UINT32_C(0x4D360024)
#define M6_RT_LOCAL_RGB10A2_HDL    UINT32_C(0x4D360025)
#define M6_RT_LOCAL_R32U_A_HDL     UINT32_C(0x4D360026)
#define M6_RT_LOCAL_R32U_B_HDL     UINT32_C(0x4D360027)
#define M6_RT_LOCAL_RG32U_HDL      UINT32_C(0x4D360028)
#define M6_RT_LOCAL_RGBA8U_A_HDL   UINT32_C(0x4D360029)
#define M6_RT_LOCAL_RGBA8U_B_HDL   UINT32_C(0x4D36002A)
#define M6_RT_LOCAL_M12_SB_HDL     UINT32_C(0x4D36002B)
#define M6_RT_LOCAL_M12_DB_HDL     UINT32_C(0x4D36002C)
#define M6_RT_LOCAL_M12_VB0_HDL    UINT32_C(0x4D36002D)
#define M6_RT_LOCAL_M12_VB1_HDL    UINT32_C(0x4D36002E)
#define M6_RT_LOCAL_M12_VB2_HDL    UINT32_C(0x4D36002F)
#define M6_RT_LOCAL_ASTC4_HDL      UINT32_C(0x4D360030)
#define M6_RT_LOCAL_ASTC8_HDL      UINT32_C(0x4D360031)
#define M6_RT_LOCAL_ASTC_SRGB_HDL  UINT32_C(0x4D360032)
#define M6_RT_LOCAL_ETC2_HDL       UINT32_C(0x4D360033)
#define M6_RT_LOCAL_EAC_HDL        UINT32_C(0x4D360034)

static inline void m12r2_fill_astc_void_extent(uint8_t blk[16], uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    blk[0] = 0xFCu; blk[1] = 0xFDu;
    blk[2] = 0xFFu; blk[3] = 0xFFu; blk[4] = 0xFFu; blk[5] = 0xFFu; blk[6] = 0xFFu; blk[7] = 0xFFu;
    blk[8] = r; blk[9] = r; blk[10] = g; blk[11] = g;
    blk[12] = b; blk[13] = b; blk[14] = a; blk[15] = a;
}

static inline void m12r2_fill_etc2_rgb8_solid(uint8_t blk[8], uint8_t r5, uint8_t g5, uint8_t b5)
{
    blk[0] = (uint8_t)(r5 << 3); blk[1] = (uint8_t)(g5 << 3); blk[2] = (uint8_t)(b5 << 3);
    blk[3] = 0x02u; blk[4] = 0x00u; blk[5] = 0x00u; blk[6] = 0x00u; blk[7] = 0x00u;
}

static inline int m12r2_rgba_near(const uint8_t px[4], uint8_t r, uint8_t g, uint8_t b, uint8_t a, uint8_t tol)
{
    uint8_t dr = px[0] >= r ? (uint8_t)(px[0] - r) : (uint8_t)(r - px[0]);
    uint8_t dg = px[1] >= g ? (uint8_t)(px[1] - g) : (uint8_t)(g - px[1]);
    uint8_t db = px[2] >= b ? (uint8_t)(px[2] - b) : (uint8_t)(b - px[2]);
    uint8_t da = px[3] >= a ? (uint8_t)(px[3] - a) : (uint8_t)(a - px[3]);
    return dr <= tol && dg <= tol && db <= tol && da <= tol;
}

static inline float m10r2_fp16_to_f32(uint16_t h)
{
    uint32_t sign = (uint32_t)(h >> 15) << 31;
    uint32_t exp  = (h >> 10) & 0x1Fu;
    uint32_t mant = h & 0x3FFu;
    uint32_t bits = 0u;
    if (exp == 0u) {
        if (mant == 0u) bits = sign;
        else {
            exp = 127u - 14u;
            while ((mant & 0x400u) == 0u) { mant <<= 1; exp--; }
            mant &= 0x3FFu;
            bits = sign | (exp << 23) | (mant << 13);
        }
    } else if (exp == 31u) {
        bits = sign | 0x7F800000u | (mant << 13);
    } else {
        bits = sign | ((exp + (127u - 15u)) << 23) | (mant << 13);
    }
    float f = 0.0f;
    memcpy(&f, &bits, sizeof(f));
    return f;
}

static inline int m10r2_nearf(float a, float b, float eps)
{
    float d = a - b;
    if (d < 0.0f) d = -d;
    return d <= eps;
}

static struct pipe_resource *m6_rt_import_buffer(void *ud, struct pipe_screen *screen,
                                                 const SweetShaderBufferBinding *binding,
                                                 uint32_t *out_offset, uint32_t *out_size)
{
    (void)screen;
    M6RtLocalHookState *st = (M6RtLocalHookState *)ud;
    if (!st || !binding) return NULL;
    struct pipe_resource *src = NULL;
    if (binding->handle == M6_RT_LOCAL_VB_HANDLE) src = st->vbuf;
    else if (binding->handle == M6_RT_LOCAL_IB_HANDLE) src = st->ib16;
    else if (binding->handle == M6_RT_LOCAL_QVB_HANDLE) src = st->qvb;
    else if (binding->handle == M6_RT_LOCAL_VDESC_HANDLE) src = st->vdesc_vb;
    else if (binding->handle == M6_RT_LOCAL_BLIT_BUF_HDL) src = st->blit_buf;
    else if (binding->handle == M6_RT_LOCAL_ARR_BUF_HDL) src = st->arr_buf;
    else if (binding->handle == M6_RT_LOCAL_IND_VB_HDL) src = st->ind_vb;
    else if (binding->handle == M6_RT_LOCAL_IND_IB_HDL) src = st->ind_ib;
    else if (binding->handle == M6_RT_LOCAL_IND_ARGS_HDL) src = st->ind_args;
    else if (binding->handle == M6_RT_LOCAL_TEX3D_UP_HDL) src = st->tex3d_up;
    else if (binding->handle == M6_RT_LOCAL_TEX3D_RD_HDL) src = st->tex3d_rd;
    else if (binding->handle == M6_RT_LOCAL_SYNC_SRC_HDL) src = st->sync_src;
    else if (binding->handle == M6_RT_LOCAL_SYNC_DST_HDL) src = st->sync_dst;
    else if (binding->handle == M6_RT_LOCAL_VIS_BUF_HDL) src = st->vis_buf;
    else if (binding->handle == M6_RT_LOCAL_M12_SB_HDL) src = st->m12_sb;
    else if (binding->handle == M6_RT_LOCAL_M12_DB_HDL) src = st->m12_db;
    else if (binding->handle == M6_RT_LOCAL_M12_VB0_HDL) src = st->m12_vb0;
    else if (binding->handle == M6_RT_LOCAL_M12_VB1_HDL) src = st->m12_vb1;
    else if (binding->handle == M6_RT_LOCAL_M12_VB2_HDL) src = st->m12_vb2;
    else {
        for (uint32_t i = 0u; i < st->m13_count; ++i) {
            if (st->m13_slots[i].handle == binding->handle) {
                src = st->m13_slots[i].res;
                break;
            }
        }
    }
    if (!src) return NULL;
    struct pipe_resource *ref = NULL;
    pipe_resource_reference(&ref, src);
    if (out_offset) *out_offset = (uint32_t)binding->offset;
    if (out_size) *out_size = (uint32_t)binding->bytes;
    return ref;
}

static struct pipe_resource *m6_rt_import_texture(void *ud, struct pipe_screen *screen,
                                                  const SweetShaderTextureBinding *binding,
                                                  uint32_t *out_pipe_format)
{
    (void)screen;
    M6RtLocalHookState *st = (M6RtLocalHookState *)ud;
    if (!st || !binding) return NULL;
    if (binding->handle == M6_RT_LOCAL_RT_HANDLE && st->rt_tex) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->rt_tex);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_Z_HANDLE && st->z_tex) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->z_tex);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_Z32_FLOAT;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_DS_HANDLE && st->ds_tex) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->ds_tex);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_Z32_FLOAT_S8X24_UINT;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_MSAA4_HANDLE && st->msaa4_tex) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->msaa4_tex);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_TEX_HANDLE && st->tex_rgba) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->tex_rgba);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_MIP_TEX_HANDLE && st->mip_tex) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->mip_tex);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_RT_BGRA_HANDLE && st->rt_bgra) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->rt_bgra);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_B8G8R8A8_UNORM;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_RT1_HANDLE && st->rt1_tex) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->rt1_tex);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_BLIT_DST_HDL && st->blit_dst) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->blit_dst);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_ARR_TEX_HANDLE && st->arr_tex) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->arr_tex);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_CUBE_TEX_HDL && st->cube_tex) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->cube_tex);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_CUBE_2D_HDL && st->cube_2d) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->cube_2d);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_RGBA16F_HDL && st->rt_rgba16f) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->rt_rgba16f);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R16G16B16A16_FLOAT;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_R32F_HDL && st->rt_r32f) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->rt_r32f);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R32_FLOAT;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_R32F_DST_HDL && st->rt_r32f_dst) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->rt_r32f_dst);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R32_FLOAT;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_R16F_HDL && st->rt_r16f) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->rt_r16f);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R16_FLOAT;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_RG16F_HDL && st->rt_rg16f) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->rt_rg16f);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R16G16_FLOAT;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_RGBA32F_HDL && st->rt_rgba32f) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->rt_rgba32f);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R32G32B32A32_FLOAT;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_TEX3D_SRC_HDL && st->tex3d_src) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->tex3d_src);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_TEX3D_DST_HDL && st->tex3d_dst) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->tex3d_dst);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_RT16_RGBA_HDL && st->rt16_rgba) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->rt16_rgba);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_Z16_F32_HDL && st->z16_f32) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->z16_f32);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_Z32_FLOAT;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_RGB10A2_HDL && st->t_rgb10) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->t_rgb10);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R10G10B10A2_UNORM;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_R32U_A_HDL && st->t_r32a) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->t_r32a);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R32_UINT;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_R32U_B_HDL && st->t_r32b) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->t_r32b);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R32_UINT;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_RG32U_HDL && st->t_rg32) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->t_rg32);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R32G32_UINT;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_RGBA8U_A_HDL && st->t_u8a) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->t_u8a);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R8G8B8A8_UINT;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_RGBA8U_B_HDL && st->t_u8b) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->t_u8b);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_R8G8B8A8_UINT;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_ASTC4_HDL && st->t_astc4) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->t_astc4);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_ASTC_4x4;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_ASTC8_HDL && st->t_astc8) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->t_astc8);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_ASTC_8x8;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_ASTC_SRGB_HDL && st->t_astc_srgb) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->t_astc_srgb);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_ASTC_4x4_SRGB;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_ETC2_HDL && st->t_etc2) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->t_etc2);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_ETC2_RGB8;
        return ref;
    }
    if (binding->handle == M6_RT_LOCAL_EAC_HDL && st->t_eac) {
        struct pipe_resource *ref = NULL;
        pipe_resource_reference(&ref, st->t_eac);
        if (out_pipe_format) *out_pipe_format = (uint32_t)PIPE_FORMAT_ETC2_RGBA8;
        return ref;
    }
    for (uint32_t i = 0u; i < st->m13_count; ++i) {
        if (st->m13_slots[i].handle == binding->handle && st->m13_slots[i].res) {
            struct pipe_resource *ref = NULL;
            pipe_resource_reference(&ref, st->m13_slots[i].res);
            if (out_pipe_format) *out_pipe_format = st->m13_slots[i].fmt;
            return ref;
        }
    }
    return NULL;
}

static void m6_rt_release_resource(void *ud, struct pipe_resource *resource)
{
    (void)ud;
    if (resource) pipe_resource_reference(&resource, NULL);
}

static int m6_rt_query_sequence(void *ud, uint32_t handle, uint32_t *out_seq)
{
    (void)ud; (void)handle;
    if (out_seq) *out_seq = 1u;
    return 0;
}

static int m6_spy_gles_compute(void *ud, const SweetShaderBufferBinding *bindings,
                               uint32_t count, const uint32_t groups[3],
                               const uint32_t local[3], const uint32_t grid[3],
                               uint32_t *sequence)
{
    (void)bindings; (void)count; (void)groups; (void)local; (void)grid;
    if (ud) (*(uint32_t *)ud)++;
    if (sequence) *sequence = 0u;
    return 0;
}

static int m6_spy_gles_render(void *ud, const SweetRenderPass *pass, const SweetRenderDraw *draw,
                              const SweetShaderBufferBinding *buffers, uint32_t buffer_count,
                              const SweetShaderTextureBinding *textures, uint32_t texture_count,
                              const SweetShaderSamplerBinding *samplers, uint32_t sampler_count,
                              uint32_t *sequence)
{
    (void)pass; (void)draw; (void)buffers; (void)buffer_count;
    (void)textures; (void)texture_count; (void)samplers; (void)sampler_count;
    if (ud) (*(uint32_t *)ud)++;
    if (sequence) *sequence = 0u;
    return 0;
}

static void gallium_m6_rt_vertical_slice_run(struct pipe_screen *screen)
{
    if (!screen) return;
    SweetMetalRuntimeOps ops = sweet_metal_rt_default_ops();
    SweetMetalRuntimeCounters ctr;
    sweet_metal_rt_counters_reset(&ctr);

    uint32_t c_ok = 0u, r_px = 0u, fsn = 0u;
    uint32_t fb_air = 0u, fb_blend = 0u, fb_depth = 0u, fb_msaa = 0u, fb_cull = 0u;
    uint32_t spy_c = 0u, spy_r = 0u, seq = 0u;
    char err[128] = { 0 };

    /* 1. Compute vertical slice: dispatchThreadgroups + dispatchThreads + Contract-7 bad_air fallback */
    const uint32_t lsz[3] = { 1u, 1u, 1u };
    const uint32_t groups_64[3] = { 64u, 1u, 1u };
    const uint32_t threads_64[3] = { 64u, 1u, 1u };
    SweetMetalGalliumComputePipeline *cp = NULL;
    if (sweet_metal_rt_compute_prepare(&ops, &ctr, NULL,
            k_gallium_m5_basic_air, sizeof(k_gallium_m5_basic_air),
            "add_seven", lsz, NULL, 0u, &cp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && cp) {
        SweetMetalBacking backing;
        memset(&backing, 0, sizeof(backing));
        if (sweetgl_metal_buffer_allocate(80u * 4u, &backing) == 0 && backing.contents && backing.handle) {
            uint32_t *w = (uint32_t *)backing.contents;
            SweetShaderBufferBinding b = { .handle = backing.handle, .index = 0u, .offset = 0u, .bytes = 80u * 4u };
            /* Hit 1: dispatchThreadgroups */
            for (uint32_t i = 0u; i < 64u; ++i) w[i] = 100u + i;
            for (uint32_t i = 64u; i < 80u; ++i) w[i] = 0xBEEF0000u + i;
            (void)sweetgl_metal_buffer_synchronize(backing.handle);
            if (sweet_metal_rt_compute_dispatch_groups(&ops, &ctr, cp, m6_spy_gles_compute, &spy_c,
                    &b, 1u, groups_64, lsz, &seq) == 0 && spy_c == 0u) {
                (void)sweetgl_metal_buffer_synchronize(backing.handle);
                uint32_t ok = 1u;
                for (uint32_t i = 0u; i < 64u; ++i) if (w[i] != 107u + i) ok = 0u;
                for (uint32_t i = 64u; i < 80u; ++i) if (w[i] != 0xBEEF0000u + i) ok = 0u;
                c_ok += ok;
            }
            /* Hit 2: dispatchThreads (ceil-div path) */
            for (uint32_t i = 0u; i < 64u; ++i) w[i] = 200u + i;
            for (uint32_t i = 64u; i < 80u; ++i) w[i] = 0xBEEF0100u + i;
            (void)sweetgl_metal_buffer_synchronize(backing.handle);
            if (sweet_metal_rt_compute_dispatch_threads(&ops, &ctr, cp, m6_spy_gles_compute, &spy_c,
                    &b, 1u, threads_64, lsz, &seq) == 0 && spy_c == 0u) {
                (void)sweetgl_metal_buffer_synchronize(backing.handle);
                uint32_t ok = 1u;
                for (uint32_t i = 0u; i < 64u; ++i) if (w[i] != 207u + i) ok = 0u;
                for (uint32_t i = 64u; i < 80u; ++i) if (w[i] != 0xBEEF0100u + i) ok = 0u;
                c_ok += ok;
            }
            (void)sweetgl_metal_buffer_release(backing.handle);
        }
        sweetgl_metal_air_compute_destroy(cp);
    }
    /* Compute 3 (M9-r1): Real MTLB container AIR->NIR->Gallium with Function Constant (index=7, step=13) */
    {
        const uint32_t fc_step = 13u;
        SweetMetalFuncConst fc7;
        memset(&fc7, 0, sizeof(fc7));
        fc7.index = 7u;
        fc7.type = 7u; /* NM_AIR_FC_UINT32 scalar */
        fc7.size = 4u;
        memcpy(fc7.data, &fc_step, sizeof(fc_step));
        SweetMetalGalliumComputePipeline *mtlb_cp = NULL;
        if (sweet_metal_rt_compute_prepare(&ops, &ctr, NULL,
                k_m9_r1_air_mtlb, sizeof(k_m9_r1_air_mtlb),
                "add_constant", lsz, &fc7, 1u, &mtlb_cp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && mtlb_cp) {
            SweetMetalBacking backing;
            memset(&backing, 0, sizeof(backing));
            if (sweetgl_metal_buffer_allocate(80u * 4u, &backing) == 0 && backing.contents && backing.handle) {
                uint32_t *w = (uint32_t *)backing.contents;
                SweetShaderBufferBinding b = { .handle = backing.handle, .index = 0u, .offset = 0u, .bytes = 80u * 4u };
                for (uint32_t i = 0u; i < 64u; ++i) w[i] = 300u + i;
                for (uint32_t i = 64u; i < 80u; ++i) w[i] = 0xBEEF0200u + i;
                (void)sweetgl_metal_buffer_synchronize(backing.handle);
                uint32_t prev_spy = spy_c;
                if (sweet_metal_rt_compute_dispatch_groups(&ops, &ctr, mtlb_cp, m6_spy_gles_compute, &spy_c,
                        &b, 1u, groups_64, lsz, &seq) == 0 && spy_c == prev_spy) {
                    (void)sweetgl_metal_buffer_synchronize(backing.handle);
                    uint32_t ok = 1u;
                    for (uint32_t i = 0u; i < 64u; ++i) if (w[i] != 313u + i) ok = 0u;
                    for (uint32_t i = 64u; i < 80u; ++i) if (w[i] != 0xBEEF0200u + i) ok = 0u;
                    c_ok += ok;
                }
                (void)sweetgl_metal_buffer_release(backing.handle);
            }
            sweetgl_metal_air_compute_destroy(mtlb_cp);
        } else {
            fb_air++;
        }
    }
    /* Compute 4 (M9-r2): Non-Uniform Grid dispatchThreads (N=100, tg=16 -> 100/100 + 16/16 guard) */
    {
        const uint32_t lsz16[3] = { 16u, 1u, 1u };
        const uint32_t threads100[3] = { 100u, 1u, 1u };
        SweetMetalGalliumComputePipeline *nu_cp = NULL;
        if (sweet_metal_rt_compute_prepare(&ops, &ctr, NULL,
                k_gallium_m5_basic_air, sizeof(k_gallium_m5_basic_air),
                "add_seven", lsz16, NULL, 0u, &nu_cp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && nu_cp) {
            SweetMetalBacking backing;
            memset(&backing, 0, sizeof(backing));
            if (sweetgl_metal_buffer_allocate(116u * 4u, &backing) == 0 && backing.contents && backing.handle) {
                uint32_t *w = (uint32_t *)backing.contents;
                SweetShaderBufferBinding b = { .handle = backing.handle, .index = 0u, .offset = 0u, .bytes = 116u * 4u };
                for (uint32_t i = 0u; i < 100u; ++i) w[i] = 400u + i;
                for (uint32_t i = 100u; i < 116u; ++i) w[i] = 0xCAFE0400u + i;
                (void)sweetgl_metal_buffer_synchronize(backing.handle);
                uint32_t prev_spy = spy_c;
                if (sweet_metal_rt_compute_dispatch_threads(&ops, &ctr, nu_cp, m6_spy_gles_compute, &spy_c,
                        &b, 1u, threads100, lsz16, &seq) == 0 && spy_c == prev_spy) {
                    (void)sweetgl_metal_buffer_synchronize(backing.handle);
                    uint32_t ok = 1u;
                    for (uint32_t i = 0u; i < 100u; ++i) if (w[i] != 407u + i) ok = 0u;
                    for (uint32_t i = 100u; i < 116u; ++i) if (w[i] != 0xCAFE0400u + i) ok = 0u;
                    c_ok += ok;
                }
                (void)sweetgl_metal_buffer_release(backing.handle);
            }
            sweetgl_metal_air_compute_destroy(nu_cp);
        }
    }
    /* Compute 5 (M10-r1): Native Compute Threadgroup Shared Memory (addrspace(3) + air.wg.barrier) */
    {
        const uint32_t lsz16[3] = { 16u, 1u, 1u };
        const uint32_t grp4[3] = { 4u, 1u, 1u };
        SweetMetalGalliumComputePipeline *tg_cp = NULL;
        if (sweet_metal_rt_compute_prepare(&ops, &ctr, NULL,
                k_m10_r1_tgmem_bc, sizeof(k_m10_r1_tgmem_bc),
                "tg_reverse_and_sum", lsz16, NULL, 0u, &tg_cp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && tg_cp) {
            int setlen_ok = (sweet_metal_rt_compute_set_threadgroup_memory_length(&ops, tg_cp, 256u, 0u) == SWEET_MG_OK);
            int cap_ok = (sweet_metal_rt_compute_set_threadgroup_memory_length(&ops, tg_cp, 40960u, 0u) == SWEET_MG_FALLBACK_GLES);
            SweetMetalBacking b_in, b_out;
            memset(&b_in, 0, sizeof(b_in));
            memset(&b_out, 0, sizeof(b_out));
            if (sweetgl_metal_buffer_allocate(80u * 4u, &b_in) == 0 && b_in.contents && b_in.handle &&
                sweetgl_metal_buffer_allocate(80u * 4u, &b_out) == 0 && b_out.contents && b_out.handle) {
                uint32_t *wi = (uint32_t *)b_in.contents;
                uint32_t *wo = (uint32_t *)b_out.contents;
                for (uint32_t i = 0u; i < 64u; ++i) { wi[i] = 100u + i; wo[i] = 0u; }
                for (uint32_t i = 64u; i < 80u; ++i) { wi[i] = 0u; wo[i] = 0xCAFE1000u + i; }
                (void)sweetgl_metal_buffer_synchronize(b_in.handle);
                (void)sweetgl_metal_buffer_synchronize(b_out.handle);
                SweetShaderBufferBinding tg_binds[2] = {
                    { .handle = b_in.handle,  .index = 0u, .offset = 0u, .bytes = 64u * 4u },
                    { .handle = b_out.handle, .index = 1u, .offset = 0u, .bytes = 80u * 4u },
                };
                uint32_t prev_spy = spy_c;
                if (sweet_metal_rt_compute_dispatch_groups(&ops, &ctr, tg_cp, m6_spy_gles_compute, &spy_c,
                        tg_binds, 2u, grp4, lsz16, &seq) == 0 && spy_c == prev_spy) {
                    (void)sweetgl_metal_buffer_synchronize(b_out.handle);
                    uint32_t ok = (setlen_ok && cap_ok) ? 1u : 0u;
                    for (uint32_t g = 0u; g < 4u; ++g) {
                        for (uint32_t t = 0u; t < 16u; ++t) {
                            uint32_t gid = g * 16u + t;
                            uint32_t exp_val = (100u + g * 16u + (15u - t)) * 1000u + (100u + g * 16u + ((t + 1u) & 15u));
                            if (wo[gid] != exp_val) ok = 0u;
                        }
                    }
                    for (uint32_t i = 64u; i < 80u; ++i) if (wo[i] != 0xCAFE1000u + i) ok = 0u;
                    c_ok += ok;
                }
            }
            if (b_out.handle) (void)sweetgl_metal_buffer_release(b_out.handle);
            if (b_in.handle) (void)sweetgl_metal_buffer_release(b_in.handle);
            sweetgl_metal_air_compute_destroy(tg_cp);
        }
    }
    /* Compute 6 (M10-r2): Native GPU-Driven Indirect Compute Dispatch */
    {
        const uint32_t lsz1[3]  = { 1u, 1u, 1u };
        const uint32_t grp3[3]  = { 3u, 1u, 1u };
        const uint32_t lsz16[3] = { 16u, 1u, 1u };
        SweetMetalGalliumComputePipeline *cp1 = NULL;
        SweetMetalGalliumComputePipeline *cp2 = NULL;
        if (sweet_metal_rt_compute_prepare(&ops, &ctr, NULL,
                k_m10_r2_indirect_cs_bc, sizeof(k_m10_r2_indirect_cs_bc),
                "m10_r2_write_indirect_args", lsz1, NULL, 0u, &cp1, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && cp1 &&
            sweet_metal_rt_compute_prepare(&ops, &ctr, NULL,
                k_m10_r2_indirect_cs_bc, sizeof(k_m10_r2_indirect_cs_bc),
                "m10_r2_indirect_compute", lsz16, NULL, 0u, &cp2, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && cp2) {
            SweetMetalBacking b_cfg, b_args, b_in, b_out;
            memset(&b_cfg, 0, sizeof(b_cfg));
            memset(&b_args, 0, sizeof(b_args));
            memset(&b_in, 0, sizeof(b_in));
            memset(&b_out, 0, sizeof(b_out));
            if (sweetgl_metal_buffer_allocate(16u, &b_cfg) == 0 && b_cfg.contents && b_cfg.handle &&
                sweetgl_metal_buffer_allocate(64u, &b_args) == 0 && b_args.contents && b_args.handle &&
                sweetgl_metal_buffer_allocate(80u * 4u, &b_in) == 0 && b_in.contents && b_in.handle &&
                sweetgl_metal_buffer_allocate(80u * 4u, &b_out) == 0 && b_out.contents && b_out.handle) {
                uint32_t *wc = (uint32_t *)b_cfg.contents;
                uint32_t *wa = (uint32_t *)b_args.contents;
                uint32_t *wi = (uint32_t *)b_in.contents;
                uint32_t *wo = (uint32_t *)b_out.contents;
                wc[0] = 4u; wc[1] = 1u; wc[2] = 1u; wc[3] = 0u;
                memset(wa, 0, 64u);
                for (uint32_t i = 0u; i < 64u; ++i) { wi[i] = 10u + i; wo[i] = 0u; }
                for (uint32_t i = 64u; i < 80u; ++i) { wi[i] = 0u; wo[i] = 0xDEAD2000u + i; }
                (void)sweetgl_metal_buffer_synchronize(b_cfg.handle);
                (void)sweetgl_metal_buffer_synchronize(b_args.handle);
                (void)sweetgl_metal_buffer_synchronize(b_in.handle);
                (void)sweetgl_metal_buffer_synchronize(b_out.handle);
                SweetShaderBufferBinding b1[2] = {
                    { .handle = b_cfg.handle,  .index = 0u, .offset = 0u, .bytes = 16u },
                    { .handle = b_args.handle, .index = 1u, .offset = 0u, .bytes = 64u },
                };
                SweetShaderBufferBinding b2[2] = {
                    { .handle = b_in.handle,  .index = 0u, .offset = 0u, .bytes = 80u * 4u },
                    { .handle = b_out.handle, .index = 1u, .offset = 0u, .bytes = 80u * 4u },
                };
                SweetShaderBufferBinding ind_bind = { .handle = b_args.handle, .index = 0u, .offset = 0u, .bytes = 64u };
                uint32_t prev_spy = spy_c;
                if (sweet_metal_rt_compute_dispatch_groups(&ops, NULL, cp1, m6_spy_gles_compute, &spy_c,
                        b1, 2u, grp3, lsz1, &seq) == 0 && spy_c == prev_spy &&
                    sweet_metal_rt_compute_dispatch_indirect(&ops, &ctr, cp2, b2, 2u, &ind_bind, 16u, &seq) == 0) {
                    (void)sweetgl_metal_buffer_synchronize(b_out.handle);
                    int neg_ok = (sweet_metal_rt_compute_dispatch_indirect(&ops, NULL, cp2, b2, 2u, &ind_bind, 2u, &seq) == SWEET_MG_ERR_INVALID_ARG &&
                                  sweet_metal_rt_compute_dispatch_indirect(&ops, NULL, cp2, b2, 2u, &ind_bind, 60u, &seq) == SWEET_MG_ERR_INVALID_ARG);
                    uint32_t ok = neg_ok ? 1u : 0u;
                    for (uint32_t i = 0u; i < 64u; ++i) if (wo[i] != (10u + i) * 3u + 7u) ok = 0u;
                    for (uint32_t i = 64u; i < 80u; ++i) if (wo[i] != 0xDEAD2000u + i) ok = 0u;
                    c_ok += ok;
                }
            }
            if (b_out.handle) (void)sweetgl_metal_buffer_release(b_out.handle);
            if (b_in.handle) (void)sweetgl_metal_buffer_release(b_in.handle);
            if (b_args.handle) (void)sweetgl_metal_buffer_release(b_args.handle);
            if (b_cfg.handle) (void)sweetgl_metal_buffer_release(b_cfg.handle);
        }
        if (cp2) sweetgl_metal_air_compute_destroy(cp2);
        if (cp1) sweetgl_metal_air_compute_destroy(cp1);
    }

    /* 2. FS buffer index normalization self-check (K+8 -> K | FRAGMENT_BIT) */
    {
        SweetShaderBufferBinding in_b[3] = {
            { .handle = 1u, .index = 0u, .offset = 0u, .bytes = 16u },
            { .handle = 2u, .index = 8u, .offset = 0u, .bytes = 16u },
            { .handle = 3u, .index = 10u, .offset = 0u, .bytes = 16u },
        };
        SweetShaderBufferBinding out_b[3];
        memset(out_b, 0, sizeof(out_b));
        sweet_metal_rt_normalize_gallium_buffers(in_b, 3u, out_b);
        if (out_b[0].index == 0u &&
            out_b[1].index == (0u | SWEET_MG_STAGE_FRAGMENT_BIT) &&
            out_b[2].index == (2u | SWEET_MG_STAGE_FRAGMENT_BIT)) {
            fsn = 1u;
        }
    }

    /* 3. Render vertical slice (M6-r2): Base + Cull + Blend + Depth32Float native Gallium (rg=4, r_px=9/9) */
    SweetRenderPipelineConfig cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.color_mask = 1u;
    cfg.format = 70u;
    cfg.write_mask = 0xFu;

    struct pipe_context *io_ctx = screen->context_create(screen, NULL, 0u);
    struct pipe_resource rt_t;
    memset(&rt_t, 0, sizeof(rt_t));
    rt_t.target = PIPE_TEXTURE_2D;
    rt_t.format = PIPE_FORMAT_R8G8B8A8_UNORM;
    rt_t.width0 = SWEET_M5_R3_GFX_WIDTH;
    rt_t.height0 = SWEET_M5_R3_GFX_HEIGHT;
    rt_t.depth0 = 1u;
    rt_t.array_size = 1u;
    rt_t.usage = PIPE_USAGE_DEFAULT;
    rt_t.bind = PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW;
    struct pipe_resource *rt_tex = io_ctx ? screen->resource_create(screen, &rt_t) : NULL;

    struct pipe_resource z_t;
    memset(&z_t, 0, sizeof(z_t));
    z_t.target = PIPE_TEXTURE_2D;
    z_t.format = PIPE_FORMAT_Z32_FLOAT;
    z_t.width0 = SWEET_M5_R3_GFX_WIDTH;
    z_t.height0 = SWEET_M5_R3_GFX_HEIGHT;
    z_t.depth0 = 1u;
    z_t.array_size = 1u;
    z_t.usage = PIPE_USAGE_DEFAULT;
    z_t.bind = PIPE_BIND_DEPTH_STENCIL;
    struct pipe_resource *z_tex = (io_ctx && rt_tex) ? screen->resource_create(screen, &z_t) : NULL;

    static const float k_verts[24] = {
        -1.0f, -1.0f, 0.0f, 1.0f,  0.125f, 0.125f,  0.75f, 1.0f,
         3.0f, -1.0f, 0.0f, 1.0f,  1.625f, 0.125f, -0.25f, 1.0f,
        -1.0f,  3.0f, 0.0f, 1.0f,  0.125f, 1.625f,  0.75f, 1.0f,
    };
    struct pipe_resource vb_t;
    memset(&vb_t, 0, sizeof(vb_t));
    vb_t.target = PIPE_BUFFER;
    vb_t.format = PIPE_FORMAT_R8_UNORM;
    vb_t.width0 = (uint32_t)sizeof(k_verts);
    vb_t.height0 = 1u;
    vb_t.depth0 = 1u;
    vb_t.array_size = 1u;
    vb_t.usage = PIPE_USAGE_DEFAULT;
    vb_t.bind = PIPE_BIND_SHADER_BUFFER | PIPE_BIND_CONSTANT_BUFFER | PIPE_BIND_VERTEX_BUFFER;
    struct pipe_resource *vbuf = (io_ctx && rt_tex && z_tex) ? screen->resource_create(screen, &vb_t) : NULL;
    struct pipe_resource st_t = rt_t;
    st_t.width0 = 2u; st_t.height0 = 2u; st_t.bind = PIPE_BIND_SAMPLER_VIEW;
    struct pipe_resource *tex_rgba = (io_ctx && vbuf) ? screen->resource_create(screen, &st_t) : NULL;
    struct pipe_resource ib_t = vb_t;
    ib_t.width0 = 16u; ib_t.bind = PIPE_BIND_INDEX_BUFFER | PIPE_BIND_SHADER_BUFFER;
    struct pipe_resource *ib16 = (io_ctx && tex_rgba) ? screen->resource_create(screen, &ib_t) : NULL;
    struct pipe_resource qvb_t = vb_t;
    qvb_t.width0 = 32u * sizeof(float);
    struct pipe_resource *qvb = (io_ctx && ib16) ? screen->resource_create(screen, &qvb_t) : NULL;
    struct pipe_resource rt_bgra_t = rt_t;
    rt_bgra_t.format = PIPE_FORMAT_B8G8R8A8_UNORM;
    struct pipe_resource *rt_bgra = (io_ctx && qvb) ? screen->resource_create(screen, &rt_bgra_t) : NULL;
    struct pipe_resource *rt1_tex = (io_ctx && rt_bgra) ? screen->resource_create(screen, &rt_t) : NULL;
    struct pipe_resource vd_t = vb_t;
    vd_t.width0 = 256u;
    struct pipe_resource *vdesc_vb = (io_ctx && rt1_tex) ? screen->resource_create(screen, &vd_t) : NULL;
    struct pipe_resource *blit_dst = (io_ctx && vdesc_vb) ? screen->resource_create(screen, &rt_t) : NULL;
    struct pipe_resource bb_t = vb_t;
    bb_t.width0 = 256u;
    struct pipe_resource *blit_buf = (io_ctx && blit_dst) ? screen->resource_create(screen, &bb_t) : NULL;
    struct pipe_resource ds_t = z_t;
    ds_t.format = PIPE_FORMAT_Z32_FLOAT_S8X24_UINT;
    struct pipe_resource *ds_tex = (io_ctx && blit_buf) ? screen->resource_create(screen, &ds_t) : NULL;
    struct pipe_resource msaa4_t = rt_t;
    msaa4_t.nr_samples = 4u;
    msaa4_t.nr_storage_samples = 4u;
    struct pipe_resource *msaa4_tex = (io_ctx && ds_tex) ? screen->resource_create(screen, &msaa4_t) : NULL;
    struct pipe_resource mip_t = rt_t;
    mip_t.width0 = 64u; mip_t.height0 = 64u; mip_t.last_level = 6u;
    mip_t.bind = PIPE_BIND_SAMPLER_VIEW | PIPE_BIND_RENDER_TARGET;
    struct pipe_resource *mip_tex = (io_ctx && msaa4_tex) ? screen->resource_create(screen, &mip_t) : NULL;
    struct pipe_resource arr_t = rt_t;
    arr_t.target = PIPE_TEXTURE_2D_ARRAY;
    arr_t.width0 = 32u; arr_t.height0 = 32u; arr_t.depth0 = 1u;
    arr_t.array_size = 4u; arr_t.last_level = 1u;
    struct pipe_resource *arr_tex = (io_ctx && mip_tex) ? screen->resource_create(screen, &arr_t) : NULL;
    struct pipe_resource cube_t = rt_t;
    cube_t.target = PIPE_TEXTURE_CUBE;
    cube_t.width0 = 32u; cube_t.height0 = 32u; cube_t.depth0 = 1u;
    cube_t.array_size = 6u; cube_t.last_level = 1u;
    struct pipe_resource *cube_tex = (io_ctx && arr_tex) ? screen->resource_create(screen, &cube_t) : NULL;
    struct pipe_resource c2d_t = rt_t;
    c2d_t.width0 = 32u; c2d_t.height0 = 32u; c2d_t.depth0 = 1u;
    c2d_t.array_size = 1u; c2d_t.last_level = 0u;
    struct pipe_resource *cube_2d = (io_ctx && cube_tex) ? screen->resource_create(screen, &c2d_t) : NULL;
    struct pipe_resource ab_t = vb_t;
    ab_t.width0 = 32u * 32u * 4u * 2u;
    ab_t.bind = PIPE_BIND_SHADER_BUFFER;
    struct pipe_resource *arr_buf = (io_ctx && cube_2d) ? screen->resource_create(screen, &ab_t) : NULL;
    struct pipe_resource f16_t = rt_t;
    f16_t.width0 = 16u; f16_t.height0 = 16u; f16_t.depth0 = 1u; f16_t.array_size = 1u; f16_t.last_level = 0u;
    f16_t.format = PIPE_FORMAT_R16G16B16A16_FLOAT;
    struct pipe_resource *rt_rgba16f = (io_ctx && arr_buf) ? screen->resource_create(screen, &f16_t) : NULL;
    f16_t.format = PIPE_FORMAT_R32_FLOAT;
    struct pipe_resource *rt_r32f = (io_ctx && rt_rgba16f) ? screen->resource_create(screen, &f16_t) : NULL;
    struct pipe_resource *rt_r32f_dst = (io_ctx && rt_r32f) ? screen->resource_create(screen, &f16_t) : NULL;
    f16_t.format = PIPE_FORMAT_R16_FLOAT;
    struct pipe_resource *rt_r16f = (io_ctx && rt_r32f_dst) ? screen->resource_create(screen, &f16_t) : NULL;
    f16_t.format = PIPE_FORMAT_R16G16_FLOAT;
    struct pipe_resource *rt_rg16f = (io_ctx && rt_r16f) ? screen->resource_create(screen, &f16_t) : NULL;
    f16_t.format = PIPE_FORMAT_R32G32B32A32_FLOAT;
    struct pipe_resource *rt_rgba32f = (io_ctx && rt_rg16f) ? screen->resource_create(screen, &f16_t) : NULL;
    struct pipe_resource ivb_t = vb_t;
    ivb_t.width0 = 1024u;
    ivb_t.bind = PIPE_BIND_SHADER_BUFFER | PIPE_BIND_INDEX_BUFFER;
    struct pipe_resource *ind_vb = (io_ctx && rt_rgba32f) ? screen->resource_create(screen, &ivb_t) : NULL;
    struct pipe_resource iib_t = ivb_t;
    iib_t.width0 = 64u;
    struct pipe_resource *ind_ib = (io_ctx && ind_vb) ? screen->resource_create(screen, &iib_t) : NULL;
    struct pipe_resource iarg_t = ivb_t;
    iarg_t.width0 = 64u;
    struct pipe_resource *ind_args = (io_ctx && ind_ib) ? screen->resource_create(screen, &iarg_t) : NULL;
    struct pipe_resource t3d_t = rt_t;
    t3d_t.target = PIPE_TEXTURE_3D;
    t3d_t.width0 = 8u; t3d_t.height0 = 8u; t3d_t.depth0 = 4u; t3d_t.array_size = 1u; t3d_t.last_level = 0u;
    struct pipe_resource *tex3d_src = (io_ctx && ind_args) ? screen->resource_create(screen, &t3d_t) : NULL;
    struct pipe_resource *tex3d_dst = (io_ctx && tex3d_src) ? screen->resource_create(screen, &t3d_t) : NULL;
    struct pipe_resource t3b_t = vb_t;
    t3b_t.width0 = 8u * 8u * 4u * 4u;
    t3b_t.bind = PIPE_BIND_SHADER_BUFFER;
    struct pipe_resource *tex3d_up = (io_ctx && tex3d_dst) ? screen->resource_create(screen, &t3b_t) : NULL;
    struct pipe_resource *tex3d_rd = (io_ctx && tex3d_up) ? screen->resource_create(screen, &t3b_t) : NULL;
    struct pipe_resource rt16_t = rt_t;
    rt16_t.width0 = 16u; rt16_t.height0 = 16u; rt16_t.depth0 = 1u; rt16_t.array_size = 1u; rt16_t.last_level = 0u;
    struct pipe_resource *rt16_rgba = (io_ctx && tex3d_rd) ? screen->resource_create(screen, &rt16_t) : NULL;
    struct pipe_resource z16_t = z_t;
    z16_t.width0 = 16u; z16_t.height0 = 16u;
    struct pipe_resource *z16_f32 = (io_ctx && rt16_rgba) ? screen->resource_create(screen, &z16_t) : NULL;
    struct pipe_resource sb_t = vb_t;
    sb_t.width0 = 128u; sb_t.bind = PIPE_BIND_SHADER_BUFFER;
    struct pipe_resource *sync_src = (io_ctx && z16_f32) ? screen->resource_create(screen, &sb_t) : NULL;
    struct pipe_resource *sync_dst = (io_ctx && sync_src) ? screen->resource_create(screen, &sb_t) : NULL;
    struct pipe_resource vis_t = vb_t;
    vis_t.width0 = 64u; vis_t.bind = PIPE_BIND_SHADER_BUFFER;
    struct pipe_resource *vis_buf = (io_ctx && sync_dst) ? screen->resource_create(screen, &vis_t) : NULL;
    struct pipe_resource m12_t = rt16_t;
    m12_t.format = PIPE_FORMAT_R10G10B10A2_UNORM;
    struct pipe_resource *t_rgb10 = (io_ctx && vis_buf) ? screen->resource_create(screen, &m12_t) : NULL;
    m12_t.format = PIPE_FORMAT_R32_UINT;
    struct pipe_resource *t_r32a = (io_ctx && t_rgb10) ? screen->resource_create(screen, &m12_t) : NULL;
    struct pipe_resource *t_r32b = (io_ctx && t_r32a) ? screen->resource_create(screen, &m12_t) : NULL;
    m12_t.format = PIPE_FORMAT_R32G32_UINT;
    struct pipe_resource *t_rg32 = (io_ctx && t_r32b) ? screen->resource_create(screen, &m12_t) : NULL;
    m12_t.format = PIPE_FORMAT_R8G8B8A8_UINT;
    struct pipe_resource *t_u8a = (io_ctx && t_rg32) ? screen->resource_create(screen, &m12_t) : NULL;
    struct pipe_resource *t_u8b = (io_ctx && t_u8a) ? screen->resource_create(screen, &m12_t) : NULL;
    struct pipe_resource m12_bt = vb_t;
    m12_bt.width0 = 16u * 16u * 8u; m12_bt.bind = PIPE_BIND_SHADER_BUFFER;
    struct pipe_resource *m12_sb = (io_ctx && t_u8b) ? screen->resource_create(screen, &m12_bt) : NULL;
    struct pipe_resource *m12_db = (io_ctx && m12_sb) ? screen->resource_create(screen, &m12_bt) : NULL;
    struct pipe_resource m12_vbt = vb_t;
    m12_vbt.width0 = 64u; m12_vbt.bind = PIPE_BIND_VERTEX_BUFFER;
    struct pipe_resource *m12_vb0 = (io_ctx && m12_db) ? screen->resource_create(screen, &m12_vbt) : NULL;
    struct pipe_resource *m12_vb1 = (io_ctx && m12_vb0) ? screen->resource_create(screen, &m12_vbt) : NULL;
    struct pipe_resource *m12_vb2 = (io_ctx && m12_vb1) ? screen->resource_create(screen, &m12_vbt) : NULL;
    struct pipe_resource m12c_t;
    memset(&m12c_t, 0, sizeof(m12c_t));
    m12c_t.target = PIPE_TEXTURE_2D; m12c_t.depth0 = 1u; m12c_t.array_size = 1u;
    m12c_t.usage = PIPE_USAGE_DEFAULT; m12c_t.bind = PIPE_BIND_SAMPLER_VIEW;
    m12c_t.width0 = 8u; m12c_t.height0 = 8u; m12c_t.format = PIPE_FORMAT_ASTC_4x4;
    struct pipe_resource *t_astc4 = (io_ctx && m12_vb2) ? screen->resource_create(screen, &m12c_t) : NULL;
    m12c_t.width0 = 16u; m12c_t.height0 = 16u; m12c_t.format = PIPE_FORMAT_ASTC_8x8;
    struct pipe_resource *t_astc8 = (io_ctx && t_astc4) ? screen->resource_create(screen, &m12c_t) : NULL;
    m12c_t.width0 = 8u; m12c_t.height0 = 8u; m12c_t.format = PIPE_FORMAT_ASTC_4x4_SRGB;
    struct pipe_resource *t_astc_srgb = (io_ctx && t_astc8) ? screen->resource_create(screen, &m12c_t) : NULL;
    m12c_t.width0 = 8u; m12c_t.height0 = 8u; m12c_t.format = PIPE_FORMAT_ETC2_RGB8;
    struct pipe_resource *t_etc2 = (io_ctx && t_astc_srgb) ? screen->resource_create(screen, &m12c_t) : NULL;
    m12c_t.width0 = 8u; m12c_t.height0 = 8u; m12c_t.format = PIPE_FORMAT_ETC2_RGBA8;
    struct pipe_resource *t_eac = (io_ctx && t_etc2) ? screen->resource_create(screen, &m12c_t) : NULL;
    uint32_t blit_ok = 0u;

    if (io_ctx && rt_tex && rt_bgra && rt1_tex && z_tex && ds_tex && msaa4_tex &&
        vbuf && tex_rgba && ib16 && qvb && vdesc_vb && blit_dst && blit_buf) {
        static const uint8_t k_checker_rgba[16] = {
            255u,0u,0u,255u, 0u,255u,0u,255u,
            0u,0u,255u,255u, 255u,255u,255u,255u,
        };
        {
            struct pipe_transfer *txf = NULL;
            uint8_t *tmap = (uint8_t *)pipe_texture_map(io_ctx, tex_rgba, 0u, 0u, PIPE_MAP_WRITE, 0u, 0u, 2u, 2u, &txf);
            if (tmap && txf) {
                memcpy(tmap, k_checker_rgba, 8u);
                memcpy(tmap + txf->stride, k_checker_rgba + 8u, 8u);
                pipe_texture_unmap(io_ctx, txf);
            }
        }
        static const uint16_t k_idx16[6] = { 0u, 2u, 1u, 1u, 2u, 3u };
        pipe_buffer_write(io_ctx, ib16, 0u, (unsigned)sizeof(k_idx16), k_idx16);
        M6RtLocalHookState hst = {
            .rt_tex = rt_tex, .rt_bgra = rt_bgra, .rt1_tex = rt1_tex, .z_tex = z_tex, .ds_tex = ds_tex,
            .msaa4_tex = msaa4_tex, .vbuf = vbuf, .tex_rgba = tex_rgba, .mip_tex = mip_tex, .ib16 = ib16, .qvb = qvb, .vdesc_vb = vdesc_vb,
            .blit_dst = blit_dst, .blit_buf = blit_buf,
            .arr_tex = arr_tex, .cube_tex = cube_tex, .cube_2d = cube_2d, .arr_buf = arr_buf,
            .rt_rgba16f = rt_rgba16f, .rt_r32f = rt_r32f, .rt_r32f_dst = rt_r32f_dst,
            .rt_r16f = rt_r16f, .rt_rg16f = rt_rg16f, .rt_rgba32f = rt_rgba32f,
            .ind_vb = ind_vb, .ind_ib = ind_ib, .ind_args = ind_args,
            .tex3d_src = tex3d_src, .tex3d_dst = tex3d_dst,
            .tex3d_up = tex3d_up, .tex3d_rd = tex3d_rd,
            .rt16_rgba = rt16_rgba, .z16_f32 = z16_f32, .sync_src = sync_src, .sync_dst = sync_dst,
            .vis_buf = vis_buf,
            .t_rgb10 = t_rgb10, .t_r32a = t_r32a, .t_r32b = t_r32b,
            .t_rg32 = t_rg32, .t_u8a = t_u8a, .t_u8b = t_u8b,
            .m12_sb = m12_sb, .m12_db = m12_db, .m12_vb0 = m12_vb0, .m12_vb1 = m12_vb1, .m12_vb2 = m12_vb2
            ,.t_astc4 = t_astc4, .t_astc8 = t_astc8, .t_astc_srgb = t_astc_srgb, .t_etc2 = t_etc2, .t_eac = t_eac
        };
        SweetMetalGalliumResourceHooks lh;
        memset(&lh, 0, sizeof(lh));
        lh.import_buffer = m6_rt_import_buffer;
        lh.import_texture = m6_rt_import_texture;
        lh.release_resource = m6_rt_release_resource;
        lh.query_sequence = m6_rt_query_sequence;
        lh.user_data = &hst;
        sweetgl_metal_gallium_set_resource_hooks(&lh);

        SweetRenderPass pass;
        memset(&pass, 0, sizeof(pass));
        pass.color_mask = 1u;
        pass.target.handle = M6_RT_LOCAL_RT_HANDLE;
        pass.target.width = SWEET_M5_R3_GFX_WIDTH;
        pass.target.height = SWEET_M5_R3_GFX_HEIGHT;
        pass.target.format = 70u;
        pass.load_action = 2u;
        pass.store_action = 1u;
        pass.clear[1] = 1.0;
        pass.clear[3] = 1.0;

        SweetRenderDraw draw;
        memset(&draw, 0, sizeof(draw));
        draw.primitive = 3u;
        draw.count = 3u;
        draw.instances = 1u;
        draw.width = (double)SWEET_M5_R3_GFX_WIDTH;
        draw.height = (double)SWEET_M5_R3_GFX_HEIGHT;
        draw.znear = 0.0;
        draw.zfar = 1.0;
        draw.scissor_width = SWEET_M5_R3_GFX_WIDTH;
        draw.scissor_height = SWEET_M5_R3_GFX_HEIGHT;

        SweetShaderBufferBinding vbind = {
            .handle = M6_RT_LOCAL_VB_HANDLE, .index = 0u, .offset = 0u, .bytes = sizeof(k_verts)
        };

        /* Render 1 (Base) + Render 2 (Cull Back on CCW tri with CW winding -> stays green) */
        SweetMetalGalliumRenderPipeline *rp = NULL;
        if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_vs", NULL, 0u,
                k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_fs", NULL, 0u,
                &cfg, &rp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp) {
            pipe_buffer_write(io_ctx, vbuf, 0u, (unsigned)sizeof(k_verts), k_verts);
            if (sweet_metal_rt_render_draw(&ops, &ctr, rp, m6_spy_gles_render, &spy_r,
                    &pass, &draw, &vbind, 1u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == 0u) {
                struct pipe_transfer *xfer = NULL;
                const uint8_t *map = (const uint8_t *)pipe_texture_map(
                    io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u,
                    SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &xfer);
                if (map && xfer) {
                    static const uint32_t coords[5][2] = { {32u,32u}, {4u,4u}, {59u,4u}, {4u,59u}, {59u,59u} };
                    static const uint8_t exp[5][4] = {
                        {129u,126u,127u,255u}, {45u,210u,182u,255u}, {210u,210u,73u,255u},
                        {45u,45u,182u,255u},   {210u,45u,73u,255u},
                    };
                    for (uint32_t i = 0u; i < 5u; ++i) {
                        const uint8_t *px = map + (size_t)coords[i][1] * xfer->stride + (size_t)coords[i][0] * 4u;
                        uint32_t ok = 1u;
                        for (uint32_t c = 0u; c < 4u; ++c) {
                            uint8_t d = (px[c] >= exp[i][c]) ? (uint8_t)(px[c] - exp[i][c]) : (uint8_t)(exp[i][c] - px[c]);
                            if (d > SWEET_M5_R3_GFX_TOLERANCE) ok = 0u;
                        }
                        r_px += ok;
                    }
                    pipe_texture_unmap(io_ctx, xfer);
                }
            }
            SweetRenderDraw draw_cull = draw;
            draw_cull.cull = 2u;
            draw_cull.winding = 0u;
            uint32_t prev_spy = spy_r;
            if (sweet_metal_rt_render_draw(&ops, &ctr, rp, m6_spy_gles_render, &spy_r,
                    &pass, &draw_cull, &vbind, 1u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                struct pipe_transfer *xfer = NULL;
                const uint8_t *map = (const uint8_t *)pipe_texture_map(
                    io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u,
                    SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &xfer);
                if (map && xfer) {
                    const uint8_t *px = map + 32u * xfer->stride + 32u * 4u;
                    if (px[0] <= SWEET_M5_R3_GFX_TOLERANCE && px[1] >= 253u && px[2] <= SWEET_M5_R3_GFX_TOLERANCE) r_px++;
                    pipe_texture_unmap(io_ctx, xfer);
                }
            } else {
                fb_cull++;
            }
            sweetgl_metal_air_render_destroy(rp);
        }

        /* Render 3 (Alpha Blend: Red bg + 50% Blue fg -> (128,0,128,191)) */
        {
            SweetRenderPipelineConfig cfg_blend = cfg;
            cfg_blend.blend_enabled = 1u;
            cfg_blend.source_rgb = 4u;
            cfg_blend.destination_rgb = 5u;
            cfg_blend.operation_rgb = 0u;
            cfg_blend.source_alpha = 4u;
            cfg_blend.destination_alpha = 5u;
            cfg_blend.operation_alpha = 0u;
            SweetMetalGalliumRenderPipeline *bp = NULL;
            if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_vs", NULL, 0u,
                    k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_fs", NULL, 0u,
                    &cfg_blend, &bp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && bp) {
                static const float k_blend_verts[24] = {
                    -1.0f, -1.0f, 0.0f, 1.0f,  0.0f, 0.0f, 1.0f, 0.5f,
                     3.0f, -1.0f, 0.0f, 1.0f,  0.0f, 0.0f, 1.0f, 0.5f,
                    -1.0f,  3.0f, 0.0f, 1.0f,  0.0f, 0.0f, 1.0f, 0.5f,
                };
                pipe_buffer_write(io_ctx, vbuf, 0u, (unsigned)sizeof(k_blend_verts), k_blend_verts);
                SweetRenderPass pb = pass;
                pb.clear[0] = 1.0; pb.clear[1] = 0.0; pb.clear[2] = 0.0; pb.clear[3] = 1.0;
                uint32_t prev_spy = spy_r;
                if (sweet_metal_rt_render_draw(&ops, &ctr, bp, m6_spy_gles_render, &spy_r,
                        &pb, &draw, &vbind, 1u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *xfer = NULL;
                    const uint8_t *map = (const uint8_t *)pipe_texture_map(
                        io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u,
                        SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &xfer);
                    if (map && xfer) {
                        const uint8_t *px = map + 32u * xfer->stride + 32u * 4u;
                        uint8_t dr = (px[0] >= 128u) ? (uint8_t)(px[0] - 128u) : (uint8_t)(128u - px[0]);
                        uint8_t db = (px[2] >= 128u) ? (uint8_t)(px[2] - 128u) : (uint8_t)(128u - px[2]);
                        uint8_t da = (px[3] >= 191u) ? (uint8_t)(px[3] - 191u) : (uint8_t)(191u - px[3]);
                        if (dr <= SWEET_M5_R3_GFX_TOLERANCE && px[1] <= SWEET_M5_R3_GFX_TOLERANCE &&
                            db <= SWEET_M5_R3_GFX_TOLERANCE && da <= SWEET_M5_R3_GFX_TOLERANCE) r_px++;
                        pipe_texture_unmap(io_ctx, xfer);
                    }
                } else {
                    fb_blend++;
                }
                sweetgl_metal_air_render_destroy(bp);
            } else {
                fb_blend++;
            }
        }

        /* Render 4 (Depth32Float Z-ramp: clearDepth=0.5, Less -> left z=0.25 blue, right z=0.75 keeps red clear) */
        {
            SweetMetalGalliumRenderPipeline *zp = NULL;
            if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 252u, 0u,
                    k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_vs", NULL, 0u,
                    k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_fs", NULL, 0u,
                    &cfg, &zp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && zp) {
                static const float k_zramp[24] = {
                    -1.0f, -1.0f, 0.0f, 1.0f,  0.0f, 0.0f, 1.0f, 1.0f,
                     3.0f, -1.0f, 2.0f, 1.0f,  0.0f, 0.0f, 1.0f, 1.0f,
                    -1.0f,  3.0f, 0.0f, 1.0f,  0.0f, 0.0f, 1.0f, 1.0f,
                };
                pipe_buffer_write(io_ctx, vbuf, 0u, (unsigned)sizeof(k_zramp), k_zramp);
                SweetRenderPass pz = pass;
                pz.clear[0] = 1.0; pz.clear[1] = 0.0; pz.clear[2] = 0.0; pz.clear[3] = 1.0;
                SweetRenderDepthPass zpass;
                memset(&zpass, 0, sizeof(zpass));
                zpass.target.handle = M6_RT_LOCAL_Z_HANDLE;
                zpass.target.width = SWEET_M5_R3_GFX_WIDTH;
                zpass.target.height = SWEET_M5_R3_GFX_HEIGHT;
                zpass.target.format = 252u;
                zpass.load_action = 2u;
                zpass.store_action = 1u;
                zpass.clear_depth = 0.5;
                zpass.state = sweet_depth_stencil_default();
                zpass.state.compare = 1u;
                zpass.state.write = 1u;
                uint32_t prev_spy = spy_r;
                if (sweet_metal_rt_render_draw_depth(&ops, &ctr, zp, m6_spy_gles_render, &spy_r,
                        &pz, &zpass, &draw, &vbind, 1u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *xfer = NULL;
                    const uint8_t *map = (const uint8_t *)pipe_texture_map(
                        io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u,
                        SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &xfer);
                    if (map && xfer) {
                        const uint8_t *pl = map + 32u * xfer->stride + 16u * 4u;
                        const uint8_t *pr = map + 32u * xfer->stride + 48u * 4u;
                        if (pl[0] <= SWEET_M5_R3_GFX_TOLERANCE && pl[1] <= SWEET_M5_R3_GFX_TOLERANCE && pl[2] >= 253u) r_px++;
                        if (pr[0] >= 253u && pr[1] <= SWEET_M5_R3_GFX_TOLERANCE && pr[2] <= SWEET_M5_R3_GFX_TOLERANCE) r_px++;
                        pipe_texture_unmap(io_ctx, xfer);
                    }
                } else {
                    fb_depth++;
                }
                sweetgl_metal_air_render_destroy(zp);
            } else {
                fb_depth++;
            }
        }
        /* Render 5 (M6-r3 Textured Quad: 2x2 RGBA checkerboard, Nearest/ClampToEdge -> 5/5 px) */
        {
            SweetMetalGalliumRenderPipeline *tp = NULL;
            if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_tex_vs", NULL, 0u,
                    k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_tex_fs", NULL, 0u,
                    &cfg, &tp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && tp) {
                static const float k_tex_quad[32] = {
                    -1.0f,  1.0f, 0.0f, 1.0f,  0.0f, 0.0f, 0.0f, 0.0f,
                     1.0f,  1.0f, 0.0f, 1.0f,  1.0f, 0.0f, 0.0f, 0.0f,
                    -1.0f, -1.0f, 0.0f, 1.0f,  0.0f, 1.0f, 0.0f, 0.0f,
                     1.0f, -1.0f, 0.0f, 1.0f,  1.0f, 1.0f, 0.0f, 0.0f,
                };
                pipe_buffer_write(io_ctx, qvb, 0u, (unsigned)sizeof(k_tex_quad), k_tex_quad);
                SweetShaderBufferBinding qvbind = { .handle = M6_RT_LOCAL_QVB_HANDLE, .index = 0u, .offset = 0u, .bytes = sizeof(k_tex_quad) };
                SweetRenderIndexedDraw idx16 = { .index_buffer_handle = M6_RT_LOCAL_IB_HANDLE, .index_type = 0u, .index_buffer_offset = 0u, .index_count = 6u, .base_vertex = 0, .base_instance = 0u };
                SweetShaderTextureBinding tb;
                memset(&tb, 0, sizeof(tb));
                tb.handle = M6_RT_LOCAL_TEX_HANDLE; tb.index = 0u; tb.stage = 2u; tb.width = 2u; tb.height = 2u; tb.format = 70u;
                SweetShaderSamplerBinding sb;
                memset(&sb, 0, sizeof(sb));
                sb.index = 0u; sb.stage = 2u; sb.normalized = 1u; sb.maximum_lod = 1000.0f;
                SweetRenderPass pt = pass;
                pt.clear[0] = 0.0; pt.clear[1] = 0.0; pt.clear[2] = 0.0; pt.clear[3] = 1.0;
                uint32_t prev_spy = spy_r;
                if (sweet_metal_rt_render_draw_ex(&ops, &ctr, tp, m6_spy_gles_render, &spy_r,
                        &pt, NULL, &draw, &idx16, &qvbind, 1u, NULL, 0u, &tb, 1u, &sb, 1u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *xfer = NULL;
                    const uint8_t *map = (const uint8_t *)pipe_texture_map(
                        io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u,
                        SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &xfer);
                    if (map && xfer) {
                        static const uint32_t tc[5][2] = { {8u,8u}, {55u,8u}, {8u,55u}, {55u,55u}, {32u,32u} };
                        static const uint8_t te[5][4] = {
                            {255u,0u,0u,255u}, {0u,255u,0u,255u}, {0u,0u,255u,255u},
                            {255u,255u,255u,255u}, {255u,255u,255u,255u},
                        };
                        for (uint32_t i = 0u; i < 5u; ++i) {
                            const uint8_t *px = map + (size_t)tc[i][1] * xfer->stride + (size_t)tc[i][0] * 4u;
                            uint32_t ok = 1u;
                            for (uint32_t c = 0u; c < 4u; ++c) {
                                uint8_t d = (px[c] >= te[i][c]) ? (uint8_t)(px[c] - te[i][c]) : (uint8_t)(te[i][c] - px[c]);
                                if (d > SWEET_M5_R3_GFX_TOLERANCE) ok = 0u;
                            }
                            r_px += ok;
                        }
                        pipe_texture_unmap(io_ctx, xfer);
                    }
                }
                sweetgl_metal_air_render_destroy(tp);
            }
        }
        /* Render 6 (M6-r3 Indexed UInt16 Quad + setFragmentBytes modulation -> 2/2 px) */
        {
            SweetMetalGalliumRenderPipeline *mp = NULL;
            if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_mod_vs", NULL, 0u,
                    k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_mod_fs", NULL, 0u,
                    &cfg, &mp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && mp) {
                static const float k_mod_quad[32] = {
                    -1.0f,  1.0f, 0.0f, 1.0f,  1.0f, 0.5f, 0.25f, 1.0f,
                     1.0f,  1.0f, 0.0f, 1.0f,  1.0f, 0.5f, 0.25f, 1.0f,
                    -1.0f, -1.0f, 0.0f, 1.0f,  1.0f, 0.5f, 0.25f, 1.0f,
                     1.0f, -1.0f, 0.0f, 1.0f,  1.0f, 0.5f, 0.25f, 1.0f,
                };
                pipe_buffer_write(io_ctx, qvb, 0u, (unsigned)sizeof(k_mod_quad), k_mod_quad);
                SweetShaderBufferBinding qvbind = { .handle = M6_RT_LOCAL_QVB_HANDLE, .index = 0u, .offset = 0u, .bytes = sizeof(k_mod_quad) };
                SweetRenderIndexedDraw idx16 = { .index_buffer_handle = M6_RT_LOCAL_IB_HANDLE, .index_type = 0u, .index_buffer_offset = 0u, .index_count = 6u, .base_vertex = 0, .base_instance = 0u };
                static const float k_fs_mod[4] = { 0.5f, 1.0f, 1.0f, 1.0f };
                SweetMetalInlineBytes fbytes = { .index = 0u | SWEET_MG_STAGE_FRAGMENT_BIT, .length = (uint32_t)sizeof(k_fs_mod), .data = k_fs_mod };
                SweetRenderPass pm = pass;
                pm.clear[0] = 0.0; pm.clear[1] = 0.0; pm.clear[2] = 0.0; pm.clear[3] = 1.0;
                uint32_t prev_spy = spy_r;
                if (sweet_metal_rt_render_draw_ex(&ops, &ctr, mp, m6_spy_gles_render, &spy_r,
                        &pm, NULL, &draw, &idx16, &qvbind, 1u, &fbytes, 1u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *xfer = NULL;
                    const uint8_t *map = (const uint8_t *)pipe_texture_map(
                        io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u,
                        SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &xfer);
                    if (map && xfer) {
                        static const uint32_t mc[2][2] = { {16u,16u}, {48u,48u} };
                        static const uint8_t me[4] = { 128u, 128u, 64u, 255u };
                        for (uint32_t i = 0u; i < 2u; ++i) {
                            const uint8_t *px = map + (size_t)mc[i][1] * xfer->stride + (size_t)mc[i][0] * 4u;
                            uint32_t ok = 1u;
                            for (uint32_t c = 0u; c < 4u; ++c) {
                                uint8_t d = (px[c] >= me[c]) ? (uint8_t)(px[c] - me[c]) : (uint8_t)(me[c] - px[c]);
                                if (d > SWEET_M5_R3_GFX_TOLERANCE) ok = 0u;
                            }
                            r_px += ok;
                        }
                        pipe_texture_unmap(io_ctx, xfer);
                    }
                }
                sweetgl_metal_air_render_destroy(mp);
            }
        }
        /* Render 7 (M7-r1 BGRA8Unorm RT: pure red -> [B=0,G=0,R=255,A=255], 2/2 px) */
        {
            SweetRenderPipelineConfig cfg_bgra = cfg;
            cfg_bgra.format = 80u;
            SweetMetalGalliumRenderPipeline *bp = NULL;
            if (sweet_metal_rt_render_prepare_vdesc(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_vs", NULL, 0u,
                    k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_fs", NULL, 0u,
                    &cfg_bgra, NULL, &bp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && bp) {
                static const float k_red_tri[24] = {
                    -1.0f, -1.0f, 0.0f, 1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
                     3.0f, -1.0f, 0.0f, 1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
                    -1.0f,  3.0f, 0.0f, 1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
                };
                pipe_buffer_write(io_ctx, vbuf, 0u, (unsigned)sizeof(k_red_tri), k_red_tri);
                SweetRenderPass pb = pass;
                pb.target.handle = M6_RT_LOCAL_RT_BGRA_HANDLE;
                pb.target.format = 80u;
                pb.clear[0] = 0.0; pb.clear[1] = 0.0; pb.clear[2] = 0.0; pb.clear[3] = 1.0;
                uint32_t prev_spy = spy_r;
                if (sweet_metal_rt_render_draw_ex(&ops, &ctr, bp, m6_spy_gles_render, &spy_r,
                        &pb, NULL, &draw, NULL, &vbind, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *xfer = NULL;
                    const uint8_t *map = (const uint8_t *)pipe_texture_map(
                        io_ctx, rt_bgra, 0u, 0u, PIPE_MAP_READ, 0u, 0u,
                        SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &xfer);
                    if (map && xfer) {
                        static const uint32_t bc[2][2] = { {32u,32u}, {4u,4u} };
                        for (uint32_t i = 0u; i < 2u; ++i) {
                            const uint8_t *px = map + (size_t)bc[i][1] * xfer->stride + (size_t)bc[i][0] * 4u;
                            if (px[0] <= SWEET_M5_R3_GFX_TOLERANCE && px[1] <= SWEET_M5_R3_GFX_TOLERANCE &&
                                px[2] >= 253u && px[3] >= 253u) r_px++;
                        }
                        pipe_texture_unmap(io_ctx, xfer);
                    }
                }
                sweetgl_metal_air_render_destroy(bp);
            }
        }
        /* Render 8 (M7-r1 MTLVertexDescriptor [[stage_in]]: Float2 pos + Float4 color, 2/2 px) */
        {
            SweetMetalVertexDescriptor vd;
            memset(&vd, 0, sizeof(vd));
            vd.attribute_count = 2u;
            vd.attributes[0].attrib_index = 0u; vd.attributes[0].format = 29u; vd.attributes[0].offset = 0u; vd.attributes[0].buffer_index = 0u;
            vd.attributes[1].attrib_index = 1u; vd.attributes[1].format = 31u; vd.attributes[1].offset = 8u; vd.attributes[1].buffer_index = 0u;
            vd.layout_count = 1u;
            vd.layouts[0].buffer_index = 0u; vd.layouts[0].stride = 24u; vd.layouts[0].step_function = 1u; vd.layouts[0].step_rate = 1u;
            SweetMetalGalliumRenderPipeline *vp = NULL;
            if (sweet_metal_rt_render_prepare_vdesc(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m7_r1_shaders_air_bc, sizeof(k_m7_r1_shaders_air_bc), "m7_r1_stagein_vs", NULL, 0u,
                    k_m7_r1_shaders_air_bc, sizeof(k_m7_r1_shaders_air_bc), "m7_r1_stagein_fs", NULL, 0u,
                    &cfg, &vd, &vp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && vp) {
                static const float k_vd_tri[18] = {
                    -1.0f, -1.0f,  0.25f, 0.75f, 0.50f, 1.0f,
                     3.0f, -1.0f,  0.25f, 0.75f, 0.50f, 1.0f,
                    -1.0f,  3.0f,  0.25f, 0.75f, 0.50f, 1.0f,
                };
                pipe_buffer_write(io_ctx, vdesc_vb, 0u, (unsigned)sizeof(k_vd_tri), k_vd_tri);
                SweetShaderBufferBinding vdbind = { .handle = M6_RT_LOCAL_VDESC_HANDLE, .index = 0u, .offset = 0u, .bytes = sizeof(k_vd_tri) };
                SweetRenderPass pv = pass;
                pv.clear[0] = 0.0; pv.clear[1] = 0.0; pv.clear[2] = 0.0; pv.clear[3] = 1.0;
                uint32_t prev_spy = spy_r;
                if (sweet_metal_rt_render_draw_ex(&ops, &ctr, vp, m6_spy_gles_render, &spy_r,
                        &pv, NULL, &draw, NULL, &vdbind, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *xfer = NULL;
                    const uint8_t *map = (const uint8_t *)pipe_texture_map(
                        io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u,
                        SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &xfer);
                    if (map && xfer) {
                        static const uint32_t vc[2][2] = { {32u,32u}, {8u,55u} };
                        static const uint8_t ve[4] = { 64u, 191u, 128u, 255u };
                        for (uint32_t i = 0u; i < 2u; ++i) {
                            const uint8_t *px = map + (size_t)vc[i][1] * xfer->stride + (size_t)vc[i][0] * 4u;
                            uint32_t ok = 1u;
                            for (uint32_t c = 0u; c < 4u; ++c) {
                                uint8_t d = (px[c] >= ve[c]) ? (uint8_t)(px[c] - ve[c]) : (uint8_t)(ve[c] - px[c]);
                                if (d > SWEET_M5_R3_GFX_TOLERANCE) ok = 0u;
                            }
                            r_px += ok;
                        }
                        pipe_texture_unmap(io_ctx, xfer);
                    }
                }
                sweetgl_metal_air_render_destroy(vp);
            }
        }
        /* Render 9 (M7-r1 2-Target MRT: RT0=Red, RT1=Blue, 2/2 px) */
        {
            SweetRenderPipelineConfig cfg_mrt = cfg;
            cfg_mrt.color_mask = 0x3u;
            cfg_mrt.colors[0].format = 70u;
            cfg_mrt.colors[0].write_mask = 0xFu;
            SweetMetalVertexDescriptor vd;
            memset(&vd, 0, sizeof(vd));
            vd.attribute_count = 2u;
            vd.attributes[0].attrib_index = 0u; vd.attributes[0].format = 29u; vd.attributes[0].offset = 0u; vd.attributes[0].buffer_index = 0u;
            vd.attributes[1].attrib_index = 1u; vd.attributes[1].format = 31u; vd.attributes[1].offset = 8u; vd.attributes[1].buffer_index = 0u;
            vd.layout_count = 1u;
            vd.layouts[0].buffer_index = 0u; vd.layouts[0].stride = 24u; vd.layouts[0].step_function = 1u; vd.layouts[0].step_rate = 1u;
            SweetMetalGalliumRenderPipeline *mp2 = NULL;
            if (sweet_metal_rt_render_prepare_vdesc(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m7_r1_shaders_air_bc, sizeof(k_m7_r1_shaders_air_bc), "m7_r1_stagein_vs", NULL, 0u,
                    k_m7_r1_shaders_air_bc, sizeof(k_m7_r1_shaders_air_bc), "m7_r1_mrt2_fs", NULL, 0u,
                    &cfg_mrt, &vd, &mp2, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && mp2) {
                static const float k_mrt_tri[18] = {
                    -1.0f, -1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
                     3.0f, -1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
                    -1.0f,  3.0f,  1.0f, 0.0f, 0.0f, 1.0f,
                };
                pipe_buffer_write(io_ctx, vdesc_vb, 0u, (unsigned)sizeof(k_mrt_tri), k_mrt_tri);
                SweetShaderBufferBinding vdbind = { .handle = M6_RT_LOCAL_VDESC_HANDLE, .index = 0u, .offset = 0u, .bytes = sizeof(k_mrt_tri) };
                SweetRenderPass pm2 = pass;
                pm2.color_mask = 0x3u;
                pm2.clear[0] = 0.0; pm2.clear[1] = 0.0; pm2.clear[2] = 0.0; pm2.clear[3] = 1.0;
                pm2.colors[0].target.handle = M6_RT_LOCAL_RT1_HANDLE;
                pm2.colors[0].target.width = SWEET_M5_R3_GFX_WIDTH;
                pm2.colors[0].target.height = SWEET_M5_R3_GFX_HEIGHT;
                pm2.colors[0].target.format = 70u;
                pm2.colors[0].load_action = 2u;
                pm2.colors[0].store_action = 1u;
                pm2.colors[0].clear[3] = 1.0;
                uint32_t prev_spy = spy_r;
                if (sweet_metal_rt_render_draw_ex(&ops, &ctr, mp2, m6_spy_gles_render, &spy_r,
                        &pm2, NULL, &draw, NULL, &vdbind, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *x0 = NULL, *x1 = NULL;
                    const uint8_t *m0 = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &x0);
                    if (m0 && x0) {
                        const uint8_t *p0 = m0 + 32u * x0->stride + 32u * 4u;
                        if (p0[0] >= 253u && p0[1] <= SWEET_M5_R3_GFX_TOLERANCE && p0[2] <= SWEET_M5_R3_GFX_TOLERANCE) r_px++;
                        pipe_texture_unmap(io_ctx, x0);
                    }
                    const uint8_t *m1 = (const uint8_t *)pipe_texture_map(io_ctx, rt1_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &x1);
                    if (m1 && x1) {
                        const uint8_t *p1 = m1 + 32u * x1->stride + 32u * 4u;
                        if (p1[0] <= SWEET_M5_R3_GFX_TOLERANCE && p1[1] <= SWEET_M5_R3_GFX_TOLERANCE && p1[2] >= 253u) r_px++;
                        pipe_texture_unmap(io_ctx, x1);
                    }
                }
                sweetgl_metal_air_render_destroy(mp2);
            }
        }
        /* Render 10 (M7-r2 Instanced Draw: instanceCount=2, baseInstance=0 -> left RED, right GREEN, 2/2 px) */
        {
            SweetMetalGalliumRenderPipeline *ip = NULL;
            if (sweet_metal_rt_render_prepare_vdesc(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_vs", NULL, 0u,
                    k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_fs", NULL, 0u,
                    &cfg, NULL, &ip, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && ip) {
                static const float k_inst_q[64] = {
                    -1.0f,-1.0f,0.0f,1.0f, 1.0f,0.0f,0.0f,1.0f,  0.0f,-1.0f,0.0f,1.0f, 1.0f,0.0f,0.0f,1.0f,
                    -1.0f, 1.0f,0.0f,1.0f, 1.0f,0.0f,0.0f,1.0f,  0.0f, 1.0f,0.0f,1.0f, 1.0f,0.0f,0.0f,1.0f,
                     0.0f,-1.0f,0.0f,1.0f, 0.0f,1.0f,0.0f,1.0f,  1.0f,-1.0f,0.0f,1.0f, 0.0f,1.0f,0.0f,1.0f,
                     0.0f, 1.0f,0.0f,1.0f, 0.0f,1.0f,0.0f,1.0f,  1.0f, 1.0f,0.0f,1.0f, 0.0f,1.0f,0.0f,1.0f,
                };
                pipe_buffer_write(io_ctx, vdesc_vb, 0u, (unsigned)sizeof(k_inst_q), k_inst_q);
                SweetShaderBufferBinding ibind = { .handle = M6_RT_LOCAL_VDESC_HANDLE, .index = 0u, .offset = 0u, .bytes = sizeof(k_inst_q) };
                SweetRenderPass pi = pass;
                pi.clear[0] = 0.0; pi.clear[1] = 0.0; pi.clear[2] = 0.0; pi.clear[3] = 1.0;
                SweetRenderDraw di = draw;
                di.primitive = 4u; di.first = 0u; di.count = 4u; di.instances = 2u;
                uint32_t prev_spy = spy_r;
                if (sweet_metal_rt_render_draw_ex(&ops, &ctr, ip, m6_spy_gles_render, &spy_r,
                        &pi, NULL, &di, NULL, &ibind, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *xi = NULL;
                    const uint8_t *mi = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &xi);
                    if (mi && xi) {
                        const uint8_t *pl = mi + 32u * xi->stride + 16u * 4u;
                        const uint8_t *pr = mi + 32u * xi->stride + 48u * 4u;
                        if (pl[0] >= 253u && pl[1] <= SWEET_M5_R3_GFX_TOLERANCE && pl[2] <= SWEET_M5_R3_GFX_TOLERANCE) r_px++;
                        if (pr[0] <= SWEET_M5_R3_GFX_TOLERANCE && pr[1] >= 253u && pr[2] <= SWEET_M5_R3_GFX_TOLERANCE) r_px++;
                        pipe_texture_unmap(io_ctx, xi);
                    }
                }
                sweetgl_metal_air_render_destroy(ip);
            }
        }
        /* M7-r2 Blit 1 (copyFromTexture) + Blit 2 (fillBuffer 64B 0x5A) */
        {
            SweetMetalBlitCopyTexture bc;
            memset(&bc, 0, sizeof(bc));
            bc.source.handle = M6_RT_LOCAL_RT_HANDLE; bc.source.width = SWEET_M5_R3_GFX_WIDTH; bc.source.height = SWEET_M5_R3_GFX_HEIGHT; bc.source.format = 70u;
            bc.destination.handle = M6_RT_LOCAL_BLIT_DST_HDL; bc.destination.width = SWEET_M5_R3_GFX_WIDTH; bc.destination.height = SWEET_M5_R3_GFX_HEIGHT; bc.destination.format = 70u;
            bc.source_x = 12u; bc.source_y = 28u; bc.width = 8u; bc.height = 8u; bc.depth = 1u;
            if (sweet_metal_rt_blit_copy_texture(&ops, &bc, &seq) == SWEET_MG_OK) {
                struct pipe_transfer *xb = NULL;
                const uint8_t *mb = (const uint8_t *)pipe_texture_map(io_ctx, blit_dst, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 8u, 8u, &xb);
                if (mb && xb) {
                    const uint8_t *px = mb + 4u * xb->stride + 4u * 4u;
                    if (px[0] >= 253u && px[1] <= SWEET_M5_R3_GFX_TOLERANCE && px[2] <= SWEET_M5_R3_GFX_TOLERANCE) blit_ok++;
                    pipe_texture_unmap(io_ctx, xb);
                }
            }
            SweetShaderBufferBinding bbind = { .handle = M6_RT_LOCAL_BLIT_BUF_HDL, .index = 0u, .offset = 0u, .bytes = 128u };
            if (sweet_metal_rt_blit_fill_buffer(&ops, &bbind, 16u, 64u, 0x5Au, &seq) == SWEET_MG_OK) {
                struct pipe_transfer *xf = NULL;
                const uint8_t *bm = (const uint8_t *)pipe_buffer_map_range(io_ctx, blit_buf, 16u, 64u, PIPE_MAP_READ, &xf);
                if (bm && xf) {
                    uint32_t ok = 1u;
                    for (uint32_t i = 0u; i < 64u; ++i) if (bm[i] != 0x5Au) ok = 0u;
                    blit_ok += ok;
                    pipe_buffer_unmap(io_ctx, xf);
                }
            }
            /* M8-r1 Blit 3 (Buffer->Texture 4x4) + Blit 4 (Texture->Buffer 4x4 readback) */
            uint8_t upload_px[64];
            for (uint32_t i = 0u; i < 16u; ++i) {
                upload_px[i * 4u + 0u] = (uint8_t)(0x10u + i * 7u);
                upload_px[i * 4u + 1u] = (uint8_t)(0x80u - i * 3u);
                upload_px[i * 4u + 2u] = (uint8_t)(0x20u + i * 5u);
                upload_px[i * 4u + 3u] = 255u;
            }
            pipe_buffer_write(io_ctx, blit_buf, 0u, 64u, upload_px);
            SweetMetalBlitBufferTexture bt;
            memset(&bt, 0, sizeof(bt));
            bt.buffer.handle = M6_RT_LOCAL_BLIT_BUF_HDL; bt.buffer.bytes = 256u;
            bt.texture.handle = M6_RT_LOCAL_BLIT_DST_HDL; bt.texture.width = SWEET_M5_R3_GFX_WIDTH; bt.texture.height = SWEET_M5_R3_GFX_HEIGHT; bt.texture.format = 70u;
            bt.buffer_offset = 0u; bt.bytes_per_row = 16u; bt.bytes_per_image = 64u;
            bt.texture_x = 16u; bt.texture_y = 16u; bt.width = 4u; bt.height = 4u; bt.depth = 1u;
            if (sweet_metal_rt_blit_copy_buffer_to_texture(&ops, &bt, &seq) == SWEET_MG_OK) {
                blit_ok++;
                bt.buffer_offset = 128u;
                if (sweet_metal_rt_blit_copy_texture_to_buffer(&ops, &bt, &seq) == SWEET_MG_OK) {
                    struct pipe_transfer *xr = NULL;
                    const uint8_t *rm = (const uint8_t *)pipe_buffer_map_range(io_ctx, blit_buf, 128u, 64u, PIPE_MAP_READ, &xr);
                    if (rm && xr) {
                        if (memcmp(rm, upload_px, 64u) == 0) blit_ok++;
                        pipe_buffer_unmap(io_ctx, xr);
                    }
                }
            }
        }
        /* Render 11 (M8-r1 Combined Depth32Float_Stencil8: write stencil=1 on left half, mask fullscreen red -> 2/2 px) */
        {
            SweetMetalGalliumRenderPipeline *dsp = NULL;
            if (sweet_metal_rt_render_prepare_vdesc(&ops, &ctr, NULL, 1u, 260u, 260u,
                    k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_vs", NULL, 0u,
                    k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_fs", NULL, 0u,
                    &cfg, NULL, &dsp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && dsp) {
                SweetRenderPass pds = pass;
                pds.clear[0] = 0.0; pds.clear[1] = 0.0; pds.clear[2] = 0.0; pds.clear[3] = 1.0;
                SweetRenderDepthPass zds;
                memset(&zds, 0, sizeof(zds));
                zds.target.handle = M6_RT_LOCAL_DS_HANDLE; zds.target.width = SWEET_M5_R3_GFX_WIDTH; zds.target.height = SWEET_M5_R3_GFX_HEIGHT; zds.target.format = 260u;
                zds.load_action = 2u; zds.store_action = 1u; zds.clear_depth = 1.0;
                zds.state = sweet_depth_stencil_default(); zds.state.compare = 3u; zds.state.write = 1u;
                zds.state.front_reference = 1u; zds.state.back_reference = 1u;
                zds.state.front.enabled = 1u; zds.state.front.compare = 7u; zds.state.front.pass = 2u; zds.state.front.read_mask = 0xFFu; zds.state.front.write_mask = 0xFFu;
                zds.state.back = zds.state.front;
                SweetRenderStencilPass sds;
                memset(&sds, 0, sizeof(sds));
                sds.target = zds.target; sds.load_action = 2u; sds.store_action = 1u; sds.clear_stencil = 0u; sds.state = zds.state;
                SweetRenderDraw d1 = draw;
                d1.winding = 1u;
                d1.scissor_x = 0u; d1.scissor_y = 0u; d1.scissor_width = SWEET_M5_R3_GFX_WIDTH / 2u; d1.scissor_height = SWEET_M5_R3_GFX_HEIGHT;
                pipe_buffer_write(io_ctx, vbuf, 0u, (unsigned)sizeof(k_verts), k_verts);
                uint32_t prev_spy = spy_r;
                if (sweet_metal_rt_render_draw_ds(&ops, &ctr, dsp, m6_spy_gles_render, &spy_r,
                        &pds, &zds, &sds, &d1, NULL, &vbind, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                    pds.load_action = 1u; zds.load_action = 1u; sds.load_action = 1u;
                    zds.state.front.compare = 2u; zds.state.front.pass = 0u; zds.state.front.write_mask = 0u;
                    zds.state.back = zds.state.front;
                    sds.state = zds.state;
                    SweetRenderDraw d2 = draw;
                    d2.winding = 1u;
                    if (sweet_metal_rt_render_draw_ds(&ops, &ctr, dsp, m6_spy_gles_render, &spy_r,
                            &pds, &zds, &sds, &d2, NULL, &vbind, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                        struct pipe_transfer *xds = NULL;
                        const uint8_t *mds = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &xds);
                        if (mds && xds) {
                            const uint8_t *pl = mds + 32u * xds->stride + 16u * 4u;
                            const uint8_t *pr = mds + 32u * xds->stride + 48u * 4u;
                            if (pl[0] > 30u || pl[1] > 30u || pl[2] > 30u) r_px++;
                            if (pr[0] <= SWEET_M5_R3_GFX_TOLERANCE && pr[1] <= SWEET_M5_R3_GFX_TOLERANCE && pr[2] <= SWEET_M5_R3_GFX_TOLERANCE) r_px++;
                            pipe_texture_unmap(io_ctx, xds);
                        }
                    }
                }
                sweetgl_metal_air_render_destroy(dsp);
            }
        }
        /* Render 12 (M8-r2 Native 4x MSAA + Resolve to 1x rt_tex -> center_rgba match, msaa:0!) */
        {
            SweetMetalGalliumRenderPipeline *mp = NULL;
            if (sweet_metal_rt_render_prepare_vdesc(&ops, &ctr, NULL, 4u, 0u, 0u,
                    k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_vs", NULL, 0u,
                    k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_fs", NULL, 0u,
                    &cfg, NULL, &mp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && mp) {
                SweetRenderPass pms = pass;
                pms.target.handle = M6_RT_LOCAL_MSAA4_HANDLE;
                pms.clear[0] = 0.0; pms.clear[1] = 0.0; pms.clear[2] = 0.0; pms.clear[3] = 1.0;
                SweetMetalMsaaResolve mr;
                memset(&mr, 0, sizeof(mr));
                mr.sample_count = 4u;
                mr.resolve_mask = 1u;
                mr.resolve_targets[0] = pass.target;
                pipe_buffer_write(io_ctx, vbuf, 0u, (unsigned)sizeof(k_verts), k_verts);
                uint32_t prev_spy = spy_r;
                if (sweet_metal_rt_render_draw_msaa(&ops, &ctr, mp, m6_spy_gles_render, &spy_r,
                        &pms, NULL, NULL, &mr, &draw, NULL, &vbind, 1u,
                        NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *xms = NULL;
                    const uint8_t *mms = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &xms);
                    if (mms && xms) {
                        const uint8_t *pc = mms + 32u * xms->stride + 32u * 4u;
                        if (pc[0] >= 120u && pc[0] <= 138u && pc[1] >= 118u && pc[1] <= 136u && pc[2] >= 118u && pc[2] <= 136u && pc[3] >= 253u) r_px++;
                        pipe_texture_unmap(io_ctx, xms);
                    }
                }
                sweetgl_metal_air_render_destroy(mp);
            } else {
                fb_msaa++;
            }
        }
        /* Render 13 (M9-r1): Real MTLB container Graphics VS+FS (position + color -> (64,128,191,255), air:0!) */
        {
            SweetMetalGalliumRenderPipeline *air_rp = NULL;
            if (sweet_metal_rt_render_prepare_vdesc(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m9_r1_air_mtlb, sizeof(k_m9_r1_air_mtlb), "position", NULL, 0u,
                    k_m9_r1_air_mtlb, sizeof(k_m9_r1_air_mtlb), "color", NULL, 0u,
                    &cfg, NULL, &air_rp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && air_rp) {
                static const float k_pos_tri[12] = {
                    -1.0f, -1.0f, 0.0f, 1.0f,
                     3.0f, -1.0f, 0.0f, 1.0f,
                    -1.0f,  3.0f, 0.0f, 1.0f,
                };
                pipe_buffer_write(io_ctx, vbuf, 0u, (unsigned)sizeof(k_pos_tri), k_pos_tri);
                SweetShaderBufferBinding pbind = { .handle = M6_RT_LOCAL_VB_HANDLE, .index = 0u, .offset = 0u, .bytes = sizeof(k_pos_tri) };
                SweetRenderPass pa = pass;
                pa.clear[0] = 0.0; pa.clear[1] = 0.0; pa.clear[2] = 0.0; pa.clear[3] = 1.0;
                uint32_t prev_spy = spy_r;
                if (sweet_metal_rt_render_draw(&ops, &ctr, air_rp, m6_spy_gles_render, &spy_r,
                        &pa, &draw, &pbind, 1u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *xa = NULL;
                    const uint8_t *ma = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &xa);
                    if (ma && xa) {
                        const uint8_t *pc = ma + 32u * xa->stride + 32u * 4u;
                        uint8_t dr = (pc[0] >= 64u)  ? (uint8_t)(pc[0] - 64u)  : (uint8_t)(64u - pc[0]);
                        uint8_t dg = (pc[1] >= 128u) ? (uint8_t)(pc[1] - 128u) : (uint8_t)(128u - pc[1]);
                        uint8_t db = (pc[2] >= 191u) ? (uint8_t)(pc[2] - 191u) : (uint8_t)(191u - pc[2]);
                        if (dr <= SWEET_M5_R3_GFX_TOLERANCE && dg <= SWEET_M5_R3_GFX_TOLERANCE &&
                            db <= SWEET_M5_R3_GFX_TOLERANCE && pc[3] >= 253u) r_px++;
                        pipe_texture_unmap(io_ctx, xa);
                    }
                }
                sweetgl_metal_air_render_destroy(air_rp);
            } else {
                fb_air++;
            }
        }
        /* M9-r2: Native generateMipmapsForTexture (64x64 checkerboard -> level 6 avg (128,0,128,255)) + mipmap draw */
        if (mip_tex) {
            struct pipe_transfer *mxf = NULL;
            uint8_t *mmap = (uint8_t *)pipe_texture_map(io_ctx, mip_tex, 0u, 0u, PIPE_MAP_WRITE, 0u, 0u, 64u, 64u, &mxf);
            if (mmap && mxf) {
                for (uint32_t y = 0u; y < 64u; ++y) {
                    uint8_t *row = mmap + (size_t)y * mxf->stride;
                    for (uint32_t x = 0u; x < 64u; ++x) {
                        const bool red = (((x ^ y) & 1u) == 0u);
                        row[x * 4u + 0u] = red ? 255u : 0u;
                        row[x * 4u + 1u] = 0u;
                        row[x * 4u + 2u] = red ? 0u : 255u;
                        row[x * 4u + 3u] = 255u;
                    }
                }
                pipe_texture_unmap(io_ctx, mxf);
            }
            SweetShaderTextureBinding mtb;
            memset(&mtb, 0, sizeof(mtb));
            mtb.handle = M6_RT_LOCAL_MIP_TEX_HANDLE; mtb.index = 0u; mtb.stage = 2u;
            mtb.width = 64u; mtb.height = 64u; mtb.format = 70u; mtb.mip_count = 7u;
            if (sweet_metal_rt_blit_generate_mipmaps(&ops, &mtb, &seq) == SWEET_MG_OK) {
                struct pipe_transfer *rxf = NULL;
                const uint8_t *l6 = (const uint8_t *)pipe_texture_map(io_ctx, mip_tex, 6u, 0u, PIPE_MAP_READ, 0u, 0u, 1u, 1u, &rxf);
                if (l6 && rxf) {
                    if (l6[0] >= 125u && l6[0] <= 130u && l6[1] <= 2u &&
                        l6[2] >= 125u && l6[2] <= 130u && l6[3] >= 253u) {
                        blit_ok++;
                    }
                    pipe_texture_unmap(io_ctx, rxf);
                }
                SweetMetalGalliumRenderPipeline *mp2 = NULL;
                if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                        k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_tex_vs", NULL, 0u,
                        k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_tex_fs", NULL, 0u,
                        &cfg, &mp2, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && mp2) {
                    SweetShaderBufferBinding qvbind = { .handle = M6_RT_LOCAL_QVB_HANDLE, .index = 0u, .offset = 0u, .bytes = 32u * sizeof(float) };
                    SweetRenderIndexedDraw idx16 = { .index_buffer_handle = M6_RT_LOCAL_IB_HANDLE, .index_type = 0u, .index_buffer_offset = 0u, .index_count = 6u, .base_vertex = 0, .base_instance = 0u };
                    SweetShaderSamplerBinding sb;
                    memset(&sb, 0, sizeof(sb));
                    sb.index = 0u; sb.stage = 2u; sb.min_filter = 1u; sb.mag_filter = 1u;
                    sb.mip_filter = 2u; sb.normalized = 1u; sb.minimum_lod = 6.0f; sb.maximum_lod = 6.0f;
                    SweetRenderPass pm = pass;
                    pm.clear[0] = 0.0; pm.clear[1] = 0.0; pm.clear[2] = 0.0; pm.clear[3] = 1.0;
                    uint32_t prev_spy = spy_r;
                    if (sweet_metal_rt_render_draw_ex(&ops, &ctr, mp2, m6_spy_gles_render, &spy_r,
                            &pm, NULL, &draw, &idx16, &qvbind, 1u, NULL, 0u, &mtb, 1u, &sb, 1u, &seq) == 0 && spy_r == prev_spy) {
                        struct pipe_transfer *xfer = NULL;
                        const uint8_t *pxm = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &xfer);
                        if (pxm && xfer) {
                            const uint8_t *pc = pxm + 32u * xfer->stride + 32u * 4u;
                            if (pc[0] >= 125u && pc[0] <= 130u && pc[1] <= 2u &&
                                pc[2] >= 125u && pc[2] <= 130u && pc[3] >= 253u) r_px++;
                            pipe_texture_unmap(io_ctx, xfer);
                        }
                    }
                    sweetgl_metal_air_render_destroy(mp2);
                }
            }
        }
        /* Render 15 (M10-r1): Native MTLTextureType2DArray (4-slice 32x32 + 2 mips, render + blit + genmip) */
        if (arr_tex && arr_buf) {
            uint8_t *rgba32 = (uint8_t *)malloc(32u * 32u * 4u);
            if (rgba32) {
                /* Slice 0: solid Red */
                for (uint32_t i = 0u; i < 32u * 32u; ++i) {
                    rgba32[i * 4u + 0u] = 255u; rgba32[i * 4u + 1u] = 0u;
                    rgba32[i * 4u + 2u] = 0u;   rgba32[i * 4u + 3u] = 255u;
                }
                struct pipe_box b0 = { .x = 0, .y = 0, .z = 0, .width = 32, .height = 32, .depth = 1 };
                io_ctx->texture_subdata(io_ctx, arr_tex, 0u, PIPE_MAP_WRITE, &b0, rgba32, 32u * 4u, 0u);
                io_ctx->flush(io_ctx, NULL, 0);

                SweetMetalGalliumRenderPipeline *rp30 = NULL;
                if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                        k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_vs", NULL, 0u,
                        k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_fs", NULL, 0u,
                        &cfg, &rp30, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp30) {
                    static const float k_tri30[24] = {
                         0.0f,  0.75f, 0.0f, 1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
                        -0.75f, -0.75f, 0.0f, 1.0f,  0.0f, 1.0f, 0.0f, 1.0f,
                         0.75f, -0.75f, 0.0f, 1.0f,  0.0f, 0.0f, 1.0f, 1.0f,
                    };
                    pipe_buffer_write(io_ctx, vbuf, 0u, (unsigned)sizeof(k_tri30), k_tri30);
                    SweetRenderPass p_s1;
                    memset(&p_s1, 0, sizeof(p_s1));
                    p_s1.target.handle = M6_RT_LOCAL_ARR_TEX_HANDLE;
                    p_s1.target.width = 32u; p_s1.target.height = 32u; p_s1.target.format = 70u;
                    p_s1.target.reserved = sweet_mg_pack_tex_subresource(SWEET_MG_TEX_TYPE_2D_ARRAY, 1u, 0u);
                    p_s1.load_action = 2u; p_s1.store_action = 1u; p_s1.color_mask = 1u;
                    p_s1.clear[0] = 0.0; p_s1.clear[1] = 1.0; p_s1.clear[2] = 0.0; p_s1.clear[3] = 1.0;
                    SweetRenderDraw d30 = draw;
                    d30.width = 32.0; d30.height = 32.0;
                    uint32_t prev_spy = spy_r;
                    int rc_s1 = sweet_metal_rt_render_draw(&ops, &ctr, rp30, m6_spy_gles_render, &spy_r,
                            &p_s1, &d30, &vbind, 1u, NULL, 0u, NULL, 0u, &seq);

                    /* Slice 2: Blit copyFromBuffer Blue + copyToBuffer readback */
                    for (uint32_t i = 0u; i < 32u * 32u; ++i) {
                        rgba32[i * 4u + 0u] = 0u; rgba32[i * 4u + 1u] = 0u;
                        rgba32[i * 4u + 2u] = 255u; rgba32[i * 4u + 3u] = 255u;
                    }
                    pipe_buffer_write(io_ctx, arr_buf, 0u, 32u * 32u * 4u, rgba32);
                    SweetMetalBlitBufferTexture b2t;
                    memset(&b2t, 0, sizeof(b2t));
                    b2t.buffer.handle = M6_RT_LOCAL_ARR_BUF_HDL; b2t.buffer.bytes = 32u * 32u * 4u * 2u;
                    b2t.texture.handle = M6_RT_LOCAL_ARR_TEX_HANDLE;
                    b2t.texture.width = 32u; b2t.texture.height = 32u; b2t.texture.format = 70u;
                    b2t.buffer_offset = 0u; b2t.bytes_per_row = 32u * 4u;
                    b2t.texture_slice = 2u; b2t.texture_level = 0u;
                    b2t.width = 32u; b2t.height = 32u; b2t.depth = 1u;
                    SweetMetalBlitBufferTexture t2b = b2t;
                    t2b.buffer_offset = 32u * 32u * 4u;
                    int b2t_ok = 0;
                    if (sweet_metal_rt_blit_copy_buffer_to_texture(&ops, &b2t, &seq) == SWEET_MG_OK &&
                        sweet_metal_rt_blit_copy_texture_to_buffer(&ops, &t2b, &seq) == SWEET_MG_OK) {
                        struct pipe_transfer *btx = NULL;
                        const uint8_t *rb = (const uint8_t *)pipe_buffer_map_range(io_ctx, arr_buf, 32u * 32u * 4u, 32u * 32u * 4u, PIPE_MAP_READ, &btx);
                        if (rb && btx) {
                            b2t_ok = (memcmp(rb, rgba32, 32u * 32u * 4u) == 0);
                            pipe_buffer_unmap(io_ctx, btx);
                        }
                    }
                    /* Slice 3: Blit copyFromTexture slice 0 -> slice 3 */
                    SweetMetalBlitCopyTexture cpy_s;
                    memset(&cpy_s, 0, sizeof(cpy_s));
                    cpy_s.source.handle = M6_RT_LOCAL_ARR_TEX_HANDLE;
                    cpy_s.source.width = 32u; cpy_s.source.height = 32u; cpy_s.source.format = 70u;
                    cpy_s.destination = cpy_s.source;
                    cpy_s.source_slice = 0u; cpy_s.destination_slice = 3u;
                    cpy_s.width = 32u; cpy_s.height = 32u; cpy_s.depth = 1u;
                    int cpy_ok = (sweet_metal_rt_blit_copy_texture(&ops, &cpy_s, &seq) == SWEET_MG_OK);

                    /* Generate mipmaps across all 4 slices */
                    SweetShaderTextureBinding tb_arr;
                    memset(&tb_arr, 0, sizeof(tb_arr));
                    tb_arr.handle = M6_RT_LOCAL_ARR_TEX_HANDLE;
                    tb_arr.width = 32u; tb_arr.height = 32u; tb_arr.format = 70u; tb_arr.mip_count = 2u;
                    int gm_ok = (sweet_metal_rt_blit_generate_mipmaps(&ops, &tb_arr, &seq) == SWEET_MG_OK);

                    if (rc_s1 == 0 && spy_r == prev_spy) {
                        struct pipe_transfer *tx0 = NULL, *tx1 = NULL, *tx2 = NULL, *tx3 = NULL;
                        const uint8_t *p0 = (const uint8_t *)pipe_texture_map(io_ctx, arr_tex, 0u, 0u, PIPE_MAP_READ, 16u, 16u, 1u, 1u, &tx0);
                        int s0_red = (p0 && tx0 && p0[0] >= 253u && p0[1] <= 2u && p0[2] <= 2u && p0[3] >= 253u);
                        if (tx0) pipe_texture_unmap(io_ctx, tx0);
                        const uint8_t *p1b = (const uint8_t *)pipe_texture_map(io_ctx, arr_tex, 0u, 1u, PIPE_MAP_READ, 1u, 1u, 1u, 1u, &tx1);
                        int s1_grn = (p1b && tx1 && p1b[0] <= 2u && p1b[1] >= 253u && p1b[2] <= 2u && p1b[3] >= 253u);
                        if (tx1) pipe_texture_unmap(io_ctx, tx1);
                        if (s0_red && s1_grn) r_px++;

                        const uint8_t *p1t = (const uint8_t *)pipe_texture_map(io_ctx, arr_tex, 0u, 1u, PIPE_MAP_READ, 16u, 16u, 1u, 1u, &tx2);
                        int s1_tri = (p1t && tx2 && p1t[0] > 80u && p1t[2] > 40u && p1t[1] < 150u && p1t[3] >= 253u);
                        if (tx2) pipe_texture_unmap(io_ctx, tx2);
                        const uint8_t *pm3 = (const uint8_t *)pipe_texture_map(io_ctx, arr_tex, 1u, 3u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &tx3);
                        int s3_m1 = (pm3 && tx3 && pm3[0] >= 253u && pm3[1] <= 2u && pm3[2] <= 2u && pm3[3] >= 253u);
                        if (tx3) pipe_texture_unmap(io_ctx, tx3);
                        if (s1_tri && s3_m1) r_px++;
                        if (b2t_ok && cpy_ok && gm_ok && s3_m1) blit_ok++;
                    }
                    sweetgl_metal_air_render_destroy(rp30);
                }
                free(rgba32);
            }
        }
        /* Render 16 (M10-r1): Native MTLTextureTypeCube (6-face 32x32 + 2 mips, render + blit + genmip) */
        if (cube_tex && cube_2d && arr_buf) {
            uint8_t *rgba32 = (uint8_t *)malloc(32u * 32u * 4u);
            if (rgba32) {
                SweetMetalGalliumRenderPipeline *rp31 = NULL;
                if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                        k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_vs", NULL, 0u,
                        k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_fs", NULL, 0u,
                        &cfg, &rp31, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp31) {
                    SweetRenderPass pf0;
                    memset(&pf0, 0, sizeof(pf0));
                    pf0.target.handle = M6_RT_LOCAL_CUBE_TEX_HDL;
                    pf0.target.width = 32u; pf0.target.height = 32u; pf0.target.format = 70u;
                    pf0.target.reserved = sweet_mg_pack_tex_subresource(SWEET_MG_TEX_TYPE_CUBE, 0u, 0u);
                    pf0.load_action = 2u; pf0.store_action = 1u; pf0.color_mask = 1u;
                    pf0.clear[0] = 1.0; pf0.clear[1] = 0.0; pf0.clear[2] = 0.0; pf0.clear[3] = 1.0;
                    SweetRenderDraw d31 = draw;
                    d31.width = 32.0; d31.height = 32.0;
                    d31.scissor_x = 0u; d31.scissor_y = 0u; d31.scissor_width = 1u; d31.scissor_height = 1u;
                    uint32_t prev_spy = spy_r;
                    int rc_f0 = sweet_metal_rt_render_draw(&ops, &ctr, rp31, m6_spy_gles_render, &spy_r,
                            &pf0, &d31, &vbind, 1u, NULL, 0u, NULL, 0u, &seq);

                    /* Face 4 (+Z): copyFromBuffer Cyan */
                    for (uint32_t i = 0u; i < 32u * 32u; ++i) {
                        rgba32[i * 4u + 0u] = 0u; rgba32[i * 4u + 1u] = 255u;
                        rgba32[i * 4u + 2u] = 255u; rgba32[i * 4u + 3u] = 255u;
                    }
                    pipe_buffer_write(io_ctx, arr_buf, 0u, 32u * 32u * 4u, rgba32);
                    SweetMetalBlitBufferTexture cb2t;
                    memset(&cb2t, 0, sizeof(cb2t));
                    cb2t.buffer.handle = M6_RT_LOCAL_ARR_BUF_HDL; cb2t.buffer.bytes = 32u * 32u * 4u * 2u;
                    cb2t.texture.handle = M6_RT_LOCAL_CUBE_TEX_HDL;
                    cb2t.texture.width = 32u; cb2t.texture.height = 32u; cb2t.texture.format = 70u;
                    cb2t.buffer_offset = 0u; cb2t.bytes_per_row = 32u * 4u;
                    cb2t.texture_slice = 4u; cb2t.texture_level = 0u;
                    cb2t.width = 32u; cb2t.height = 32u; cb2t.depth = 1u;
                    int rc_f4 = sweet_metal_rt_blit_copy_buffer_to_texture(&ops, &cb2t, &seq);

                    /* Face 5 (-Z): 2D staging -> copyFromTexture Magenta */
                    for (uint32_t i = 0u; i < 32u * 32u; ++i) {
                        rgba32[i * 4u + 0u] = 255u; rgba32[i * 4u + 1u] = 0u;
                        rgba32[i * 4u + 2u] = 255u; rgba32[i * 4u + 3u] = 255u;
                    }
                    struct pipe_box b2d = { .x = 0, .y = 0, .z = 0, .width = 32, .height = 32, .depth = 1 };
                    io_ctx->texture_subdata(io_ctx, cube_2d, 0u, PIPE_MAP_WRITE, &b2d, rgba32, 32u * 4u, 0u);
                    io_ctx->flush(io_ctx, NULL, 0);
                    SweetMetalBlitCopyTexture c2d_f5;
                    memset(&c2d_f5, 0, sizeof(c2d_f5));
                    c2d_f5.source.handle = M6_RT_LOCAL_CUBE_2D_HDL;
                    c2d_f5.source.width = 32u; c2d_f5.source.height = 32u; c2d_f5.source.format = 70u;
                    c2d_f5.destination.handle = M6_RT_LOCAL_CUBE_TEX_HDL;
                    c2d_f5.destination.width = 32u; c2d_f5.destination.height = 32u; c2d_f5.destination.format = 70u;
                    c2d_f5.source_slice = 0u; c2d_f5.destination_slice = 5u;
                    c2d_f5.width = 32u; c2d_f5.height = 32u; c2d_f5.depth = 1u;
                    int rc_f5 = sweet_metal_rt_blit_copy_texture(&ops, &c2d_f5, &seq);

                    /* Generate mipmaps across all 6 faces */
                    SweetShaderTextureBinding tb_cube;
                    memset(&tb_cube, 0, sizeof(tb_cube));
                    tb_cube.handle = M6_RT_LOCAL_CUBE_TEX_HDL;
                    tb_cube.width = 32u; tb_cube.height = 32u; tb_cube.format = 70u; tb_cube.mip_count = 2u;
                    int rc_cmip = sweet_metal_rt_blit_generate_mipmaps(&ops, &tb_cube, &seq);

                    if (rc_f0 == 0 && spy_r == prev_spy) {
                        struct pipe_transfer *tf0 = NULL, *tf0m = NULL, *tf4m = NULL, *tf5m = NULL;
                        const uint8_t *p0 = (const uint8_t *)pipe_texture_map(io_ctx, cube_tex, 0u, 0u, PIPE_MAP_READ, 16u, 16u, 1u, 1u, &tf0);
                        int f0_ok = (p0 && tf0 && p0[0] >= 253u && p0[1] <= 2u && p0[2] <= 2u && p0[3] >= 253u);
                        if (tf0) pipe_texture_unmap(io_ctx, tf0);
                        const uint8_t *p0m = (const uint8_t *)pipe_texture_map(io_ctx, cube_tex, 1u, 0u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &tf0m);
                        int f0m_ok = (p0m && tf0m && p0m[0] >= 253u && p0m[1] <= 2u && p0m[2] <= 2u && p0m[3] >= 253u);
                        if (tf0m) pipe_texture_unmap(io_ctx, tf0m);
                        if (f0_ok && f0m_ok) r_px++;

                        const uint8_t *p4m = (const uint8_t *)pipe_texture_map(io_ctx, cube_tex, 1u, 4u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &tf4m);
                        int f4m_ok = (p4m && tf4m && p4m[0] <= 2u && p4m[1] >= 253u && p4m[2] >= 253u && p4m[3] >= 253u);
                        if (tf4m) pipe_texture_unmap(io_ctx, tf4m);
                        const uint8_t *p5m = (const uint8_t *)pipe_texture_map(io_ctx, cube_tex, 1u, 5u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &tf5m);
                        int f5m_ok = (p5m && tf5m && p5m[0] >= 253u && p5m[1] <= 2u && p5m[2] >= 253u && p5m[3] >= 253u);
                        if (tf5m) pipe_texture_unmap(io_ctx, tf5m);
                        if (f4m_ok && f5m_ok) r_px++;
                        if (rc_f4 == SWEET_MG_OK && rc_f5 == SWEET_MG_OK && rc_cmip == SWEET_MG_OK && f4m_ok && f5m_ok) blit_ok++;
                    }
                    sweetgl_metal_air_render_destroy(rp31);
                }
                free(rgba32);
            }
        }
        /* Render 17 (M10-r2): Native HDR / Float Render Targets (RGBA16F, R32F, R16F, RG16F, RGBA32F) */
        if (rt_rgba16f && rt_r32f && rt_r32f_dst && rt_r16f && rt_rg16f && rt_rgba32f && ind_vb && arr_buf) {
            static const float k_hdr_quads[64] = {
                -1.f, -1.f, 0.f, 1.f,  2.5f, 4.25f, 0.125f, 1.0f,
                 1.f, -1.f, 0.f, 1.f,  2.5f, 4.25f, 0.125f, 1.0f,
                -1.f,  1.f, 0.f, 1.f,  2.5f, 4.25f, 0.125f, 1.0f,
                 1.f,  1.f, 0.f, 1.f,  2.5f, 4.25f, 0.125f, 1.0f,
                -1.f, -1.f, 0.f, 1.f, 12.75f, 0.0f, 0.0f, 1.0f,
                 1.f, -1.f, 0.f, 1.f, 12.75f, 0.0f, 0.0f, 1.0f,
                -1.f,  1.f, 0.f, 1.f, 12.75f, 0.0f, 0.0f, 1.0f,
                 1.f,  1.f, 0.f, 1.f, 12.75f, 0.0f, 0.0f, 1.0f,
            };
            pipe_buffer_write(io_ctx, ind_vb, 0u, (unsigned)sizeof(k_hdr_quads), k_hdr_quads);
            SweetShaderBufferBinding vb34 = { .handle = M6_RT_LOCAL_IND_VB_HDL, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(k_hdr_quads) };
            int fp16_ok = 0, fp16_t2b_ok = 0, r32f_ok = 0, r32f_blit_ok = 0, r16f_ok = 0, rg16f_ok = 0, rgba32f_ok = 0;

            /* 17A: RGBA16Float (115) */
            {
                SweetRenderPipelineConfig cfg16f;
                memset(&cfg16f, 0, sizeof(cfg16f));
                cfg16f.color_mask = 1u; cfg16f.format = 115u; cfg16f.write_mask = 0xFu;
                SweetMetalGalliumRenderPipeline *rp16f = NULL;
                if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                        k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_vs", NULL, 0u,
                        k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_fs", NULL, 0u,
                        &cfg16f, &rp16f, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp16f) {
                    SweetRenderPass p16f;
                    memset(&p16f, 0, sizeof(p16f));
                    p16f.target.handle = M6_RT_LOCAL_RGBA16F_HDL;
                    p16f.target.width = 16u; p16f.target.height = 16u; p16f.target.format = 115u;
                    p16f.load_action = 2u; p16f.store_action = 1u; p16f.color_mask = 1u;
                    p16f.clear[0] = 0.25; p16f.clear[1] = 0.5; p16f.clear[2] = 0.75; p16f.clear[3] = 1.0;
                    SweetRenderDraw d16f;
                    memset(&d16f, 0, sizeof(d16f));
                    d16f.primitive = 4u; d16f.first = 0u; d16f.count = 4u; d16f.instances = 1u;
                    d16f.width = 16.0; d16f.height = 16.0; d16f.znear = 0.0; d16f.zfar = 1.0;
                    uint32_t prev_spy = spy_r;
                    if (sweet_metal_rt_render_draw(&ops, &ctr, rp16f, m6_spy_gles_render, &spy_r,
                            &p16f, &d16f, &vb34, 1u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                        struct pipe_transfer *tx = NULL;
                        const uint16_t *px = (const uint16_t *)pipe_texture_map(io_ctx, rt_rgba16f, 0u, 0u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &tx);
                        if (px && tx) {
                            fp16_ok = (m10r2_nearf(m10r2_fp16_to_f32(px[0]), 2.5f, 0.01f) &&
                                       m10r2_nearf(m10r2_fp16_to_f32(px[1]), 4.25f, 0.01f) &&
                                       m10r2_nearf(m10r2_fp16_to_f32(px[2]), 0.125f, 0.01f) &&
                                       m10r2_nearf(m10r2_fp16_to_f32(px[3]), 1.0f, 0.01f));
                            pipe_texture_unmap(io_ctx, tx);
                        }
                        SweetMetalBlitBufferTexture t2b16;
                        memset(&t2b16, 0, sizeof(t2b16));
                        t2b16.buffer.handle = M6_RT_LOCAL_ARR_BUF_HDL; t2b16.buffer.bytes = 16u * 16u * 8u;
                        t2b16.texture.handle = M6_RT_LOCAL_RGBA16F_HDL; t2b16.texture.width = 16u; t2b16.texture.height = 16u;
                        t2b16.texture.format = 115u; t2b16.bytes_per_row = 16u * 8u;
                        t2b16.width = 16u; t2b16.height = 16u; t2b16.depth = 1u;
                        if (sweet_metal_rt_blit_copy_texture_to_buffer(&ops, &t2b16, &seq) == SWEET_MG_OK) {
                            struct pipe_transfer *btx = NULL;
                            const uint16_t *bp = (const uint16_t *)pipe_buffer_map_range(io_ctx, arr_buf, (8u * 16u + 8u) * 8u, 8u, PIPE_MAP_READ, &btx);
                            if (bp && btx) {
                                fp16_t2b_ok = (m10r2_nearf(m10r2_fp16_to_f32(bp[0]), 2.5f, 0.01f) &&
                                               m10r2_nearf(m10r2_fp16_to_f32(bp[1]), 4.25f, 0.01f) &&
                                               m10r2_nearf(m10r2_fp16_to_f32(bp[2]), 0.125f, 0.01f) &&
                                               m10r2_nearf(m10r2_fp16_to_f32(bp[3]), 1.0f, 0.01f));
                                pipe_buffer_unmap(io_ctx, btx);
                            }
                        }
                    }
                    sweetgl_metal_air_render_destroy(rp16f);
                }
            }
            /* 17B: R32Float (55) + copyTexture */
            {
                SweetRenderPipelineConfig cfg32f;
                memset(&cfg32f, 0, sizeof(cfg32f));
                cfg32f.color_mask = 1u; cfg32f.format = 55u; cfg32f.write_mask = 0xFu;
                SweetMetalGalliumRenderPipeline *rp32f = NULL;
                if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                        k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_vs", NULL, 0u,
                        k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_fs", NULL, 0u,
                        &cfg32f, &rp32f, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp32f) {
                    SweetRenderPass p32f;
                    memset(&p32f, 0, sizeof(p32f));
                    p32f.target.handle = M6_RT_LOCAL_R32F_HDL;
                    p32f.target.width = 16u; p32f.target.height = 16u; p32f.target.format = 55u;
                    p32f.load_action = 2u; p32f.store_action = 1u; p32f.color_mask = 1u;
                    p32f.clear[0] = 0.5;
                    SweetRenderDraw d32f;
                    memset(&d32f, 0, sizeof(d32f));
                    d32f.primitive = 4u; d32f.first = 0u; d32f.count = 4u; d32f.instances = 1u;
                    d32f.width = 16.0; d32f.height = 16.0; d32f.znear = 0.0; d32f.zfar = 1.0;
                    SweetRenderIndexedDraw bi1;
                    memset(&bi1, 0, sizeof(bi1));
                    bi1.base_instance = 1u;
                    if (sweet_metal_rt_render_draw_ex(&ops, NULL, rp32f, m6_spy_gles_render, &spy_r,
                            &p32f, NULL, &d32f, &bi1, &vb34, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0) {
                        struct pipe_transfer *tx = NULL;
                        const float *fp = (const float *)pipe_texture_map(io_ctx, rt_r32f, 0u, 0u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &tx);
                        if (fp && tx) { r32f_ok = m10r2_nearf(fp[0], 12.75f, 0.001f); pipe_texture_unmap(io_ctx, tx); }
                        SweetMetalBlitCopyTexture cpy32;
                        memset(&cpy32, 0, sizeof(cpy32));
                        cpy32.source.handle = M6_RT_LOCAL_R32F_HDL; cpy32.source.width = 16u; cpy32.source.height = 16u; cpy32.source.format = 55u;
                        cpy32.destination = cpy32.source; cpy32.destination.handle = M6_RT_LOCAL_R32F_DST_HDL;
                        cpy32.width = 16u; cpy32.height = 16u; cpy32.depth = 1u;
                        if (sweet_metal_rt_blit_copy_texture(&ops, &cpy32, &seq) == SWEET_MG_OK) {
                            struct pipe_transfer *dtx = NULL;
                            const float *dfp = (const float *)pipe_texture_map(io_ctx, rt_r32f_dst, 0u, 0u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &dtx);
                            if (dfp && dtx) { r32f_blit_ok = m10r2_nearf(dfp[0], 12.75f, 0.001f); pipe_texture_unmap(io_ctx, dtx); }
                        }
                    }
                    sweetgl_metal_air_render_destroy(rp32f);
                }
            }
            /* 17C: R16Float (25), RG16Float (65), RGBA32Float (125) HDR clear & readback */
            {
                static const struct { uint32_t fmt; uint32_t hdl; double c[4]; } k_hdr_clears[3] = {
                    { 25u,  M6_RT_LOCAL_R16F_HDL,    {   3.5,  0.0, 0.0,    1.0 } },
                    { 65u,  M6_RT_LOCAL_RG16F_HDL,   {  6.25,  9.5, 0.0,    1.0 } },
                    { 125u, M6_RT_LOCAL_RGBA32F_HDL, { 100.25, -3.5, 0.0625, 2.0 } },
                };
                for (int k = 0; k < 3; ++k) {
                    SweetRenderPipelineConfig cfgh;
                    memset(&cfgh, 0, sizeof(cfgh));
                    cfgh.color_mask = 1u; cfgh.format = k_hdr_clears[k].fmt; cfgh.write_mask = 0xFu;
                    SweetMetalGalliumRenderPipeline *rph = NULL;
                    if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                            k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_vs", NULL, 0u,
                            k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_fs", NULL, 0u,
                            &cfgh, &rph, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rph) {
                        SweetRenderPass ph;
                        memset(&ph, 0, sizeof(ph));
                        ph.target.handle = k_hdr_clears[k].hdl; ph.target.width = 16u; ph.target.height = 16u; ph.target.format = k_hdr_clears[k].fmt;
                        ph.load_action = 2u; ph.store_action = 1u; ph.color_mask = 1u;
                        ph.clear[0] = k_hdr_clears[k].c[0]; ph.clear[1] = k_hdr_clears[k].c[1];
                        ph.clear[2] = k_hdr_clears[k].c[2]; ph.clear[3] = k_hdr_clears[k].c[3];
                        SweetRenderDraw dh;
                        memset(&dh, 0, sizeof(dh));
                        dh.primitive = 4u; dh.first = 0u; dh.count = 4u; dh.instances = 1u;
                        dh.width = 16.0; dh.height = 16.0; dh.znear = 0.0; dh.zfar = 1.0;
                        dh.scissor_x = 0u; dh.scissor_y = 0u; dh.scissor_width = 1u; dh.scissor_height = 1u;
                        (void)sweet_metal_rt_render_draw(&ops, NULL, rph, m6_spy_gles_render, &spy_r,
                            &ph, &dh, &vb34, 1u, NULL, 0u, NULL, 0u, &seq);
                        sweetgl_metal_air_render_destroy(rph);
                    }
                }
                struct pipe_transfer *tx = NULL;
                const uint16_t *p16 = (const uint16_t *)pipe_texture_map(io_ctx, rt_r16f, 0u, 0u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &tx);
                if (p16 && tx) { r16f_ok = m10r2_nearf(m10r2_fp16_to_f32(p16[0]), 3.5f, 0.01f); pipe_texture_unmap(io_ctx, tx); }
                tx = NULL;
                const uint16_t *prg = (const uint16_t *)pipe_texture_map(io_ctx, rt_rg16f, 0u, 0u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &tx);
                if (prg && tx) {
                    rg16f_ok = (m10r2_nearf(m10r2_fp16_to_f32(prg[0]), 6.25f, 0.01f) &&
                                m10r2_nearf(m10r2_fp16_to_f32(prg[1]), 9.5f, 0.01f));
                    pipe_texture_unmap(io_ctx, tx);
                }
                tx = NULL;
                const float *p32 = (const float *)pipe_texture_map(io_ctx, rt_rgba32f, 0u, 0u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &tx);
                if (p32 && tx) {
                    rgba32f_ok = (m10r2_nearf(p32[0], 100.25f, 0.001f) && m10r2_nearf(p32[1], -3.5f, 0.001f) &&
                                  m10r2_nearf(p32[2], 0.0625f, 0.001f) && m10r2_nearf(p32[3], 2.0f, 0.001f));
                    pipe_texture_unmap(io_ctx, tx);
                }
            }
            if (fp16_ok && r16f_ok && rg16f_ok) r_px++;
            if (r32f_ok && rgba32f_ok) r_px++;
            if (fp16_t2b_ok && r32f_blit_ok) blit_ok++;
        }
        /* Render 18 (M10-r2): Native Indirect Draw (Non-Indexed 16B & Indexed 20B) */
        if (ind_vb && ind_ib && ind_args) {
            static const float k_ind_verts[128] = {
                -1.f, -1.f, 0.f, 1.f,  1.f, 0.f, 0.f, 1.f,
                 0.f, -1.f, 0.f, 1.f,  1.f, 0.f, 0.f, 1.f,
                -1.f,  1.f, 0.f, 1.f,  1.f, 0.f, 0.f, 1.f,
                 0.f,  1.f, 0.f, 1.f,  1.f, 0.f, 0.f, 1.f,
                 0.f, -1.f, 0.f, 1.f,  0.f, 1.f, 0.f, 1.f,
                 1.f, -1.f, 0.f, 1.f,  0.f, 1.f, 0.f, 1.f,
                 0.f,  1.f, 0.f, 1.f,  0.f, 1.f, 0.f, 1.f,
                 1.f,  1.f, 0.f, 1.f,  0.f, 1.f, 0.f, 1.f,
                -1.f, -1.f, 0.f, 1.f,  0.f, 0.f, 1.f, 1.f,
                 0.f, -1.f, 0.f, 1.f,  0.f, 0.f, 1.f, 1.f,
                -1.f,  1.f, 0.f, 1.f,  0.f, 0.f, 1.f, 1.f,
                 0.f,  1.f, 0.f, 1.f,  0.f, 0.f, 1.f, 1.f,
                 0.f, -1.f, 0.f, 1.f,  1.f, 1.f, 0.f, 1.f,
                 1.f, -1.f, 0.f, 1.f,  1.f, 1.f, 0.f, 1.f,
                 0.f,  1.f, 0.f, 1.f,  1.f, 1.f, 0.f, 1.f,
                 1.f,  1.f, 0.f, 1.f,  1.f, 1.f, 0.f, 1.f,
            };
            /* Adreno 540 a5xx/ir3 uploads instid_base from info->start_instance (CPU), so use baseInstance=0 + IB indices 8..11 (iid*4+vid -> Blue/Yellow). */
            static const uint16_t k_ind_ib[8] = { 0xFFFFu, 0xFFFFu, 8u, 9u, 10u, 10u, 9u, 11u };
            uint32_t ind_words[16];
            memset(ind_words, 0, sizeof(ind_words));
            ind_words[4] = 4u; ind_words[5] = 2u; ind_words[6] = 0u; ind_words[7] = 0u;
            ind_words[8] = 6u; ind_words[9] = 2u; ind_words[10] = 0u; ind_words[11] = 0u; ind_words[12] = 0u;
            pipe_buffer_write(io_ctx, ind_vb, 0u, (unsigned)sizeof(k_ind_verts), k_ind_verts);
            pipe_buffer_write(io_ctx, ind_ib, 0u, (unsigned)sizeof(k_ind_ib), k_ind_ib);
            pipe_buffer_write(io_ctx, ind_args, 0u, (unsigned)sizeof(ind_words), ind_words);
            SweetMetalGalliumRenderPipeline *rp35 = NULL;
            if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_vs", NULL, 0u,
                    k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_fs", NULL, 0u,
                    &cfg, &rp35, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp35) {
                SweetRenderPass p35 = pass;
                p35.load_action = 2u; p35.store_action = 1u;
                p35.clear[0] = 0.0; p35.clear[1] = 0.0; p35.clear[2] = 0.0; p35.clear[3] = 1.0;
                SweetShaderBufferBinding vb35 = { .handle = M6_RT_LOCAL_IND_VB_HDL, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(k_ind_verts) };
                uint32_t lx = SWEET_M5_R3_GFX_WIDTH / 4u, rx = (SWEET_M5_R3_GFX_WIDTH * 3u) / 4u, cy = SWEET_M5_R3_GFX_HEIGHT / 2u;
                /* 18A: Non-indexed indirect draw */
                SweetRenderDraw dni;
                memset(&dni, 0, sizeof(dni));
                dni.primitive = 4u; dni.width = (double)SWEET_M5_R3_GFX_WIDTH; dni.height = (double)SWEET_M5_R3_GFX_HEIGHT;
                dni.znear = 0.0; dni.zfar = 1.0;
                SweetRenderIndirectDraw ind_ni;
                memset(&ind_ni, 0, sizeof(ind_ni));
                ind_ni.indirect_buffer.handle = M6_RT_LOCAL_IND_ARGS_HDL;
                ind_ni.indirect_buffer.bytes = 64u;
                ind_ni.indirect_buffer_offset = 16u;
                if (sweet_metal_rt_render_draw_indirect(&ops, &ctr, rp35, &p35, NULL, NULL, NULL,
                        &dni, &ind_ni, &vb35, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0) {
                    struct pipe_transfer *tl = NULL, *tr = NULL;
                    const uint8_t *pl = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, lx, cy, 1u, 1u, &tl);
                    int ni_l = (pl && tl && pl[0] >= 253u && pl[1] <= 2u && pl[2] <= 2u && pl[3] >= 253u);
                    if (tl) pipe_texture_unmap(io_ctx, tl);
                    const uint8_t *pr = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, rx, cy, 1u, 1u, &tr);
                    int ni_r = (pr && tr && pr[0] <= 2u && pr[1] >= 253u && pr[2] <= 2u && pr[3] >= 253u);
                    if (tr) pipe_texture_unmap(io_ctx, tr);
                    if (ni_l && ni_r) r_px++;
                }
                /* 18B: Indexed indirect draw (UInt16, offset=4, baseInstance=2) + negative checks */
                SweetRenderDraw dix = dni;
                dix.primitive = 3u;
                SweetRenderIndirectDraw ind_ix;
                memset(&ind_ix, 0, sizeof(ind_ix));
                ind_ix.indirect_buffer.handle = M6_RT_LOCAL_IND_ARGS_HDL;
                ind_ix.indirect_buffer.bytes = 64u;
                ind_ix.indirect_buffer_offset = 32u;
                ind_ix.index_buffer_handle = M6_RT_LOCAL_IND_IB_HDL;
                ind_ix.index_type = 0u;
                ind_ix.index_buffer_offset = 4u;
                ind_ix.index_buffer_bytes = 64u;
                if (sweet_metal_rt_render_draw_indirect(&ops, NULL, rp35, &p35, NULL, NULL, NULL,
                        &dix, &ind_ix, &vb35, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0) {
                    struct pipe_transfer *tl = NULL, *tr = NULL;
                    const uint8_t *pl = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, lx, cy, 1u, 1u, &tl);
                    int ix_l = (pl && tl && pl[0] <= 2u && pl[1] <= 2u && pl[2] >= 253u && pl[3] >= 253u);
                    if (tl) pipe_texture_unmap(io_ctx, tl);
                    const uint8_t *pr = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, rx, cy, 1u, 1u, &tr);
                    int ix_r = (pr && tr && pr[0] >= 253u && pr[1] >= 253u && pr[2] <= 2u && pr[3] >= 253u);
                    if (tr) pipe_texture_unmap(io_ctx, tr);
                    SweetRenderIndirectDraw bad_a = ind_ni; bad_a.indirect_buffer_offset = 2u;
                    SweetRenderIndirectDraw bad_o = ind_ix; bad_o.indirect_buffer_offset = 48u;
                    SweetRenderIndirectDraw bad_i = ind_ix; bad_i.index_buffer_offset = 1u;
                    int neg_ok = (sweet_metal_rt_render_draw_indirect(&ops, NULL, rp35, &p35, NULL, NULL, NULL,
                                      &dni, &bad_a, &vb35, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == SWEET_MG_ERR_INVALID_ARG &&
                                  sweet_metal_rt_render_draw_indirect(&ops, NULL, rp35, &p35, NULL, NULL, NULL,
                                      &dix, &bad_o, &vb35, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == SWEET_MG_ERR_INVALID_ARG &&
                                  sweet_metal_rt_render_draw_indirect(&ops, NULL, rp35, &p35, NULL, NULL, NULL,
                                      &dix, &bad_i, &vb35, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == SWEET_MG_ERR_INVALID_ARG);
                    if (ix_l && ix_r && neg_ok) r_px++;
                }
                sweetgl_metal_air_render_destroy(rp35);
            }
        }
        /* Render 19 (M11-r1): Native 3D Volume Texture (MTLTextureType3D -> PIPE_TEXTURE_3D, B2T/T2T/T2B + 3D LUT) */
        if (tex3d_src && tex3d_dst && tex3d_up && tex3d_rd && rt16_rgba && ind_vb) {
            static const uint8_t k_s3d[4][4] = {
                { 255u, 0u, 0u, 255u }, { 0u, 255u, 0u, 255u },
                { 0u, 0u, 255u, 255u }, { 255u, 255u, 0u, 255u },
            };
            uint8_t *vol = (uint8_t *)malloc(1024u);
            if (vol) {
                for (uint32_t z = 0u; z < 4u; ++z)
                    for (uint32_t p = 0u; p < 64u; ++p)
                        memcpy(vol + z * 256u + p * 4u, k_s3d[z], 4u);
                pipe_buffer_write(io_ctx, tex3d_up, 0u, 1024u, vol);
                free(vol);
            }
            SweetMetalBlitBufferTexture b2t3d;
            memset(&b2t3d, 0, sizeof(b2t3d));
            b2t3d.buffer.handle = M6_RT_LOCAL_TEX3D_UP_HDL; b2t3d.buffer.bytes = 1024u;
            b2t3d.texture.handle = M6_RT_LOCAL_TEX3D_SRC_HDL; b2t3d.texture.width = 8u; b2t3d.texture.height = 8u;
            b2t3d.texture.format = 70u;
            b2t3d.texture.reserved = sweet_mg_pack_tex_subresource(SWEET_MG_TEX_TYPE_3D, 0u, 0u);
            b2t3d.bytes_per_row = 32u; b2t3d.bytes_per_image = 256u;
            b2t3d.width = 8u; b2t3d.height = 8u; b2t3d.depth = 4u;
            if (sweet_metal_rt_blit_copy_buffer_to_texture(&ops, &b2t3d, &seq) == SWEET_MG_OK) blit_ok++;

            SweetMetalBlitCopyTexture t2t3d;
            memset(&t2t3d, 0, sizeof(t2t3d));
            t2t3d.source = b2t3d.texture;
            t2t3d.destination = b2t3d.texture;
            t2t3d.destination.handle = M6_RT_LOCAL_TEX3D_DST_HDL;
            t2t3d.width = 8u; t2t3d.height = 8u; t2t3d.depth = 4u;
            if (sweet_metal_rt_blit_copy_texture(&ops, &t2t3d, &seq) == SWEET_MG_OK) blit_ok++;

            SweetMetalBlitBufferTexture t2b3d;
            memset(&t2b3d, 0, sizeof(t2b3d));
            t2b3d.buffer.handle = M6_RT_LOCAL_TEX3D_RD_HDL; t2b3d.buffer.bytes = 1024u;
            t2b3d.texture = t2t3d.destination;
            t2b3d.bytes_per_row = 32u; t2b3d.bytes_per_image = 256u;
            t2b3d.width = 8u; t2b3d.height = 8u; t2b3d.depth = 4u;
            if (sweet_metal_rt_blit_copy_texture_to_buffer(&ops, &t2b3d, &seq) == SWEET_MG_OK) {
                blit_ok++;
                struct pipe_transfer *btx = NULL;
                const uint8_t *rb = (const uint8_t *)pipe_buffer_map_range(io_ctx, tex3d_rd, 0u, 1024u, PIPE_MAP_READ, &btx);
                if (rb && btx) {
                    uint32_t rb_m = 0u;
                    for (uint32_t z = 0u; z < 4u; ++z) {
                        const uint8_t *px = rb + z * 256u + (4u * 8u + 4u) * 4u;
                        if (px[0] == k_s3d[z][0] && px[1] == k_s3d[z][1] &&
                            px[2] == k_s3d[z][2] && px[3] == k_s3d[z][3]) rb_m++;
                    }
                    pipe_buffer_unmap(io_ctx, btx);
                    if (rb_m == 4u) r_px++;
                }
            }

            SweetRenderPipelineConfig cfg3d;
            memset(&cfg3d, 0, sizeof(cfg3d));
            cfg3d.color_mask = 1u; cfg3d.format = 70u; cfg3d.write_mask = 0xFu;
            cfg3d.fragment_texture_slots = 1u;
            SweetMetalGalliumRenderPipeline *rp3d = NULL;
            if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m11_r1_shaders_bc, sizeof(k_m11_r1_shaders_bc), "m11_r1_tex3d_vs", NULL, 0u,
                    k_m11_r1_shaders_bc, sizeof(k_m11_r1_shaders_bc), "m11_r1_tex3d_fs", NULL, 0u,
                    &cfg3d, &rp3d, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp3d) {
                SweetShaderTextureBinding tb3d;
                memset(&tb3d, 0, sizeof(tb3d));
                tb3d.handle = M6_RT_LOCAL_TEX3D_DST_HDL; tb3d.width = 8u; tb3d.height = 8u; tb3d.format = 70u;
                tb3d.reserved = sweet_mg_pack_tex_subresource(SWEET_MG_TEX_TYPE_3D, 0u, 0u);
                SweetShaderSamplerBinding sb3d;
                memset(&sb3d, 0, sizeof(sb3d));
                sb3d.normalized = 1u;
                uint32_t lut_m = 0u;
                for (uint32_t z = 0u; z < 4u; ++z) {
                    const float wc = ((float)z + 0.5f) / 4.0f;
                    const float q3d[32] = {
                        -1.f, -1.f, 0.f, 1.f,  0.5f, 0.5f, wc, 0.f,
                         1.f, -1.f, 0.f, 1.f,  0.5f, 0.5f, wc, 0.f,
                        -1.f,  1.f, 0.f, 1.f,  0.5f, 0.5f, wc, 0.f,
                         1.f,  1.f, 0.f, 1.f,  0.5f, 0.5f, wc, 0.f,
                    };
                    pipe_buffer_write(io_ctx, ind_vb, 0u, (unsigned)sizeof(q3d), q3d);
                    SweetShaderBufferBinding vb3d = { .handle = M6_RT_LOCAL_IND_VB_HDL, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(q3d) };
                    SweetRenderPass p3d;
                    memset(&p3d, 0, sizeof(p3d));
                    p3d.target.handle = M6_RT_LOCAL_RT16_RGBA_HDL; p3d.target.width = 16u; p3d.target.height = 16u; p3d.target.format = 70u;
                    p3d.load_action = 2u; p3d.store_action = 1u; p3d.color_mask = 1u;
                    SweetRenderDraw d3d;
                    memset(&d3d, 0, sizeof(d3d));
                    d3d.primitive = 4u; d3d.count = 4u; d3d.instances = 1u;
                    d3d.width = 16.0; d3d.height = 16.0; d3d.znear = 0.0; d3d.zfar = 1.0;
                    if (sweet_metal_rt_render_draw(&ops, (z == 0u) ? &ctr : NULL, rp3d, m6_spy_gles_render, &spy_r,
                            &p3d, &d3d, &vb3d, 1u, &tb3d, 1u, &sb3d, 1u, &seq) == 0) {
                        struct pipe_transfer *ptx = NULL;
                        const uint8_t *px = (const uint8_t *)pipe_texture_map(io_ctx, rt16_rgba, 0u, 0u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &ptx);
                        if (px && ptx) {
                            if (px[0] == k_s3d[z][0] && px[1] == k_s3d[z][1] &&
                                px[2] == k_s3d[z][2] && px[3] == k_s3d[z][3]) lut_m++;
                            pipe_texture_unmap(io_ctx, ptx);
                        }
                    }
                }
                if (lut_m == 4u) r_px++;
                sweetgl_metal_air_render_destroy(rp3d);
            }
        }
        /* Render 20 (M11-r1): Native Shadow Depth Bias & Depth Clip Mode */
        if (rt16_rgba && z16_f32 && ind_vb) {
            static const float k_q39[5 * 32] = {
                -1.f,-1.f,0.5f,1.f, 0.f,1.f,0.f,1.f,   1.f,-1.f,0.5f,1.f, 0.f,1.f,0.f,1.f,
                -1.f, 1.f,0.5f,1.f, 0.f,1.f,0.f,1.f,   1.f, 1.f,0.5f,1.f, 0.f,1.f,0.f,1.f,
                -1.f,-1.f,0.5f,1.f, 1.f,0.f,0.f,1.f,   1.f,-1.f,0.5f,1.f, 1.f,0.f,0.f,1.f,
                -1.f, 1.f,0.5f,1.f, 1.f,0.f,0.f,1.f,   1.f, 1.f,0.5f,1.f, 1.f,0.f,0.f,1.f,
                -1.f,-1.f,0.5f,1.f, 0.f,0.f,1.f,1.f,   1.f,-1.f,0.5f,1.f, 0.f,0.f,1.f,1.f,
                -1.f, 1.f,0.5f,1.f, 0.f,0.f,1.f,1.f,   1.f, 1.f,0.5f,1.f, 0.f,0.f,1.f,1.f,
                -1.f,-1.f,1.5f,1.f, 1.f,1.f,0.f,1.f,   1.f,-1.f,1.5f,1.f, 1.f,1.f,0.f,1.f,
                -1.f, 1.f,1.5f,1.f, 1.f,1.f,0.f,1.f,   1.f, 1.f,1.5f,1.f, 1.f,1.f,0.f,1.f,
                -1.f,-1.f,1.5f,1.f, 0.f,1.f,1.f,1.f,   1.f,-1.f,1.5f,1.f, 0.f,1.f,1.f,1.f,
                -1.f, 1.f,1.5f,1.f, 0.f,1.f,1.f,1.f,   1.f, 1.f,1.5f,1.f, 0.f,1.f,1.f,1.f,
            };
            pipe_buffer_write(io_ctx, ind_vb, 0u, (unsigned)sizeof(k_q39), k_q39);
            SweetShaderBufferBinding vb39 = { .handle = M6_RT_LOCAL_IND_VB_HDL, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(k_q39) };
            SweetMetalGalliumRenderPipeline *rp39 = NULL;
            if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_vs", NULL, 0u,
                    k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_fs", NULL, 0u,
                    &cfg, &rp39, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp39) {
                SweetRenderPass p39;
                memset(&p39, 0, sizeof(p39));
                p39.target.handle = M6_RT_LOCAL_RT16_RGBA_HDL; p39.target.width = 16u; p39.target.height = 16u; p39.target.format = 70u;
                p39.load_action = 2u; p39.store_action = 1u; p39.color_mask = 1u; p39.clear[3] = 1.0;
                SweetRenderDepthPass dp39;
                memset(&dp39, 0, sizeof(dp39));
                dp39.target.handle = M6_RT_LOCAL_Z16_F32_HDL; dp39.target.width = 16u; dp39.target.height = 16u; dp39.target.format = 252u;
                dp39.load_action = 2u; dp39.store_action = 1u; dp39.clear_depth = 1.0;
                dp39.state.compare = 1u; dp39.state.write = 1u;
                SweetRenderDraw d39;
                memset(&d39, 0, sizeof(d39));
                d39.primitive = 4u; d39.count = 4u; d39.instances = 1u;
                d39.width = 16.0; d39.height = 16.0; d39.znear = 0.0; d39.zfar = 1.0;
                SweetRenderIndexedDraw bi39;
                memset(&bi39, 0, sizeof(bi39));
                SweetMetalDepthBiasClip dbc_none = { 0.f, 0.f, 0.f, SWEET_MG_DEPTH_CLIP_MODE_CLIP };
                SweetMetalDepthBiasClip dbc_bias = { -10.f, 0.f, 0.f, SWEET_MG_DEPTH_CLIP_MODE_CLIP };
                SweetMetalDepthBiasClip dbc_clamp = { 0.f, 0.f, 0.f, SWEET_MG_DEPTH_CLIP_MODE_CLAMP };
                SweetMetalDepthBiasClip dbc_bad = { 0.f, 0.f, 0.f, 2u };
                int unbias_ok = 0, bias_ok = 0, clip_ok = 0, clamp_ok = 0;

                (void)sweet_metal_rt_render_draw_depth_bias(&ops, &ctr, rp39, &p39, &dp39, NULL, NULL, &dbc_none,
                    &d39, &bi39, &vb39, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                p39.load_action = 1u; dp39.load_action = 1u;
                bi39.base_instance = 1u;
                (void)sweet_metal_rt_render_draw_depth_bias(&ops, NULL, rp39, &p39, &dp39, NULL, NULL, &dbc_none,
                    &d39, &bi39, &vb39, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *px = (const uint8_t *)pipe_texture_map(io_ctx, rt16_rgba, 0u, 0u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &tx);
                    if (px && tx) { unbias_ok = (px[0] <= 2u && px[1] >= 253u && px[2] <= 2u); pipe_texture_unmap(io_ctx, tx); }
                }
                bi39.base_instance = 2u;
                (void)sweet_metal_rt_render_draw_depth_bias(&ops, NULL, rp39, &p39, &dp39, NULL, NULL, &dbc_bias,
                    &d39, &bi39, &vb39, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                (void)sweet_metal_rt_render_draw_depth_bias(&ops, NULL, rp39, &p39, &dp39, NULL, NULL, &dbc_bias,
                    &d39, &bi39, &vb39, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *px = (const uint8_t *)pipe_texture_map(io_ctx, rt16_rgba, 0u, 0u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &tx);
                    if (px && tx) { bias_ok = (px[0] <= 2u && px[1] <= 2u && px[2] >= 253u); pipe_texture_unmap(io_ctx, tx); }
                }
                if (unbias_ok && bias_ok) r_px++;

                p39.load_action = 2u; dp39.load_action = 2u; dp39.state.compare = 3u;
                bi39.base_instance = 3u;
                (void)sweet_metal_rt_render_draw_depth_bias(&ops, NULL, rp39, &p39, &dp39, NULL, NULL, &dbc_none,
                    &d39, &bi39, &vb39, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *px = (const uint8_t *)pipe_texture_map(io_ctx, rt16_rgba, 0u, 0u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &tx);
                    if (px && tx) { clip_ok = (px[0] <= 2u && px[1] <= 2u && px[2] <= 2u); pipe_texture_unmap(io_ctx, tx); }
                }
                p39.load_action = 1u; dp39.load_action = 1u;
                bi39.base_instance = 4u;
                int clamp_rc = sweet_metal_rt_render_draw_depth_bias(&ops, NULL, rp39, &p39, &dp39, NULL, NULL, &dbc_clamp,
                    &d39, &bi39, &vb39, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                int has_depth_clamp = (screen->get_param && screen->get_param(screen, PIPE_CAP_DEPTH_CLIP_DISABLE)) ? 1 : 0;
                if (clamp_rc == 0) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *px = (const uint8_t *)pipe_texture_map(io_ctx, rt16_rgba, 0u, 0u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &tx);
                    if (px && tx) {
                        /* Freedreno a5xx (FD540) reports PIPE_CAP_DEPTH_CLIP_DISABLE=0 (fd5_rasterizer.c L71-74). */
                        clamp_ok = has_depth_clamp ? (px[0] <= 2u && px[1] >= 253u && px[2] >= 253u) : (px[0] <= 2u && px[1] <= 2u && px[2] <= 2u);
                        pipe_texture_unmap(io_ctx, tx);
                    }
                }
                int neg39 = (sweet_metal_rt_render_draw_depth_bias(&ops, NULL, rp39, &p39, &dp39, NULL, NULL, &dbc_bad,
                                 &d39, &bi39, &vb39, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == SWEET_MG_ERR_INVALID_ARG);
                if (clip_ok && clamp_ok && neg39) r_px++;
                sweetgl_metal_air_render_destroy(rp39);
            }
        }
        /* Compute 7 + Render 21 (M11-r1): Native GPU Memory Barrier & MTLFence Sync (Zero CPU Stall) */
        if (sync_src && sync_dst && rt16_rgba) {
            static const float k_q40[32] = {
                -1.f, -1.f, 0.f, 1.f,  0.25f, 0.75f, 0.5f, 1.0f,
                 1.f, -1.f, 0.f, 1.f,  0.25f, 0.75f, 0.5f, 1.0f,
                -1.f,  1.f, 0.f, 1.f,  0.25f, 0.75f, 0.5f, 1.0f,
                 1.f,  1.f, 0.f, 1.f,  0.25f, 0.75f, 0.5f, 1.0f,
            };
            static const uint8_t k_z128[128] = { 0 };
            pipe_buffer_write(io_ctx, sync_src, 0u, (unsigned)sizeof(k_q40), k_q40);
            pipe_buffer_write(io_ctx, sync_dst, 0u, (unsigned)sizeof(k_z128), k_z128);
            const uint32_t lsz8[3] = { 8u, 1u, 1u };
            const uint32_t grp1[3] = { 1u, 1u, 1u };
            SweetMetalGalliumComputePipeline *cp40 = NULL;
            SweetMetalGalliumRenderPipeline *rp40 = NULL;
            if (sweet_metal_rt_compute_prepare(&ops, &ctr, NULL,
                    k_m11_r1_shaders_bc, sizeof(k_m11_r1_shaders_bc), "m11_r1_cs_fill_quad",
                    lsz8, NULL, 0u, &cp40, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && cp40 &&
                sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_vs", NULL, 0u,
                    k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_fs", NULL, 0u,
                    &cfg, &rp40, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp40) {
                SweetShaderBufferBinding cb40[2] = {
                    { .handle = M6_RT_LOCAL_SYNC_SRC_HDL, .index = 0u, .offset = 0u, .bytes = 128u },
                    { .handle = M6_RT_LOCAL_SYNC_DST_HDL, .index = 1u, .offset = 0u, .bytes = 128u },
                };
                uint32_t prev_sc = spy_c, prev_sr = spy_r;
                int crc = sweet_metal_rt_compute_dispatch_groups(&ops, &ctr, cp40, m6_spy_gles_compute, &spy_c,
                    cb40, 2u, grp1, lsz8, &seq);
                int brc = sweet_metal_rt_memory_barrier(&ops, SWEET_MG_BARRIER_SCOPE_BUFFERS | SWEET_MG_BARRIER_SCOPE_TEXTURES, &seq);
                int fsrc = sweet_metal_rt_fence_signal(&ops, 1u, SWEET_MG_BARRIER_SCOPE_ALL, &seq);
                int fwrc = sweet_metal_rt_fence_wait(&ops, 1u, SWEET_MG_BARRIER_SCOPE_ALL, &seq);
                SweetShaderBufferBinding vb40 = { .handle = M6_RT_LOCAL_SYNC_DST_HDL, .index = 0u, .offset = 0u, .bytes = 128u };
                SweetRenderPass p40;
                memset(&p40, 0, sizeof(p40));
                p40.target.handle = M6_RT_LOCAL_RT16_RGBA_HDL; p40.target.width = 16u; p40.target.height = 16u; p40.target.format = 70u;
                p40.load_action = 2u; p40.store_action = 1u; p40.color_mask = 1u;
                SweetRenderDraw d40;
                memset(&d40, 0, sizeof(d40));
                d40.primitive = 4u; d40.count = 4u; d40.instances = 1u;
                d40.width = 16.0; d40.height = 16.0; d40.znear = 0.0; d40.zfar = 1.0;
                int rrc = sweet_metal_rt_render_draw(&ops, &ctr, rp40, m6_spy_gles_render, &spy_r,
                    &p40, &d40, &vb40, 1u, NULL, 0u, NULL, 0u, &seq);
                int tbrc = sweet_metal_rt_texture_barrier(&ops, PIPE_TEXTURE_BARRIER_SAMPLER, &seq);
                int neg40 = (sweet_metal_rt_fence_signal(&ops, 0u, SWEET_MG_BARRIER_SCOPE_ALL, &seq) == SWEET_MG_ERR_INVALID_ARG &&
                             sweet_metal_rt_fence_wait(&ops, 0u, SWEET_MG_BARRIER_SCOPE_ALL, &seq) == SWEET_MG_ERR_INVALID_ARG);
                if (crc == 0 && brc == SWEET_MG_OK && fsrc == SWEET_MG_OK && fwrc == SWEET_MG_OK &&
                    rrc == 0 && tbrc == SWEET_MG_OK && neg40 && spy_c == prev_sc && spy_r == prev_sr) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *px = (const uint8_t *)pipe_texture_map(io_ctx, rt16_rgba, 0u, 0u, PIPE_MAP_READ, 8u, 8u, 1u, 1u, &tx);
                    if (px && tx) {
                        int dr = (px[0] >= 64u) ? (int)(px[0] - 64u) : (int)(64u - px[0]);
                        int dg = (px[1] >= 191u) ? (int)(px[1] - 191u) : (int)(191u - px[1]);
                        int db = (px[2] >= 128u) ? (int)(px[2] - 128u) : (int)(128u - px[2]);
                        if (dr <= 2 && dg <= 2 && db <= 2 && px[3] >= 253u) {
                            c_ok++;
                            r_px++;
                        }
                        pipe_texture_unmap(io_ctx, tx);
                    }
                }
            }
            if (rp40) sweetgl_metal_air_render_destroy(rp40);
            if (cp40) sweetgl_metal_air_compute_destroy(cp40);
        }
        /* Compute 8 (M11-r2): Native Shader / Pipeline LRU Cache (cold miss, hot hit, FC isolation, bounded LRU eviction) */
        if (sync_src) {
            const uint32_t lsz42[3] = { 1u, 1u, 1u };
            const uint32_t g16[3] = { 16u, 1u, 1u };
            SweetMetalGalliumPipelineCacheStats st0, st_cold, st_hot, st_diff, st_rcold, st_rhot, st_ev1, st_mru, st_fin;
            memset(&st0, 0, sizeof(st0));
            memset(&st_cold, 0, sizeof(st_cold));
            memset(&st_hot, 0, sizeof(st_hot));
            memset(&st_diff, 0, sizeof(st_diff));
            memset(&st_rcold, 0, sizeof(st_rcold));
            memset(&st_rhot, 0, sizeof(st_rhot));
            memset(&st_ev1, 0, sizeof(st_ev1));
            memset(&st_mru, 0, sizeof(st_mru));
            memset(&st_fin, 0, sizeof(st_fin));
            SweetMetalGalliumStats gs0, gs_cold, gs_hot;
            memset(&gs0, 0, sizeof(gs0));
            memset(&gs_cold, 0, sizeof(gs_cold));
            memset(&gs_hot, 0, sizeof(gs_hot));
            int src0 = sweet_metal_rt_get_pipeline_cache_stats(&ops, &st0);
            (void)sweetgl_metal_gallium_get_stats(&gs0);

            const uint32_t step_a = 1001u;
            SweetMetalFuncConst fc_a;
            memset(&fc_a, 0, sizeof(fc_a));
            fc_a.index = 7u; fc_a.type = 7u; fc_a.size = 4u;
            memcpy(fc_a.data, &step_a, sizeof(step_a));

            SweetMetalGalliumComputePipeline *cp_cold = NULL;
            int dec_cold = (int)sweet_metal_rt_compute_prepare(&ops, &ctr, NULL,
                k_m9_r1_air_mtlb, sizeof(k_m9_r1_air_mtlb), "add_constant",
                lsz42, &fc_a, 1u, &cp_cold, err, sizeof(err));
            (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st_cold);
            (void)sweetgl_metal_gallium_get_stats(&gs_cold);
            if (cp_cold) sweetgl_metal_air_compute_destroy(cp_cold);

            SweetMetalGalliumComputePipeline *cp_hot = NULL;
            int dec_hot = (int)sweet_metal_rt_compute_prepare(&ops, &ctr, NULL,
                k_m9_r1_air_mtlb, sizeof(k_m9_r1_air_mtlb), "add_constant",
                lsz42, &fc_a, 1u, &cp_hot, err, sizeof(err));
            (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st_hot);
            (void)sweetgl_metal_gallium_get_stats(&gs_hot);

            int hot_exec_ok = 0;
            uint32_t prev_sc42 = spy_c;
            if (dec_hot == SWEET_METAL_ROUTE_GALLIUM && cp_hot) {
                uint32_t in_a[16];
                for (uint32_t i = 0u; i < 16u; ++i) in_a[i] = 10u + i;
                pipe_buffer_write(io_ctx, sync_src, 0u, (unsigned)sizeof(in_a), in_a);
                SweetShaderBufferBinding cb42 = { .handle = M6_RT_LOCAL_SYNC_SRC_HDL, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(in_a) };
                if (sweet_metal_rt_compute_dispatch_groups(&ops, &ctr, cp_hot, m6_spy_gles_compute, &spy_c,
                        &cb42, 1u, g16, lsz42, &seq) == 0 && spy_c == prev_sc42) {
                    struct pipe_transfer *tx = NULL;
                    const uint32_t *out_a = (const uint32_t *)pipe_buffer_map_range(io_ctx, sync_src, 0u, (unsigned)sizeof(in_a), PIPE_MAP_READ, &tx);
                    if (out_a && tx) {
                        hot_exec_ok = 1;
                        for (uint32_t i = 0u; i < 16u; ++i) {
                            if (out_a[i] != 10u + i + step_a) hot_exec_ok = 0;
                        }
                        pipe_buffer_unmap(io_ctx, tx);
                    }
                }
                sweetgl_metal_air_compute_destroy(cp_hot);
            }

            const uint32_t step_b = 2002u;
            SweetMetalFuncConst fc_b;
            memset(&fc_b, 0, sizeof(fc_b));
            fc_b.index = 7u; fc_b.type = 7u; fc_b.size = 4u;
            memcpy(fc_b.data, &step_b, sizeof(step_b));
            SweetMetalGalliumComputePipeline *cp_diff = NULL;
            (void)sweet_metal_rt_compute_prepare(&ops, &ctr, NULL,
                k_m9_r1_air_mtlb, sizeof(k_m9_r1_air_mtlb), "add_constant",
                lsz42, &fc_b, 1u, &cp_diff, err, sizeof(err));
            (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st_diff);
            if (cp_diff) sweetgl_metal_air_compute_destroy(cp_diff);
            int fc_iso_ok = (st_diff.misses == st_hot.misses + 1u && st_diff.hits == st_hot.hits);

            SweetRenderPipelineConfig cfg42 = cfg;
            cfg42.write_mask = 0x7u;
            SweetMetalGalliumRenderPipeline *rp_cold = NULL;
            int rdec0 = (int)sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_vs", NULL, 0u,
                k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_fs", NULL, 0u,
                &cfg42, &rp_cold, err, sizeof(err));
            (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st_rcold);
            if (rp_cold) sweetgl_metal_air_render_destroy(rp_cold);

            SweetMetalGalliumRenderPipeline *rp_hot = NULL;
            int rdec1 = (int)sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_vs", NULL, 0u,
                k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_fs", NULL, 0u,
                &cfg42, &rp_hot, err, sizeof(err));
            (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st_rhot);
            if (rp_hot) sweetgl_metal_air_render_destroy(rp_hot);

            int evict_ok = 0;
            if (ops.gallium_set_pipeline_cache_capacity &&
                ops.gallium_set_pipeline_cache_capacity(8u) == SWEET_MG_OK) {
                SweetMetalGalliumPipelineCacheStats st_ev0;
                memset(&st_ev0, 0, sizeof(st_ev0));
                (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st_ev0);
                SweetMetalGalliumComputePipeline *pinned_oldest = NULL;
                int ev_all = 1;
                for (uint32_t k = 0u; k < 10u; ++k) {
                    const uint32_t step_k = 5000u + k;
                    SweetMetalFuncConst fc_k;
                    memset(&fc_k, 0, sizeof(fc_k));
                    fc_k.index = 7u; fc_k.type = 7u; fc_k.size = 4u;
                    memcpy(fc_k.data, &step_k, sizeof(step_k));
                    SweetMetalGalliumComputePipeline *cp_k = NULL;
                    if (sweet_metal_rt_compute_prepare(&ops, &ctr, NULL,
                            k_m9_r1_air_mtlb, sizeof(k_m9_r1_air_mtlb), "add_constant",
                            lsz42, &fc_k, 1u, &cp_k, err, sizeof(err)) != SWEET_METAL_ROUTE_GALLIUM || !cp_k) {
                        ev_all = 0;
                        break;
                    }
                    if (k == 0u) pinned_oldest = cp_k;
                    else sweetgl_metal_air_compute_destroy(cp_k);
                }
                (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st_ev1);
                int pinned_ok = 0;
                if (pinned_oldest) {
                    uint32_t in_p[16];
                    for (uint32_t i = 0u; i < 16u; ++i) in_p[i] = 1u + i;
                    pipe_buffer_write(io_ctx, sync_src, 0u, (unsigned)sizeof(in_p), in_p);
                    SweetShaderBufferBinding cb_p = { .handle = M6_RT_LOCAL_SYNC_SRC_HDL, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(in_p) };
                    if (sweet_metal_rt_compute_dispatch_groups(&ops, NULL, pinned_oldest, m6_spy_gles_compute, &spy_c,
                            &cb_p, 1u, g16, lsz42, &seq) == 0 && spy_c == prev_sc42) {
                        struct pipe_transfer *tx = NULL;
                        const uint32_t *out_p = (const uint32_t *)pipe_buffer_map_range(io_ctx, sync_src, 0u, (unsigned)sizeof(in_p), PIPE_MAP_READ, &tx);
                        if (out_p && tx) {
                            pinned_ok = (out_p[0] == 5001u && out_p[15] == 5016u);
                            pipe_buffer_unmap(io_ctx, tx);
                        }
                    }
                    sweetgl_metal_air_compute_destroy(pinned_oldest);
                }
                const uint32_t step_mru = 5009u;
                SweetMetalFuncConst fc_mru;
                memset(&fc_mru, 0, sizeof(fc_mru));
                fc_mru.index = 7u; fc_mru.type = 7u; fc_mru.size = 4u;
                memcpy(fc_mru.data, &step_mru, sizeof(step_mru));
                SweetMetalGalliumComputePipeline *cp_mru = NULL;
                (void)sweet_metal_rt_compute_prepare(&ops, &ctr, NULL,
                    k_m9_r1_air_mtlb, sizeof(k_m9_r1_air_mtlb), "add_constant",
                    lsz42, &fc_mru, 1u, &cp_mru, err, sizeof(err));
                (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st_mru);
                if (cp_mru) sweetgl_metal_air_compute_destroy(cp_mru);

                const uint32_t step_old = 5000u;
                SweetMetalFuncConst fc_old;
                memset(&fc_old, 0, sizeof(fc_old));
                fc_old.index = 7u; fc_old.type = 7u; fc_old.size = 4u;
                memcpy(fc_old.data, &step_old, sizeof(step_old));
                SweetMetalGalliumComputePipeline *cp_old = NULL;
                (void)sweet_metal_rt_compute_prepare(&ops, &ctr, NULL,
                    k_m9_r1_air_mtlb, sizeof(k_m9_r1_air_mtlb), "add_constant",
                    lsz42, &fc_old, 1u, &cp_old, err, sizeof(err));
                (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st_fin);
                if (cp_old) sweetgl_metal_air_compute_destroy(cp_old);

                evict_ok = (ev_all && pinned_ok && st_ev1.capacity == 8u && st_ev1.entries == 8u &&
                            st_ev1.evictions > st_ev0.evictions &&
                            st_mru.hits == st_ev1.hits + 1u &&
                            st_fin.misses == st_mru.misses + 1u);
                (void)ops.gallium_set_pipeline_cache_capacity(64u);
            }
            if (src0 == SWEET_MG_OK &&
                dec_cold == SWEET_METAL_ROUTE_GALLIUM && dec_hot == SWEET_METAL_ROUTE_GALLIUM &&
                rdec0 == SWEET_METAL_ROUTE_GALLIUM && rdec1 == SWEET_METAL_ROUTE_GALLIUM &&
                st_cold.misses == st0.misses + 1u &&
                gs_cold.nir_shaders_created == gs0.nir_shaders_created + 1u &&
                st_hot.hits == st_cold.hits + 1u && st_hot.misses == st_cold.misses &&
                gs_hot.nir_shaders_created == gs_cold.nir_shaders_created &&
                st_rhot.hits == st_rcold.hits + 1u &&
                hot_exec_ok && fc_iso_ok && evict_ok) {
                c_ok++;
            }
        }
        /* Render 23-24 (M11-r2): Native Occlusion Queries (Counting & Boolean + negative contract) */
        if (rt16_rgba && z16_f32 && ind_vb && vis_buf) {
            static const float k_q43[4 * 32] = {
                -1.f,-1.f,0.25f,1.f, 0.f,1.f,0.f,1.f,   1.f,-1.f,0.25f,1.f, 0.f,1.f,0.f,1.f,
                -1.f, 1.f,0.25f,1.f, 0.f,1.f,0.f,1.f,   1.f, 1.f,0.25f,1.f, 0.f,1.f,0.f,1.f,
                -1.f,-1.f,0.75f,1.f, 1.f,0.f,0.f,1.f,   1.f,-1.f,0.75f,1.f, 1.f,0.f,0.f,1.f,
                -1.f, 1.f,0.75f,1.f, 1.f,0.f,0.f,1.f,   1.f, 1.f,0.75f,1.f, 1.f,0.f,0.f,1.f,
                -1.f,-1.f,0.10f,1.f, 0.f,0.f,1.f,1.f,   1.f,-1.f,0.10f,1.f, 0.f,0.f,1.f,1.f,
                -1.f, 1.f,0.10f,1.f, 0.f,0.f,1.f,1.f,   1.f, 1.f,0.10f,1.f, 0.f,0.f,1.f,1.f,
                -1.f,-1.f,0.90f,1.f, 1.f,1.f,0.f,1.f,   1.f,-1.f,0.90f,1.f, 1.f,1.f,0.f,1.f,
                -1.f, 1.f,0.90f,1.f, 1.f,1.f,0.f,1.f,   1.f, 1.f,0.90f,1.f, 1.f,1.f,0.f,1.f,
            };
            pipe_buffer_write(io_ctx, ind_vb, 0u, (unsigned)sizeof(k_q43), k_q43);
            uint64_t sentinel[8];
            for (int i = 0; i < 8; ++i) sentinel[i] = UINT64_C(0xAA55AA55AA55AA55);
            pipe_buffer_write(io_ctx, vis_buf, 0u, (unsigned)sizeof(sentinel), sentinel);
            SweetMetalGalliumRenderPipeline *rp43 = NULL;
            if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 252u, 0u,
                    k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_vs", NULL, 0u,
                    k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_fs", NULL, 0u,
                    &cfg, &rp43, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp43) {
                SweetShaderBufferBinding vb43 = { .handle = M6_RT_LOCAL_IND_VB_HDL, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(k_q43) };
                SweetRenderPass p43;
                memset(&p43, 0, sizeof(p43));
                p43.target.handle = M6_RT_LOCAL_RT16_RGBA_HDL; p43.target.width = 16u; p43.target.height = 16u; p43.target.format = 70u;
                p43.load_action = 2u; p43.store_action = 1u; p43.color_mask = 1u; p43.clear[3] = 1.0;
                SweetRenderDepthPass dp43;
                memset(&dp43, 0, sizeof(dp43));
                dp43.target.handle = M6_RT_LOCAL_Z16_F32_HDL; dp43.target.width = 16u; dp43.target.height = 16u; dp43.target.format = 252u;
                dp43.load_action = 2u; dp43.store_action = 1u; dp43.clear_depth = 1.0;
                dp43.state.compare = 1u; dp43.state.write = 1u;
                SweetRenderDraw d43;
                memset(&d43, 0, sizeof(d43));
                d43.primitive = 3u; d43.first = 0u; d43.count = 3u; d43.instances = 1u;
                d43.width = 16.0; d43.height = 16.0; d43.znear = 0.0; d43.zfar = 1.0;
                SweetMetalVisibilityResult vr;
                memset(&vr, 0, sizeof(vr));
                vr.buffer.handle = M6_RT_LOCAL_VIS_BUF_HDL; vr.buffer.bytes = 64u;
                SweetRenderIndexedDraw bi43;
                memset(&bi43, 0, sizeof(bi43));

                bi43.base_instance = 0u; vr.mode = SWEET_MG_VISIBILITY_MODE_COUNTING; vr.offset = 0u;
                int rc0 = sweet_metal_rt_render_draw_visibility(&ops, &ctr, rp43, &p43, &dp43, NULL, NULL, NULL, &vr,
                    &d43, &bi43, &vb43, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                p43.load_action = 1u; dp43.load_action = 1u; dp43.state.write = 0u;
                bi43.base_instance = 1u; vr.mode = SWEET_MG_VISIBILITY_MODE_COUNTING; vr.offset = 8u;
                int rc1 = sweet_metal_rt_render_draw_visibility(&ops, NULL, rp43, &p43, &dp43, NULL, NULL, NULL, &vr,
                    &d43, &bi43, &vb43, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                bi43.base_instance = 2u; vr.mode = SWEET_MG_VISIBILITY_MODE_BOOLEAN; vr.offset = 16u;
                int rc2 = sweet_metal_rt_render_draw_visibility(&ops, &ctr, rp43, &p43, &dp43, NULL, NULL, NULL, &vr,
                    &d43, &bi43, &vb43, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                bi43.base_instance = 3u; vr.mode = SWEET_MG_VISIBILITY_MODE_BOOLEAN; vr.offset = 24u;
                int rc3 = sweet_metal_rt_render_draw_visibility(&ops, NULL, rp43, &p43, &dp43, NULL, NULL, NULL, &vr,
                    &d43, &bi43, &vb43, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);

                uint64_t c43_cv = 0u, c43_co = 0xFFFFu, c43_bv = 0u, c43_bo = 0xFFFFu;
                if (rc0 == 0 && rc1 == 0 && rc2 == 0 && rc3 == 0) {
                    struct pipe_transfer *tx = NULL;
                    const uint64_t *slots = (const uint64_t *)pipe_buffer_map_range(io_ctx, vis_buf, 0u, 64u, PIPE_MAP_READ, &tx);
                    if (slots && tx) {
                        c43_cv = slots[0]; c43_co = slots[1]; c43_bv = slots[2]; c43_bo = slots[3];
                        pipe_buffer_unmap(io_ctx, tx);
                    }
                }
                SweetMetalVisibilityResult vr_bad = vr;
                vr_bad.mode = SWEET_MG_VISIBILITY_MODE_COUNTING; vr_bad.offset = 4u;
                int n0 = sweet_metal_rt_render_draw_visibility(&ops, NULL, rp43, &p43, &dp43, NULL, NULL, NULL, &vr_bad,
                    &d43, &bi43, &vb43, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                vr_bad.offset = 64u;
                int n1 = sweet_metal_rt_render_draw_visibility(&ops, NULL, rp43, &p43, &dp43, NULL, NULL, NULL, &vr_bad,
                    &d43, &bi43, &vb43, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                vr_bad.mode = SWEET_MG_VISIBILITY_MODE_BOOLEAN; vr_bad.offset = 60u;
                int n2 = sweet_metal_rt_render_draw_visibility(&ops, NULL, rp43, &p43, &dp43, NULL, NULL, NULL, &vr_bad,
                    &d43, &bi43, &vb43, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                vr_bad.mode = 3u; vr_bad.offset = 0u;
                int n3 = sweet_metal_rt_render_draw_visibility(&ops, NULL, rp43, &p43, &dp43, NULL, NULL, NULL, &vr_bad,
                    &d43, &bi43, &vb43, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                int neg43 = (n0 == SWEET_MG_ERR_INVALID_ARG && n1 == SWEET_MG_ERR_INVALID_ARG &&
                             n2 == SWEET_MG_ERR_INVALID_ARG && n3 == SWEET_MG_ERR_INVALID_ARG);
                if (c43_cv > 0u && c43_co == 0u) r_px++;
                if (c43_bv == 1u && c43_bo == 0u && neg43) r_px++;
                sweetgl_metal_air_render_destroy(rp43);
            }
        }
        /* Render 25 (M12-r1): Native RGB10A2Unorm (90) + Integer Formats (R32Uint=53, RG32Uint=103, RGBA8Uint=73) */
        if (t_rgb10 && t_r32a && t_r32b && t_rg32 && t_u8a && t_u8b && m12_sb && m12_db && ind_vb) {
            int rules45_ok = (sweet_metal_rt_color_target_format_supported(90u) &&
                              sweet_metal_rt_color_target_format_supported(53u) &&
                              sweet_metal_rt_color_target_format_supported(103u) &&
                              sweet_metal_rt_color_target_format_supported(73u) &&
                              sweet_metal_rt_texture_format_supported(90u) &&
                              sweet_metal_rt_texture_format_supported(53u) &&
                              sweet_metal_rt_texture_format_supported(103u) &&
                              sweet_metal_rt_texture_format_supported(73u) &&
                              sweet_metal_rt_blit_2d_format_supported(90u) &&
                              sweet_metal_rt_blit_2d_format_supported(53u) &&
                              sweet_metal_rt_blit_2d_format_supported(103u) &&
                              sweet_metal_rt_blit_2d_format_supported(73u) &&
                              sweet_metal_rt_blit_buf_tex_bpp(90u) == 4u &&
                              sweet_metal_rt_blit_buf_tex_bpp(53u) == 4u &&
                              sweet_metal_rt_blit_buf_tex_bpp(103u) == 8u &&
                              sweet_metal_rt_blit_buf_tex_bpp(73u) == 4u);
            static const float k_quad10[32] = {
                -1.f, -1.f, 0.f, 1.f,  0.75f, 0.25f, 0.50f, 1.0f,
                 1.f, -1.f, 0.f, 1.f,  0.75f, 0.25f, 0.50f, 1.0f,
                -1.f,  1.f, 0.f, 1.f,  0.75f, 0.25f, 0.50f, 1.0f,
                 1.f,  1.f, 0.f, 1.f,  0.75f, 0.25f, 0.50f, 1.0f,
            };
            pipe_buffer_write(io_ctx, ind_vb, 0u, (unsigned)sizeof(k_quad10), k_quad10);
            SweetRenderPipelineConfig cfg10 = cfg;
            cfg10.format = 90u; cfg10.write_mask = 0xFu;
            SweetMetalGalliumRenderPipeline *rp10 = NULL;
            if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_vs", NULL, 0u,
                    k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_fs", NULL, 0u,
                    &cfg10, &rp10, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp10) {
                SweetRenderPass p10;
                memset(&p10, 0, sizeof(p10));
                p10.target.handle = M6_RT_LOCAL_RGB10A2_HDL; p10.target.width = 16u; p10.target.height = 16u;
                p10.target.pitch = 16u * 4u; p10.target.format = 90u;
                p10.color_mask = 1u; p10.load_action = 2u; p10.store_action = 1u; p10.clear[3] = 1.0;
                SweetRenderDraw d10;
                memset(&d10, 0, sizeof(d10));
                d10.primitive = 4u; d10.first = 0u; d10.count = 4u; d10.instances = 1u;
                d10.width = 16.0; d10.height = 16.0; d10.zfar = 1.0;
                d10.scissor_width = 16u; d10.scissor_height = 16u;
                SweetShaderBufferBinding vbb10 = { .handle = M6_RT_LOCAL_IND_VB_HDL, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(k_quad10) };
                if (sweet_metal_rt_render_draw_multi_vp(&ops, &ctr, rp10, &p10, NULL, NULL, NULL,
                        NULL, NULL, NULL, &d10, NULL, &vbb10, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0) {
                    SweetMetalBlitBufferTexture t2b10;
                    memset(&t2b10, 0, sizeof(t2b10));
                    t2b10.texture = p10.target;
                    t2b10.buffer.handle = M6_RT_LOCAL_M12_DB_HDL; t2b10.buffer.bytes = 16u * 16u * 4u;
                    t2b10.bytes_per_row = 16u * 4u; t2b10.width = 16u; t2b10.height = 16u; t2b10.depth = 1u;
                    if (sweet_metal_rt_blit_copy_texture_to_buffer(&ops, &t2b10, &seq) == 0) {
                        struct pipe_transfer *tx = NULL;
                        const uint32_t *px = (const uint32_t *)pipe_buffer_map_range(io_ctx, m12_db, 0u, 16u * 16u * 4u, PIPE_MAP_READ, &tx);
                        if (px && tx) {
                            uint32_t w = px[8u * 16u + 8u];
                            uint32_t r10 = w & 0x3FFu;
                            uint32_t g10 = (w >> 10) & 0x3FFu;
                            uint32_t b10 = (w >> 20) & 0x3FFu;
                            uint32_t a2  = (w >> 30) & 0x3u;
                            if (rules45_ok && r10 >= 766u && r10 <= 768u && g10 >= 255u && g10 <= 257u &&
                                b10 >= 511u && b10 <= 513u && a2 == 3u) {
                                r_px++;
                            }
                            pipe_buffer_unmap(io_ctx, tx);
                        }
                    }
                }
                sweetgl_metal_air_render_destroy(rp10);
            }
            /* 45B: R32Uint (53) B->T -> T->T -> T->B + pure-uint RT clear */
            {
                uint32_t ids[256];
                for (uint32_t i = 0u; i < 256u; ++i) ids[i] = 0xCAFE0000u | i;
                pipe_buffer_write(io_ctx, m12_sb, 0u, (unsigned)sizeof(ids), ids);
                SweetShaderTextureBinding tb_a = { 0 };
                tb_a.handle = M6_RT_LOCAL_R32U_A_HDL; tb_a.width = 16u; tb_a.height = 16u; tb_a.pitch = 16u * 4u; tb_a.format = 53u;
                SweetShaderTextureBinding tb_b = { 0 };
                tb_b.handle = M6_RT_LOCAL_R32U_B_HDL; tb_b.width = 16u; tb_b.height = 16u; tb_b.pitch = 16u * 4u; tb_b.format = 53u;
                SweetMetalBlitBufferTexture b2t = { 0 };
                b2t.buffer.handle = M6_RT_LOCAL_M12_SB_HDL; b2t.buffer.bytes = (uint32_t)sizeof(ids);
                b2t.texture = tb_a; b2t.bytes_per_row = 16u * 4u; b2t.width = 16u; b2t.height = 16u; b2t.depth = 1u;
                SweetMetalBlitCopyTexture t2t = { 0 };
                t2t.source = tb_a; t2t.destination = tb_b; t2t.width = 16u; t2t.height = 16u; t2t.depth = 1u;
                SweetMetalBlitBufferTexture t2b = { 0 };
                t2b.texture = tb_b; t2b.buffer.handle = M6_RT_LOCAL_M12_DB_HDL; t2b.buffer.bytes = (uint32_t)sizeof(ids);
                t2b.bytes_per_row = 16u * 4u; t2b.width = 16u; t2b.height = 16u; t2b.depth = 1u;
                if (sweet_metal_rt_blit_copy_buffer_to_texture(&ops, &b2t, &seq) == 0 &&
                    sweet_metal_rt_blit_copy_texture(&ops, &t2t, &seq) == 0 &&
                    sweet_metal_rt_blit_copy_texture_to_buffer(&ops, &t2b, &seq) == 0) {
                    struct pipe_transfer *tx = NULL;
                    const uint32_t *out = (const uint32_t *)pipe_buffer_map_range(io_ctx, m12_db, 0u, (unsigned)sizeof(ids), PIPE_MAP_READ, &tx);
                    if (out && tx) {
                        if (memcmp(out, ids, sizeof(ids)) == 0) blit_ok++;
                        pipe_buffer_unmap(io_ctx, tx);
                    }
                }
                SweetRenderPipelineConfig cfg_u32 = cfg;
                cfg_u32.format = 53u; cfg_u32.write_mask = 0xFu;
                SweetMetalGalliumRenderPipeline *rp_u32 = NULL;
                if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                        k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_vs", NULL, 0u,
                        k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_fs", NULL, 0u,
                        &cfg_u32, &rp_u32, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp_u32) {
                    SweetRenderPass pu = { 0 };
                    pu.target = tb_a; pu.color_mask = 1u; pu.load_action = 2u; pu.store_action = 1u; pu.clear[0] = 42.0;
                    SweetRenderDraw du = { 0 };
                    du.primitive = 4u; du.first = 0u; du.count = 4u; du.instances = 1u;
                    du.width = 16.0; du.height = 16.0; du.zfar = 1.0;
                    du.scissor_x = 0u; du.scissor_y = 0u; du.scissor_width = 1u; du.scissor_height = 1u;
                    SweetShaderBufferBinding vbbu = { .handle = M6_RT_LOCAL_IND_VB_HDL, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(k_quad10) };
                    if (sweet_metal_rt_render_draw_multi_vp(&ops, NULL, rp_u32, &pu, NULL, NULL, NULL,
                            NULL, NULL, NULL, &du, NULL, &vbbu, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0) {
                        SweetMetalBlitBufferTexture t2bc = { 0 };
                        t2bc.texture = tb_a; t2bc.buffer.handle = M6_RT_LOCAL_M12_DB_HDL; t2bc.buffer.bytes = (uint32_t)sizeof(ids);
                        t2bc.bytes_per_row = 16u * 4u; t2bc.width = 16u; t2bc.height = 16u; t2bc.depth = 1u;
                        if (sweet_metal_rt_blit_copy_texture_to_buffer(&ops, &t2bc, &seq) == 0) {
                            struct pipe_transfer *tx = NULL;
                            const uint32_t *out = (const uint32_t *)pipe_buffer_map_range(io_ctx, m12_db, 0u, (unsigned)sizeof(ids), PIPE_MAP_READ, &tx);
                            if (out && tx) {
                                if (out[8u * 16u + 8u] == 42u) r_px++;
                                pipe_buffer_unmap(io_ctx, tx);
                            }
                        }
                    }
                    sweetgl_metal_air_render_destroy(rp_u32);
                }
            }
            /* 45C: RG32Uint (103, 8 B/px) B->T -> T->B */
            {
                uint32_t rg_in[512];
                for (uint32_t i = 0u; i < 256u; ++i) {
                    rg_in[i * 2u + 0u] = 0x11220000u | i;
                    rg_in[i * 2u + 1u] = 0x55660000u | (255u - i);
                }
                pipe_buffer_write(io_ctx, m12_sb, 0u, (unsigned)sizeof(rg_in), rg_in);
                SweetShaderTextureBinding tb_rg = { 0 };
                tb_rg.handle = M6_RT_LOCAL_RG32U_HDL; tb_rg.width = 16u; tb_rg.height = 16u; tb_rg.pitch = 16u * 8u; tb_rg.format = 103u;
                SweetMetalBlitBufferTexture b2t = { 0 };
                b2t.buffer.handle = M6_RT_LOCAL_M12_SB_HDL; b2t.buffer.bytes = (uint32_t)sizeof(rg_in);
                b2t.texture = tb_rg; b2t.bytes_per_row = 16u * 8u; b2t.width = 16u; b2t.height = 16u; b2t.depth = 1u;
                SweetMetalBlitBufferTexture t2b = { 0 };
                t2b.texture = tb_rg; t2b.buffer.handle = M6_RT_LOCAL_M12_DB_HDL; t2b.buffer.bytes = (uint32_t)sizeof(rg_in);
                t2b.bytes_per_row = 16u * 8u; t2b.width = 16u; t2b.height = 16u; t2b.depth = 1u;
                if (sweet_metal_rt_blit_copy_buffer_to_texture(&ops, &b2t, &seq) == 0 &&
                    sweet_metal_rt_blit_copy_texture_to_buffer(&ops, &t2b, &seq) == 0) {
                    struct pipe_transfer *tx = NULL;
                    const uint32_t *out = (const uint32_t *)pipe_buffer_map_range(io_ctx, m12_db, 0u, (unsigned)sizeof(rg_in), PIPE_MAP_READ, &tx);
                    if (out && tx) {
                        if (memcmp(out, rg_in, sizeof(rg_in)) == 0) blit_ok++;
                        pipe_buffer_unmap(io_ctx, tx);
                    }
                }
            }
            /* 45D: RGBA8Uint (73, 4 B/px) B->T -> T->T -> T->B */
            {
                uint8_t u8_in[1024];
                for (uint32_t i = 0u; i < 256u; ++i) {
                    u8_in[i * 4u + 0u] = (uint8_t)(i & 0xFFu);
                    u8_in[i * 4u + 1u] = (uint8_t)((i * 3u + 17u) & 0xFFu);
                    u8_in[i * 4u + 2u] = (uint8_t)((i * 7u + 33u) & 0xFFu);
                    u8_in[i * 4u + 3u] = 200u;
                }
                pipe_buffer_write(io_ctx, m12_sb, 0u, (unsigned)sizeof(u8_in), u8_in);
                SweetShaderTextureBinding tb_a = { 0 };
                tb_a.handle = M6_RT_LOCAL_RGBA8U_A_HDL; tb_a.width = 16u; tb_a.height = 16u; tb_a.pitch = 16u * 4u; tb_a.format = 73u;
                SweetShaderTextureBinding tb_b = { 0 };
                tb_b.handle = M6_RT_LOCAL_RGBA8U_B_HDL; tb_b.width = 16u; tb_b.height = 16u; tb_b.pitch = 16u * 4u; tb_b.format = 73u;
                SweetMetalBlitBufferTexture b2t = { 0 };
                b2t.buffer.handle = M6_RT_LOCAL_M12_SB_HDL; b2t.buffer.bytes = (uint32_t)sizeof(u8_in);
                b2t.texture = tb_a; b2t.bytes_per_row = 16u * 4u; b2t.width = 16u; b2t.height = 16u; b2t.depth = 1u;
                SweetMetalBlitCopyTexture t2t = { 0 };
                t2t.source = tb_a; t2t.destination = tb_b; t2t.width = 16u; t2t.height = 16u; t2t.depth = 1u;
                SweetMetalBlitBufferTexture t2b = { 0 };
                t2b.texture = tb_b; t2b.buffer.handle = M6_RT_LOCAL_M12_DB_HDL; t2b.buffer.bytes = (uint32_t)sizeof(u8_in);
                t2b.bytes_per_row = 16u * 4u; t2b.width = 16u; t2b.height = 16u; t2b.depth = 1u;
                if (sweet_metal_rt_blit_copy_buffer_to_texture(&ops, &b2t, &seq) == 0 &&
                    sweet_metal_rt_blit_copy_texture(&ops, &t2t, &seq) == 0 &&
                    sweet_metal_rt_blit_copy_texture_to_buffer(&ops, &t2b, &seq) == 0) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *out = (const uint8_t *)pipe_buffer_map_range(io_ctx, m12_db, 0u, (unsigned)sizeof(u8_in), PIPE_MAP_READ, &tx);
                    if (out && tx) {
                        if (memcmp(out, u8_in, sizeof(u8_in)) == 0) blit_ok++;
                        pipe_buffer_unmap(io_ctx, tx);
                    }
                }
            }
        }
        /* Render 26 (M12-r1): Native PerInstance stepRate > 1 (instance_divisor = 2) */
        if (rt_tex && m12_vb0 && m12_vb1 && m12_vb2) {
            static const float k_pos46[8]  = { -0.4f,-0.4f,  0.4f,-0.4f, -0.4f,0.4f,  0.4f,0.4f };
            static const float k_off46[8]  = { -0.5f,0.5f,  0.5f,0.5f, -0.5f,-0.5f,  0.5f,-0.5f };
            static const float k_col46[8]  = { 1.0f,0.0f,0.0f,1.0f,  0.0f,1.0f,0.0f,1.0f };
            pipe_buffer_write(io_ctx, m12_vb0, 0u, (unsigned)sizeof(k_pos46), k_pos46);
            pipe_buffer_write(io_ctx, m12_vb1, 0u, (unsigned)sizeof(k_off46), k_off46);
            pipe_buffer_write(io_ctx, m12_vb2, 0u, (unsigned)sizeof(k_col46), k_col46);
            SweetMetalVertexDescriptor vd46;
            memset(&vd46, 0, sizeof(vd46));
            vd46.attribute_count = 3u;
            vd46.attributes[0].attrib_index = 0u; vd46.attributes[0].format = 29u; vd46.attributes[0].offset = 0u; vd46.attributes[0].buffer_index = 0u;
            vd46.attributes[1].attrib_index = 1u; vd46.attributes[1].format = 29u; vd46.attributes[1].offset = 0u; vd46.attributes[1].buffer_index = 1u;
            vd46.attributes[2].attrib_index = 2u; vd46.attributes[2].format = 31u; vd46.attributes[2].offset = 0u; vd46.attributes[2].buffer_index = 2u;
            vd46.layout_count = 3u;
            vd46.layouts[0].buffer_index = 0u; vd46.layouts[0].stride = 8u;  vd46.layouts[0].step_function = 1u; vd46.layouts[0].step_rate = 1u;
            vd46.layouts[1].buffer_index = 1u; vd46.layouts[1].stride = 8u;  vd46.layouts[1].step_function = 2u; vd46.layouts[1].step_rate = 1u;
            vd46.layouts[2].buffer_index = 2u; vd46.layouts[2].stride = 16u; vd46.layouts[2].step_function = 2u; vd46.layouts[2].step_rate = 2u;
            SweetMetalGalliumRenderPipeline *rp46 = NULL;
            int draw46_ok = 0;
            if (sweet_metal_rt_vertex_desc_eligible(&vd46) &&
                sweetgl_metal_air_render_create_with_vdesc(
                    k_m12_r1_shaders_air_bc, sizeof(k_m12_r1_shaders_air_bc), "m12_r1_steprate_vs", NULL, 0u,
                    k_m12_r1_shaders_air_bc, sizeof(k_m12_r1_shaders_air_bc), "m12_r1_steprate_fs", NULL, 0u,
                    &cfg, &vd46, &rp46, err, sizeof(err)) == SWEET_MG_OK && rp46) {
                SweetRenderPass p46 = pass;
                p46.load_action = 2u; p46.store_action = 1u; p46.clear[0] = 0.0; p46.clear[1] = 0.0; p46.clear[2] = 0.0; p46.clear[3] = 1.0;
                SweetRenderDraw d46 = { 0 };
                d46.primitive = 4u; d46.first = 0u; d46.count = 4u; d46.instances = 4u;
                d46.width = (double)SWEET_M5_R3_GFX_WIDTH; d46.height = (double)SWEET_M5_R3_GFX_HEIGHT; d46.zfar = 1.0;
                d46.scissor_width = SWEET_M5_R3_GFX_WIDTH; d46.scissor_height = SWEET_M5_R3_GFX_HEIGHT;
                SweetShaderBufferBinding vbs46[3] = {
                    { .handle = M6_RT_LOCAL_M12_VB0_HDL, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(k_pos46) },
                    { .handle = M6_RT_LOCAL_M12_VB1_HDL, .index = 1u, .offset = 0u, .bytes = (uint32_t)sizeof(k_off46) },
                    { .handle = M6_RT_LOCAL_M12_VB2_HDL, .index = 2u, .offset = 0u, .bytes = (uint32_t)sizeof(k_col46) },
                };
                if (sweet_metal_rt_render_draw_multi_vp(&ops, &ctr, rp46, &p46, NULL, NULL, NULL,
                        NULL, NULL, NULL, &d46, NULL, vbs46, 3u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *pm = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &tx);
                    if (pm && tx) {
                        const uint8_t *q0 = pm + 16u * tx->stride + 16u * 4u;
                        const uint8_t *q1 = pm + 16u * tx->stride + 48u * 4u;
                        const uint8_t *q2 = pm + 48u * tx->stride + 16u * 4u;
                        const uint8_t *q3 = pm + 48u * tx->stride + 48u * 4u;
                        draw46_ok = (q0[0] >= 252u && q0[1] <= 3u && q0[2] <= 3u && q0[3] >= 252u &&
                                     q1[0] >= 252u && q1[1] <= 3u && q1[2] <= 3u && q1[3] >= 252u &&
                                     q2[0] <= 3u && q2[1] >= 252u && q2[2] <= 3u && q2[3] >= 252u &&
                                     q3[0] <= 3u && q3[1] >= 252u && q3[2] <= 3u && q3[3] >= 252u);
                        pipe_texture_unmap(io_ctx, tx);
                    }
                }
                sweetgl_metal_air_render_destroy(rp46);
            }
            SweetMetalVertexDescriptor vd_bad0 = vd46; vd_bad0.layouts[2].step_rate = 0u;
            SweetMetalVertexDescriptor vd_const = vd46; vd_const.layouts[2].step_function = 0u; vd_const.layouts[2].step_rate = 0u;
            SweetMetalGalliumRenderPipeline *neg46 = NULL;
            int nr0 = sweetgl_metal_air_render_create_with_vdesc(
                k_m12_r1_shaders_air_bc, sizeof(k_m12_r1_shaders_air_bc), "m12_r1_steprate_vs", NULL, 0u,
                k_m12_r1_shaders_air_bc, sizeof(k_m12_r1_shaders_air_bc), "m12_r1_steprate_fs", NULL, 0u,
                &cfg, &vd_bad0, &neg46, err, sizeof(err));
            int nr1 = sweetgl_metal_air_render_create_with_vdesc(
                k_m12_r1_shaders_air_bc, sizeof(k_m12_r1_shaders_air_bc), "m12_r1_steprate_vs", NULL, 0u,
                k_m12_r1_shaders_air_bc, sizeof(k_m12_r1_shaders_air_bc), "m12_r1_steprate_fs", NULL, 0u,
                &cfg, &vd_const, &neg46, err, sizeof(err));
            if (draw46_ok && nr0 == SWEET_MG_FALLBACK_GLES && nr1 == SWEET_MG_FALLBACK_GLES &&
                neg46 == NULL && !sweet_metal_rt_vertex_desc_eligible(&vd_bad0) &&
                !sweet_metal_rt_vertex_desc_eligible(&vd_const)) {
                r_px++;
            }
        }
        /* Render 27 (M12-r1): Native Multi-Viewport / Multi-Scissor Arrays (4x, 16x max + negative) */
        if (rt_tex && ind_vb) {
            static const float k_quad47[32] = {
                -1.f, -1.f, 0.f, 1.f,  0.0f, 0.5f, 1.0f, 1.0f,
                 1.f, -1.f, 0.f, 1.f,  0.0f, 0.5f, 1.0f, 1.0f,
                -1.f,  1.f, 0.f, 1.f,  0.0f, 0.5f, 1.0f, 1.0f,
                 1.f,  1.f, 0.f, 1.f,  0.0f, 0.5f, 1.0f, 1.0f,
            };
            pipe_buffer_write(io_ctx, ind_vb, 0u, (unsigned)sizeof(k_quad47), k_quad47);
            SweetMetalGalliumRenderPipeline *rp47 = NULL;
            if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_vs", NULL, 0u,
                    k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_fs", NULL, 0u,
                    &cfg, &rp47, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp47) {
                SweetRenderPass p47 = pass;
                p47.load_action = 2u; p47.store_action = 1u; p47.clear[0] = 0.0; p47.clear[1] = 0.0; p47.clear[2] = 0.0; p47.clear[3] = 1.0;
                SweetRenderDraw d47 = { 0 };
                d47.primitive = 4u; d47.first = 0u; d47.count = 4u; d47.instances = 1u;
                d47.width = (double)SWEET_M5_R3_GFX_WIDTH; d47.height = (double)SWEET_M5_R3_GFX_HEIGHT; d47.zfar = 1.0;
                d47.scissor_width = SWEET_M5_R3_GFX_WIDTH; d47.scissor_height = SWEET_M5_R3_GFX_HEIGHT;
                SweetShaderBufferBinding vbb47 = { .handle = M6_RT_LOCAL_IND_VB_HDL, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(k_quad47) };
                SweetMetalViewport vps4[4] = {
                    { 8.0,  8.0,  24.0, 24.0, 0.0, 1.0 },
                    { 32.0, 8.0,  24.0, 24.0, 0.0, 1.0 },
                    { 8.0,  32.0, 24.0, 24.0, 0.0, 1.0 },
                    { 32.0, 32.0, 24.0, 24.0, 0.0, 1.0 },
                };
                SweetMetalScissorRect scs4[4] = {
                    { 12u, 12u, 16u, 16u }, { 36u, 12u, 16u, 16u },
                    { 12u, 36u, 16u, 16u }, { 36u, 36u, 16u, 16u },
                };
                SweetMetalViewportScissorArray arr4 = { vps4, 4u, scs4, 4u };
                int draw4_ok = 0;
                if (sweet_metal_rt_render_draw_multi_vp(&ops, &ctr, rp47, &p47, NULL, NULL, NULL, NULL, NULL, &arr4,
                        &d47, NULL, &vbb47, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *pm = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &tx);
                    if (pm && tx) {
                        const uint8_t *pin = pm + 20u * tx->stride + 20u * 4u;
                        const uint8_t *psc = pm + 10u * tx->stride + 10u * 4u;
                        const uint8_t *pvp = pm + 50u * tx->stride + 50u * 4u;
                        draw4_ok = (pin[0] <= 3u && pin[1] >= 125u && pin[1] <= 131u && pin[2] >= 252u && pin[3] >= 252u &&
                                    psc[0] <= 3u && psc[1] <= 3u && psc[2] <= 3u && psc[3] >= 252u &&
                                    pvp[0] <= 3u && pvp[1] <= 3u && pvp[2] <= 3u && pvp[3] >= 252u);
                        pipe_texture_unmap(io_ctx, tx);
                    }
                }
                SweetMetalViewport vps16[SWEET_MG_MAX_VIEWPORTS];
                SweetMetalScissorRect scs16[SWEET_MG_MAX_VIEWPORTS];
                for (uint32_t i = 0u; i < SWEET_MG_MAX_VIEWPORTS; ++i) {
                    vps16[i].x = 0.0; vps16[i].y = 0.0;
                    vps16[i].width = (double)SWEET_M5_R3_GFX_WIDTH; vps16[i].height = (double)SWEET_M5_R3_GFX_HEIGHT;
                    vps16[i].znear = 0.0; vps16[i].zfar = 1.0;
                    scs16[i].x = 0u; scs16[i].y = 0u;
                    scs16[i].width = SWEET_M5_R3_GFX_WIDTH; scs16[i].height = SWEET_M5_R3_GFX_HEIGHT;
                }
                SweetMetalViewportScissorArray arr16 = { vps16, SWEET_MG_MAX_VIEWPORTS, scs16, SWEET_MG_MAX_VIEWPORTS };
                int max16_ok = 0;
                if (sweet_metal_rt_render_draw_multi_vp(&ops, NULL, rp47, &p47, NULL, NULL, NULL, NULL, NULL, &arr16,
                        &d47, NULL, &vbb47, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *pm = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &tx);
                    if (pm && tx) {
                        const uint8_t *p32 = pm + 32u * tx->stride + 32u * 4u;
                        max16_ok = (p32[0] <= 3u && p32[1] >= 125u && p32[1] <= 131u && p32[2] >= 252u && p32[3] >= 252u);
                        pipe_texture_unmap(io_ctx, tx);
                    }
                }
                SweetMetalViewportScissorArray bad0 = { vps16, SWEET_MG_MAX_VIEWPORTS + 1u, NULL, 0u };
                SweetMetalViewportScissorArray bad1 = { NULL, 0u, scs16, SWEET_MG_MAX_VIEWPORTS + 1u };
                SweetMetalViewportScissorArray bad2 = { NULL, 2u, NULL, 0u };
                SweetMetalViewportScissorArray bad3 = { NULL, 0u, NULL, 2u };
                SweetMetalViewport bad_dim_v[1] = {{ 0.0, 0.0, -4.0, 16.0, 0.0, 1.0 }};
                SweetMetalViewportScissorArray bad4 = { bad_dim_v, 1u, NULL, 0u };
                int n0 = sweet_metal_rt_render_draw_multi_vp(&ops, NULL, rp47, &p47, NULL, NULL, NULL, NULL, NULL, &bad0, &d47, NULL, &vbb47, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                int n1 = sweet_metal_rt_render_draw_multi_vp(&ops, NULL, rp47, &p47, NULL, NULL, NULL, NULL, NULL, &bad1, &d47, NULL, &vbb47, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                int n2 = sweet_metal_rt_render_draw_multi_vp(&ops, NULL, rp47, &p47, NULL, NULL, NULL, NULL, NULL, &bad2, &d47, NULL, &vbb47, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                int n3 = sweet_metal_rt_render_draw_multi_vp(&ops, NULL, rp47, &p47, NULL, NULL, NULL, NULL, NULL, &bad3, &d47, NULL, &vbb47, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                int n4 = sweet_metal_rt_render_draw_multi_vp(&ops, NULL, rp47, &p47, NULL, NULL, NULL, NULL, NULL, &bad4, &d47, NULL, &vbb47, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                if (draw4_ok && max16_ok &&
                    n0 == SWEET_MG_ERR_INVALID_ARG && n1 == SWEET_MG_ERR_INVALID_ARG &&
                    n2 == SWEET_MG_ERR_INVALID_ARG && n3 == SWEET_MG_ERR_INVALID_ARG &&
                    n4 == SWEET_MG_ERR_INVALID_ARG) {
                    r_px++;
                }
                sweetgl_metal_air_render_destroy(rp47);
            }
        }
        /* Render 28 (M12-r2): Native Hardware Compressed Textures (ASTC 4x4/8x8/sRGB + ETC2_RGB8 + EAC_RGBA8) */
        if (rt_tex && m12_sb && qvb && ib16 && t_astc4 && t_astc8 && t_astc_srgb && t_etc2 && t_eac) {
            int rules_ok = (sweet_metal_rt_texture_format_supported(178u) &&
                            sweet_metal_rt_texture_format_supported(180u) &&
                            sweet_metal_rt_texture_format_supported(186u) &&
                            sweet_metal_rt_texture_format_supported(204u) &&
                            sweet_metal_rt_texture_format_supported(214u) &&
                            !sweet_metal_rt_color_target_format_supported(178u) &&
                            !sweet_metal_rt_color_target_format_supported(180u) &&
                            !sweet_metal_rt_color_target_format_supported(186u) &&
                            !sweet_metal_rt_color_target_format_supported(204u) &&
                            !sweet_metal_rt_color_target_format_supported(214u));
            static const float k_quad49[32] = {
                -1.0f,  1.0f, 0.0f, 1.0f,   0.0f, 0.0f, 0.0f, 0.0f,
                 1.0f,  1.0f, 0.0f, 1.0f,   1.0f, 0.0f, 0.0f, 0.0f,
                -1.0f, -1.0f, 0.0f, 1.0f,   0.0f, 1.0f, 0.0f, 0.0f,
                 1.0f, -1.0f, 0.0f, 1.0f,   1.0f, 1.0f, 0.0f, 0.0f,
            };
            pipe_buffer_write(io_ctx, qvb, 0u, (unsigned)sizeof(k_quad49), k_quad49);
            SweetMetalGalliumRenderPipeline *rp49 = NULL;
            if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_tex_vs", NULL, 0u,
                    k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_tex_fs", NULL, 0u,
                    &cfg, &rp49, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp49) {
                SweetShaderBufferBinding vbb49 = { .handle = M6_RT_LOCAL_QVB_HANDLE, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(k_quad49) };
                SweetRenderIndexedDraw idx49 = { .index_buffer_handle = M6_RT_LOCAL_IB_HANDLE, .index_type = 0u, .index_buffer_offset = 0u, .index_count = 6u, .base_vertex = 0, .base_instance = 0u };
                SweetShaderSamplerBinding sb49;
                memset(&sb49, 0, sizeof(sb49));
                sb49.index = 0u; sb49.stage = 2u; sb49.normalized = 1u; sb49.maximum_lod = 1000.0f;
                SweetRenderPass p49 = pass;
                p49.clear[0] = 0.0; p49.clear[1] = 0.0; p49.clear[2] = 0.0; p49.clear[3] = 1.0;
                SweetRenderDraw d49 = draw;
                d49.primitive = 3u; d49.count = 0u; d49.instances = 1u;

                uint8_t blk_a4[64], blk_a8[64], blk_srgb[64], blk_etc2[32], blk_eac[64];
                memset(blk_a4, 0, sizeof(blk_a4)); memset(blk_a8, 0, sizeof(blk_a8));
                memset(blk_srgb, 0, sizeof(blk_srgb)); memset(blk_etc2, 0, sizeof(blk_etc2));
                memset(blk_eac, 0, sizeof(blk_eac));
                for (int i = 0; i < 4; ++i) {
                    m12r2_fill_astc_void_extent(blk_a4 + i * 16, 255u, 64u, 128u, 255u);
                    m12r2_fill_astc_void_extent(blk_a8 + i * 16, 32u, 224u, 96u, 255u);
                    m12r2_fill_astc_void_extent(blk_srgb + i * 16, 188u, 188u, 188u, 255u);
                    m12r2_fill_etc2_rgb8_solid(blk_etc2 + i * 8, 16u, 8u, 24u);
                    blk_eac[i * 16 + 0] = 128u; blk_eac[i * 16 + 1] = 0u;
                    m12r2_fill_etc2_rgb8_solid(blk_eac + i * 16 + 8, 16u, 8u, 24u);
                }
                struct {
                    uint32_t hdl, fmt, w, h, bpr, total;
                    const uint8_t *data;
                    uint8_t exp[4];
                    uint8_t tol;
                } k_c49[5] = {
                    { M6_RT_LOCAL_ASTC4_HDL,     204u,  8u,  8u, 32u, 64u, blk_a4,   {255u, 64u, 128u, 255u}, 2u },
                    { M6_RT_LOCAL_ASTC8_HDL,     214u, 16u, 16u, 32u, 64u, blk_a8,   { 32u, 224u,  96u, 255u}, 2u },
                    { M6_RT_LOCAL_ASTC_SRGB_HDL, 186u,  8u,  8u, 32u, 64u, blk_srgb, {128u, 128u, 128u, 255u}, 3u },
                    { M6_RT_LOCAL_ETC2_HDL,      180u,  8u,  8u, 16u, 32u, blk_etc2, {134u,  68u, 200u, 255u}, 2u },
                    { M6_RT_LOCAL_EAC_HDL,       178u,  8u,  8u, 32u, 64u, blk_eac,  {134u,  68u, 200u, 128u}, 2u },
                };
                int up_ok[5] = {0, 0, 0, 0, 0};
                int px_ok[5] = {0, 0, 0, 0, 0};
                uint8_t got[5][4];
                memset(got, 0, sizeof(got));
                for (int ci = 0; ci < 5; ++ci) {
                    pipe_buffer_write(io_ctx, m12_sb, 0u, k_c49[ci].total, k_c49[ci].data);
                    SweetMetalBlitBufferTexture b2t;
                    memset(&b2t, 0, sizeof(b2t));
                    b2t.buffer.handle = M6_RT_LOCAL_M12_SB_HDL; b2t.buffer.bytes = 512u;
                    b2t.texture.handle = k_c49[ci].hdl;
                    b2t.texture.width = k_c49[ci].w; b2t.texture.height = k_c49[ci].h;
                    b2t.texture.format = k_c49[ci].fmt;
                    b2t.bytes_per_row = k_c49[ci].bpr;
                    b2t.width = k_c49[ci].w; b2t.height = k_c49[ci].h; b2t.depth = 1u;
                    if (sweet_metal_rt_blit_copy_buffer_to_texture(&ops, &b2t, &seq) == 0) {
                        up_ok[ci] = 1;
                        SweetShaderTextureBinding tb;
                        memset(&tb, 0, sizeof(tb));
                        tb.handle = k_c49[ci].hdl; tb.index = 0u; tb.stage = 2u;
                        tb.width = k_c49[ci].w; tb.height = k_c49[ci].h; tb.format = k_c49[ci].fmt;
                        uint32_t prev_spy = spy_r;
                        if (sweet_metal_rt_render_draw_ex(&ops, (ci == 0) ? &ctr : NULL, rp49,
                                m6_spy_gles_render, &spy_r, &p49, NULL, &d49, &idx49,
                                &vbb49, 1u, NULL, 0u, &tb, 1u, &sb49, 1u, &seq) == 0 && spy_r == prev_spy) {
                            struct pipe_transfer *tx = NULL;
                            const uint8_t *pm = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &tx);
                            if (pm && tx) {
                                const uint8_t *pc = pm + 32u * tx->stride + 32u * 4u;
                                memcpy(got[ci], pc, 4u);
                                px_ok[ci] = m12r2_rgba_near(pc, k_c49[ci].exp[0], k_c49[ci].exp[1], k_c49[ci].exp[2], k_c49[ci].exp[3], k_c49[ci].tol);
                                pipe_texture_unmap(io_ctx, tx);
                            }
                        }
                    }
                }
                /* Negative Contract-7 checks: compressed formats rejected as Color RT, generateMipmaps, and t2b */
                SweetRenderPipelineConfig cfg_bad = cfg;
                cfg_bad.format = 204u;
                SweetMetalGalliumRenderPipeline *bad_rp = NULL;
                int rc_rt_astc = sweetgl_metal_air_render_create(
                    k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_tex_vs",
                    k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_tex_fs",
                    &cfg_bad, &bad_rp, err, sizeof(err));
                SweetRenderPass p_bad = p49;
                p_bad.target.handle = M6_RT_LOCAL_ASTC4_HDL;
                p_bad.target.format = 204u; p_bad.target.width = 8u; p_bad.target.height = 8u;
                int rc_draw_bad = sweetgl_metal_gallium_draw_render_ex(
                    rp49, &p_bad, NULL, &d49, &idx49, &vbb49, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                SweetShaderTextureBinding tb_bad_mip;
                memset(&tb_bad_mip, 0, sizeof(tb_bad_mip));
                tb_bad_mip.handle = M6_RT_LOCAL_ASTC4_HDL; tb_bad_mip.width = 8u; tb_bad_mip.height = 8u; tb_bad_mip.format = 204u;
                int rc_bad_mip = sweetgl_metal_gallium_blit_generate_mipmaps(&tb_bad_mip, &seq);
                SweetMetalBlitBufferTexture t2b_bad;
                memset(&t2b_bad, 0, sizeof(t2b_bad));
                t2b_bad.buffer.handle = M6_RT_LOCAL_M12_DB_HDL; t2b_bad.buffer.bytes = 512u;
                t2b_bad.texture = tb_bad_mip; t2b_bad.bytes_per_row = 32u;
                t2b_bad.width = 8u; t2b_bad.height = 8u; t2b_bad.depth = 1u;
                int rc_bad_t2b = sweet_metal_rt_blit_copy_texture_to_buffer(&ops, &t2b_bad, &seq);
                int neg49_ok = (rc_rt_astc == SWEET_MG_FALLBACK_GLES && bad_rp == NULL &&
                                rc_draw_bad == SWEET_MG_FALLBACK_GLES &&
                                rc_bad_mip == SWEET_MG_FALLBACK_GLES &&
                                rc_bad_t2b == SWEET_MG_FALLBACK_GLES);

                if (up_ok[0] && up_ok[1] && up_ok[2]) blit_ok++;
                if (up_ok[3] && up_ok[4]) blit_ok++;
                if (px_ok[0] && px_ok[1] && px_ok[2]) r_px++;
                if (rules_ok && px_ok[3] && px_ok[4] && neg49_ok) r_px++;
                if (!(up_ok[0] && up_ok[1] && up_ok[2] && up_ok[3] && up_ok[4] &&
                      px_ok[0] && px_ok[1] && px_ok[2] && px_ok[3] && px_ok[4] && rules_ok && neg49_ok)) {
                    sweet_drm_log("SWEET M12R2 C49 DIAG u=%d%d%d%d%d p=%d%d%d%d%d r=%d n=%d a4=%u,%u,%u,%u s=%u,%u,%u e2=%u,%u,%u ea=%u",
                                  up_ok[0], up_ok[1], up_ok[2], up_ok[3], up_ok[4],
                                  px_ok[0], px_ok[1], px_ok[2], px_ok[3], px_ok[4], rules_ok, neg49_ok,
                                  got[0][0], got[0][1], got[0][2], got[0][3],
                                  got[2][0], got[2][1], got[2][2],
                                  got[3][0], got[3][1], got[3][2], got[4][3]);
                }
                sweetgl_metal_air_render_destroy(rp49);
            }
        }
        /* Render 29 (M12-r2): Advanced Sampler Modes (ClampToBorderColor + MirrorRepeat + maxAnisotropy=8) */
        if (rt_tex && tex_rgba && qvb && ib16) {
            SweetMetalGalliumRenderPipeline *rp50 = NULL;
            if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_tex_vs", NULL, 0u,
                    k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_tex_fs", NULL, 0u,
                    &cfg, &rp50, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp50) {
                SweetShaderBufferBinding vbb50 = { .handle = M6_RT_LOCAL_QVB_HANDLE, .index = 0u, .offset = 0u, .bytes = 128u };
                SweetRenderIndexedDraw idx50 = { .index_buffer_handle = M6_RT_LOCAL_IB_HANDLE, .index_type = 0u, .index_buffer_offset = 0u, .index_count = 6u, .base_vertex = 0, .base_instance = 0u };
                SweetShaderTextureBinding tb50;
                memset(&tb50, 0, sizeof(tb50));
                tb50.handle = M6_RT_LOCAL_TEX_HANDLE; tb50.index = 0u; tb50.stage = 2u;
                tb50.width = 2u; tb50.height = 2u; tb50.format = 70u;
                SweetRenderPass p50 = pass;
                p50.clear[0] = 1.0; p50.clear[1] = 0.0; p50.clear[2] = 1.0; p50.clear[3] = 1.0;
                SweetRenderDraw d50 = draw;
                d50.primitive = 3u; d50.count = 0u; d50.instances = 1u;

                static const float k_oob50[32] = {
                    -1.0f,  1.0f, 0.0f, 1.0f,  -0.5f, -0.5f, 0.0f, 0.0f,
                     1.0f,  1.0f, 0.0f, 1.0f,   1.5f, -0.5f, 0.0f, 0.0f,
                    -1.0f, -1.0f, 0.0f, 1.0f,  -0.5f,  1.5f, 0.0f, 0.0f,
                     1.0f, -1.0f, 0.0f, 1.0f,   1.5f,  1.5f, 0.0f, 0.0f,
                };
                pipe_buffer_write(io_ctx, qvb, 0u, (unsigned)sizeof(k_oob50), k_oob50);

                SweetShaderSamplerBinding sb_w;
                memset(&sb_w, 0, sizeof(sb_w));
                sb_w.index = 0u; sb_w.stage = 2u; sb_w.address_s = 5u; sb_w.address_t = 5u;
                sb_w.normalized = sweet_mg_pack_sampler_ext(1u, SWEET_MG_BORDER_COLOR_OPAQUE_WHITE, 1u);
                sb_w.maximum_lod = 1000.0f;
                uint32_t prev_spy = spy_r;
                int w_ok = 0, tb_ok = 0, ob_ok = 0, mir_ok = 0, aniso_ok = 0;
                uint8_t gw[4] = {0}, gtb[4] = {0}, gob[4] = {0};
                if (sweet_metal_rt_render_draw_ex(&ops, &ctr, rp50, m6_spy_gles_render, &spy_r,
                        &p50, NULL, &d50, &idx50, &vbb50, 1u, NULL, 0u, &tb50, 1u, &sb_w, 1u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *pm = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &tx);
                    if (pm && tx) {
                        const uint8_t *po = pm + 4u * tx->stride + 4u * 4u;
                        const uint8_t *pi = pm + 24u * tx->stride + 24u * 4u;
                        memcpy(gw, po, 4u);
                        w_ok = m12r2_rgba_near(po, 255u, 255u, 255u, 255u, 1u) && m12r2_rgba_near(pi, 255u, 0u, 0u, 255u, 1u);
                        pipe_texture_unmap(io_ctx, tx);
                    }
                }
                SweetShaderSamplerBinding sb_tb = sb_w;
                sb_tb.normalized = sweet_mg_pack_sampler_ext(1u, SWEET_MG_BORDER_COLOR_TRANSPARENT_BLACK, 1u);
                prev_spy = spy_r;
                if (sweet_metal_rt_render_draw_ex(&ops, NULL, rp50, m6_spy_gles_render, &spy_r,
                        &p50, NULL, &d50, &idx50, &vbb50, 1u, NULL, 0u, &tb50, 1u, &sb_tb, 1u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *pm = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &tx);
                    if (pm && tx) {
                        const uint8_t *po = pm + 4u * tx->stride + 4u * 4u;
                        memcpy(gtb, po, 4u);
                        tb_ok = m12r2_rgba_near(po, 0u, 0u, 0u, 0u, 1u);
                        pipe_texture_unmap(io_ctx, tx);
                    }
                }
                SweetShaderSamplerBinding sb_ob = sb_w;
                sb_ob.normalized = sweet_mg_pack_sampler_ext(1u, SWEET_MG_BORDER_COLOR_OPAQUE_BLACK, 1u);
                prev_spy = spy_r;
                if (sweet_metal_rt_render_draw_ex(&ops, NULL, rp50, m6_spy_gles_render, &spy_r,
                        &p50, NULL, &d50, &idx50, &vbb50, 1u, NULL, 0u, &tb50, 1u, &sb_ob, 1u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *pm = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &tx);
                    if (pm && tx) {
                        const uint8_t *po = pm + 4u * tx->stride + 4u * 4u;
                        memcpy(gob, po, 4u);
                        ob_ok = m12r2_rgba_near(po, 0u, 0u, 0u, 255u, 1u);
                        pipe_texture_unmap(io_ctx, tx);
                    }
                }
                static const float k_mir50[32] = {
                    -1.0f,  1.0f, 0.0f, 1.0f,   0.0f, 0.0f, 0.0f, 0.0f,
                     1.0f,  1.0f, 0.0f, 1.0f,   2.0f, 0.0f, 0.0f, 0.0f,
                    -1.0f, -1.0f, 0.0f, 1.0f,   0.0f, 2.0f, 0.0f, 0.0f,
                     1.0f, -1.0f, 0.0f, 1.0f,   2.0f, 2.0f, 0.0f, 0.0f,
                };
                pipe_buffer_write(io_ctx, qvb, 0u, (unsigned)sizeof(k_mir50), k_mir50);
                SweetShaderSamplerBinding sb_mir;
                memset(&sb_mir, 0, sizeof(sb_mir));
                sb_mir.index = 0u; sb_mir.stage = 2u; sb_mir.address_s = 3u; sb_mir.address_t = 3u;
                sb_mir.normalized = sweet_mg_pack_sampler_ext(1u, SWEET_MG_BORDER_COLOR_TRANSPARENT_BLACK, 1u);
                sb_mir.maximum_lod = 1000.0f;
                prev_spy = spy_r;
                if (sweet_metal_rt_render_draw_ex(&ops, NULL, rp50, m6_spy_gles_render, &spy_r,
                        &p50, NULL, &d50, &idx50, &vbb50, 1u, NULL, 0u, &tb50, 1u, &sb_mir, 1u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *pm = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &tx);
                    if (pm && tx) {
                        const uint8_t *q0 = pm + 8u * tx->stride + 8u * 4u;
                        const uint8_t *q1 = pm + 8u * tx->stride + 40u * 4u;
                        const uint8_t *q2 = pm + 8u * tx->stride + 56u * 4u;
                        mir_ok = m12r2_rgba_near(q0, 255u, 0u, 0u, 255u, 1u) &&
                                 m12r2_rgba_near(q1, 0u, 255u, 0u, 255u, 1u) &&
                                 m12r2_rgba_near(q2, 255u, 0u, 0u, 255u, 1u);
                        pipe_texture_unmap(io_ctx, tx);
                    }
                }
                SweetShaderSamplerBinding sb_an = sb_mir;
                sb_an.min_filter = 1u; sb_an.mag_filter = 1u;
                sb_an.normalized = sweet_mg_pack_sampler_ext(1u, SWEET_MG_BORDER_COLOR_TRANSPARENT_BLACK, 8u);
                prev_spy = spy_r;
                if (sweet_metal_rt_render_draw_ex(&ops, NULL, rp50, m6_spy_gles_render, &spy_r,
                        &p50, NULL, &d50, &idx50, &vbb50, 1u, NULL, 0u, &tb50, 1u, &sb_an, 1u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *pm = (const uint8_t *)pipe_texture_map(io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &tx);
                    if (pm && tx) {
                        const uint8_t *q0 = pm + 8u * tx->stride + 8u * 4u;
                        const uint8_t *q1 = pm + 8u * tx->stride + 40u * 4u;
                        const uint8_t *q2 = pm + 8u * tx->stride + 56u * 4u;
                        aniso_ok = (q0[0] > 160u && q1[1] > 160u && q2[0] > 160u);
                        pipe_texture_unmap(io_ctx, tx);
                    }
                }
                SweetShaderSamplerBinding sb_ba = sb_w; sb_ba.address_s = 6u;
                SweetShaderSamplerBinding sb_bb = sb_w; sb_bb.normalized = sweet_mg_pack_sampler_ext(1u, 3u, 1u);
                SweetShaderSamplerBinding sb_bn = sb_w; sb_bn.normalized = sweet_mg_pack_sampler_ext(1u, 0u, 17u);
                int n0 = sweetgl_metal_gallium_draw_render_ex(rp50, &p50, NULL, &d50, &idx50, &vbb50, 1u, NULL, 0u, &tb50, 1u, &sb_ba, 1u, &seq);
                int n1 = sweetgl_metal_gallium_draw_render_ex(rp50, &p50, NULL, &d50, &idx50, &vbb50, 1u, NULL, 0u, &tb50, 1u, &sb_bb, 1u, &seq);
                int n2 = sweetgl_metal_gallium_draw_render_ex(rp50, &p50, NULL, &d50, &idx50, &vbb50, 1u, NULL, 0u, &tb50, 1u, &sb_bn, 1u, &seq);
                int neg50_ok = (n0 == SWEET_MG_FALLBACK_GLES && n1 == SWEET_MG_FALLBACK_GLES && n2 == SWEET_MG_FALLBACK_GLES);
                if (w_ok && tb_ok && ob_ok && mir_ok && aniso_ok && neg50_ok) {
                    r_px++;
                } else {
                    sweet_drm_log("SWEET M12R2 C50 DIAG w=%d tb=%d ob=%d mir=%d an=%d n=%d gw=%u,%u,%u,%u gtb=%u,%u,%u,%u gob=%u,%u,%u,%u",
                                  w_ok, tb_ok, ob_ok, mir_ok, aniso_ok, neg50_ok,
                                  gw[0], gw[1], gw[2], gw[3], gtb[0], gtb[1], gtb[2], gtb[3], gob[0], gob[1], gob[2], gob[3]);
                }
                sweetgl_metal_air_render_destroy(rp50);
            }
        }
        /* M13-r1 Case 52: Compute SSBO Native Atomics (64 threads, 11 ops + float32 Contract-7 reject) */
        {
            const uint32_t kH52Buf = UINT32_C(0x523200D0);
            const uint32_t kH52Out = UINT32_C(0x523200D1);
            struct pipe_resource tmpl_a;
            memset(&tmpl_a, 0, sizeof(tmpl_a));
            tmpl_a.target = PIPE_BUFFER; tmpl_a.format = PIPE_FORMAT_R8_UNORM;
            tmpl_a.width0 = 16u * 4u; tmpl_a.height0 = 1u; tmpl_a.depth0 = 1u; tmpl_a.array_size = 1u;
            tmpl_a.usage = PIPE_USAGE_DEFAULT; tmpl_a.bind = PIPE_BIND_SHADER_BUFFER;
            struct pipe_resource *atom_buf = screen->resource_create(screen, &tmpl_a);
            tmpl_a.width0 = 80u * 4u;
            struct pipe_resource *atom_out = screen->resource_create(screen, &tmpl_a);
            hst.m13_count = 0u;
            if (atom_buf && atom_out) {
                m13_slot_add(&hst, kH52Buf, atom_buf, (uint32_t)PIPE_FORMAT_R8_UNORM);
                m13_slot_add(&hst, kH52Out, atom_out, (uint32_t)PIPE_FORMAT_R8_UNORM);
                uint32_t init_a[16];
                memset(init_a, 0, sizeof(init_a));
                init_a[2] = 0xFFFFFFFFu; init_a[4] = 0xFFFFFFFFu;
                init_a[9] = 1000u; init_a[10] = (uint32_t)((int32_t)-1000);
                pipe_buffer_write(io_ctx, atom_buf, 0u, (unsigned)sizeof(init_a), init_a);
                uint32_t init_o[80];
                memset(init_o, 0, sizeof(init_o));
                for (uint32_t i = 65u; i < 80u; ++i) init_o[i] = 0xCAFE5200u + i;
                pipe_buffer_write(io_ctx, atom_out, 0u, (unsigned)sizeof(init_o), init_o);
                const uint32_t lsz16[3] = { 16u, 1u, 1u };
                const uint32_t grp4[3]  = { 4u, 1u, 1u };
                SweetMetalGalliumComputePipeline *cp52 = NULL;
                int c52_exec_ok = 0, c52_neg_ok = 0;
                uint32_t ra_d[11] = {0};
                if (sweet_metal_rt_compute_prepare(&ops, &ctr, "gallium",
                        k_m13_r1_ssbo_atomics_bc, sizeof(k_m13_r1_ssbo_atomics_bc),
                        "ssbo_atomics_probe", lsz16, NULL, 0u, &cp52, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && cp52) {
                    SweetShaderBufferBinding b52[2] = {
                        { .handle = kH52Buf, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(init_a) },
                        { .handle = kH52Out, .index = 1u, .offset = 0u, .bytes = (uint32_t)sizeof(init_o) },
                    };
                    uint32_t prev_spy = spy_c;
                    if (sweet_metal_rt_compute_dispatch_groups(&ops, &ctr, cp52, m6_spy_gles_compute, &spy_c,
                            b52, 2u, grp4, lsz16, &seq) == 0 && spy_c == prev_spy) {
                        struct pipe_transfer *tx_a = NULL, *tx_o = NULL;
                        const uint32_t *ra = (const uint32_t *)pipe_buffer_map_range(io_ctx, atom_buf, 0u, (unsigned)sizeof(init_a), PIPE_MAP_READ, &tx_a);
                        const uint32_t *ro = (const uint32_t *)pipe_buffer_map_range(io_ctx, atom_out, 0u, (unsigned)sizeof(init_o), PIPE_MAP_READ, &tx_o);
                        if (ra && tx_a && ro && tx_o) {
                            memcpy(ra_d, ra, sizeof(ra_d));
                            uint32_t guard_ok = 0u;
                            for (uint32_t i = 65u; i < 80u; ++i) if (ro[i] == 0xCAFE5200u + i) guard_ok++;
                            int old_ok = 1;
                            for (uint32_t i = 1u; i <= 64u; ++i) if (ro[i] >= 2080u) old_ok = 0;
                            c52_exec_ok = (ra[0] == 2080u && ra[1] == 196u && ra[2] == 685u &&
                                           ra[3] == 0xFFFFFFFFu && ra[4] == 0xFFFF0000u && ra[5] == 0x0000FFFFu &&
                                           ra[6] >= 100u && ra[6] <= 163u && ra[6] == ro[0] &&
                                           ra[7] == 0x13370001u && ra[8] == 1u &&
                                           (int32_t)ra[9] == -32 && (int32_t)ra[10] == 13 &&
                                           guard_ok == 15u && old_ok);
                        }
                        if (tx_o) pipe_buffer_unmap(io_ctx, tx_o);
                        if (tx_a) pipe_buffer_unmap(io_ctx, tx_a);
                    }
                    sweetgl_metal_air_compute_destroy(cp52);
                }
                SweetMetalGalliumComputePipeline *cp52_neg = NULL;
                int rc_f32 = sweetgl_metal_air_compute_create(
                    k_m13_r1_ssbo_atomics_bc, sizeof(k_m13_r1_ssbo_atomics_bc),
                    "ssbo_atomic_f32_neg", lsz16, &cp52_neg, err, sizeof(err));
                if (cp52_neg) sweetgl_metal_air_compute_destroy(cp52_neg);
                c52_neg_ok = (rc_f32 == SWEET_MG_FALLBACK_GLES && cp52_neg == NULL);
                if (c52_exec_ok && c52_neg_ok) {
                    c_ok++;
                } else {
                    sweet_drm_log("SWEET M13 C52 DIAG ex=%d neg=%d a=%u,%u,%u,%x,%x,%x,%u,%x,%u,%d,%d",
                                  c52_exec_ok, c52_neg_ok, ra_d[0], ra_d[1], ra_d[2], ra_d[3], ra_d[4], ra_d[5],
                                  ra_d[6], ra_d[7], ra_d[8], (int)ra_d[9], (int)ra_d[10]);
                }
            }
            hst.m13_count = 0u;
            if (atom_out) pipe_resource_reference(&atom_out, NULL);
            if (atom_buf) pipe_resource_reference(&atom_buf, NULL);
        }
        /* M13-r1 Case 53: Render-to-MipLevel, Render-to-ArraySlice + Depth & MSAA Resolve-to-Slice/Level */
        {
            const uint32_t kH53Mip = UINT32_C(0x523200D4);
            const uint32_t kH53ArrC = UINT32_C(0x523200D5);
            const uint32_t kH53ArrD = UINT32_C(0x523200D6);
            const uint32_t kH53Ms4  = UINT32_C(0x523200D7);
            const uint32_t kH53ResA = UINT32_C(0x523200D8);
            struct pipe_resource t_mip;
            memset(&t_mip, 0, sizeof(t_mip));
            t_mip.target = PIPE_TEXTURE_2D; t_mip.format = PIPE_FORMAT_R8G8B8A8_UNORM;
            t_mip.width0 = 8u; t_mip.height0 = 8u; t_mip.depth0 = 1u; t_mip.array_size = 1u;
            t_mip.last_level = 2u; t_mip.usage = PIPE_USAGE_DEFAULT;
            t_mip.bind = PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW;
            struct pipe_resource *c53_mip = screen->resource_create(screen, &t_mip);
            struct pipe_resource t_arr = t_mip;
            t_arr.target = PIPE_TEXTURE_2D_ARRAY; t_arr.array_size = 4u; t_arr.last_level = 1u;
            struct pipe_resource *c53_arrc = screen->resource_create(screen, &t_arr);
            struct pipe_resource t_dep = t_arr;
            t_dep.format = PIPE_FORMAT_Z32_FLOAT; t_dep.bind = PIPE_BIND_DEPTH_STENCIL;
            struct pipe_resource *c53_arrd = screen->resource_create(screen, &t_dep);
            struct pipe_resource t_ms4;
            memset(&t_ms4, 0, sizeof(t_ms4));
            t_ms4.target = PIPE_TEXTURE_2D; t_ms4.format = PIPE_FORMAT_R8G8B8A8_UNORM;
            t_ms4.width0 = 4u; t_ms4.height0 = 4u; t_ms4.depth0 = 1u; t_ms4.array_size = 1u;
            t_ms4.nr_samples = 4u; t_ms4.nr_storage_samples = 4u;
            t_ms4.bind = PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW;
            struct pipe_resource *c53_ms4 = screen->resource_create(screen, &t_ms4);
            struct pipe_resource *c53_resa = screen->resource_create(screen, &t_arr);
            hst.m13_count = 0u;
            if (c53_mip && c53_arrc && c53_arrd && c53_ms4 && c53_resa) {
                m13_slot_add(&hst, kH53Mip, c53_mip, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH53ArrC, c53_arrc, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH53ArrD, c53_arrd, (uint32_t)PIPE_FORMAT_Z32_FLOAT);
                m13_slot_add(&hst, kH53Ms4, c53_ms4, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH53ResA, c53_resa, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                uint8_t sent8[8u * 8u * 4u], sent4[4u * 4u * 4u];
                for (uint32_t i = 0u; i < 64u; ++i) { sent8[i*4u]=17u; sent8[i*4u+1u]=34u; sent8[i*4u+2u]=51u; sent8[i*4u+3u]=255u; }
                for (uint32_t i = 0u; i < 16u; ++i) { sent4[i*4u]=17u; sent4[i*4u+1u]=34u; sent4[i*4u+2u]=51u; sent4[i*4u+3u]=255u; }
                struct pipe_box b8, b4;
                u_box_2d(0, 0, 8, 8, &b8);
                io_ctx->texture_subdata(io_ctx, c53_mip, 0u, PIPE_MAP_WRITE, &b8, sent8, 32u, 0u);
                for (uint32_t s = 0u; s < 4u; ++s) {
                    u_box_2d_zslice(0, 0, (int)s, 8, 8, &b8);
                    u_box_2d_zslice(0, 0, (int)s, 4, 4, &b4);
                    io_ctx->texture_subdata(io_ctx, c53_arrc, 0u, PIPE_MAP_WRITE, &b8, sent8, 32u, 0u);
                    io_ctx->texture_subdata(io_ctx, c53_resa, 0u, PIPE_MAP_WRITE, &b8, sent8, 32u, 0u);
                    io_ctx->texture_subdata(io_ctx, c53_resa, 1u, PIPE_MAP_WRITE, &b4, sent4, 16u, 0u);
                }
                io_ctx->flush(io_ctx, NULL, 0);
                SweetRenderPipelineConfig cfg53;
                memset(&cfg53, 0, sizeof(cfg53));
                cfg53.color_mask = 1u; cfg53.format = 70u; cfg53.write_mask = 0xFu;
                SweetMetalGalliumRenderPipeline *rp53_1x = NULL, *rp53_4x = NULL;
                if (sweet_metal_rt_render_prepare(&ops, &ctr, "gallium", 1u, 0u, 0u,
                        k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_vs", NULL, 0u,
                        k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_fs", NULL, 0u,
                        &cfg53, &rp53_1x, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp53_1x &&
                    sweet_metal_rt_render_prepare_vdesc(&ops, &ctr, "gallium", 4u, 0u, 0u,
                        k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_vs", NULL, 0u,
                        k_m5_r3_gfx_air_bc, sizeof(k_m5_r3_gfx_air_bc), "m5_r3_fs", NULL, 0u,
                        &cfg53, NULL, &rp53_4x, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp53_4x) {
                    static const float fs_green[24] = {
                        -1.f,-1.f,0.4f,1.f, 0.f,1.f,0.f,1.f,  3.f,-1.f,0.4f,1.f, 0.f,1.f,0.f,1.f, -1.f,3.f,0.4f,1.f, 0.f,1.f,0.f,1.f
                    };
                    static const float fs_blue[24] = {
                        -1.f,-1.f,0.3f,1.f, 0.f,0.f,1.f,1.f,  3.f,-1.f,0.3f,1.f, 0.f,0.f,1.f,1.f, -1.f,3.f,0.3f,1.f, 0.f,0.f,1.f,1.f
                    };
                    static const float fs_red_far[24] = {
                        -1.f,-1.f,0.8f,1.f, 1.f,0.f,0.f,1.f,  3.f,-1.f,0.8f,1.f, 1.f,0.f,0.f,1.f, -1.f,3.f,0.8f,1.f, 1.f,0.f,0.f,1.f
                    };
                    SweetShaderBufferBinding vb53 = { .handle = M6_RT_LOCAL_VB_HANDLE, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(fs_green) };
                    /* 53a: Render to 2D mip level 1 (4x4) */
                    pipe_buffer_write(io_ctx, vbuf, 0u, (unsigned)sizeof(fs_green), fs_green);
                    SweetRenderPass p53a; memset(&p53a, 0, sizeof(p53a));
                    p53a.target.handle = kH53Mip; p53a.target.width = 8u; p53a.target.height = 8u;
                    p53a.target.format = 70u; p53a.color_mask = 1u; p53a.load_action = 2u; p53a.store_action = 1u; p53a.clear[3] = 1.0;
                    SweetMetalRenderPassDescriptor rpd53a; memset(&rpd53a, 0, sizeof(rpd53a));
                    rpd53a.color_attachments[0].level = 1u;
                    sweet_metal_rt_apply_render_pass_descriptor(&rpd53a, &p53a, NULL, NULL, NULL);
                    SweetRenderDraw d53a; memset(&d53a, 0, sizeof(d53a));
                    d53a.primitive = 3u; d53a.count = 3u; d53a.instances = 1u; d53a.width = 4.0; d53a.height = 4.0; d53a.zfar = 1.0;
                    uint32_t prev_spy = spy_r;
                    int rc53a = sweet_metal_rt_render_draw(&ops, &ctr, rp53_1x, m6_spy_gles_render, &spy_r, &p53a, &d53a, &vb53, 1u, NULL, 0u, NULL, 0u, &seq);
                    uint8_t m1px[4]={0}, m0px[4]={0};
                    { struct pipe_transfer *tx=NULL; const uint8_t *pm=(const uint8_t *)pipe_texture_map(io_ctx, c53_mip, 1u, 0u, PIPE_MAP_READ, 2u, 2u, 1u, 1u, &tx); if (pm&&tx){ memcpy(m1px,pm,4u); pipe_texture_unmap(io_ctx,tx);} }
                    { struct pipe_transfer *tx=NULL; const uint8_t *pm=(const uint8_t *)pipe_texture_map(io_ctx, c53_mip, 0u, 0u, PIPE_MAP_READ, 4u, 4u, 1u, 1u, &tx); if (pm&&tx){ memcpy(m0px,pm,4u); pipe_texture_unmap(io_ctx,tx);} }
                    if (rc53a == 0 && spy_r == prev_spy && m12r2_rgba_near(m1px,0u,255u,0u,255u,1u) && m12r2_rgba_near(m0px,17u,34u,51u,255u,0u)) r_px++;
                    else sweet_drm_log("SWEET M13 C53A DIAG rc=%d m1=%u,%u,%u,%u m0=%u,%u,%u", rc53a, m1px[0],m1px[1],m1px[2],m1px[3], m0px[0],m0px[1],m0px[2]);
                    /* 53b: Render to 2DArray slice 2 + depth slice 2 */
                    SweetRenderPass p53b; memset(&p53b, 0, sizeof(p53b));
                    p53b.target.handle = kH53ArrC; p53b.target.width = 8u; p53b.target.height = 8u; p53b.target.format = 70u;
                    p53b.target.reserved = sweet_mg_pack_tex_subresource(SWEET_MG_TEX_TYPE_2D_ARRAY, 0u, 0u);
                    p53b.color_mask = 1u; p53b.load_action = 2u; p53b.store_action = 1u; p53b.clear[3] = 1.0;
                    SweetRenderDepthPass dp53b; memset(&dp53b, 0, sizeof(dp53b));
                    dp53b.target.handle = kH53ArrD; dp53b.target.width = 8u; dp53b.target.height = 8u; dp53b.target.format = 252u;
                    dp53b.target.reserved = sweet_mg_pack_tex_subresource(SWEET_MG_TEX_TYPE_2D_ARRAY, 0u, 0u);
                    dp53b.load_action = 2u; dp53b.store_action = 1u; dp53b.clear_depth = 1.0; dp53b.state.compare = 1u; dp53b.state.write = 1u;
                    SweetMetalRenderPassDescriptor rpd53b; memset(&rpd53b, 0, sizeof(rpd53b));
                    rpd53b.color_attachments[0].slice = 2u; rpd53b.depth_attachment.slice = 2u;
                    sweet_metal_rt_apply_render_pass_descriptor(&rpd53b, &p53b, &dp53b, NULL, NULL);
                    SweetRenderDraw d53b = d53a; d53b.width = 8.0; d53b.height = 8.0;
                    prev_spy = spy_r;
                    pipe_buffer_write(io_ctx, vbuf, 0u, (unsigned)sizeof(fs_blue), fs_blue);
                    int rc53b1 = sweet_metal_rt_render_draw_depth(&ops, &ctr, rp53_1x, m6_spy_gles_render, &spy_r, &p53b, &dp53b, &d53b, &vb53, 1u, NULL, 0u, NULL, 0u, &seq);
                    p53b.load_action = 1u; dp53b.load_action = 1u;
                    pipe_buffer_write(io_ctx, vbuf, 0u, (unsigned)sizeof(fs_red_far), fs_red_far);
                    int rc53b2 = sweet_metal_rt_render_draw_depth(&ops, NULL, rp53_1x, m6_spy_gles_render, &spy_r, &p53b, &dp53b, &d53b, &vb53, 1u, NULL, 0u, NULL, 0u, &seq);
                    uint8_t s2px[4]={0}, s1px[4]={0}, s3px[4]={0};
                    { struct pipe_transfer *tx=NULL; const uint8_t *pm=(const uint8_t *)pipe_texture_map(io_ctx, c53_arrc, 0u, 2u, PIPE_MAP_READ, 4u, 4u, 1u, 1u, &tx); if (pm&&tx){ memcpy(s2px,pm,4u); pipe_texture_unmap(io_ctx,tx);} }
                    { struct pipe_transfer *tx=NULL; const uint8_t *pm=(const uint8_t *)pipe_texture_map(io_ctx, c53_arrc, 0u, 1u, PIPE_MAP_READ, 4u, 4u, 1u, 1u, &tx); if (pm&&tx){ memcpy(s1px,pm,4u); pipe_texture_unmap(io_ctx,tx);} }
                    { struct pipe_transfer *tx=NULL; const uint8_t *pm=(const uint8_t *)pipe_texture_map(io_ctx, c53_arrc, 0u, 3u, PIPE_MAP_READ, 4u, 4u, 1u, 1u, &tx); if (pm&&tx){ memcpy(s3px,pm,4u); pipe_texture_unmap(io_ctx,tx);} }
                    if (rc53b1 == 0 && rc53b2 == 0 && spy_r == prev_spy &&
                        m12r2_rgba_near(s2px,0u,0u,255u,255u,1u) && m12r2_rgba_near(s1px,17u,34u,51u,255u,0u) && m12r2_rgba_near(s3px,17u,34u,51u,255u,0u)) r_px++;
                    else sweet_drm_log("SWEET M13 C53B DIAG rc=%d,%d s2=%u,%u,%u s1=%u,%u,%u", rc53b1,rc53b2, s2px[0],s2px[1],s2px[2], s1px[0],s1px[1],s1px[2]);
                    /* 53c: 4x MSAA -> inline resolve to 2DArray slice 1 mip 1 */
                    pipe_buffer_write(io_ctx, vbuf, 0u, (unsigned)sizeof(fs_green), fs_green);
                    SweetRenderPass p53c; memset(&p53c, 0, sizeof(p53c));
                    p53c.target.handle = kH53Ms4; p53c.target.width = 4u; p53c.target.height = 4u; p53c.target.format = 70u;
                    p53c.color_mask = 1u; p53c.load_action = 2u; p53c.store_action = 0u; p53c.clear[3] = 1.0;
                    SweetMetalMsaaResolve mr53c; memset(&mr53c, 0, sizeof(mr53c));
                    mr53c.sample_count = 4u; mr53c.sample_mask = 0xFu; mr53c.resolve_mask = 1u;
                    mr53c.resolve_targets[0].handle = kH53ResA; mr53c.resolve_targets[0].width = 8u; mr53c.resolve_targets[0].height = 8u;
                    mr53c.resolve_targets[0].format = 70u;
                    mr53c.resolve_targets[0].reserved = sweet_mg_pack_tex_subresource(SWEET_MG_TEX_TYPE_2D_ARRAY, 0u, 0u);
                    SweetMetalRenderPassDescriptor rpd53c; memset(&rpd53c, 0, sizeof(rpd53c));
                    rpd53c.color_attachments[0].resolve_level = 1u; rpd53c.color_attachments[0].resolve_slice = 1u;
                    sweet_metal_rt_apply_render_pass_descriptor(&rpd53c, &p53c, NULL, NULL, &mr53c);
                    prev_spy = spy_r;
                    int rc53c = sweet_metal_rt_render_draw_msaa(&ops, &ctr, rp53_4x, m6_spy_gles_render, &spy_r,
                        &p53c, NULL, NULL, &mr53c, &d53a, NULL, &vb53, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                    uint8_t rpx[4]={0}, ospx[4]={0}, ompx[4]={0};
                    { struct pipe_transfer *tx=NULL; const uint8_t *pm=(const uint8_t *)pipe_texture_map(io_ctx, c53_resa, 1u, 1u, PIPE_MAP_READ, 2u, 2u, 1u, 1u, &tx); if (pm&&tx){ memcpy(rpx,pm,4u); pipe_texture_unmap(io_ctx,tx);} }
                    { struct pipe_transfer *tx=NULL; const uint8_t *pm=(const uint8_t *)pipe_texture_map(io_ctx, c53_resa, 1u, 2u, PIPE_MAP_READ, 2u, 2u, 1u, 1u, &tx); if (pm&&tx){ memcpy(ospx,pm,4u); pipe_texture_unmap(io_ctx,tx);} }
                    { struct pipe_transfer *tx=NULL; const uint8_t *pm=(const uint8_t *)pipe_texture_map(io_ctx, c53_resa, 0u, 1u, PIPE_MAP_READ, 4u, 4u, 1u, 1u, &tx); if (pm&&tx){ memcpy(ompx,pm,4u); pipe_texture_unmap(io_ctx,tx);} }
                    if (rc53c == 0 && spy_r == prev_spy &&
                        m12r2_rgba_near(rpx,0u,255u,0u,255u,1u) && m12r2_rgba_near(ospx,17u,34u,51u,255u,0u) && m12r2_rgba_near(ompx,17u,34u,51u,255u,0u)) r_px++;
                    else sweet_drm_log("SWEET M13 C53C DIAG rc=%d r=%u,%u,%u os=%u,%u,%u om=%u,%u,%u", rc53c, rpx[0],rpx[1],rpx[2], ospx[0],ospx[1],ospx[2], ompx[0],ompx[1],ompx[2]);
                    /* 53d: Negative OOB level / slice checks */
                    SweetRenderPass p53_bad = p53a;
                    p53_bad.target.reserved = sweet_mg_pack_tex_subresource(SWEET_MG_TEX_TYPE_2D, 0u, 9u);
                    int rc_ol = sweetgl_metal_gallium_draw_render(rp53_1x, &p53_bad, &d53a, &vb53, 1u, NULL, 0u, NULL, 0u, &seq);
                    SweetRenderPass p53_bads = p53b;
                    p53_bads.target.reserved = sweet_mg_pack_tex_subresource(SWEET_MG_TEX_TYPE_2D_ARRAY, 9u, 0u);
                    int rc_os = sweetgl_metal_gallium_draw_render(rp53_1x, &p53_bads, &d53b, &vb53, 1u, NULL, 0u, NULL, 0u, &seq);
                    if (rc_ol != SWEET_MG_OK && rc_os != SWEET_MG_OK) r_px++;
                    else sweet_drm_log("SWEET M13 C53D DIAG ol=%d os=%d", rc_ol, rc_os);
                }
                if (rp53_4x) sweetgl_metal_air_render_destroy(rp53_4x);
                if (rp53_1x) sweetgl_metal_air_render_destroy(rp53_1x);
            }
            hst.m13_count = 0u;
            if (c53_resa) pipe_resource_reference(&c53_resa, NULL);
            if (c53_ms4)  pipe_resource_reference(&c53_ms4, NULL);
            if (c53_arrd) pipe_resource_reference(&c53_arrd, NULL);
            if (c53_arrc) pipe_resource_reference(&c53_arrc, NULL);
            if (c53_mip)  pipe_resource_reference(&c53_mip, NULL);
        }
        /* M13-r1 Case 54: Native MTLBlitCommandEncoder Buffer<->Buffer Copy & fillBuffer */
        {
            const uint32_t kH54Src = UINT32_C(0x523200DA);
            const uint32_t kH54Dst = UINT32_C(0x523200DB);
            struct pipe_resource tb; memset(&tb, 0, sizeof(tb));
            tb.target = PIPE_BUFFER; tb.format = PIPE_FORMAT_R8_UNORM;
            tb.width0 = 256u; tb.height0 = 1u; tb.depth0 = 1u; tb.array_size = 1u;
            tb.usage = PIPE_USAGE_DEFAULT; tb.bind = PIPE_BIND_SHADER_BUFFER;
            struct pipe_resource *sb = screen->resource_create(screen, &tb);
            struct pipe_resource *db = screen->resource_create(screen, &tb);
            hst.m13_count = 0u;
            if (sb && db) {
                m13_slot_add(&hst, kH54Src, sb, (uint32_t)PIPE_FORMAT_R8_UNORM);
                m13_slot_add(&hst, kH54Dst, db, (uint32_t)PIPE_FORMAT_R8_UNORM);
                uint8_t seed[256]; memset(seed, 0xA5, sizeof(seed));
                pipe_buffer_write(io_ctx, db, 0u, 256u, seed);
                SweetShaderBufferBinding b_dst = { .handle = kH54Dst, .index = 0u, .offset = 0u, .bytes = 256u };
                int f_ok = 0;
                if (sweet_metal_rt_blit_fill_buffer(&ops, &b_dst, 37u, 91u, 0x5Cu, &seq) == SWEET_MG_OK) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *m = (const uint8_t *)pipe_buffer_map_range(io_ctx, db, 0u, 256u, PIPE_MAP_READ, &tx);
                    if (m && tx) {
                        f_ok = 1;
                        for (uint32_t i = 0u; i < 256u; ++i) {
                            if (m[i] != ((i >= 37u && i < 128u) ? 0x5Cu : 0xA5u)) { f_ok = 0; break; }
                        }
                        pipe_buffer_unmap(io_ctx, tx);
                    }
                }
                if (f_ok) blit_ok++;
                else sweet_drm_log("SWEET M13 C54A DIAG fill=0");
                uint8_t spat[256], dseed[256];
                for (uint32_t i = 0u; i < 256u; ++i) { spat[i] = (uint8_t)((i * 37u + 13u) & 0xFFu); dseed[i] = 0xEEu; }
                pipe_buffer_write(io_ctx, sb, 0u, 256u, spat);
                pipe_buffer_write(io_ctx, db, 0u, 256u, dseed);
                SweetMetalBlitCopyBuffer cp; memset(&cp, 0, sizeof(cp));
                cp.source.handle = kH54Src; cp.source.bytes = 256u; cp.source_offset = 19u;
                cp.destination.handle = kH54Dst; cp.destination.bytes = 256u; cp.destination_offset = 41u;
                cp.size = 73u;
                int cp_ok = 0, self_ok = 0;
                if (sweet_metal_rt_blit_copy_buffer(&ops, &cp, &seq) == SWEET_MG_OK) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *m = (const uint8_t *)pipe_buffer_map_range(io_ctx, db, 0u, 256u, PIPE_MAP_READ, &tx);
                    if (m && tx) {
                        cp_ok = 1;
                        for (uint32_t i = 0u; i < 256u; ++i) {
                            uint8_t exp = (i >= 41u && i < 114u) ? spat[19u + (i - 41u)] : 0xEEu;
                            if (m[i] != exp) { cp_ok = 0; break; }
                        }
                        pipe_buffer_unmap(io_ctx, tx);
                    }
                }
                SweetMetalBlitCopyBuffer cps = cp;
                cps.source = cp.destination; cps.source_offset = 41u; cps.destination_offset = 160u; cps.size = 32u;
                if (sweet_metal_rt_blit_copy_buffer(&ops, &cps, &seq) == SWEET_MG_OK) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *m = (const uint8_t *)pipe_buffer_map_range(io_ctx, db, 0u, 256u, PIPE_MAP_READ, &tx);
                    if (m && tx) {
                        self_ok = (memcmp(m + 160u, m + 41u, 32u) == 0 && m[159u] == 0xEEu && m[192u] == 0xEEu);
                        pipe_buffer_unmap(io_ctx, tx);
                    }
                }
                SweetMetalBlitCopyBuffer cpo = cp; cpo.destination_offset = 200u; cpo.size = 64u;
                SweetMetalBlitCopyBuffer cpz = cp; cpz.size = 0u;
                int neg_ok = (sweet_metal_rt_blit_copy_buffer(&ops, &cpo, &seq) == SWEET_MG_ERR_INVALID_ARG &&
                              sweet_metal_rt_blit_copy_buffer(&ops, &cpz, &seq) == SWEET_MG_ERR_INVALID_ARG &&
                              sweet_metal_rt_blit_fill_buffer(&ops, &b_dst, 240u, 32u, 0x11u, &seq) == SWEET_MG_ERR_INVALID_ARG);
                if (cp_ok && self_ok && neg_ok) blit_ok++;
                else sweet_drm_log("SWEET M13 C54B DIAG cp=%d self=%d neg=%d", cp_ok, self_ok, neg_ok);
            }
            hst.m13_count = 0u;
            if (db) pipe_resource_reference(&db, NULL);
            if (sb) pipe_resource_reference(&sb, NULL);
        }
        /* M13-r2 Case 56: Compute Native Storage Texture Write (image_store + set_shader_images) */
        {
            const uint32_t kH56Out = UINT32_C(0x56000001);
            const uint32_t kH56Bgr = UINT32_C(0x56000002);
            const uint32_t kH56Ms  = UINT32_C(0x56000003);
            struct pipe_resource t56; memset(&t56, 0, sizeof(t56));
            t56.target = PIPE_TEXTURE_2D; t56.format = PIPE_FORMAT_R8G8B8A8_UNORM;
            t56.width0 = 8u; t56.height0 = 8u; t56.depth0 = 1u; t56.array_size = 1u;
            t56.usage = PIPE_USAGE_DEFAULT;
            t56.bind = PIPE_BIND_SHADER_IMAGE | PIPE_BIND_SAMPLER_VIEW | PIPE_BIND_RENDER_TARGET;
            struct pipe_resource *out_t = screen->resource_create(screen, &t56);
            struct pipe_resource t56b = t56; t56b.format = PIPE_FORMAT_B8G8R8A8_UNORM;
            struct pipe_resource *bgr_t = screen->resource_create(screen, &t56b);
            struct pipe_resource t56m = t56; t56m.nr_samples = 4u; t56m.nr_storage_samples = 4u;
            t56m.bind = PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW;
            struct pipe_resource *ms_t = screen->resource_create(screen, &t56m);
            hst.m13_count = 0u;
            if (out_t && bgr_t && ms_t) {
                m13_slot_add(&hst, kH56Out, out_t, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH56Bgr, bgr_t, (uint32_t)PIPE_FORMAT_B8G8R8A8_UNORM);
                m13_slot_add(&hst, kH56Ms,  ms_t,  (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                uint8_t zinit[8u * 8u * 4u]; memset(zinit, 0x55, sizeof(zinit));
                struct pipe_box b8; u_box_2d(0, 0, 8, 8, &b8);
                io_ctx->texture_subdata(io_ctx, out_t, 0u, PIPE_MAP_WRITE, &b8, zinit, 32u, 0u);
                io_ctx->flush(io_ctx, NULL, 0);
                const uint32_t lsz4[3] = { 4u, 4u, 1u };
                const uint32_t grp2[3] = { 2u, 2u, 1u };
                SweetMetalGalliumComputePipeline *cp56 = NULL;
                uint32_t px_m = 0u;
                int n_bgr = 0, n_ms = 0, n_air = 0;
                uint8_t p0[4] = {0};
                if (sweet_metal_rt_compute_prepare(&ops, &ctr, "gallium",
                        k_m13_r2_imgstore_bc, sizeof(k_m13_r2_imgstore_bc),
                        "cs_imgstore_2d", lsz4, NULL, 0u, &cp56, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && cp56) {
                    SweetShaderTextureBinding tb56; memset(&tb56, 0, sizeof(tb56));
                    tb56.handle = kH56Out; tb56.width = 8u; tb56.height = 8u; tb56.pitch = 32u; tb56.format = 70u;
                    if (sweet_metal_rt_compute_dispatch_groups_ex(&ops, &ctr, cp56, NULL, 0u, &tb56, 1u, grp2, &seq) == 0) {
                        struct pipe_transfer *tx = NULL;
                        const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, out_t, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 8u, 8u, &tx);
                        if (m && tx) {
                            memcpy(p0, m, 4u);
                            for (uint32_t y = 0u; y < 8u; ++y) {
                                const uint8_t *row = m + y * tx->stride;
                                for (uint32_t x = 0u; x < 8u; ++x) {
                                    int er = (int)(x * 32u + 16u), eg = (int)(y * 32u + 8u), eb = (int)((x + y) * 16u + 4u);
                                    if (m13_abs_i32((int)row[x*4u] - er) <= 1 && m13_abs_i32((int)row[x*4u+1u] - eg) <= 1 &&
                                        m13_abs_i32((int)row[x*4u+2u] - eb) <= 1 && row[x*4u+3u] == 255u) px_m++;
                                }
                            }
                            pipe_texture_unmap(io_ctx, tx);
                        }
                    }
                    SweetShaderTextureBinding tbb = tb56; tbb.handle = kH56Bgr; tbb.format = 80u;
                    n_bgr = (sweetgl_metal_gallium_dispatch_compute_ex(cp56, NULL, 0u, &tbb, 1u, grp2, &seq) == SWEET_MG_FALLBACK_GLES);
                    SweetShaderTextureBinding tbm = tb56; tbm.handle = kH56Ms; tbm.format = 70u;
                    n_ms = (sweetgl_metal_gallium_dispatch_compute_ex(cp56, NULL, 0u, &tbm, 1u, grp2, &seq) == SWEET_MG_FALLBACK_GLES);
                    sweetgl_metal_air_compute_destroy(cp56);
                }
                SweetMetalGalliumComputePipeline *cp56n = NULL;
                int rc_amn = sweetgl_metal_air_compute_create(k_m13_r2_imgstore_bc, sizeof(k_m13_r2_imgstore_bc), "cs_imgstore_2d_ms_neg", lsz4, &cp56n, err, sizeof(err));
                if (cp56n) sweetgl_metal_air_compute_destroy(cp56n);
                n_air = (rc_amn == SWEET_MG_FALLBACK_GLES && cp56n == NULL);
                if (px_m == 64u && n_bgr && n_ms && n_air) c_ok++;
                else sweet_drm_log("SWEET M13 C56 DIAG px=%u/64 nb=%d nm=%d na=%d p0=%u,%u,%u,%u", px_m, n_bgr, n_ms, n_air, p0[0],p0[1],p0[2],p0[3]);
            }
            hst.m13_count = 0u;
            if (ms_t)  pipe_resource_reference(&ms_t, NULL);
            if (bgr_t) pipe_resource_reference(&bgr_t, NULL);
            if (out_t) pipe_resource_reference(&out_t, NULL);
        }
        /* M13-r2 Case 57: Native MTLBlitCommandEncoder Texture<->Texture Copy (2D sub-region, Mip, 2DArray) */
        {
            const uint32_t kH57S2D = UINT32_C(0x57000001), kH57D2D = UINT32_C(0x57000002);
            const uint32_t kH57SM  = UINT32_C(0x57000003), kH57DM  = UINT32_C(0x57000004);
            const uint32_t kH57SA  = UINT32_C(0x57000005), kH57DA  = UINT32_C(0x57000006);
            struct pipe_resource t57; memset(&t57, 0, sizeof(t57));
            t57.target = PIPE_TEXTURE_2D; t57.format = PIPE_FORMAT_R8G8B8A8_UNORM;
            t57.width0 = 8u; t57.height0 = 8u; t57.depth0 = 1u; t57.array_size = 1u;
            t57.usage = PIPE_USAGE_DEFAULT; t57.bind = PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW;
            struct pipe_resource *s2d = screen->resource_create(screen, &t57);
            struct pipe_resource *d2d = screen->resource_create(screen, &t57);
            t57.width0 = 16u; t57.height0 = 16u; t57.last_level = 2u;
            struct pipe_resource *smip = screen->resource_create(screen, &t57);
            struct pipe_resource *dmip = screen->resource_create(screen, &t57);
            t57.target = PIPE_TEXTURE_2D_ARRAY; t57.width0 = 8u; t57.height0 = 8u; t57.last_level = 0u; t57.array_size = 4u;
            struct pipe_resource *sarr = screen->resource_create(screen, &t57);
            struct pipe_resource *darr = screen->resource_create(screen, &t57);
            hst.m13_count = 0u;
            if (s2d && d2d && smip && dmip && sarr && darr) {
                m13_slot_add(&hst, kH57S2D, s2d,  (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH57D2D, d2d,  (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH57SM,  smip, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH57DM,  dmip, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH57SA,  sarr, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH57DA,  darr, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                /* 57a: 2D sub-region */
                uint8_t spx[256], dpx[256];
                for (uint32_t y = 0u; y < 8u; ++y) for (uint32_t x = 0u; x < 8u; ++x) {
                    uint32_t idx = (y * 8u + x) * 4u;
                    spx[idx]=100u+x*10u; spx[idx+1u]=50u+y*15u; spx[idx+2u]=x+y*8u; spx[idx+3u]=255u;
                    dpx[idx]=10u; dpx[idx+1u]=20u; dpx[idx+2u]=30u; dpx[idx+3u]=255u;
                }
                struct pipe_box b8; u_box_2d(0, 0, 8, 8, &b8);
                io_ctx->texture_subdata(io_ctx, s2d, 0u, PIPE_MAP_WRITE, &b8, spx, 32u, 0u);
                io_ctx->texture_subdata(io_ctx, d2d, 0u, PIPE_MAP_WRITE, &b8, dpx, 32u, 0u);
                io_ctx->flush(io_ctx, NULL, 0);
                SweetMetalBlitCopyTexture c57a; memset(&c57a, 0, sizeof(c57a));
                c57a.source.handle=kH57S2D; c57a.source.width=8u; c57a.source.height=8u; c57a.source.pitch=32u; c57a.source.format=70u;
                c57a.destination.handle=kH57D2D; c57a.destination.width=8u; c57a.destination.height=8u; c57a.destination.pitch=32u; c57a.destination.format=70u;
                c57a.source_x=2u; c57a.source_y=3u; c57a.destination_x=1u; c57a.destination_y=2u; c57a.width=4u; c57a.height=3u; c57a.depth=1u;
                int ok57a = 0;
                if (sweet_metal_rt_blit_copy_texture(&ops, &c57a, &seq) == SWEET_MG_OK) {
                    struct pipe_transfer *tx = NULL;
                    const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, d2d, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 8u, 8u, &tx);
                    if (m && tx) {
                        uint32_t okp = 0u;
                        for (uint32_t y = 0u; y < 8u; ++y) {
                            const uint8_t *row = m + y * tx->stride;
                            for (uint32_t x = 0u; x < 8u; ++x) {
                                if (x >= 1u && x < 5u && y >= 2u && y < 5u) {
                                    uint32_t si = (((y - 2u) + 3u) * 8u + ((x - 1u) + 2u)) * 4u;
                                    if (memcmp(row + x*4u, spx + si, 4u) == 0) okp++;
                                } else if (row[x*4u]==10u && row[x*4u+1u]==20u && row[x*4u+2u]==30u && row[x*4u+3u]==255u) okp++;
                            }
                        }
                        ok57a = (okp == 64u);
                        pipe_texture_unmap(io_ctx, tx);
                    }
                }
                if (ok57a) blit_ok++; else sweet_drm_log("SWEET M13 C57A DIAG sub2d=0");
                /* 57b: 2D mip level copy */
                uint8_t m0g[16u*16u*4u], m1s[256], m1d[256];
                for (uint32_t i = 0u; i < 256u; ++i) { m0g[i*4u]=11u; m0g[i*4u+1u]=22u; m0g[i*4u+2u]=33u; m0g[i*4u+3u]=255u; }
                for (uint32_t i = 0u; i < 64u; ++i) {
                    m1s[i*4u]=200u; m1s[i*4u+1u]=100u; m1s[i*4u+2u]=50u; m1s[i*4u+3u]=255u;
                    m1d[i*4u]=44u; m1d[i*4u+1u]=55u; m1d[i*4u+2u]=66u; m1d[i*4u+3u]=255u;
                }
                struct pipe_box b16; u_box_2d(0, 0, 16, 16, &b16);
                io_ctx->texture_subdata(io_ctx, dmip, 0u, PIPE_MAP_WRITE, &b16, m0g, 64u, 0u);
                io_ctx->texture_subdata(io_ctx, smip, 1u, PIPE_MAP_WRITE, &b8, m1s, 32u, 0u);
                io_ctx->texture_subdata(io_ctx, dmip, 1u, PIPE_MAP_WRITE, &b8, m1d, 32u, 0u);
                io_ctx->flush(io_ctx, NULL, 0);
                SweetMetalBlitCopyTexture c57b; memset(&c57b, 0, sizeof(c57b));
                c57b.source.handle=kH57SM; c57b.source.width=16u; c57b.source.height=16u; c57b.source.pitch=64u; c57b.source.format=70u;
                c57b.destination.handle=kH57DM; c57b.destination.width=16u; c57b.destination.height=16u; c57b.destination.pitch=64u; c57b.destination.format=70u;
                c57b.source_level=1u; c57b.source_x=2u; c57b.source_y=2u; c57b.destination_level=1u; c57b.destination_x=1u; c57b.destination_y=1u;
                c57b.width=4u; c57b.height=4u; c57b.depth=1u;
                int ok57b = 0;
                if (sweet_metal_rt_blit_copy_texture(&ops, &c57b, &seq) == SWEET_MG_OK) {
                    int m1o = 0, m0o = 0;
                    struct pipe_transfer *tx1 = NULL, *tx0 = NULL;
                    const uint8_t *m1 = (const uint8_t *)pipe_texture_map(io_ctx, dmip, 1u, 0u, PIPE_MAP_READ, 0u, 0u, 8u, 8u, &tx1);
                    if (m1 && tx1) {
                        uint32_t okp = 0u;
                        for (uint32_t y = 0u; y < 8u; ++y) {
                            const uint8_t *row = m1 + y * tx1->stride;
                            for (uint32_t x = 0u; x < 8u; ++x) {
                                if (x >= 1u && x < 5u && y >= 1u && y < 5u) { if (row[x*4u]==200u && row[x*4u+1u]==100u && row[x*4u+2u]==50u) okp++; }
                                else { if (row[x*4u]==44u && row[x*4u+1u]==55u && row[x*4u+2u]==66u) okp++; }
                            }
                        }
                        m1o = (okp == 64u);
                        pipe_texture_unmap(io_ctx, tx1);
                    }
                    const uint8_t *m0 = (const uint8_t *)pipe_texture_map(io_ctx, dmip, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 16u, 16u, &tx0);
                    if (m0 && tx0) { m0o = (m0[0]==11u && m0[1]==22u && m0[2]==33u && m0[3]==255u); pipe_texture_unmap(io_ctx, tx0); }
                    ok57b = (m1o && m0o);
                }
                if (ok57b) blit_ok++; else sweet_drm_log("SWEET M13 C57B DIAG mip=0");
                /* 57c + 57d: 2DArray slice-to-slice + negative checks */
                uint8_t s1d[256];
                for (uint32_t i = 0u; i < 64u; ++i) { s1d[i*4u]=0u; s1d[i*4u+1u]=180u; s1d[i*4u+2u]=240u; s1d[i*4u+3u]=255u; }
                struct pipe_box bs1; u_box_2d_zslice(0, 0, 1, 8, 8, &bs1);
                io_ctx->texture_subdata(io_ctx, sarr, 0u, PIPE_MAP_WRITE, &bs1, s1d, 32u, 0u);
                for (uint32_t sl = 0u; sl < 4u; ++sl) {
                    uint8_t fsl[256];
                    for (uint32_t i = 0u; i < 64u; ++i) { fsl[i*4u]=(uint8_t)(20u+sl*20u); fsl[i*4u+1u]=30u; fsl[i*4u+2u]=40u; fsl[i*4u+3u]=255u; }
                    struct pipe_box bsl; u_box_2d_zslice(0, 0, (int)sl, 8, 8, &bsl);
                    io_ctx->texture_subdata(io_ctx, darr, 0u, PIPE_MAP_WRITE, &bsl, fsl, 32u, 0u);
                }
                io_ctx->flush(io_ctx, NULL, 0);
                SweetMetalBlitCopyTexture c57c; memset(&c57c, 0, sizeof(c57c));
                c57c.source.handle=kH57SA; c57c.source.width=8u; c57c.source.height=8u; c57c.source.pitch=32u; c57c.source.format=70u;
                c57c.source.reserved = sweet_mg_pack_tex_subresource(SWEET_MG_TEX_TYPE_2D_ARRAY, 0u, 0u);
                c57c.destination.handle=kH57DA; c57c.destination.width=8u; c57c.destination.height=8u; c57c.destination.pitch=32u; c57c.destination.format=70u;
                c57c.destination.reserved = sweet_mg_pack_tex_subresource(SWEET_MG_TEX_TYPE_2D_ARRAY, 0u, 0u);
                c57c.source_slice=1u; c57c.source_x=2u; c57c.source_y=2u; c57c.destination_slice=2u; c57c.destination_x=1u; c57c.destination_y=1u;
                c57c.width=4u; c57c.height=4u; c57c.depth=1u;
                int ok57c = 0;
                if (sweet_metal_rt_blit_copy_texture(&ops, &c57c, &seq) == SWEET_MG_OK) {
                    ok57c = 1;
                    for (uint32_t sl = 0u; sl < 4u && ok57c; ++sl) {
                        struct pipe_transfer *txs = NULL;
                        const uint8_t *ms = (const uint8_t *)pipe_texture_map(io_ctx, darr, 0u, sl, PIPE_MAP_READ, 0u, 0u, 8u, 8u, &txs);
                        if (!ms || !txs) { ok57c = 0; break; }
                        for (uint32_t y = 0u; y < 8u && ok57c; ++y) {
                            const uint8_t *row = ms + y * txs->stride;
                            for (uint32_t x = 0u; x < 8u; ++x) {
                                if (sl == 2u && x >= 1u && x < 5u && y >= 1u && y < 5u) {
                                    if (row[x*4u]!=0u || row[x*4u+1u]!=180u || row[x*4u+2u]!=240u) ok57c = 0;
                                } else if (row[x*4u]!=(uint8_t)(20u+sl*20u) || row[x*4u+1u]!=30u || row[x*4u+2u]!=40u) ok57c = 0;
                            }
                        }
                        pipe_texture_unmap(io_ctx, txs);
                    }
                }
                SweetMetalBlitCopyTexture c57_bf = c57a; c57_bf.destination.format = 80u;
                SweetMetalBlitCopyTexture c57_ob = c57a; c57_ob.destination_x = 6u; c57_ob.width = 4u;
                int ok57d = (sweet_metal_rt_blit_copy_texture(&ops, &c57_bf, &seq) == SWEET_MG_FALLBACK_GLES &&
                             sweet_metal_rt_blit_copy_texture(&ops, &c57_ob, &seq) == SWEET_MG_ERR_INVALID_ARG);
                if (ok57c && ok57d) blit_ok++; else sweet_drm_log("SWEET M13 C57C DIAG arr=%d neg=%d", ok57c, ok57d);
            }
            hst.m13_count = 0u;
            if (darr) pipe_resource_reference(&darr, NULL);
            if (sarr) pipe_resource_reference(&sarr, NULL);
            if (dmip) pipe_resource_reference(&dmip, NULL);
            if (smip) pipe_resource_reference(&smip, NULL);
            if (d2d)  pipe_resource_reference(&d2d, NULL);
            if (s2d)  pipe_resource_reference(&s2d, NULL);
        }
        /* M13-r2 Case 58: 16-bit & Snorm Texture Formats (R16Unorm, RG16Unorm, RGBA16Unorm, R8Snorm, RGBA8Snorm) */
        {
            const uint32_t kH58[6] = {
                UINT32_C(0x58000001), UINT32_C(0x58000002), UINT32_C(0x58000003),
                UINT32_C(0x58000004), UINT32_C(0x58000005), UINT32_C(0x58000006)
            };
            const uint32_t kH58VB = UINT32_C(0x58000007);
            const enum pipe_format kPf[6] = {
                PIPE_FORMAT_R16_UNORM, PIPE_FORMAT_R16G16_UNORM, PIPE_FORMAT_R16G16B16A16_UNORM,
                PIPE_FORMAT_R8_SNORM, PIPE_FORMAT_R8G8B8A8_SNORM, PIPE_FORMAT_R8G8B8A8_UNORM
            };
            const uint32_t kMf[5] = { 20u, 60u, 110u, 12u, 72u };
            const uint32_t kBp[5] = { 2u, 4u, 8u, 1u, 4u };
            const float kCol[5][4] = {
                { 0.5f, 0.0f, 0.0f, 1.0f },
                { 0.25f, 0.75f, 0.0f, 1.0f },
                { 0.25f, 0.5f, 0.75f, 1.0f },
                { -0.5f, 0.0f, 0.0f, 1.0f },
                { -0.5f, 0.5f, -1.0f, 1.0f },
            };
            struct pipe_resource *t58[6] = { NULL, NULL, NULL, NULL, NULL, NULL };
            struct pipe_resource tmpl58; memset(&tmpl58, 0, sizeof(tmpl58));
            tmpl58.target = PIPE_TEXTURE_2D; tmpl58.width0 = 8u; tmpl58.height0 = 8u;
            tmpl58.depth0 = 1u; tmpl58.array_size = 1u; tmpl58.usage = PIPE_USAGE_DEFAULT;
            tmpl58.bind = PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW;
            int all_t58 = 1;
            for (int i = 0; i < 6; ++i) {
                tmpl58.format = kPf[i];
                t58[i] = screen->resource_create(screen, &tmpl58);
                if (!t58[i]) all_t58 = 0;
            }
            struct pipe_resource tvb; memset(&tvb, 0, sizeof(tvb));
            tvb.target = PIPE_BUFFER; tvb.format = PIPE_FORMAT_R8_UNORM; tvb.width0 = 256u;
            tvb.height0 = 1u; tvb.depth0 = 1u; tvb.array_size = 1u; tvb.usage = PIPE_USAGE_DEFAULT; tvb.bind = PIPE_BIND_SHADER_BUFFER;
            struct pipe_resource *vb58 = screen->resource_create(screen, &tvb);
            hst.m13_count = 0u;
            if (all_t58 && vb58) {
                for (int i = 0; i < 6; ++i) m13_slot_add(&hst, kH58[i], t58[i], (uint32_t)kPf[i]);
                m13_slot_add(&hst, kH58VB, vb58, (uint32_t)PIPE_FORMAT_R8_UNORM);
                int f_ok[5] = { 0, 0, 0, 0, 0 };
                for (int i = 0; i < 5; ++i) {
                    const float q[32] = {
                        -1.f,-1.f,0.f,1.f, kCol[i][0],kCol[i][1],kCol[i][2],kCol[i][3],
                         1.f,-1.f,0.f,1.f, kCol[i][0],kCol[i][1],kCol[i][2],kCol[i][3],
                        -1.f, 1.f,0.f,1.f, kCol[i][0],kCol[i][1],kCol[i][2],kCol[i][3],
                         1.f, 1.f,0.f,1.f, kCol[i][0],kCol[i][1],kCol[i][2],kCol[i][3],
                    };
                    pipe_buffer_write(io_ctx, vb58, 0u, (unsigned)sizeof(q), q);
                    SweetRenderPipelineConfig cfg58; memset(&cfg58, 0, sizeof(cfg58));
                    cfg58.color_mask = 1u; cfg58.format = kMf[i]; cfg58.write_mask = 0xFu;
                    SweetMetalGalliumRenderPipeline *rp58 = NULL;
                    if (sweet_metal_rt_render_prepare(&ops, &ctr, "gallium", 1u, 0u, 0u,
                            k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_vs", NULL, 0u,
                            k_m7_r2_shaders_air_bc, sizeof(k_m7_r2_shaders_air_bc), "m7_r2_inst_fs", NULL, 0u,
                            &cfg58, &rp58, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp58) {
                        SweetRenderPass p58; memset(&p58, 0, sizeof(p58));
                        p58.target.handle = kH58[i]; p58.target.width = 8u; p58.target.height = 8u;
                        p58.target.pitch = 8u * kBp[i]; p58.target.format = kMf[i];
                        p58.color_mask = 1u; p58.load_action = 2u; p58.store_action = 1u;
                        SweetRenderDraw d58; memset(&d58, 0, sizeof(d58));
                        d58.primitive = 4u; d58.count = 4u; d58.instances = 1u; d58.width = 8.0; d58.height = 8.0; d58.zfar = 1.0;
                        d58.scissor_width = 8u; d58.scissor_height = 8u;
                        SweetShaderBufferBinding bb58 = { .handle = kH58VB, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(q) };
                        uint32_t prev_spy = spy_r;
                        if (sweet_metal_rt_render_draw(&ops, &ctr, rp58, m6_spy_gles_render, &spy_r,
                                &p58, &d58, &bb58, 1u, NULL, 0u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                            struct pipe_transfer *tx = NULL;
                            const void *pm = pipe_texture_map(io_ctx, t58[i], 0u, 0u, PIPE_MAP_READ, 4u, 4u, 1u, 1u, &tx);
                            if (pm && tx) {
                                if (i == 0) { const uint16_t *p=(const uint16_t *)pm; f_ok[0]=(m13_abs_i32((int)p[0]-32768)<=2); }
                                else if (i == 1) { const uint16_t *p=(const uint16_t *)pm; f_ok[1]=(m13_abs_i32((int)p[0]-16384)<=2 && m13_abs_i32((int)p[1]-49151)<=2); }
                                else if (i == 2) { const uint16_t *p=(const uint16_t *)pm; f_ok[2]=(m13_abs_i32((int)p[0]-16384)<=2 && m13_abs_i32((int)p[1]-32768)<=2 && m13_abs_i32((int)p[2]-49151)<=2 && p[3]==65535u); }
                                else if (i == 3) { const int8_t *p=(const int8_t *)pm; f_ok[3]=(m13_abs_i32((int)p[0]-(-64))<=1); }
                                else if (i == 4) { const int8_t *p=(const int8_t *)pm; f_ok[4]=(m13_abs_i32((int)p[0]-(-64))<=1 && m13_abs_i32((int)p[1]-64)<=1 && p[2]<=-126 && p[3]==127); }
                                pipe_texture_unmap(io_ctx, tx);
                            }
                        }
                        sweetgl_metal_air_render_destroy(rp58);
                    }
                }
                int samp_ok = 0;
                {
                    static const float k_tq58[32] = {
                        -1.f,-1.f,0.f,1.f, 0.5f,0.5f,0.f,0.f,  1.f,-1.f,0.f,1.f, 0.5f,0.5f,0.f,0.f,
                        -1.f, 1.f,0.f,1.f, 0.5f,0.5f,0.f,0.f,  1.f, 1.f,0.f,1.f, 0.5f,0.5f,0.f,0.f,
                    };
                    pipe_buffer_write(io_ctx, vb58, 0u, (unsigned)sizeof(k_tq58), k_tq58);
                    SweetRenderPipelineConfig cfgs; memset(&cfgs, 0, sizeof(cfgs));
                    cfgs.color_mask = 1u; cfgs.format = 70u; cfgs.write_mask = 0xFu;
                    SweetMetalGalliumRenderPipeline *rps = NULL;
                    if (sweet_metal_rt_render_prepare(&ops, &ctr, "gallium", 1u, 0u, 0u,
                            k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_tex_vs", NULL, 0u,
                            k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_tex_fs", NULL, 0u,
                            &cfgs, &rps, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rps) {
                        SweetRenderPass ps; memset(&ps, 0, sizeof(ps));
                        ps.target.handle = kH58[5]; ps.target.width = 8u; ps.target.height = 8u; ps.target.pitch = 32u; ps.target.format = 70u;
                        ps.color_mask = 1u; ps.load_action = 2u; ps.store_action = 1u;
                        SweetRenderDraw ds; memset(&ds, 0, sizeof(ds));
                        ds.primitive = 4u; ds.count = 4u; ds.instances = 1u; ds.width = 8.0; ds.height = 8.0; ds.zfar = 1.0;
                        ds.scissor_width = 8u; ds.scissor_height = 8u;
                        SweetShaderBufferBinding bbs = { .handle = kH58VB, .index = 0u, .offset = 0u, .bytes = (uint32_t)sizeof(k_tq58) };
                        SweetShaderTextureBinding tbs; memset(&tbs, 0, sizeof(tbs));
                        tbs.handle = kH58[2]; tbs.index = 0u; tbs.stage = 2u; tbs.width = 8u; tbs.height = 8u; tbs.pitch = 64u; tbs.format = 110u;
                        SweetShaderSamplerBinding sbs; memset(&sbs, 0, sizeof(sbs));
                        sbs.index = 0u; sbs.stage = 2u; sbs.normalized = 1u;
                        int s16 = 0, s8s = 0;
                        uint32_t prev_spy = spy_r;
                        if (sweet_metal_rt_render_draw(&ops, NULL, rps, m6_spy_gles_render, &spy_r,
                                &ps, &ds, &bbs, 1u, &tbs, 1u, &sbs, 1u, &seq) == 0 && spy_r == prev_spy) {
                            struct pipe_transfer *tx = NULL;
                            const uint8_t *p = (const uint8_t *)pipe_texture_map(io_ctx, t58[5], 0u, 0u, PIPE_MAP_READ, 4u, 4u, 1u, 1u, &tx);
                            if (p && tx) { s16 = (m13_abs_i32((int)p[0]-64)<=2 && m13_abs_i32((int)p[1]-128)<=2 && m13_abs_i32((int)p[2]-191)<=2 && p[3]==255u); pipe_texture_unmap(io_ctx, tx); }
                        }
                        tbs.handle = kH58[4]; tbs.pitch = 32u; tbs.format = 72u;
                        prev_spy = spy_r;
                        if (sweet_metal_rt_render_draw(&ops, NULL, rps, m6_spy_gles_render, &spy_r,
                                &ps, &ds, &bbs, 1u, &tbs, 1u, &sbs, 1u, &seq) == 0 && spy_r == prev_spy) {
                            struct pipe_transfer *tx = NULL;
                            const uint8_t *p = (const uint8_t *)pipe_texture_map(io_ctx, t58[5], 0u, 0u, PIPE_MAP_READ, 4u, 4u, 1u, 1u, &tx);
                            if (p && tx) { s8s = (p[0]==0u && m13_abs_i32((int)p[1]-128)<=2 && p[2]==0u && p[3]==255u); pipe_texture_unmap(io_ctx, tx); }
                        }
                        samp_ok = (s16 && s8s);
                        sweetgl_metal_air_render_destroy(rps);
                    }
                }
                if (f_ok[0]) r_px++;
                if (f_ok[1]) r_px++;
                if (f_ok[2]) r_px++;
                if (f_ok[3]) r_px++;
                if (f_ok[4] && samp_ok) r_px++;
                if (!(f_ok[0] && f_ok[1] && f_ok[2] && f_ok[3] && f_ok[4] && samp_ok)) {
                    sweet_drm_log("SWEET M13 C58 DIAG f=%d%d%d%d%d samp=%d", f_ok[0], f_ok[1], f_ok[2], f_ok[3], f_ok[4], samp_ok);
                }
            }
            hst.m13_count = 0u;
            if (vb58) pipe_resource_reference(&vb58, NULL);
            for (int i = 5; i >= 0; --i) if (t58[i]) pipe_resource_reference(&t58[i], NULL);
        }
        /* M14-r1 Case 60: Compute read_texture_2d + get_width/get_height + write_texture_2d RMW (RGBA8 + BGRA8) */
        {
            const uint32_t kH60In = 0x60000001u, kH60Out = 0x60000002u, kH60Bgra = 0x60000003u;
            struct pipe_resource tmpl;
            memset(&tmpl, 0, sizeof(tmpl));
            tmpl.target = PIPE_TEXTURE_2D; tmpl.format = PIPE_FORMAT_R8G8B8A8_UNORM;
            tmpl.width0 = 8u; tmpl.height0 = 8u; tmpl.depth0 = 1u; tmpl.array_size = 1u;
            tmpl.usage = PIPE_USAGE_DEFAULT;
            tmpl.bind = PIPE_BIND_SHADER_IMAGE | PIPE_BIND_SAMPLER_VIEW | PIPE_BIND_RENDER_TARGET;
            struct pipe_resource *in_tex = screen->resource_create(screen, &tmpl);
            struct pipe_resource *out_tex = screen->resource_create(screen, &tmpl);
            struct pipe_resource tmpl_bgra = tmpl;
            tmpl_bgra.format = PIPE_FORMAT_B8G8R8A8_UNORM;
            tmpl_bgra.bind = PIPE_BIND_SAMPLER_VIEW | PIPE_BIND_RENDER_TARGET;
            struct pipe_resource *bgra_in = screen->resource_create(screen, &tmpl_bgra);
            hst.m13_count = 0u;
            if (in_tex && out_tex && bgra_in) {
                m13_slot_add(&hst, kH60In,   in_tex,  (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH60Out,  out_tex, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH60Bgra, bgra_in, (uint32_t)PIPE_FORMAT_B8G8R8A8_UNORM);
                uint8_t src_rgba[8u * 8u * 4u], src_bgra[8u * 8u * 4u], sentinel[8u * 8u * 4u];
                memset(sentinel, 0x55, sizeof(sentinel));
                for (uint32_t y = 0u; y < 8u; ++y) {
                    for (uint32_t x = 0u; x < 8u; ++x) {
                        uint8_t sr = (uint8_t)(x * 28u + 20u);
                        uint8_t sg = (uint8_t)(y * 24u + 12u);
                        uint8_t sb = (uint8_t)(((x + y) * 14u + 10u) & 0xFFu);
                        size_t off = (y * 8u + x) * 4u;
                        src_rgba[off + 0u] = sr; src_rgba[off + 1u] = sg; src_rgba[off + 2u] = sb; src_rgba[off + 3u] = 255u;
                        src_bgra[off + 0u] = sb; src_bgra[off + 1u] = sg; src_bgra[off + 2u] = sr; src_bgra[off + 3u] = 255u;
                    }
                }
                struct pipe_box box8; u_box_2d(0, 0, 8, 8, &box8);
                io_ctx->texture_subdata(io_ctx, in_tex,  0u, PIPE_MAP_WRITE, &box8, src_rgba, 32u, 0u);
                io_ctx->texture_subdata(io_ctx, bgra_in, 0u, PIPE_MAP_WRITE, &box8, src_bgra, 32u, 0u);
                io_ctx->texture_subdata(io_ctx, out_tex, 0u, PIPE_MAP_WRITE, &box8, sentinel, 32u, 0u);
                io_ctx->flush(io_ctx, NULL, 0);
                const uint32_t lsz4x4[3] = {4u, 4u, 1u}, grp2x2[3] = {2u, 2u, 1u};
                SweetMetalGalliumComputePipeline *cp60 = NULL;
                uint32_t px_m = 0u, bgra_m = 0u;
                int rc60a = -99, rc60b = -99;
                if (sweet_metal_rt_compute_prepare(&ops, &ctr, "gallium",
                        k_m14_r1_bc, sizeof(k_m14_r1_bc),
                        "cs_imgload_rmw_2d", lsz4x4, NULL, 0u, &cp60, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && cp60) {
                    SweetShaderTextureBinding tbs[2];
                    memset(tbs, 0, sizeof(tbs));
                    tbs[0].handle = kH60In;  tbs[0].index = 0u; tbs[0].width = 8u; tbs[0].height = 8u; tbs[0].pitch = 32u; tbs[0].format = 70u;
                    tbs[1].handle = kH60Out; tbs[1].index = 1u; tbs[1].width = 8u; tbs[1].height = 8u; tbs[1].pitch = 32u; tbs[1].format = 70u;
                    rc60a = sweet_metal_rt_compute_dispatch_groups_ex(&ops, &ctr, cp60, NULL, 0u, tbs, 2u, grp2x2, &seq);
                    if (rc60a == 0) {
                        struct pipe_transfer *tx = NULL;
                        const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, out_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 8u, 8u, &tx);
                        if (m && tx) {
                            for (uint32_t y = 0u; y < 8u; ++y) {
                                const uint8_t *row = m + y * tx->stride;
                                for (uint32_t x = 0u; x < 8u; ++x) {
                                    int er = 255 - (int)(x * 28u + 20u);
                                    int eg = ((int)(y * 24u + 12u) / 2) + 8;
                                    int eb = ((int)(((x + y) * 14u + 10u) & 0xFFu) / 2) + 8;
                                    if (m13_abs_i32((int)row[x * 4u + 0u] - er) <= 1 &&
                                        m13_abs_i32((int)row[x * 4u + 1u] - eg) <= 1 &&
                                        m13_abs_i32((int)row[x * 4u + 2u] - eb) <= 1 &&
                                        row[x * 4u + 3u] == 255u) px_m++;
                                }
                            }
                            pipe_texture_unmap(io_ctx, tx);
                        }
                    }
                    io_ctx->texture_subdata(io_ctx, out_tex, 0u, PIPE_MAP_WRITE, &box8, sentinel, 32u, 0u);
                    io_ctx->flush(io_ctx, NULL, 0);
                    tbs[0].handle = kH60Bgra; tbs[0].format = 80u;
                    rc60b = sweet_metal_rt_compute_dispatch_groups_ex(&ops, NULL, cp60, NULL, 0u, tbs, 2u, grp2x2, &seq);
                    if (rc60b == 0) {
                        struct pipe_transfer *tx = NULL;
                        const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, out_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 8u, 8u, &tx);
                        if (m && tx) {
                            for (uint32_t y = 0u; y < 8u; ++y) {
                                const uint8_t *row = m + y * tx->stride;
                                for (uint32_t x = 0u; x < 8u; ++x) {
                                    int er = 255 - (int)(x * 28u + 20u);
                                    int eg = ((int)(y * 24u + 12u) / 2) + 8;
                                    int eb = ((int)(((x + y) * 14u + 10u) & 0xFFu) / 2) + 8;
                                    if (m13_abs_i32((int)row[x * 4u + 0u] - er) <= 1 &&
                                        m13_abs_i32((int)row[x * 4u + 1u] - eg) <= 1 &&
                                        m13_abs_i32((int)row[x * 4u + 2u] - eb) <= 1 &&
                                        row[x * 4u + 3u] == 255u) bgra_m++;
                                }
                            }
                            pipe_texture_unmap(io_ctx, tx);
                        }
                    }
                    sweetgl_metal_air_compute_destroy(cp60);
                }
                if (px_m == 64u && bgra_m == 64u) c_ok++;
                else sweet_drm_log("SWEET M14 C60 DIAG rc=%d,%d px=%u/64 bgra=%u/64", rc60a, rc60b, px_m, bgra_m);
            }
            hst.m13_count = 0u;
            if (bgra_in) pipe_resource_reference(&bgra_in, NULL);
            if (out_tex) pipe_resource_reference(&out_tex, NULL);
            if (in_tex)  pipe_resource_reference(&in_tex, NULL);
        }
        /* M14-r1 Case 61: Vertex Texture Fetch (VTF: VS texture2d::sample) */
        {
            const uint32_t kH61VTex = 0x61000001u, kH61RT = 0x61000002u, kH61VB = 0x61000003u;
            struct pipe_resource tmpl;
            memset(&tmpl, 0, sizeof(tmpl));
            tmpl.target = PIPE_TEXTURE_2D; tmpl.format = PIPE_FORMAT_R8G8B8A8_UNORM;
            tmpl.width0 = 2u; tmpl.height0 = 2u; tmpl.depth0 = 1u; tmpl.array_size = 1u;
            tmpl.usage = PIPE_USAGE_DEFAULT; tmpl.bind = PIPE_BIND_SAMPLER_VIEW;
            struct pipe_resource *vtex = screen->resource_create(screen, &tmpl);
            struct pipe_resource tmpl_rt = tmpl;
            tmpl_rt.width0 = 16u; tmpl_rt.height0 = 16u;
            tmpl_rt.bind = PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW;
            struct pipe_resource *rt61 = screen->resource_create(screen, &tmpl_rt);
            const float k_vtf_verts[4u * 8u] = {
                -0.5f, -0.5f, 0.0f, 1.0f,  0.25f, 0.25f, 0.0f, 0.0f,
                 0.5f, -0.5f, 0.0f, 1.0f,  0.25f, 0.25f, 0.0f, 0.0f,
                -0.5f,  0.0f, 0.0f, 1.0f,  0.25f, 0.25f, 0.0f, 0.0f,
                 0.5f,  0.0f, 0.0f, 1.0f,  0.25f, 0.25f, 0.0f, 0.0f,
            };
            struct pipe_resource *vb61 = pipe_buffer_create(screen, PIPE_BIND_CONSTANT_BUFFER | PIPE_BIND_VERTEX_BUFFER,
                                                            PIPE_USAGE_DEFAULT, sizeof(k_vtf_verts));
            hst.m13_count = 0u;
            if (vtex && rt61 && vb61) {
                const uint8_t vtex_px[16] = {
                    128u, 255u, 64u, 255u,  255u, 0u, 0u, 255u,
                    0u, 0u, 255u, 255u,     0u, 64u, 255u, 255u,
                };
                struct pipe_box box2; u_box_2d(0, 0, 2, 2, &box2);
                io_ctx->texture_subdata(io_ctx, vtex, 0u, PIPE_MAP_WRITE, &box2, vtex_px, 8u, 0u);
                pipe_buffer_write(io_ctx, vb61, 0u, sizeof(k_vtf_verts), k_vtf_verts);
                io_ctx->flush(io_ctx, NULL, 0);
                m13_slot_add(&hst, kH61VTex, vtex, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH61RT,   rt61, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH61VB,   vb61, (uint32_t)PIPE_FORMAT_R8_UNORM);
                SweetRenderPipelineConfig cfg61;
                memset(&cfg61, 0, sizeof(cfg61));
                cfg61.format = 70u; cfg61.write_mask = 0xFu; cfg61.color_mask = 1u;
                SweetMetalGalliumRenderPipeline *rp61 = NULL;
                int disp_ok = 0, clr_ok = 0, rc61 = -99;
                uint8_t pm[4] = {0}, pt[4] = {0}, pb[4] = {0};
                if (sweet_metal_rt_render_prepare(&ops, &ctr, "gallium", 1u, 0u, 0u,
                        k_m14_r1_bc, sizeof(k_m14_r1_bc), "vs_vtf_sample_2d", NULL, 0u,
                        k_m14_r1_bc, sizeof(k_m14_r1_bc), "fs_m14_pass_color", NULL, 0u,
                        &cfg61, &rp61, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp61) {
                    SweetRenderPass ps; memset(&ps, 0, sizeof(ps));
                    ps.target.handle = kH61RT; ps.target.width = 16u; ps.target.height = 16u;
                    ps.target.pitch = 64u; ps.target.format = 70u;
                    ps.color_mask = 1u; ps.load_action = 2u; ps.store_action = 1u;
                    ps.clear[3] = 1.0;
                    SweetRenderDraw dr; memset(&dr, 0, sizeof(dr));
                    dr.primitive = 4u; dr.first = 0u; dr.count = 4u; dr.instances = 1u;
                    dr.width = 16.0; dr.height = 16.0; dr.zfar = 1.0;
                    dr.scissor_width = 16u; dr.scissor_height = 16u;
                    SweetShaderBufferBinding bb; memset(&bb, 0, sizeof(bb));
                    bb.handle = kH61VB; bb.index = 0u; bb.offset = 0u; bb.bytes = sizeof(k_vtf_verts);
                    SweetShaderTextureBinding tb; memset(&tb, 0, sizeof(tb));
                    tb.handle = kH61VTex; tb.index = 0u; tb.stage = 1u;
                    tb.width = 2u; tb.height = 2u; tb.pitch = 8u; tb.format = 70u;
                    SweetShaderSamplerBinding sb; memset(&sb, 0, sizeof(sb));
                    sb.index = 0u; sb.stage = 1u; sb.normalized = 1u;
                    uint32_t spy = 0u;
                    rc61 = sweet_metal_rt_render_draw(&ops, &ctr, rp61, m6_spy_gles_render, &spy,
                                                      &ps, &dr, &bb, 1u, &tb, 1u, &sb, 1u, &seq);
                    if (rc61 == 0 && spy == 0u) {
                        struct pipe_transfer *tx = NULL;
                        const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, rt61, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 16u, 16u, &tx);
                        if (m && tx) {
                            memcpy(pm, m + 8u * tx->stride + 8u * 4u, 4u);
                            memcpy(pt, m + 6u * tx->stride + 8u * 4u, 4u);
                            memcpy(pb, m + 11u * tx->stride + 8u * 4u, 4u);
                            disp_ok = (m13_abs_i32((int)pm[0]-128)<=2 && m13_abs_i32((int)pm[1]-255)<=2 && m13_abs_i32((int)pm[2]-64)<=2 && pm[3]==255u &&
                                       m13_abs_i32((int)pt[0]-128)<=2 && m13_abs_i32((int)pt[1]-255)<=2 && m13_abs_i32((int)pt[2]-64)<=2 && pt[3]==255u);
                            clr_ok = (pb[0]==0u && pb[1]==0u && pb[2]==0u && pb[3]==255u);
                            pipe_texture_unmap(io_ctx, tx);
                        }
                    }
                    sweetgl_metal_air_render_destroy(rp61);
                }
                if (disp_ok) r_px++;
                if (clr_ok) r_px++;
                if (!(disp_ok && clr_ok)) {
                    sweet_drm_log("SWEET M14 C61 DIAG rc=%d m=%u,%u,%u t=%u,%u,%u b=%u,%u,%u",
                                  rc61, pm[0],pm[1],pm[2], pt[0],pt[1],pt[2], pb[0],pb[1],pb[2]);
                }
            }
            hst.m13_count = 0u;
            if (vb61) pipe_resource_reference(&vb61, NULL);
            if (rt61) pipe_resource_reference(&rt61, NULL);
            if (vtex) pipe_resource_reference(&vtex, NULL);
        }
        /* M14-r1 Case 62: Complete MTLPrimitiveType Topology (TriangleStrip/Line/LineStrip/Point+[[point_size]]) + Contract-7 */
        {
            const uint32_t kH62RT = 0x62000001u, kH62VB = 0x62000002u;
            struct pipe_resource tmpl_rt;
            memset(&tmpl_rt, 0, sizeof(tmpl_rt));
            tmpl_rt.target = PIPE_TEXTURE_2D; tmpl_rt.format = PIPE_FORMAT_R8G8B8A8_UNORM;
            tmpl_rt.width0 = 16u; tmpl_rt.height0 = 16u; tmpl_rt.depth0 = 1u; tmpl_rt.array_size = 1u;
            tmpl_rt.usage = PIPE_USAGE_DEFAULT;
            tmpl_rt.bind = PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW;
            struct pipe_resource *rt62 = screen->resource_create(screen, &tmpl_rt);
            struct pipe_resource *vb62 = pipe_buffer_create(screen, PIPE_BIND_CONSTANT_BUFFER | PIPE_BIND_VERTEX_BUFFER,
                                                            PIPE_USAGE_DEFAULT, 256u);
            hst.m13_count = 0u;
            if (rt62 && vb62) {
                m13_slot_add(&hst, kH62RT, rt62, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH62VB, vb62, (uint32_t)PIPE_FORMAT_R8_UNORM);
                SweetRenderPipelineConfig cfg62;
                memset(&cfg62, 0, sizeof(cfg62));
                cfg62.format = 70u; cfg62.write_mask = 0xFu; cfg62.color_mask = 1u;
                SweetMetalGalliumRenderPipeline *rp_prim = NULL, *rp_psiz = NULL;
                int ok62a = 0, ok62b = 0, ok62c = 0, ok62d = 0, ok62e = 0;
                uint32_t pt_px = 0u;
                SweetRenderPass ps; memset(&ps, 0, sizeof(ps));
                ps.target.handle = kH62RT; ps.target.width = 16u; ps.target.height = 16u;
                ps.target.pitch = 64u; ps.target.format = 70u;
                ps.color_mask = 1u; ps.load_action = 2u; ps.store_action = 1u;
                ps.clear[3] = 1.0;
                if (sweet_metal_rt_render_prepare(&ops, &ctr, "gallium", 1u, 0u, 0u,
                        k_m14_r1_bc, sizeof(k_m14_r1_bc), "vs_m14_prim", NULL, 0u,
                        k_m14_r1_bc, sizeof(k_m14_r1_bc), "fs_m14_pass_color", NULL, 0u,
                        &cfg62, &rp_prim, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp_prim) {
                    /* 62a: TriangleStrip (primitive=4) */
                    const float v_ts[4u * 8u] = {
                        -1.0f,-1.0f,0.0f,1.0f, 1.0f,0.25f,0.125f,1.0f,
                         1.0f,-1.0f,0.0f,1.0f, 1.0f,0.25f,0.125f,1.0f,
                        -1.0f, 1.0f,0.0f,1.0f, 1.0f,0.25f,0.125f,1.0f,
                         1.0f, 1.0f,0.0f,1.0f, 1.0f,0.25f,0.125f,1.0f,
                    };
                    pipe_buffer_write(io_ctx, vb62, 0u, sizeof(v_ts), v_ts);
                    io_ctx->flush(io_ctx, NULL, 0);
                    SweetRenderDraw dr; memset(&dr, 0, sizeof(dr));
                    dr.primitive = 4u; dr.first = 0u; dr.count = 4u; dr.instances = 1u;
                    dr.width = 16.0; dr.height = 16.0; dr.zfar = 1.0;
                    dr.scissor_width = 16u; dr.scissor_height = 16u;
                    SweetShaderBufferBinding bb; memset(&bb, 0, sizeof(bb));
                    bb.handle = kH62VB; bb.index = 0u; bb.offset = 0u; bb.bytes = sizeof(v_ts);
                    uint32_t spy = 0u;
                    if (sweet_metal_rt_render_draw(&ops, &ctr, rp_prim, m6_spy_gles_render, &spy,
                                                   &ps, &dr, &bb, 1u, NULL, 0u, NULL, 0u, &seq) == 0 && spy == 0u) {
                        struct pipe_transfer *tx = NULL;
                        const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, rt62, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 16u, 16u, &tx);
                        if (m && tx) {
                            const uint32_t pts[5][2] = {{1,1},{14,1},{1,14},{14,14},{8,8}};
                            ok62a = 1;
                            for (int i = 0; i < 5; ++i) {
                                const uint8_t *p = m + pts[i][1] * tx->stride + pts[i][0] * 4u;
                                if (!(p[0]==255u && m13_abs_i32((int)p[1]-64)<=2 && m13_abs_i32((int)p[2]-32)<=2 && p[3]==255u)) ok62a = 0;
                            }
                            pipe_texture_unmap(io_ctx, tx);
                        }
                    }
                    /* 62b: Line (primitive=1) */
                    const float v_ln[2u * 8u] = {
                        -0.75f,-0.0625f,0.0f,1.0f, 0.0f,1.0f,0.0f,1.0f,
                         0.75f,-0.0625f,0.0f,1.0f, 0.0f,1.0f,0.0f,1.0f,
                    };
                    pipe_buffer_write(io_ctx, vb62, 0u, sizeof(v_ln), v_ln);
                    io_ctx->flush(io_ctx, NULL, 0);
                    dr.primitive = 1u; dr.count = 2u; bb.bytes = sizeof(v_ln);
                    spy = 0u;
                    if (sweet_metal_rt_render_draw(&ops, &ctr, rp_prim, m6_spy_gles_render, &spy,
                                                   &ps, &dr, &bb, 1u, NULL, 0u, NULL, 0u, &seq) == 0 && spy == 0u) {
                        struct pipe_transfer *tx = NULL;
                        const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, rt62, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 16u, 16u, &tx);
                        if (m && tx) {
                            uint32_t hit = 0u;
                            for (uint32_t x = 3u; x <= 12u; ++x) {
                                const uint8_t *p = m + 8u * tx->stride + x * 4u;
                                if (p[0]==0u && p[1]==255u && p[2]==0u && p[3]==255u) hit++;
                            }
                            const uint8_t *pa = m + 4u * tx->stride + 8u * 4u;
                            const uint8_t *pb = m + 12u * tx->stride + 8u * 4u;
                            ok62b = (hit >= 8u && pa[1] == 0u && pb[1] == 0u);
                            pipe_texture_unmap(io_ctx, tx);
                        }
                    }
                    /* 62c: LineStrip (primitive=2) */
                    const float v_ls[3u * 8u] = {
                        -0.75f,  0.4375f,0.0f,1.0f, 0.0f,0.5f,1.0f,1.0f,
                         0.5625f,0.4375f,0.0f,1.0f, 0.0f,0.5f,1.0f,1.0f,
                         0.5625f,-0.6875f,0.0f,1.0f, 0.0f,0.5f,1.0f,1.0f,
                    };
                    pipe_buffer_write(io_ctx, vb62, 0u, sizeof(v_ls), v_ls);
                    io_ctx->flush(io_ctx, NULL, 0);
                    dr.primitive = 2u; dr.count = 3u; bb.bytes = sizeof(v_ls);
                    spy = 0u;
                    if (sweet_metal_rt_render_draw(&ops, &ctr, rp_prim, m6_spy_gles_render, &spy,
                                                   &ps, &dr, &bb, 1u, NULL, 0u, NULL, 0u, &seq) == 0 && spy == 0u) {
                        struct pipe_transfer *tx = NULL;
                        const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, rt62, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 16u, 16u, &tx);
                        if (m && tx) {
                            uint32_t leg1 = 0u, leg2 = 0u;
                            for (uint32_t x = 3u; x <= 11u; ++x) {
                                const uint8_t *p = m + 4u * tx->stride + x * 4u;
                                if (p[0]==0u && m13_abs_i32((int)p[1]-128)<=2 && p[2]==255u) leg1++;
                            }
                            for (uint32_t y = 5u; y <= 12u; ++y) {
                                const uint8_t *p = m + y * tx->stride + 12u * 4u;
                                if (p[0]==0u && m13_abs_i32((int)p[1]-128)<=2 && p[2]==255u) leg2++;
                            }
                            const uint8_t *pbg = m + 12u * tx->stride + 4u * 4u;
                            ok62c = (leg1 >= 6u && leg2 >= 6u && pbg[2] == 0u);
                            pipe_texture_unmap(io_ctx, tx);
                        }
                    }
                    /* 62e negative: primitive=5 rejected under Contract-7 */
                    dr.primitive = 5u; dr.count = 3u;
                    SweetMetalFallbackReason neg_r = sweet_metal_rt_render_draw_ex_check_reason(
                        &ps, NULL, &dr, NULL, NULL, 0u, NULL, 0u, NULL, 0u);
                    int neg_rc = sweetgl_metal_gallium_draw_render(rp_prim, &ps, &dr, &bb, 1u, NULL, 0u, NULL, 0u, &seq);
                    ok62e = (neg_r == SWEET_MG_FB_OTHER && neg_rc == SWEET_MG_FALLBACK_GLES);
                    sweetgl_metal_air_render_destroy(rp_prim);
                }
                if (sweet_metal_rt_render_prepare(&ops, &ctr, "gallium", 1u, 0u, 0u,
                        k_m14_r1_bc, sizeof(k_m14_r1_bc), "vs_m14_psize", NULL, 0u,
                        k_m14_r1_bc, sizeof(k_m14_r1_bc), "fs_m14_pass_color", NULL, 0u,
                        &cfg62, &rp_psiz, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp_psiz) {
                    /* 62d: Point (primitive=0) + [[point_size]]=5.0 */
                    const float v_pt[8u] = { 0.0625f, -0.0625f, 5.0f, 1.0f,  1.0f, 1.0f, 0.0f, 1.0f };
                    pipe_buffer_write(io_ctx, vb62, 0u, sizeof(v_pt), v_pt);
                    io_ctx->flush(io_ctx, NULL, 0);
                    SweetRenderDraw dr; memset(&dr, 0, sizeof(dr));
                    dr.primitive = 0u; dr.first = 0u; dr.count = 1u; dr.instances = 1u;
                    dr.width = 16.0; dr.height = 16.0; dr.zfar = 1.0;
                    dr.scissor_width = 16u; dr.scissor_height = 16u;
                    SweetShaderBufferBinding bb; memset(&bb, 0, sizeof(bb));
                    bb.handle = kH62VB; bb.index = 0u; bb.offset = 0u; bb.bytes = sizeof(v_pt);
                    uint32_t spy = 0u;
                    if (sweet_metal_rt_render_draw(&ops, &ctr, rp_psiz, m6_spy_gles_render, &spy,
                                                   &ps, &dr, &bb, 1u, NULL, 0u, NULL, 0u, &seq) == 0 && spy == 0u) {
                        struct pipe_transfer *tx = NULL;
                        const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, rt62, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 16u, 16u, &tx);
                        if (m && tx) {
                            for (uint32_t y = 0u; y < 16u; ++y) {
                                const uint8_t *row = m + y * tx->stride;
                                for (uint32_t x = 0u; x < 16u; ++x) {
                                    if (row[x*4u]==255u && row[x*4u+1u]==255u && row[x*4u+2u]==0u && row[x*4u+3u]==255u) pt_px++;
                                }
                            }
                            const uint8_t *pc = m + 8u * tx->stride + 8u * 4u;
                            const uint8_t *p0 = m + 1u * tx->stride + 1u * 4u;
                            ok62d = (pt_px >= 20u && pt_px <= 25u &&
                                     pc[0]==255u && pc[1]==255u && pc[2]==0u &&
                                     p0[0]==0u && p0[1]==0u && p0[2]==0u);
                            pipe_texture_unmap(io_ctx, tx);
                        }
                    }
                    sweetgl_metal_air_render_destroy(rp_psiz);
                }
                if (ok62a) r_px++;
                if (ok62b) r_px++;
                if (ok62c) r_px++;
                if (ok62d) r_px++;
                if (ok62e) r_px++;
                if (!(ok62a && ok62b && ok62c && ok62d && ok62e)) {
                    sweet_drm_log("SWEET M14 C62 DIAG ts=%d ln=%d ls=%d pt=%d(px=%u) neg=%d",
                                  ok62a, ok62b, ok62c, ok62d, pt_px, ok62e);
                }
            }
            hst.m13_count = 0u;
            if (vb62) pipe_resource_reference(&vb62, NULL);
            if (rt62) pipe_resource_reference(&rt62, NULL);
        }
        /* M14-r2 Case 64: Fragment Derivatives (dfdx/dfdy/fwidth) + discard_fragment() + [[front_facing]] */
        {
            const uint32_t kH64RT = 0x64000001u, kH64VB = 0x64000002u;
            struct pipe_resource rt_t; memset(&rt_t, 0, sizeof(rt_t));
            rt_t.target = PIPE_TEXTURE_2D; rt_t.format = PIPE_FORMAT_R8G8B8A8_UNORM;
            rt_t.width0 = 16u; rt_t.height0 = 16u; rt_t.depth0 = 1u; rt_t.array_size = 1u;
            rt_t.usage = PIPE_USAGE_DEFAULT; rt_t.bind = PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW;
            struct pipe_resource *rt64 = screen->resource_create(screen, &rt_t);
            struct pipe_resource *vb64 = pipe_buffer_create(screen, PIPE_BIND_CONSTANT_BUFFER | PIPE_BIND_SHADER_BUFFER | PIPE_BIND_VERTEX_BUFFER,
                                                            PIPE_USAGE_DEFAULT, 256u);
            hst.m13_count = 0u;
            if (rt64 && vb64) {
                m13_slot_add(&hst, kH64RT, rt64, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH64VB, vb64, (uint32_t)PIPE_FORMAT_R8_UNORM);
                SweetRenderPipelineConfig rpc; memset(&rpc, 0, sizeof(rpc));
                rpc.format = 70u; rpc.color_mask = 1u; rpc.write_mask = 0xFu;
                SweetRenderPass pass; memset(&pass, 0, sizeof(pass));
                pass.target.handle = kH64RT; pass.target.width = 16u; pass.target.height = 16u;
                pass.target.pitch = 64u; pass.target.format = 70u;
                pass.load_action = 2u; pass.store_action = 1u; pass.color_mask = 1u;
                SweetShaderBufferBinding vbb; memset(&vbb, 0, sizeof(vbb));
                vbb.handle = kH64VB; vbb.index = 0u; vbb.offset = 0u; vbb.bytes = 256u;
                SweetRenderDraw dr; memset(&dr, 0, sizeof(dr));
                dr.primitive = 3u; dr.first = 0u; dr.count = 6u; dr.instances = 1u;
                dr.width = 16.0; dr.height = 16.0;
                const float qverts[6 * 8] = {
                    -1.0f,-1.0f,0.0f,1.0f, 0.0f,0.0f, 0.0f,1.0f,
                     1.0f,-1.0f,0.0f,1.0f, 4.0f,0.0f, 4.0f,1.0f,
                     1.0f, 1.0f,0.0f,1.0f, 4.0f,8.0f,12.0f,1.0f,
                    -1.0f,-1.0f,0.0f,1.0f, 0.0f,0.0f, 0.0f,1.0f,
                     1.0f, 1.0f,0.0f,1.0f, 4.0f,8.0f,12.0f,1.0f,
                    -1.0f, 1.0f,0.0f,1.0f, 0.0f,8.0f, 8.0f,1.0f,
                };
                pipe_buffer_write(io_ctx, vb64, 0u, sizeof(qverts), qverts);
                io_ctx->flush(io_ctx, NULL, 0);
                int ok64a = 0, ok64b = 0, ok64c = 0;
                uint8_t dp[4] = {0}, dl[4] = {0}, drp[4] = {0};
                /* 64a: dfdx/dfdy/fwidth */
                {
                    SweetMetalGalliumRenderPipeline *rp = NULL;
                    if (sweet_metal_rt_render_prepare(&ops, &ctr, "gallium", 1u, 0u, 0u,
                            k_m14_r2_bc, sizeof(k_m14_r2_bc), "vs_m14r2_pos_col", NULL, 0u,
                            k_m14_r2_bc, sizeof(k_m14_r2_bc), "fs_m14r2_deriv", NULL, 0u,
                            &rpc, &rp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp) {
                        pass.clear[0] = 0.0; pass.clear[1] = 0.0; pass.clear[2] = 0.0; pass.clear[3] = 1.0;
                        uint32_t spy = 0u;
                        if (sweet_metal_rt_render_draw_ex(&ops, &ctr, rp, m6_spy_gles_render, &spy,
                                &pass, NULL, &dr, NULL, &vbb, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0 && spy == 0u) {
                            struct pipe_transfer *tx = NULL;
                            const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, rt64, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 16u, 16u, &tx);
                            if (m && tx) {
                                memcpy(dp, m + 8u * tx->stride + 8u * 4u, 4u);
                                ok64a = (m13_abs_i32((int)dp[0]-64)<=2 && m13_abs_i32((int)dp[1]-128)<=2 &&
                                         m13_abs_i32((int)dp[2]-191)<=2 && dp[3]==255u);
                                pipe_texture_unmap(io_ctx, tx);
                            }
                        }
                        sweetgl_metal_air_render_destroy(rp);
                    }
                }
                /* 64b: discard_fragment() */
                {
                    SweetMetalGalliumRenderPipeline *rp = NULL;
                    if (sweet_metal_rt_render_prepare(&ops, &ctr, "gallium", 1u, 0u, 0u,
                            k_m14_r2_bc, sizeof(k_m14_r2_bc), "vs_m14r2_pos_col", NULL, 0u,
                            k_m14_r2_bc, sizeof(k_m14_r2_bc), "fs_m14r2_discard", NULL, 0u,
                            &rpc, &rp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp) {
                        pass.clear[0] = 10.0/255.0; pass.clear[1] = 20.0/255.0; pass.clear[2] = 200.0/255.0; pass.clear[3] = 1.0;
                        uint32_t spy = 0u;
                        if (sweet_metal_rt_render_draw_ex(&ops, NULL, rp, m6_spy_gles_render, &spy,
                                &pass, NULL, &dr, NULL, &vbb, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0 && spy == 0u) {
                            struct pipe_transfer *tx = NULL;
                            const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, rt64, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 16u, 16u, &tx);
                            if (m && tx) {
                                memcpy(dl, m + 8u * tx->stride + 4u * 4u, 4u);
                                memcpy(drp, m + 8u * tx->stride + 12u * 4u, 4u);
                                ok64b = (m13_abs_i32((int)dl[0]-10)<=1 && m13_abs_i32((int)dl[1]-20)<=1 &&
                                         m13_abs_i32((int)dl[2]-200)<=1 && dl[3]==255u &&
                                         drp[0]==255u && m13_abs_i32((int)drp[1]-128)<=1 && drp[2]==0u && drp[3]==255u);
                                pipe_texture_unmap(io_ctx, tx);
                            }
                        }
                        sweetgl_metal_air_render_destroy(rp);
                    }
                }
                /* 64c: [[front_facing]] double-sided coloring + winding flip */
                {
                    const float fverts[6 * 8] = {
                        -0.9f,-0.8f,0.0f,1.0f, 0.0f,0.0f,0.0f,1.0f,
                        -0.5f, 0.8f,0.0f,1.0f, 0.0f,0.0f,0.0f,1.0f,
                        -0.1f,-0.8f,0.0f,1.0f, 0.0f,0.0f,0.0f,1.0f,
                         0.1f,-0.8f,0.0f,1.0f, 0.0f,0.0f,0.0f,1.0f,
                         0.9f,-0.8f,0.0f,1.0f, 0.0f,0.0f,0.0f,1.0f,
                         0.5f, 0.8f,0.0f,1.0f, 0.0f,0.0f,0.0f,1.0f,
                    };
                    pipe_buffer_write(io_ctx, vb64, 0u, sizeof(fverts), fverts);
                    io_ctx->flush(io_ctx, NULL, 0);
                    SweetMetalGalliumRenderPipeline *rp = NULL;
                    if (sweet_metal_rt_render_prepare(&ops, &ctr, "gallium", 1u, 0u, 0u,
                            k_m14_r2_bc, sizeof(k_m14_r2_bc), "vs_m14r2_pos_col", NULL, 0u,
                            k_m14_r2_bc, sizeof(k_m14_r2_bc), "fs_m14r2_frontface", NULL, 0u,
                            &rpc, &rp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp) {
                        pass.clear[0] = 0.0; pass.clear[1] = 0.0; pass.clear[2] = 0.0; pass.clear[3] = 1.0;
                        uint32_t spy = 0u;
                        if (sweet_metal_rt_render_draw_ex(&ops, NULL, rp, m6_spy_gles_render, &spy,
                                &pass, NULL, &dr, NULL, &vbb, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0 && spy == 0u) {
                            struct pipe_transfer *tx = NULL;
                            const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, rt64, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 16u, 16u, &tx);
                            if (m && tx) {
                                const uint8_t *pl = m + 8u * tx->stride + 4u * 4u;
                                const uint8_t *pr = m + 8u * tx->stride + 12u * 4u;
                                int p0_lg = (pl[0]==0u && pl[1]==255u && pl[2]==0u && pl[3]==255u);
                                int p0_rr = (pr[0]==255u && pr[1]==0u && pr[2]==0u && pr[3]==255u);
                                int p0_lr = (pl[0]==255u && pl[1]==0u && pl[2]==0u && pl[3]==255u);
                                int p0_rg = (pr[0]==0u && pr[1]==255u && pr[2]==0u && pr[3]==255u);
                                int p0_ok = (p0_lg && p0_rr) || (p0_lr && p0_rg);
                                pipe_texture_unmap(io_ctx, tx);
                                SweetRenderDraw dr_ccw = dr; dr_ccw.winding = 1u;
                                uint32_t spy2 = 0u;
                                int p1_ok = 0;
                                if (sweet_metal_rt_render_draw_ex(&ops, NULL, rp, m6_spy_gles_render, &spy2,
                                        &pass, NULL, &dr_ccw, NULL, &vbb, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0 && spy2 == 0u) {
                                    struct pipe_transfer *tx2 = NULL;
                                    const uint8_t *m2 = (const uint8_t *)pipe_texture_map(io_ctx, rt64, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 16u, 16u, &tx2);
                                    if (m2 && tx2) {
                                        const uint8_t *pl2 = m2 + 8u * tx2->stride + 4u * 4u;
                                        const uint8_t *pr2 = m2 + 8u * tx2->stride + 12u * 4u;
                                        if (p0_lg) p1_ok = (pl2[0]==255u && pl2[1]==0u && pr2[0]==0u && pr2[1]==255u);
                                        else p1_ok = (pl2[0]==0u && pl2[1]==255u && pr2[0]==255u && pr2[1]==0u);
                                        pipe_texture_unmap(io_ctx, tx2);
                                    }
                                }
                                ok64c = (p0_ok && p1_ok);
                            }
                        }
                        sweetgl_metal_air_render_destroy(rp);
                    }
                }
                if (ok64a) r_px++;
                if (ok64b) r_px++;
                if (ok64c) r_px++;
                if (!(ok64a && ok64b && ok64c)) {
                    sweet_drm_log("SWEET M14 C64 DIAG d=%d(%u,%u,%u) disc=%d ff=%d",
                                  ok64a, dp[0],dp[1],dp[2], ok64b, ok64c);
                }
            }
            hst.m13_count = 0u;
            if (vb64) pipe_resource_reference(&vb64, NULL);
            if (rt64) pipe_resource_reference(&rt64, NULL);
        }
        /* M14-r2 Case 65: Indexed Primitive Restart (0xFFFF / 0xFFFFFFFF) + baseVertex (index_bias=4) */
        {
            const uint32_t kH65RT = 0x65000001u, kH65VB = 0x65000002u, kH65IB16 = 0x65000003u, kH65IB32 = 0x65000004u;
            struct pipe_resource rt_t; memset(&rt_t, 0, sizeof(rt_t));
            rt_t.target = PIPE_TEXTURE_2D; rt_t.format = PIPE_FORMAT_R8G8B8A8_UNORM;
            rt_t.width0 = 32u; rt_t.height0 = 16u; rt_t.depth0 = 1u; rt_t.array_size = 1u;
            rt_t.usage = PIPE_USAGE_DEFAULT; rt_t.bind = PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW;
            struct pipe_resource *rt65 = screen->resource_create(screen, &rt_t);
            const float verts65[12 * 8] = {
                -1.0f,-1.0f,0.0f,1.0f, 1.0f,0.0f,0.0f,1.0f,
                 1.0f,-1.0f,0.0f,1.0f, 1.0f,0.0f,0.0f,1.0f,
                -1.0f, 1.0f,0.0f,1.0f, 1.0f,0.0f,0.0f,1.0f,
                 1.0f, 1.0f,0.0f,1.0f, 1.0f,0.0f,0.0f,1.0f,
                -0.875f,-0.75f,0.0f,1.0f, 0.0f,1.0f,0.0f,1.0f,
                -0.375f,-0.75f,0.0f,1.0f, 0.0f,1.0f,0.0f,1.0f,
                -0.875f, 0.75f,0.0f,1.0f, 0.0f,1.0f,0.0f,1.0f,
                -0.375f, 0.75f,0.0f,1.0f, 0.0f,1.0f,0.0f,1.0f,
                 0.375f,-0.75f,0.0f,1.0f, 0.0f,1.0f,0.0f,1.0f,
                 0.875f,-0.75f,0.0f,1.0f, 0.0f,1.0f,0.0f,1.0f,
                 0.375f, 0.75f,0.0f,1.0f, 0.0f,1.0f,0.0f,1.0f,
                 0.875f, 0.75f,0.0f,1.0f, 0.0f,1.0f,0.0f,1.0f,
            };
            const uint16_t idx16_65[9] = { 0u,1u,2u,3u, 0xFFFFu, 4u,5u,6u,7u };
            const uint32_t idx32_65[9] = { 0u,1u,2u,3u, 0xFFFFFFFFu, 4u,5u,6u,7u };
            uint32_t bbind = PIPE_BIND_CONSTANT_BUFFER | PIPE_BIND_SHADER_BUFFER | PIPE_BIND_VERTEX_BUFFER | PIPE_BIND_INDEX_BUFFER;
            struct pipe_resource *vb65 = pipe_buffer_create(screen, bbind, PIPE_USAGE_DEFAULT, sizeof(verts65));
            struct pipe_resource *ib16_65 = pipe_buffer_create(screen, bbind, PIPE_USAGE_DEFAULT, 64u);
            struct pipe_resource *ib32_65 = pipe_buffer_create(screen, bbind, PIPE_USAGE_DEFAULT, 64u);
            hst.m13_count = 0u;
            if (rt65 && vb65 && ib16_65 && ib32_65) {
                pipe_buffer_write(io_ctx, vb65, 0u, sizeof(verts65), verts65);
                pipe_buffer_write(io_ctx, ib16_65, 0u, sizeof(idx16_65), idx16_65);
                pipe_buffer_write(io_ctx, ib32_65, 0u, sizeof(idx32_65), idx32_65);
                io_ctx->flush(io_ctx, NULL, 0);
                m13_slot_add(&hst, kH65RT,   rt65,    (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH65VB,   vb65,    (uint32_t)PIPE_FORMAT_R8_UNORM);
                m13_slot_add(&hst, kH65IB16, ib16_65, (uint32_t)PIPE_FORMAT_R8_UNORM);
                m13_slot_add(&hst, kH65IB32, ib32_65, (uint32_t)PIPE_FORMAT_R8_UNORM);
                SweetRenderPipelineConfig rpc; memset(&rpc, 0, sizeof(rpc));
                rpc.format = 70u; rpc.color_mask = 1u; rpc.write_mask = 0xFu;
                SweetMetalGalliumRenderPipeline *rp = NULL;
                int ok65a = 0, ok65b = 0;
                if (sweet_metal_rt_render_prepare(&ops, &ctr, "gallium", 1u, 0u, 0u,
                        k_m14_r2_bc, sizeof(k_m14_r2_bc), "vs_m14r2_pos_col", NULL, 0u,
                        k_m14_r2_bc, sizeof(k_m14_r2_bc), "fs_m14r2_pass_color", NULL, 0u,
                        &rpc, &rp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp) {
                    SweetRenderPass pass; memset(&pass, 0, sizeof(pass));
                    pass.target.handle = kH65RT; pass.target.width = 32u; pass.target.height = 16u;
                    pass.target.pitch = 128u; pass.target.format = 70u;
                    pass.load_action = 2u; pass.store_action = 1u; pass.clear[3] = 1.0; pass.color_mask = 1u;
                    SweetShaderBufferBinding vbb; memset(&vbb, 0, sizeof(vbb));
                    vbb.handle = kH65VB; vbb.index = 0u; vbb.offset = 0u; vbb.bytes = sizeof(verts65);
                    SweetRenderDraw dr; memset(&dr, 0, sizeof(dr));
                    dr.primitive = 4u; dr.instances = 1u; dr.width = 32.0; dr.height = 16.0;
                    for (int pass_i = 0; pass_i < 2; ++pass_i) {
                        SweetRenderIndexedDraw ix; memset(&ix, 0, sizeof(ix));
                        ix.index_buffer_handle = (pass_i == 0) ? kH65IB16 : kH65IB32;
                        ix.index_type = (uint32_t)pass_i;
                        ix.index_count = 9u; ix.base_vertex = 4;
                        uint32_t spy = 0u;
                        int rc = sweet_metal_rt_render_draw_ex(&ops, (pass_i == 0) ? &ctr : NULL, rp,
                                m6_spy_gles_render, &spy, &pass, NULL, &dr, &ix,
                                &vbb, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq);
                        if (rc == 0 && spy == 0u) {
                            struct pipe_transfer *tx = NULL;
                            const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, rt65, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 32u, 16u, &tx);
                            if (m && tx) {
                                const uint8_t *pl = m + 8u * tx->stride + 6u * 4u;
                                const uint8_t *pg = m + 8u * tx->stride + 16u * 4u;
                                const uint8_t *pr = m + 8u * tx->stride + 26u * 4u;
                                int ok = (pl[0]==0u && pl[1]==255u && pl[2]==0u && pl[3]==255u &&
                                          pg[0]==0u && pg[1]==0u   && pg[2]==0u && pg[3]==255u &&
                                          pr[0]==0u && pr[1]==255u && pr[2]==0u && pr[3]==255u);
                                if (pass_i == 0) ok65a = ok; else ok65b = ok;
                                pipe_texture_unmap(io_ctx, tx);
                            }
                        }
                    }
                    sweetgl_metal_air_render_destroy(rp);
                }
                if (ok65a && ok65b) r_px++;
                else sweet_drm_log("SWEET M14 C65 DIAG u16=%d u32=%d", ok65a, ok65b);
            }
            hst.m13_count = 0u;
            if (ib32_65) pipe_resource_reference(&ib32_65, NULL);
            if (ib16_65) pipe_resource_reference(&ib16_65, NULL);
            if (vb65)    pipe_resource_reference(&vb65, NULL);
            if (rt65)    pipe_resource_reference(&rt65, NULL);
        }
        /* M14-r2 Case 66: Texture Swizzle Views (BGRA/RRRR/R01A) + sRGB Reinterpretation + Contract-7 Negative */
        {
            const uint32_t kH66RT = 0x66000001u, kH66VB = 0x66000002u, kH66RGBA = 0x66000003u, kH66BGRA = 0x66000004u;
            struct pipe_resource rt_t; memset(&rt_t, 0, sizeof(rt_t));
            rt_t.target = PIPE_TEXTURE_2D; rt_t.format = PIPE_FORMAT_R8G8B8A8_UNORM;
            rt_t.width0 = 8u; rt_t.height0 = 8u; rt_t.depth0 = 1u; rt_t.array_size = 1u;
            rt_t.usage = PIPE_USAGE_DEFAULT; rt_t.bind = PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW;
            struct pipe_resource *rt66 = screen->resource_create(screen, &rt_t);
            struct pipe_resource t4 = rt_t;
            t4.width0 = 4u; t4.height0 = 4u; t4.bind = PIPE_BIND_SAMPLER_VIEW;
            struct pipe_resource *t_rgba = screen->resource_create(screen, &t4);
            t4.format = PIPE_FORMAT_B8G8R8A8_UNORM;
            struct pipe_resource *t_bgra = screen->resource_create(screen, &t4);
            const float qverts[6 * 8] = {
                -1.0f,-1.0f,0.0f,1.0f, 0.5f,0.5f,0.0f,1.0f,
                 1.0f,-1.0f,0.0f,1.0f, 0.5f,0.5f,0.0f,1.0f,
                 1.0f, 1.0f,0.0f,1.0f, 0.5f,0.5f,0.0f,1.0f,
                -1.0f,-1.0f,0.0f,1.0f, 0.5f,0.5f,0.0f,1.0f,
                 1.0f, 1.0f,0.0f,1.0f, 0.5f,0.5f,0.0f,1.0f,
                -1.0f, 1.0f,0.0f,1.0f, 0.5f,0.5f,0.0f,1.0f,
            };
            struct pipe_resource *vb66 = pipe_buffer_create(screen, PIPE_BIND_CONSTANT_BUFFER | PIPE_BIND_SHADER_BUFFER | PIPE_BIND_VERTEX_BUFFER,
                                                            PIPE_USAGE_DEFAULT, sizeof(qverts));
            hst.m13_count = 0u;
            if (rt66 && t_rgba && t_bgra && vb66) {
                uint8_t px_r[64], px_b[64];
                for (int i = 0; i < 16; ++i) {
                    px_r[i*4+0]=188u; px_r[i*4+1]=64u; px_r[i*4+2]=32u;  px_r[i*4+3]=200u;
                    px_b[i*4+0]=32u;  px_b[i*4+1]=64u; px_b[i*4+2]=188u; px_b[i*4+3]=200u;
                }
                struct pipe_box b4; u_box_2d(0, 0, 4, 4, &b4);
                io_ctx->texture_subdata(io_ctx, t_rgba, 0u, PIPE_MAP_WRITE, &b4, px_r, 16u, 0u);
                io_ctx->texture_subdata(io_ctx, t_bgra, 0u, PIPE_MAP_WRITE, &b4, px_b, 16u, 0u);
                pipe_buffer_write(io_ctx, vb66, 0u, sizeof(qverts), qverts);
                io_ctx->flush(io_ctx, NULL, 0);
                m13_slot_add(&hst, kH66RT,   rt66,   (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH66VB,   vb66,   (uint32_t)PIPE_FORMAT_R8_UNORM);
                m13_slot_add(&hst, kH66RGBA, t_rgba, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH66BGRA, t_bgra, (uint32_t)PIPE_FORMAT_B8G8R8A8_UNORM);
                SweetRenderPipelineConfig rpc; memset(&rpc, 0, sizeof(rpc));
                rpc.format = 70u; rpc.color_mask = 1u; rpc.write_mask = 0xFu; rpc.fragment_texture_slots = 1u;
                SweetMetalGalliumRenderPipeline *rp = NULL;
                int ok66[6] = {0,0,0,0,0,0};
                if (sweet_metal_rt_render_prepare(&ops, &ctr, "gallium", 1u, 0u, 0u,
                        k_m14_r2_bc, sizeof(k_m14_r2_bc), "vs_m14r2_pos_col", NULL, 0u,
                        k_m14_r2_bc, sizeof(k_m14_r2_bc), "fs_m14r2_sample_tex", NULL, 0u,
                        &rpc, &rp, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp) {
                    SweetRenderPass pass; memset(&pass, 0, sizeof(pass));
                    pass.target.handle = kH66RT; pass.target.width = 8u; pass.target.height = 8u;
                    pass.target.pitch = 32u; pass.target.format = 70u;
                    pass.load_action = 2u; pass.store_action = 1u; pass.clear[3] = 1.0; pass.color_mask = 1u;
                    SweetShaderBufferBinding vbb; memset(&vbb, 0, sizeof(vbb));
                    vbb.handle = kH66VB; vbb.index = 0u; vbb.offset = 0u; vbb.bytes = sizeof(qverts);
                    SweetRenderDraw dr; memset(&dr, 0, sizeof(dr));
                    dr.primitive = 3u; dr.first = 0u; dr.count = 6u; dr.instances = 1u; dr.width = 8.0; dr.height = 8.0;
                    SweetShaderSamplerBinding smp; memset(&smp, 0, sizeof(smp));
                    smp.index = 0u; smp.stage = 2u; smp.normalized = 1u;
                    const struct { uint32_t h, fmt, usg; int er, eg, eb, ea, tol; } kCases[5] = {
                        { kH66RGBA, 70u, sweet_mg_pack_tex_swizzle(SWEET_MG_SWIZZLE_B, SWEET_MG_SWIZZLE_G, SWEET_MG_SWIZZLE_R, SWEET_MG_SWIZZLE_A), 32, 64, 188, 200, 1 },
                        { kH66RGBA, 70u, sweet_mg_pack_tex_swizzle(SWEET_MG_SWIZZLE_R, SWEET_MG_SWIZZLE_R, SWEET_MG_SWIZZLE_R, SWEET_MG_SWIZZLE_R), 188, 188, 188, 188, 1 },
                        { kH66RGBA, 70u, sweet_mg_pack_tex_swizzle(SWEET_MG_SWIZZLE_R, SWEET_MG_SWIZZLE_ZERO, SWEET_MG_SWIZZLE_ONE, SWEET_MG_SWIZZLE_A), 188, 0, 255, 200, 1 },
                        { kH66RGBA, 71u, 0u, 128, 13, 4, 200, 2 },
                        { kH66BGRA, 81u, sweet_mg_pack_tex_swizzle(SWEET_MG_SWIZZLE_B, SWEET_MG_SWIZZLE_G, SWEET_MG_SWIZZLE_R, SWEET_MG_SWIZZLE_A), 4, 13, 128, 200, 2 },
                    };
                    for (int ci = 0; ci < 5; ++ci) {
                        SweetShaderTextureBinding tb; memset(&tb, 0, sizeof(tb));
                        tb.handle = kCases[ci].h; tb.index = 0u; tb.stage = 2u;
                        tb.width = 4u; tb.height = 4u; tb.pitch = 16u;
                        tb.format = kCases[ci].fmt; tb.usage = kCases[ci].usg;
                        uint32_t spy = 0u;
                        int rc = sweet_metal_rt_render_draw_ex(&ops, (ci == 0) ? &ctr : NULL, rp,
                                m6_spy_gles_render, &spy, &pass, NULL, &dr, NULL,
                                &vbb, 1u, NULL, 0u, &tb, 1u, &smp, 1u, &seq);
                        if (rc == 0 && spy == 0u) {
                            struct pipe_transfer *tx = NULL;
                            const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, rt66, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 8u, 8u, &tx);
                            if (m && tx) {
                                const uint8_t *p = m + 4u * tx->stride + 4u * 4u;
                                ok66[ci] = (m13_abs_i32((int)p[0]-kCases[ci].er) <= kCases[ci].tol &&
                                            m13_abs_i32((int)p[1]-kCases[ci].eg) <= kCases[ci].tol &&
                                            m13_abs_i32((int)p[2]-kCases[ci].eb) <= kCases[ci].tol &&
                                            m13_abs_i32((int)p[3]-kCases[ci].ea) <= kCases[ci].tol);
                                pipe_texture_unmap(io_ctx, tx);
                            }
                        }
                    }
                    /* 66f: Contract-7 negative checks */
                    SweetShaderTextureBinding tb_bad; memset(&tb_bad, 0, sizeof(tb_bad));
                    tb_bad.handle = kH66RGBA; tb_bad.index = 0u; tb_bad.stage = 2u;
                    tb_bad.width = 4u; tb_bad.height = 4u; tb_bad.pitch = 16u; tb_bad.format = 115u;
                    int rc_bf = sweetgl_metal_gallium_draw_render_ex(rp, &pass, NULL, &dr, NULL, &vbb, 1u, NULL, 0u, &tb_bad, 1u, &smp, 1u, &seq);
                    tb_bad.format = 70u; tb_bad.usage = sweet_mg_pack_tex_swizzle(6u, 1u, 2u, 3u);
                    SweetMetalFallbackReason r_bs = sweet_metal_rt_render_draw_ex_check_reason(&pass, NULL, &dr, NULL, NULL, 0u, &tb_bad, 1u, &smp, 1u);
                    int rc_bs = sweetgl_metal_gallium_draw_render_ex(rp, &pass, NULL, &dr, NULL, &vbb, 1u, NULL, 0u, &tb_bad, 1u, &smp, 1u, &seq);
                    ok66[5] = (sweet_metal_rt_texture_view_format_compatible(70u, 71u) &&
                               sweet_metal_rt_texture_view_format_compatible(80u, 81u) &&
                               !sweet_metal_rt_texture_view_format_compatible(70u, 115u) &&
                               !sweet_metal_rt_texture_view_format_compatible(70u, 80u) &&
                               rc_bf == SWEET_MG_FALLBACK_GLES &&
                               r_bs == SWEET_MG_FB_FMT &&
                               rc_bs == SWEET_MG_FALLBACK_GLES);
                    sweetgl_metal_air_render_destroy(rp);
                }
                if (ok66[0] && ok66[1] && ok66[2]) r_px++;
                if (ok66[3] && ok66[4] && ok66[5]) r_px++;
                if (!(ok66[0] && ok66[1] && ok66[2] && ok66[3] && ok66[4] && ok66[5])) {
                    sweet_drm_log("SWEET M14 C66 DIAG ok=%d%d%d%d%d%d", ok66[0],ok66[1],ok66[2],ok66[3],ok66[4],ok66[5]);
                }
            }
            hst.m13_count = 0u;
            if (vb66)   pipe_resource_reference(&vb66, NULL);
            if (t_bgra) pipe_resource_reference(&t_bgra, NULL);
            if (t_rgba) pipe_resource_reference(&t_rgba, NULL);
            if (rt66)   pipe_resource_reference(&rt66, NULL);
        }
        /* M15-r1 Case 68: Runtime MTLFunctionConstantValues Compute + Cache Isolation (+2 cg, +2 c_ok) */
        {
            const uint32_t kH68In = 0x68000001u, kH68Out0 = 0x68000002u, kH68Out1 = 0x68000003u;
            const uint32_t kN68 = 16u;
            struct pipe_resource bt; memset(&bt, 0, sizeof(bt));
            bt.target = PIPE_BUFFER; bt.format = PIPE_FORMAT_R8_UNORM;
            bt.width0 = kN68 * sizeof(uint32_t); bt.height0 = 1u; bt.depth0 = 1u; bt.array_size = 1u;
            bt.usage = PIPE_USAGE_DEFAULT; bt.bind = PIPE_BIND_SHADER_BUFFER;
            struct pipe_resource *in_b = screen->resource_create(screen, &bt);
            struct pipe_resource *o0_b = screen->resource_create(screen, &bt);
            struct pipe_resource *o1_b = screen->resource_create(screen, &bt);
            hst.m13_count = 0u;
            int ok_neg = 0, ok_fc0 = 0, ok_fc1 = 0, ok_iso = 0;
            if (in_b && o0_b && o1_b) {
                m13_slot_add(&hst, kH68In,   in_b, (uint32_t)PIPE_FORMAT_R8_UNORM);
                m13_slot_add(&hst, kH68Out0, o0_b, (uint32_t)PIPE_FORMAT_R8_UNORM);
                m13_slot_add(&hst, kH68Out1, o1_b, (uint32_t)PIPE_FORMAT_R8_UNORM);
                uint32_t inv[16], zbuf[16];
                for (uint32_t i = 0u; i < kN68; ++i) { inv[i] = i + 10u; zbuf[i] = 0u; }
                pipe_buffer_write(io_ctx, in_b, 0u, sizeof(inv), inv);
                pipe_buffer_write(io_ctx, o0_b, 0u, sizeof(zbuf), zbuf);
                pipe_buffer_write(io_ctx, o1_b, 0u, sizeof(zbuf), zbuf);
                io_ctx->flush(io_ctx, NULL, 0);
                const uint32_t lsz16[3] = { 16u, 1u, 1u }, grp1[3] = { 1u, 1u, 1u };
                SweetMetalGalliumComputePipeline *cp_neg = NULL;
                ok_neg = (sweet_metal_rt_compute_prepare(&ops, NULL, "gallium",
                            k_m15_r1_cs_fc_bc, sizeof(k_m15_r1_cs_fc_bc), "cs_fc_branch",
                            lsz16, NULL, 0u, &cp_neg, err, sizeof(err)) == SWEET_METAL_ROUTE_FALLBACK_GLES &&
                          cp_neg == NULL);
                SweetMetalFuncConstBag bag0, bag1;
                sweet_metal_rt_fc_bag_init(&bag0);
                sweet_metal_rt_fc_bag_init(&bag1);
                const uint8_t bf = 0u, bt_v = 1u;
                const uint32_t bias0 = 5u, bias1 = 7u;
                int bag_ok = sweet_metal_rt_fc_bag_set_mtl(&bag0, 0u, 53u, &bf) &&
                             sweet_metal_rt_fc_bag_set_mtl(&bag0, 1u, 33u, &bias0) &&
                             sweet_metal_rt_fc_bag_set_mtl(&bag1, 0u, 53u, &bt_v) &&
                             sweet_metal_rt_fc_bag_set_mtl(&bag1, 1u, 33u, &bias1);
                SweetMetalGalliumPipelineCacheStats st0, st1, st2;
                memset(&st0, 0, sizeof(st0)); memset(&st1, 0, sizeof(st1)); memset(&st2, 0, sizeof(st2));
                (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st0);
                SweetMetalGalliumComputePipeline *cp0 = NULL, *cp1 = NULL;
                SweetMetalRoutingDecision d0 = sweet_metal_rt_compute_prepare(&ops, &ctr, "gallium",
                    k_m15_r1_cs_fc_bc, sizeof(k_m15_r1_cs_fc_bc), "cs_fc_branch",
                    lsz16, bag0.items, bag0.count, &cp0, err, sizeof(err));
                SweetMetalRoutingDecision d1 = sweet_metal_rt_compute_prepare(&ops, &ctr, "gallium",
                    k_m15_r1_cs_fc_bc, sizeof(k_m15_r1_cs_fc_bc), "cs_fc_branch",
                    lsz16, bag1.items, bag1.count, &cp1, err, sizeof(err));
                (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st1);
                if (bag_ok && d0 == SWEET_METAL_ROUTE_GALLIUM && cp0 &&
                    d1 == SWEET_METAL_ROUTE_GALLIUM && cp1) {
                    SweetShaderBufferBinding b0[2], b1[2];
                    memset(b0, 0, sizeof(b0)); memset(b1, 0, sizeof(b1));
                    b0[0].handle = kH68In;   b0[0].index = 0u; b0[0].bytes = sizeof(inv);
                    b0[1].handle = kH68Out0; b0[1].index = 1u; b0[1].bytes = sizeof(inv);
                    b1[0].handle = kH68In;   b1[0].index = 0u; b1[0].bytes = sizeof(inv);
                    b1[1].handle = kH68Out1; b1[1].index = 1u; b1[1].bytes = sizeof(inv);
                    uint32_t spy_c0 = 0u, spy_c1 = 0u;
                    int rc0 = sweet_metal_rt_compute_dispatch_groups(&ops, &ctr, cp0, m6_spy_gles_compute, &spy_c0, b0, 2u, grp1, lsz16, &seq);
                    int rc1 = sweet_metal_rt_compute_dispatch_groups(&ops, &ctr, cp1, m6_spy_gles_compute, &spy_c1, b1, 2u, grp1, lsz16, &seq);
                    if (rc0 == 0 && rc1 == 0 && spy_c0 == 0u && spy_c1 == 0u) {
                        struct pipe_transfer *tx0 = NULL, *tx1 = NULL;
                        const uint32_t *r0 = (const uint32_t *)pipe_buffer_map(io_ctx, o0_b, PIPE_MAP_READ, &tx0);
                        const uint32_t *r1 = (const uint32_t *)pipe_buffer_map(io_ctx, o1_b, PIPE_MAP_READ, &tx1);
                        if (r0 && tx0 && r1 && tx1) {
                            int m0 = 1, m1 = 1;
                            for (uint32_t i = 0u; i < kN68; ++i) {
                                if (r0[i] != inv[i] * 2u + 5u) m0 = 0;
                                if (r1[i] != inv[i] * 3u + 7u + 100u) m1 = 0;
                            }
                            ok_fc0 = m0; ok_fc1 = m1;
                        }
                        if (tx1) pipe_buffer_unmap(io_ctx, tx1);
                        if (tx0) pipe_buffer_unmap(io_ctx, tx0);
                    }
                    SweetMetalGalliumComputePipeline *cp0h = NULL, *cp1h = NULL;
                    SweetMetalRoutingDecision d0h = sweet_metal_rt_compute_prepare(&ops, NULL, "gallium",
                        k_m15_r1_cs_fc_bc, sizeof(k_m15_r1_cs_fc_bc), "cs_fc_branch",
                        lsz16, bag0.items, bag0.count, &cp0h, err, sizeof(err));
                    SweetMetalRoutingDecision d1h = sweet_metal_rt_compute_prepare(&ops, NULL, "gallium",
                        k_m15_r1_cs_fc_bc, sizeof(k_m15_r1_cs_fc_bc), "cs_fc_branch",
                        lsz16, bag1.items, bag1.count, &cp1h, err, sizeof(err));
                    (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st2);
                    if (d0h == SWEET_METAL_ROUTE_GALLIUM && cp0h && d1h == SWEET_METAL_ROUTE_GALLIUM && cp1h) {
                        pipe_buffer_write(io_ctx, o0_b, 0u, sizeof(zbuf), zbuf);
                        pipe_buffer_write(io_ctx, o1_b, 0u, sizeof(zbuf), zbuf);
                        io_ctx->flush(io_ctx, NULL, 0);
                        int rch0 = sweet_metal_rt_compute_dispatch_groups(&ops, NULL, cp0h, m6_spy_gles_compute, &spy_c0, b0, 2u, grp1, lsz16, &seq);
                        int rch1 = sweet_metal_rt_compute_dispatch_groups(&ops, NULL, cp1h, m6_spy_gles_compute, &spy_c1, b1, 2u, grp1, lsz16, &seq);
                        struct pipe_transfer *tx0 = NULL, *tx1 = NULL;
                        const uint32_t *r0h = (const uint32_t *)pipe_buffer_map(io_ctx, o0_b, PIPE_MAP_READ, &tx0);
                        const uint32_t *r1h = (const uint32_t *)pipe_buffer_map(io_ctx, o1_b, PIPE_MAP_READ, &tx1);
                        if (rch0 == 0 && rch1 == 0 && r0h && tx0 && r1h && tx1) {
                            ok_iso = (st1.misses >= st0.misses + 2u && st2.hits >= st1.hits + 2u &&
                                      st2.misses == st1.misses && r0h[0] == (10u * 2u + 5u) &&
                                      r1h[0] == (10u * 3u + 7u + 100u));
                        }
                        if (tx1) pipe_buffer_unmap(io_ctx, tx1);
                        if (tx0) pipe_buffer_unmap(io_ctx, tx0);
                    }
                    if (cp0h) sweetgl_metal_air_compute_destroy(cp0h);
                    if (cp1h) sweetgl_metal_air_compute_destroy(cp1h);
                }
                if (cp0) sweetgl_metal_air_compute_destroy(cp0);
                if (cp1) sweetgl_metal_air_compute_destroy(cp1);
            }
            if (ok_neg && ok_fc0) c_ok++;
            if (ok_fc1 && ok_iso) c_ok++;
            if (!(ok_neg && ok_fc0 && ok_fc1 && ok_iso)) {
                sweet_drm_log("SWEET M15 C68 DIAG neg=%d fc0=%d fc1=%d iso=%d", ok_neg, ok_fc0, ok_fc1, ok_iso);
            }
            hst.m13_count = 0u;
            if (o1_b) pipe_resource_reference(&o1_b, NULL);
            if (o0_b) pipe_resource_reference(&o0_b, NULL);
            if (in_b) pipe_resource_reference(&in_b, NULL);
        }
        /* M15-r1 Case 69: Runtime MTLFunctionConstantValues Render + Cache Isolation (+2 rg, +2 r_px) */
        {
            const uint32_t kH69RT = 0x69000001u, kH69VB = 0x69000002u;
            struct pipe_resource rt_t; memset(&rt_t, 0, sizeof(rt_t));
            rt_t.target = PIPE_TEXTURE_2D; rt_t.format = PIPE_FORMAT_R8G8B8A8_UNORM;
            rt_t.width0 = 16u; rt_t.height0 = 16u; rt_t.depth0 = 1u; rt_t.array_size = 1u;
            rt_t.usage = PIPE_USAGE_DEFAULT; rt_t.bind = PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW;
            struct pipe_resource *rt69 = screen->resource_create(screen, &rt_t);
            struct pipe_resource vb_t; memset(&vb_t, 0, sizeof(vb_t));
            vb_t.target = PIPE_BUFFER; vb_t.format = PIPE_FORMAT_R8_UNORM;
            vb_t.width0 = 256u; vb_t.height0 = 1u; vb_t.depth0 = 1u; vb_t.array_size = 1u;
            vb_t.usage = PIPE_USAGE_DEFAULT; vb_t.bind = PIPE_BIND_CONSTANT_BUFFER | PIPE_BIND_SHADER_BUFFER | PIPE_BIND_VERTEX_BUFFER;
            struct pipe_resource *vb69 = screen->resource_create(screen, &vb_t);
            hst.m13_count = 0u;
            int ok_r0 = 0, ok_r1 = 0, ok_riso = 0;
            if (rt69 && vb69) {
                m13_slot_add(&hst, kH69RT, rt69, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                m13_slot_add(&hst, kH69VB, vb69, (uint32_t)PIPE_FORMAT_R8_UNORM);
                const float q69[6 * 8] = {
                    -1.0f,-1.0f,0.0f,1.0f, 1.0f,1.0f,1.0f,1.0f,
                     1.0f,-1.0f,0.0f,1.0f, 1.0f,1.0f,1.0f,1.0f,
                     1.0f, 1.0f,0.0f,1.0f, 1.0f,1.0f,1.0f,1.0f,
                    -1.0f,-1.0f,0.0f,1.0f, 1.0f,1.0f,1.0f,1.0f,
                     1.0f, 1.0f,0.0f,1.0f, 1.0f,1.0f,1.0f,1.0f,
                    -1.0f, 1.0f,0.0f,1.0f, 1.0f,1.0f,1.0f,1.0f,
                };
                pipe_buffer_write(io_ctx, vb69, 0u, sizeof(q69), q69);
                io_ctx->flush(io_ctx, NULL, 0);
                SweetRenderPipelineConfig cfg69; memset(&cfg69, 0, sizeof(cfg69));
                cfg69.format = 70u; cfg69.color_mask = 1u; cfg69.write_mask = 0xFu;
                SweetMetalFuncConstBag fbag0, fbag1;
                sweet_metal_rt_fc_bag_init(&fbag0);
                sweet_metal_rt_fc_bag_init(&fbag1);
                const uint8_t s0 = 0u, s1 = 1u;
                const float col0[4] = { 1.0f, 0.0f, 0.0f, 1.0f };
                const float col1[4] = { 0.0f, 1.0f, 0.0f, 1.0f };
                int fbag_ok = sweet_metal_rt_fc_bag_set_mtl(&fbag0, 0u, 53u, &s0) &&
                              sweet_metal_rt_fc_bag_set_mtl(&fbag0, 1u, 6u, col0) &&
                              sweet_metal_rt_fc_bag_set_mtl(&fbag1, 0u, 53u, &s1) &&
                              sweet_metal_rt_fc_bag_set_mtl(&fbag1, 1u, 6u, col1);
                SweetMetalGalliumPipelineCacheStats rs0, rs1, rs2;
                memset(&rs0, 0, sizeof(rs0)); memset(&rs1, 0, sizeof(rs1)); memset(&rs2, 0, sizeof(rs2));
                (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &rs0);
                SweetMetalGalliumRenderPipeline *rp0 = NULL, *rp1 = NULL;
                SweetMetalRoutingDecision rd0 = sweet_metal_rt_render_prepare(&ops, &ctr, "gallium", 1u, 0u, 0u,
                    k_m14_r2_bc, sizeof(k_m14_r2_bc), "vs_m14r2_pos_col", NULL, 0u,
                    k_m15_r1_fs_fc_bc, sizeof(k_m15_r1_fs_fc_bc), "fs_fc_color", fbag0.items, fbag0.count,
                    &cfg69, &rp0, err, sizeof(err));
                SweetMetalRoutingDecision rd1 = sweet_metal_rt_render_prepare(&ops, &ctr, "gallium", 1u, 0u, 0u,
                    k_m14_r2_bc, sizeof(k_m14_r2_bc), "vs_m14r2_pos_col", NULL, 0u,
                    k_m15_r1_fs_fc_bc, sizeof(k_m15_r1_fs_fc_bc), "fs_fc_color", fbag1.items, fbag1.count,
                    &cfg69, &rp1, err, sizeof(err));
                (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &rs1);
                if (fbag_ok && rd0 == SWEET_METAL_ROUTE_GALLIUM && rp0 &&
                    rd1 == SWEET_METAL_ROUTE_GALLIUM && rp1) {
                    SweetRenderPass pass; memset(&pass, 0, sizeof(pass));
                    pass.target.handle = kH69RT; pass.target.width = 16u; pass.target.height = 16u;
                    pass.target.pitch = 64u; pass.target.format = 70u;
                    pass.load_action = 2u; pass.store_action = 1u; pass.color_mask = 1u; pass.clear[3] = 1.0;
                    SweetShaderBufferBinding vbb69; memset(&vbb69, 0, sizeof(vbb69));
                    vbb69.handle = kH69VB; vbb69.index = 0u; vbb69.bytes = 256u;
                    SweetRenderDraw dr; memset(&dr, 0, sizeof(dr));
                    dr.primitive = 3u; dr.count = 6u; dr.instances = 1u; dr.width = 16.0; dr.height = 16.0;
                    uint32_t spy0 = 0u, spy1 = 0u;
                    if (sweet_metal_rt_render_draw_ex(&ops, &ctr, rp0, m6_spy_gles_render, &spy0,
                            &pass, NULL, &dr, NULL, &vbb69, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0 && spy0 == 0u) {
                        struct pipe_transfer *tx = NULL;
                        const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, rt69, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 16u, 16u, &tx);
                        if (m && tx) {
                            const uint8_t *p = m + 8u * tx->stride + 8u * 4u;
                            ok_r0 = (p[0] == 255u && p[1] == 0u && p[2] == 0u && p[3] == 255u);
                            pipe_texture_unmap(io_ctx, tx);
                        }
                    }
                    if (sweet_metal_rt_render_draw_ex(&ops, &ctr, rp1, m6_spy_gles_render, &spy1,
                            &pass, NULL, &dr, NULL, &vbb69, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0 && spy1 == 0u) {
                        struct pipe_transfer *tx = NULL;
                        const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, rt69, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 16u, 16u, &tx);
                        if (m && tx) {
                            const uint8_t *p = m + 8u * tx->stride + 8u * 4u;
                            ok_r1 = (p[0] == 0u && p[1] == 255u && p[2] == 255u && p[3] == 255u);
                            pipe_texture_unmap(io_ctx, tx);
                        }
                    }
                    SweetMetalGalliumRenderPipeline *rp0h = NULL, *rp1h = NULL;
                    SweetMetalRoutingDecision rd0h = sweet_metal_rt_render_prepare(&ops, NULL, "gallium", 1u, 0u, 0u,
                        k_m14_r2_bc, sizeof(k_m14_r2_bc), "vs_m14r2_pos_col", NULL, 0u,
                        k_m15_r1_fs_fc_bc, sizeof(k_m15_r1_fs_fc_bc), "fs_fc_color", fbag0.items, fbag0.count,
                        &cfg69, &rp0h, err, sizeof(err));
                    SweetMetalRoutingDecision rd1h = sweet_metal_rt_render_prepare(&ops, NULL, "gallium", 1u, 0u, 0u,
                        k_m14_r2_bc, sizeof(k_m14_r2_bc), "vs_m14r2_pos_col", NULL, 0u,
                        k_m15_r1_fs_fc_bc, sizeof(k_m15_r1_fs_fc_bc), "fs_fc_color", fbag1.items, fbag1.count,
                        &cfg69, &rp1h, err, sizeof(err));
                    (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &rs2);
                    if (rd0h == SWEET_METAL_ROUTE_GALLIUM && rp0h && rd1h == SWEET_METAL_ROUTE_GALLIUM && rp1h &&
                        sweet_metal_rt_render_draw_ex(&ops, NULL, rp0h, m6_spy_gles_render, &spy0,
                            &pass, NULL, &dr, NULL, &vbb69, 1u, NULL, 0u, NULL, 0u, NULL, 0u, &seq) == 0) {
                        struct pipe_transfer *tx = NULL;
                        const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, rt69, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 16u, 16u, &tx);
                        if (m && tx) {
                            const uint8_t *p = m + 8u * tx->stride + 8u * 4u;
                            ok_riso = (rs1.misses >= rs0.misses + 2u && rs2.hits >= rs1.hits + 2u &&
                                       rs2.misses == rs1.misses && p[0] == 255u && p[1] == 0u && p[2] == 0u && p[3] == 255u);
                            pipe_texture_unmap(io_ctx, tx);
                        }
                    }
                    if (rp0h) sweetgl_metal_air_render_destroy(rp0h);
                    if (rp1h) sweetgl_metal_air_render_destroy(rp1h);
                }
                if (rp0) sweetgl_metal_air_render_destroy(rp0);
                if (rp1) sweetgl_metal_air_render_destroy(rp1);
            }
            if (ok_r0) r_px++;
            if (ok_r1 && ok_riso) r_px++;
            if (!(ok_r0 && ok_r1 && ok_riso)) {
                sweet_drm_log("SWEET M15 C69 DIAG r0=%d r1=%d iso=%d", ok_r0, ok_r1, ok_riso);
            }
            hst.m13_count = 0u;
            if (vb69) pipe_resource_reference(&vb69, NULL);
            if (rt69) pipe_resource_reference(&rt69, NULL);
        }
        /* M15-r1 Case 70: High-Slot [[texture(10)]] Compact Storage Image Remap (+1 cg, +1 c_ok) */
        {
            const uint32_t kH70Tex = 0x70000001u;
            struct pipe_resource t70; memset(&t70, 0, sizeof(t70));
            t70.target = PIPE_TEXTURE_2D; t70.format = PIPE_FORMAT_R8G8B8A8_UNORM;
            t70.width0 = 8u; t70.height0 = 8u; t70.depth0 = 1u; t70.array_size = 1u;
            t70.usage = PIPE_USAGE_DEFAULT;
            t70.bind = PIPE_BIND_SHADER_IMAGE | PIPE_BIND_SAMPLER_VIEW | PIPE_BIND_RENDER_TARGET;
            struct pipe_resource *tex70 = screen->resource_create(screen, &t70);
            hst.m13_count = 0u;
            uint32_t c70_match = 0u;
            if (tex70) {
                m13_slot_add(&hst, kH70Tex, tex70, (uint32_t)PIPE_FORMAT_R8G8B8A8_UNORM);
                uint8_t sent[8u * 8u * 4u]; memset(sent, 0x33, sizeof(sent));
                struct pipe_box b8; u_box_2d(0, 0, 8, 8, &b8);
                io_ctx->texture_subdata(io_ctx, tex70, 0u, PIPE_MAP_WRITE, &b8, sent, 32u, 0u);
                io_ctx->flush(io_ctx, NULL, 0);
                const uint32_t lsz4[3] = { 4u, 4u, 1u }, grp2[3] = { 2u, 2u, 1u };
                SweetMetalGalliumComputePipeline *cp70 = NULL;
                if (sweet_metal_rt_compute_prepare(&ops, &ctr, "gallium",
                        k_m15_r1_vs_img10_bc, sizeof(k_m15_r1_vs_img10_bc),
                        "cs_imgstore_slot10", lsz4, NULL, 0u, &cp70, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && cp70) {
                    SweetShaderTextureBinding tb70; memset(&tb70, 0, sizeof(tb70));
                    tb70.handle = kH70Tex; tb70.index = 10u;
                    tb70.width = 8u; tb70.height = 8u; tb70.pitch = 32u; tb70.format = 70u;
                    if (sweet_metal_rt_compute_dispatch_groups_ex(&ops, &ctr, cp70, NULL, 0u, &tb70, 1u, grp2, &seq) == 0) {
                        struct pipe_transfer *tx = NULL;
                        const uint8_t *m = (const uint8_t *)pipe_texture_map(io_ctx, tex70, 0u, 0u, PIPE_MAP_READ, 0u, 0u, 8u, 8u, &tx);
                        if (m && tx) {
                            for (uint32_t y = 0u; y < 8u; ++y) {
                                const uint8_t *row = m + y * tx->stride;
                                for (uint32_t x = 0u; x < 8u; ++x) {
                                    int er = (int)(x * 24u + 32u), eg = (int)(y * 24u + 16u), eb = (int)((x + y) * 12u + 40u);
                                    if (m13_abs_i32((int)row[x*4u] - er) <= 1 && m13_abs_i32((int)row[x*4u+1u] - eg) <= 1 &&
                                        m13_abs_i32((int)row[x*4u+2u] - eb) <= 1 && row[x*4u+3u] == 255u) c70_match++;
                                }
                            }
                            pipe_texture_unmap(io_ctx, tx);
                        }
                    }
                    sweetgl_metal_air_compute_destroy(cp70);
                }
            }
            if (c70_match == 64u) c_ok++;
            else sweet_drm_log("SWEET M15 C70 DIAG match=%u/64", c70_match);
            hst.m13_count = 0u;
            if (tex70) pipe_resource_reference(&tex70, NULL);
        }
        /* M15-r2 Case 72: MTLLinkedFunctions / [[visible]] Static Inline + Cache Isolation (+2 cg, +2 c_ok) */
        {
            const uint32_t kH72In = 0x72000001u, kH72O0 = 0x72000002u, kH72O1 = 0x72000003u;
            const uint32_t kN72 = 16u;
            struct pipe_resource b72; memset(&b72, 0, sizeof(b72));
            b72.target = PIPE_BUFFER; b72.format = PIPE_FORMAT_R8_UNORM;
            b72.width0 = kN72 * sizeof(uint32_t); b72.height0 = 1u; b72.depth0 = 1u; b72.array_size = 1u;
            b72.usage = PIPE_USAGE_DEFAULT; b72.bind = PIPE_BIND_SHADER_BUFFER;
            struct pipe_resource *in_b = screen->resource_create(screen, &b72);
            struct pipe_resource *o0_b = screen->resource_create(screen, &b72);
            struct pipe_resource *o1_b = screen->resource_create(screen, &b72);
            hst.m13_count = 0u;
            int ok_neg = 0, ok_mul2 = 0, ok_add10 = 0, ok_iso = 0;
            if (in_b && o0_b && o1_b) {
                m13_slot_add(&hst, kH72In, in_b, (uint32_t)PIPE_FORMAT_R8_UNORM);
                m13_slot_add(&hst, kH72O0, o0_b, (uint32_t)PIPE_FORMAT_R8_UNORM);
                m13_slot_add(&hst, kH72O1, o1_b, (uint32_t)PIPE_FORMAT_R8_UNORM);
                uint32_t inv[16], zbuf[16];
                for (uint32_t i = 0u; i < kN72; ++i) { inv[i] = i + 3u; zbuf[i] = 0u; }
                pipe_buffer_write(io_ctx, in_b, 0u, sizeof(inv), inv);
                pipe_buffer_write(io_ctx, o0_b, 0u, sizeof(zbuf), zbuf);
                pipe_buffer_write(io_ctx, o1_b, 0u, sizeof(zbuf), zbuf);
                io_ctx->flush(io_ctx, NULL, 0);
                const uint32_t lsz16[3] = { 16u, 1u, 1u }, grp1[3] = { 1u, 1u, 1u };
                SweetMetalGalliumComputePipeline *cp_neg = NULL;
                ok_neg = (sweetgl_metal_air_compute_create_with_linked(
                            k_m15_r2_cs_linked_bc, sizeof(k_m15_r2_cs_linked_bc), "cs_linked_caller",
                            lsz16, NULL, 0u, NULL, 0u, &cp_neg, err, sizeof(err)) == SWEET_MG_FALLBACK_GLES &&
                          cp_neg == NULL);
                SweetMetalLinkedFunctionBag bag_a, bag_b;
                sweet_metal_rt_linked_bag_init(&bag_a);
                sweet_metal_rt_linked_bag_init(&bag_b);
                int bag_ok = sweet_metal_rt_linked_bag_add(
                                 &bag_a, "transform_u32.MTL_VISIBLE_FN_REF",
                                 k_m15_r2_vis_mul2_bc, sizeof(k_m15_r2_vis_mul2_bc),
                                 "transform_u32", NULL, 0u) &&
                             sweet_metal_rt_linked_bag_add(
                                 &bag_b, "transform_u32.MTL_VISIBLE_FN_REF",
                                 k_m15_r2_vis_add10_bc, sizeof(k_m15_r2_vis_add10_bc),
                                 "transform_u32", NULL, 0u);
                SweetMetalGalliumPipelineCacheStats st0, st1, st2;
                memset(&st0, 0, sizeof(st0)); memset(&st1, 0, sizeof(st1)); memset(&st2, 0, sizeof(st2));
                (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st0);
                SweetMetalGalliumComputePipeline *cp_a = NULL, *cp_b = NULL;
                int rca = sweetgl_metal_air_compute_create_with_linked(
                    k_m15_r2_cs_linked_bc, sizeof(k_m15_r2_cs_linked_bc), "cs_linked_caller",
                    lsz16, NULL, 0u, bag_a.items, bag_a.count, &cp_a, err, sizeof(err));
                int rcb = sweetgl_metal_air_compute_create_with_linked(
                    k_m15_r2_cs_linked_bc, sizeof(k_m15_r2_cs_linked_bc), "cs_linked_caller",
                    lsz16, NULL, 0u, bag_b.items, bag_b.count, &cp_b, err, sizeof(err));
                (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st1);
                if (bag_ok && rca == SWEET_MG_OK && cp_a && rcb == SWEET_MG_OK && cp_b) {
                    SweetShaderBufferBinding b0[2], b1[2];
                    memset(b0, 0, sizeof(b0)); memset(b1, 0, sizeof(b1));
                    b0[0].handle = kH72In; b0[0].index = 0u; b0[0].bytes = sizeof(inv);
                    b0[1].handle = kH72O0; b0[1].index = 1u; b0[1].bytes = sizeof(inv);
                    b1[0].handle = kH72In; b1[0].index = 0u; b1[0].bytes = sizeof(inv);
                    b1[1].handle = kH72O1; b1[1].index = 1u; b1[1].bytes = sizeof(inv);
                    uint32_t spy_c0 = 0u, spy_c1 = 0u;
                    int da = sweet_metal_rt_compute_dispatch_groups(&ops, &ctr, cp_a, m6_spy_gles_compute, &spy_c0, b0, 2u, grp1, lsz16, &seq);
                    int db = sweet_metal_rt_compute_dispatch_groups(&ops, &ctr, cp_b, m6_spy_gles_compute, &spy_c1, b1, 2u, grp1, lsz16, &seq);
                    if (da == 0 && db == 0 && spy_c0 == 0u && spy_c1 == 0u) {
                        struct pipe_transfer *tx0 = NULL, *tx1 = NULL;
                        const uint32_t *r0 = (const uint32_t *)pipe_buffer_map(io_ctx, o0_b, PIPE_MAP_READ, &tx0);
                        const uint32_t *r1 = (const uint32_t *)pipe_buffer_map(io_ctx, o1_b, PIPE_MAP_READ, &tx1);
                        if (r0 && tx0 && r1 && tx1) {
                            int m0 = 1, m1 = 1;
                            for (uint32_t i = 0u; i < kN72; ++i) {
                                if (r0[i] != inv[i] * 2u + 1u) m0 = 0;
                                if (r1[i] != inv[i] + 10u) m1 = 0;
                            }
                            ok_mul2 = m0; ok_add10 = m1;
                        }
                        if (tx1) pipe_buffer_unmap(io_ctx, tx1);
                        if (tx0) pipe_buffer_unmap(io_ctx, tx0);
                    }
                    SweetMetalGalliumComputePipeline *cp_a2 = NULL, *cp_b2 = NULL;
                    int ra2 = sweetgl_metal_air_compute_create_with_linked(
                        k_m15_r2_cs_linked_bc, sizeof(k_m15_r2_cs_linked_bc), "cs_linked_caller",
                        lsz16, NULL, 0u, bag_a.items, bag_a.count, &cp_a2, err, sizeof(err));
                    int rb2 = sweetgl_metal_air_compute_create_with_linked(
                        k_m15_r2_cs_linked_bc, sizeof(k_m15_r2_cs_linked_bc), "cs_linked_caller",
                        lsz16, NULL, 0u, bag_b.items, bag_b.count, &cp_b2, err, sizeof(err));
                    (void)sweet_metal_rt_get_pipeline_cache_stats(&ops, &st2);
                    ok_iso = (ra2 == SWEET_MG_OK && rb2 == SWEET_MG_OK &&
                              st1.misses >= st0.misses + 2u && st2.hits >= st1.hits + 2u &&
                              st2.misses == st1.misses);
                    if (cp_a2) sweetgl_metal_air_compute_destroy(cp_a2);
                    if (cp_b2) sweetgl_metal_air_compute_destroy(cp_b2);
                }
                if (cp_a) sweetgl_metal_air_compute_destroy(cp_a);
                if (cp_b) sweetgl_metal_air_compute_destroy(cp_b);
            }
            if (ok_neg && ok_mul2 && ok_iso) c_ok++;
            if (ok_add10) c_ok++;
            if (!(ok_neg && ok_mul2 && ok_add10 && ok_iso))
                sweet_drm_log("SWEET M15R2 C72 DIAG neg=%d mul2=%d add10=%d iso=%d", ok_neg, ok_mul2, ok_add10, ok_iso);
            hst.m13_count = 0u;
            if (in_b) pipe_resource_reference(&in_b, NULL);
            if (o0_b) pipe_resource_reference(&o0_b, NULL);
            if (o1_b) pipe_resource_reference(&o1_b, NULL);
        }
        /* M15-r2 Case 73: SceneKit Compute air.stage_in (+1 cg, +1 c_ok) */
        {
            const uint32_t kH73In = 0x73000001u, kH73Out = 0x73000002u;
            const uint32_t kN73 = 8u;
            struct pipe_resource b73; memset(&b73, 0, sizeof(b73));
            b73.target = PIPE_BUFFER; b73.format = PIPE_FORMAT_R8_UNORM;
            b73.width0 = kN73 * 4u * sizeof(float); b73.height0 = 1u; b73.depth0 = 1u; b73.array_size = 1u;
            b73.usage = PIPE_USAGE_DEFAULT; b73.bind = PIPE_BIND_SHADER_BUFFER;
            struct pipe_resource *in_b = screen->resource_create(screen, &b73);
            struct pipe_resource *out_b = screen->resource_create(screen, &b73);
            hst.m13_count = 0u;
            int ok73 = 0;
            if (in_b && out_b) {
                m13_slot_add(&hst, kH73In, in_b, (uint32_t)PIPE_FORMAT_R8_UNORM);
                m13_slot_add(&hst, kH73Out, out_b, (uint32_t)PIPE_FORMAT_R8_UNORM);
                float inv[32], zbuf[32];
                memset(zbuf, 0, sizeof(zbuf));
                for (uint32_t i = 0u; i < kN73; ++i) {
                    inv[i * 4u + 0u] = (float)i + 1.0f;
                    inv[i * 4u + 1u] = (float)i + 2.0f;
                    inv[i * 4u + 2u] = (float)i + 3.0f;
                    inv[i * 4u + 3u] = 1.0f;
                }
                pipe_buffer_write(io_ctx, in_b, 0u, sizeof(inv), inv);
                pipe_buffer_write(io_ctx, out_b, 0u, sizeof(zbuf), zbuf);
                io_ctx->flush(io_ctx, NULL, 0);
                const uint32_t lsz8[3] = { 8u, 1u, 1u }, grp1[3] = { 1u, 1u, 1u };
                SweetMetalGalliumComputePipeline *cp73 = NULL;
                if (sweet_metal_rt_compute_prepare(&ops, &ctr, "gallium",
                        k_m15_r2_cs_stage_in_bc, sizeof(k_m15_r2_cs_stage_in_bc),
                        "cs_stage_in_copy", lsz8, NULL, 0u, &cp73, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && cp73) {
                    SweetShaderBufferBinding b0[2];
                    memset(b0, 0, sizeof(b0));
                    b0[0].handle = kH73In;  b0[0].index = 8u; b0[0].bytes = sizeof(inv);
                    b0[1].handle = kH73Out; b0[1].index = 0u; b0[1].bytes = sizeof(inv);
                    uint32_t spy_c = 0u;
                    if (sweet_metal_rt_compute_dispatch_groups(&ops, &ctr, cp73, m6_spy_gles_compute, &spy_c, b0, 2u, grp1, lsz8, &seq) == 0 && spy_c == 0u) {
                        struct pipe_transfer *tx = NULL;
                        const float *ro = (const float *)pipe_buffer_map(io_ctx, out_b, PIPE_MAP_READ, &tx);
                        if (ro && tx) {
                            int m = 1;
                            for (uint32_t i = 0u; i < kN73; ++i) {
                                float d0 = ro[i * 4u + 0u] - inv[i * 4u + 0u] * 2.0f;
                                float d1 = ro[i * 4u + 1u] - inv[i * 4u + 1u] * 2.0f;
                                float d2 = ro[i * 4u + 2u] - inv[i * 4u + 2u] * 2.0f;
                                float d3 = ro[i * 4u + 3u] - 1.0f;
                                if (d0 < 0.0f) d0 = -d0; if (d1 < 0.0f) d1 = -d1;
                                if (d2 < 0.0f) d2 = -d2; if (d3 < 0.0f) d3 = -d3;
                                if (d0 > 1e-4f || d1 > 1e-4f || d2 > 1e-4f || d3 > 1e-4f) m = 0;
                            }
                            ok73 = m;
                            pipe_buffer_unmap(io_ctx, tx);
                        }
                    }
                    sweetgl_metal_air_compute_destroy(cp73);
                }
            }
            if (ok73) c_ok++;
            else sweet_drm_log("SWEET M15R2 C73 DIAG ok=%d", ok73);
            hst.m13_count = 0u;
            if (in_b) pipe_resource_reference(&in_b, NULL);
            if (out_b) pipe_resource_reference(&out_b, NULL);
        }
        /* M15-r2 Case 74: ConstGlobalData Selected Sampler Pointer Load on FD540 Render (+1 rg, +2 r_px) */
        {
            SweetMetalGalliumRenderPipeline *rp74 = NULL;
            if (sweet_metal_rt_render_prepare(&ops, &ctr, NULL, 1u, 0u, 0u,
                    k_m6_r3_shaders_air_bc, sizeof(k_m6_r3_shaders_air_bc), "m6_r3_tex_vs", NULL, 0u,
                    k_m15_r2_fs_const_smp_bc, sizeof(k_m15_r2_fs_const_smp_bc), "fs_const_smp_select", NULL, 0u,
                    &cfg, &rp74, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && rp74) {
                static const float k_tex_quad74[32] = {
                    -1.0f,  1.0f, 0.0f, 1.0f,  0.0f, 0.0f, 0.0f, 0.0f,
                     1.0f,  1.0f, 0.0f, 1.0f,  1.0f, 0.0f, 0.0f, 0.0f,
                    -1.0f, -1.0f, 0.0f, 1.0f,  0.0f, 1.0f, 0.0f, 0.0f,
                     1.0f, -1.0f, 0.0f, 1.0f,  1.0f, 1.0f, 0.0f, 0.0f,
                };
                pipe_buffer_write(io_ctx, qvb, 0u, (unsigned)sizeof(k_tex_quad74), k_tex_quad74);
                SweetShaderBufferBinding qvbind = { .handle = M6_RT_LOCAL_QVB_HANDLE, .index = 0u, .offset = 0u, .bytes = 32u * sizeof(float) };
                SweetRenderIndexedDraw idx16 = { .index_buffer_handle = M6_RT_LOCAL_IB_HANDLE, .index_type = 0u, .index_buffer_offset = 0u, .index_count = 6u, .base_vertex = 0, .base_instance = 0u };
                SweetShaderTextureBinding tb;
                memset(&tb, 0, sizeof(tb));
                tb.handle = M6_RT_LOCAL_TEX_HANDLE; tb.index = 0u; tb.stage = 2u; tb.width = 2u; tb.height = 2u; tb.format = 70u;
                SweetRenderPass pt = pass;
                pt.clear[0] = 0.0; pt.clear[1] = 0.0; pt.clear[2] = 0.0; pt.clear[3] = 1.0;
                uint32_t prev_spy = spy_r;
                if (sweet_metal_rt_render_draw_ex(&ops, &ctr, rp74, m6_spy_gles_render, &spy_r,
                        &pt, NULL, &draw, &idx16, &qvbind, 1u, NULL, 0u, &tb, 1u, NULL, 0u, &seq) == 0 && spy_r == prev_spy) {
                    struct pipe_transfer *xfer = NULL;
                    const uint8_t *map = (const uint8_t *)pipe_texture_map(
                        io_ctx, rt_tex, 0u, 0u, PIPE_MAP_READ, 0u, 0u,
                        SWEET_M5_R3_GFX_WIDTH, SWEET_M5_R3_GFX_HEIGHT, &xfer);
                    if (map && xfer) {
                        /* (2,8): pos.x <= 4.0 -> @smp_b -> Red; (55,8): pos.x > 4.0 -> @smp_a -> Green */
                        static const uint32_t tc74[2][2] = { {2u, 8u}, {55u, 8u} };
                        static const uint8_t te74[2][4] = { {113u, 0u, 0u, 113u}, {0u, 255u, 0u, 255u} };
                        for (uint32_t i = 0u; i < 2u; ++i) {
                            const uint8_t *px = map + (size_t)tc74[i][1] * xfer->stride + (size_t)tc74[i][0] * 4u;
                            uint32_t ok = 1u;
                            for (uint32_t c = 0u; c < 4u; ++c) {
                                uint8_t d = (px[c] >= te74[i][c]) ? (uint8_t)(px[c] - te74[i][c]) : (uint8_t)(te74[i][c] - px[c]);
                                if (d > SWEET_M5_R3_GFX_TOLERANCE) ok = 0u;
                            }
                            r_px += ok;
                        }
                        pipe_texture_unmap(io_ctx, xfer);
                    }
                }
                sweetgl_metal_air_render_destroy(rp74);
            } else {
                sweet_drm_log("SWEET M15R2 C74 DIAG err=%s", err);
            }
        }
        /* M15-r2 Case 75: Aggregate & Wide-Vector PHI/Spill SROA (+1 cg, +1 c_ok) */
        {
            const uint32_t kH75In = 0x75000001u, kH75Out = 0x75000002u;
            const uint32_t kN75 = 16u;
            struct pipe_resource b75; memset(&b75, 0, sizeof(b75));
            b75.target = PIPE_BUFFER; b75.format = PIPE_FORMAT_R8_UNORM;
            b75.width0 = kN75 * sizeof(uint32_t); b75.height0 = 1u; b75.depth0 = 1u; b75.array_size = 1u;
            b75.usage = PIPE_USAGE_DEFAULT; b75.bind = PIPE_BIND_SHADER_BUFFER;
            struct pipe_resource *in_b = screen->resource_create(screen, &b75);
            struct pipe_resource *out_b = screen->resource_create(screen, &b75);
            hst.m13_count = 0u;
            int ok75 = 0;
            if (in_b && out_b) {
                m13_slot_add(&hst, kH75In, in_b, (uint32_t)PIPE_FORMAT_R8_UNORM);
                m13_slot_add(&hst, kH75Out, out_b, (uint32_t)PIPE_FORMAT_R8_UNORM);
                uint32_t inv[16], zbuf[16];
                for (uint32_t i = 0u; i < kN75; ++i) { inv[i] = i + 5u; zbuf[i] = 0u; }
                pipe_buffer_write(io_ctx, in_b, 0u, sizeof(inv), inv);
                pipe_buffer_write(io_ctx, out_b, 0u, sizeof(zbuf), zbuf);
                io_ctx->flush(io_ctx, NULL, 0);
                const uint32_t lsz16[3] = { 16u, 1u, 1u }, grp1[3] = { 1u, 1u, 1u };
                SweetMetalGalliumComputePipeline *cp75 = NULL;
                if (sweet_metal_rt_compute_prepare(&ops, &ctr, "gallium",
                        k_m15_r2_cs_agg_phi_bc, sizeof(k_m15_r2_cs_agg_phi_bc),
                        "cs_agg_phi_sroa", lsz16, NULL, 0u, &cp75, err, sizeof(err)) == SWEET_METAL_ROUTE_GALLIUM && cp75) {
                    SweetShaderBufferBinding b0[2];
                    memset(b0, 0, sizeof(b0));
                    b0[0].handle = kH75In;  b0[0].index = 0u; b0[0].bytes = sizeof(inv);
                    b0[1].handle = kH75Out; b0[1].index = 1u; b0[1].bytes = sizeof(inv);
                    uint32_t spy_c = 0u;
                    if (sweet_metal_rt_compute_dispatch_groups(&ops, &ctr, cp75, m6_spy_gles_compute, &spy_c, b0, 2u, grp1, lsz16, &seq) == 0 && spy_c == 0u) {
                        struct pipe_transfer *tx = NULL;
                        const uint32_t *ro = (const uint32_t *)pipe_buffer_map(io_ctx, out_b, PIPE_MAP_READ, &tx);
                        if (ro && tx) {
                            int m = 1;
                            for (uint32_t i = 0u; i < kN75; ++i) {
                                uint32_t exp = ((i & 1u) == 0u) ? ((inv[i] + 100u) + inv[i] * 2u)
                                                                : ((inv[i] + 200u) + inv[i] * 3u);
                                if (ro[i] != exp) m = 0;
                            }
                            ok75 = m;
                            pipe_buffer_unmap(io_ctx, tx);
                        }
                    }
                    sweetgl_metal_air_compute_destroy(cp75);
                }
            }
            if (ok75) c_ok++;
            else sweet_drm_log("SWEET M15R2 C75 DIAG ok=%d", ok75);
            hst.m13_count = 0u;
            if (in_b) pipe_resource_reference(&in_b, NULL);
            if (out_b) pipe_resource_reference(&out_b, NULL);
        }
        sweetgl_metal_gallium_set_resource_hooks(sweetgl_metal_gallium_kms_hooks());
    }
    if (t_eac) pipe_resource_reference(&t_eac, NULL);
    if (t_etc2) pipe_resource_reference(&t_etc2, NULL);
    if (t_astc_srgb) pipe_resource_reference(&t_astc_srgb, NULL);
    if (t_astc8) pipe_resource_reference(&t_astc8, NULL);
    if (t_astc4) pipe_resource_reference(&t_astc4, NULL);
    if (m12_vb2) pipe_resource_reference(&m12_vb2, NULL);
    if (m12_vb1) pipe_resource_reference(&m12_vb1, NULL);
    if (m12_vb0) pipe_resource_reference(&m12_vb0, NULL);
    if (m12_db) pipe_resource_reference(&m12_db, NULL);
    if (m12_sb) pipe_resource_reference(&m12_sb, NULL);
    if (t_u8b) pipe_resource_reference(&t_u8b, NULL);
    if (t_u8a) pipe_resource_reference(&t_u8a, NULL);
    if (t_rg32) pipe_resource_reference(&t_rg32, NULL);
    if (t_r32b) pipe_resource_reference(&t_r32b, NULL);
    if (t_r32a) pipe_resource_reference(&t_r32a, NULL);
    if (t_rgb10) pipe_resource_reference(&t_rgb10, NULL);
    if (vis_buf) pipe_resource_reference(&vis_buf, NULL);
    if (sync_dst) pipe_resource_reference(&sync_dst, NULL);
    if (sync_src) pipe_resource_reference(&sync_src, NULL);
    if (z16_f32) pipe_resource_reference(&z16_f32, NULL);
    if (rt16_rgba) pipe_resource_reference(&rt16_rgba, NULL);
    if (tex3d_rd) pipe_resource_reference(&tex3d_rd, NULL);
    if (tex3d_up) pipe_resource_reference(&tex3d_up, NULL);
    if (tex3d_dst) pipe_resource_reference(&tex3d_dst, NULL);
    if (tex3d_src) pipe_resource_reference(&tex3d_src, NULL);
    if (ind_args) pipe_resource_reference(&ind_args, NULL);
    if (ind_ib) pipe_resource_reference(&ind_ib, NULL);
    if (ind_vb) pipe_resource_reference(&ind_vb, NULL);
    if (rt_rgba32f) pipe_resource_reference(&rt_rgba32f, NULL);
    if (rt_rg16f) pipe_resource_reference(&rt_rg16f, NULL);
    if (rt_r16f) pipe_resource_reference(&rt_r16f, NULL);
    if (rt_r32f_dst) pipe_resource_reference(&rt_r32f_dst, NULL);
    if (rt_r32f) pipe_resource_reference(&rt_r32f, NULL);
    if (rt_rgba16f) pipe_resource_reference(&rt_rgba16f, NULL);
    if (arr_buf) pipe_resource_reference(&arr_buf, NULL);
    if (cube_2d) pipe_resource_reference(&cube_2d, NULL);
    if (cube_tex) pipe_resource_reference(&cube_tex, NULL);
    if (arr_tex) pipe_resource_reference(&arr_tex, NULL);
    if (mip_tex) pipe_resource_reference(&mip_tex, NULL);
    if (msaa4_tex) pipe_resource_reference(&msaa4_tex, NULL);
    if (ds_tex) pipe_resource_reference(&ds_tex, NULL);
    if (blit_buf) pipe_resource_reference(&blit_buf, NULL);
    if (blit_dst) pipe_resource_reference(&blit_dst, NULL);
    if (vdesc_vb) pipe_resource_reference(&vdesc_vb, NULL);
    if (rt1_tex) pipe_resource_reference(&rt1_tex, NULL);
    if (rt_bgra) pipe_resource_reference(&rt_bgra, NULL);
    if (qvb) pipe_resource_reference(&qvb, NULL);
    if (ib16) pipe_resource_reference(&ib16, NULL);
    if (tex_rgba) pipe_resource_reference(&tex_rgba, NULL);
    if (vbuf) pipe_resource_reference(&vbuf, NULL);
    if (z_tex) pipe_resource_reference(&z_tex, NULL);
    if (rt_tex) pipe_resource_reference(&rt_tex, NULL);
    if (io_ctx) io_ctx->destroy(io_ctx);

    SweetMetalRuntimeStats st = sweet_metal_rt_counters_snapshot(&ctr);
    char base[128] = { 0 };
    char line[180] = { 0 };
    sweet_metal_rt_format_stats_line("gallium", &st, base, sizeof(base));
    snprintf(line, sizeof(line), "%s c_ok=%u/18 r_px=%u/77 blit=%u/21 fsn=%u fb=air:%u,blend:%u,depth:%u,msaa:%u,cull:%u",
             base, c_ok, r_px, blit_ok, fsn, fb_air, fb_blend, fb_depth, fb_msaa, fb_cull);
    sweet_drm_log("%s", line);
    SweetMetalSysTelemetryStats sys_st;
    memset(&sys_st, 0, sizeof(sys_st));
    char sys_line[180] = { 0 };
    sweet_metal_sys_format_line_proc("gallium", getprogname(), &sys_st, sys_line, sizeof(sys_line));
    sweet_drm_log("%s", sys_line);
}

static void *gallium_m5_smoke_thread(void *arg)
{
    (void)arg;
    /* Wait up to 90s for existing 9-test GLES selftest suite to finish cleanly (state==2). */
    for (int i = 0; i < 450; ++i) {
        uint32_t st = sweetgl_selftest_state();
        if (st == 2u || st == 3u)
            break;
        usleep(200000);
    }
    SweetMetalGalliumBackendPolicy pol = sweetgl_metal_select_backend_policy(NULL);
    const char *pol_name = sweetgl_metal_gallium_backend_name(pol);
    if (pol != SWEET_MG_BACKEND_GALLIUM)
        return NULL;
    int ready_rc = sweetgl_metal_gallium_ensure_ready();

    int comp_rc = -99, disp_rc = -99, alloc_rc = -99;
    uint32_t match = 0u, guard = 0u, seq = 0u;
    uint32_t o0 = 0u, o1 = 0u, o2 = 0u, o63 = 0u;
    uint64_t comp_us = 0u, disp_us = 0u;
    char errbuf[128] = { 0 };

    if (ready_rc == SWEET_MG_OK) {
        const uint32_t lsz[3] = { 1u, 1u, 1u };
        SweetMetalGalliumComputePipeline *add7_pipe = NULL;
        uint64_t t0 = gallium_now_us();
        comp_rc = sweetgl_metal_air_compute_create(
            k_gallium_m5_basic_air, sizeof(k_gallium_m5_basic_air),
            "add_seven", lsz, &add7_pipe, errbuf, sizeof(errbuf));
        comp_us = gallium_now_us() - t0;
        if (comp_rc == SWEET_MG_OK && add7_pipe) {
            SweetMetalBacking backing;
            memset(&backing, 0, sizeof(backing));
            alloc_rc = sweetgl_metal_buffer_allocate(80u * 4u, &backing);
            if (alloc_rc == 0 && backing.contents && backing.handle) {
                uint32_t *words = (uint32_t *)backing.contents;
                for (uint32_t i = 0u; i < 64u; ++i) words[i] = 100u + i;
                for (uint32_t i = 64u; i < 80u; ++i) words[i] = 0xCAFE0000u + i;
                (void)sweetgl_metal_buffer_synchronize(backing.handle);
                SweetShaderBufferBinding b;
                memset(&b, 0, sizeof(b));
                b.handle = backing.handle;
                b.index = 0u;
                b.offset = 0u;
                b.bytes = 80u * 4u;
                const uint32_t groups[3] = { 64u, 1u, 1u };
                uint64_t t1 = gallium_now_us();
                disp_rc = sweetgl_metal_gallium_dispatch_compute(add7_pipe, &b, 1u, groups, &seq);
                disp_us = gallium_now_us() - t1;
                (void)sweetgl_metal_buffer_synchronize(backing.handle);
                for (uint32_t i = 0u; i < 64u; ++i)
                    if (words[i] == 107u + i) ++match;
                for (uint32_t i = 64u; i < 80u; ++i)
                    if (words[i] == 0xCAFE0000u + i) ++guard;
                o0 = words[0]; o1 = words[1]; o2 = words[2]; o63 = words[63];
                (void)sweetgl_metal_buffer_release(backing.handle);
            }
            sweetgl_metal_air_compute_destroy(add7_pipe);
        }
    }

    /* Negative Contract-7 / invalid-AIR probe to verify safe fallback-to-GLES without crash. */
    const uint8_t bad_air[4] = { 0x42u, 0x43u, 0x00u, 0x00u };
    const uint32_t lsz[3] = { 1u, 1u, 1u };
    SweetMetalGalliumComputePipeline *pipe = NULL;
    char perr[64] = { 0 };
    int probe_rc = sweetgl_metal_air_compute_create_with_fc(
        bad_air, sizeof(bad_air), "smoke_invalid", lsz, NULL, 0u, &pipe, perr, sizeof(perr));
    if (pipe)
        sweetgl_metal_air_compute_destroy(pipe);
    SweetMetalGalliumStats stats;
    memset(&stats, 0, sizeof(stats));
    (void)sweetgl_metal_gallium_get_stats(&stats);
    sweet_drm_log("SWEET GALLIUM M5 COMPUTE pol=%d(%s) ready=%d drv=%s comp=%d alloc=%d disp=%d match=%u/64 guard=%u/16 out=%u,%u,%u,%u seq=%u cus=%llu dus=%llu probe=%d fb=%llu",
                  (int)pol, pol_name ? pol_name : "?", ready_rc,
                  stats.driver_name[0] ? stats.driver_name : "none",
                  comp_rc, alloc_rc, disp_rc, match, guard, o0, o1, o2, o63, seq,
                  (unsigned long long)comp_us, (unsigned long long)disp_us,
                  probe_rc, (unsigned long long)stats.fallback_to_gles_count);
    if (ready_rc == SWEET_MG_OK && sweetgl_metal_gallium_is_initialized()) {
        SweetM5R3GfxSmokeResult gfx_res;
        char gfx_line[192];
        memset(&gfx_res, 0, sizeof(gfx_res));
        memset(gfx_line, 0, sizeof(gfx_line));
        sweetgl_metal_gallium_run_m5_r3_gfx_smoke(
            sweetgl_screen(), sweetgl_metal_gallium_kms_hooks(), NULL, NULL, &gfx_res);
        sweetgl_metal_gallium_format_m5_r3_line(&gfx_res, gfx_line, sizeof(gfx_line));
        sweet_drm_log("%s", gfx_line);
        gallium_m6_rt_vertical_slice_run(sweetgl_screen());
    }
    return NULL;
}

__attribute__((constructor)) static void gallium_m5_smoke_ctor(void)
{
    if (sweetgl_metal_select_backend_policy(NULL) != SWEET_MG_BACKEND_GALLIUM)
        return;
    const char *test_env = getenv("SWEETGL_TEST");
    if (test_env && strcmp(test_env, "1") == 0) {
        pthread_t th;
        if (pthread_create(&th, NULL, gallium_m5_smoke_thread, NULL) == 0)
            pthread_detach(th);
        return;
    }
    const char *prog = getprogname();
    if (prog && sweet_gallium_cfg_process_allowed(prog, NULL)) {
        void *mr = dlopen("/dev/sglram/MetalResources.dylib", RTLD_NOW);
        if (!mr) {
            const char *derr = dlerror();
            sweet_drm_log("SWEET GALLIUM CFG proc=%.24s dlopen_mr=0 err=%.64s",
                          prog, derr ? derr : "unknown");
            return;
        }
        typedef void *(*SweetMTLCreateRegisteredDeviceFn)(void **error);
        SweetMTLCreateRegisteredDeviceFn reg_fn =
            (SweetMTLCreateRegisteredDeviceFn)dlsym(mr, "SweetMTLCreateRegisteredDevice");
        if (!reg_fn) {
            sweet_drm_log("SWEET GALLIUM CFG proc=%.24s dlopen_mr=1 dlsym=0", prog);
            return;
        }
        void *err_obj = NULL;
        void *dev = reg_fn(&err_obj);
        sweet_drm_log("SWEET GALLIUM CFG proc=%.24s dlopen_mr=1 dlsym=1 reg_dev=%d",
                      prog, dev != NULL ? 1 : 0);
    }
}
