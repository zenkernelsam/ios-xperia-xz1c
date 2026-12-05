/* SPDX-License-Identifier: BSD-2-Clause */
/* M5 zero-copy sweet_drm KMS handle views for MetalGalliumBridge (Adreno 540). */
#include "metal_gallium_kms.h"
#include "MetalBackingAPI.h"
#include "sweetgl.h"
#include "pipe/p_screen.h"
#include "pipe/p_state.h"
#include "frontend/winsys_handle.h"
#include "util/u_inlines.h"
#include "drm-uapi/drm_fourcc.h"
#include "sweet_drm.h"
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static pthread_mutex_t g_kms_ready_lock = PTHREAD_MUTEX_INITIALIZER;

static enum pipe_format kms_texture_format(uint32_t mtl_format, uint32_t *out_bpp)
{
    switch (mtl_format) {
    case 70u:  *out_bpp = 4u;  return PIPE_FORMAT_R8G8B8A8_UNORM;
    case 71u:  *out_bpp = 4u;  return PIPE_FORMAT_R8G8B8A8_SRGB;
    case 80u:  *out_bpp = 4u;  return PIPE_FORMAT_B8G8R8A8_UNORM;
    case 81u:  *out_bpp = 4u;  return PIPE_FORMAT_B8G8R8A8_SRGB;
    case 115u: *out_bpp = 8u;  return PIPE_FORMAT_R16G16B16A16_FLOAT;
    case 125u: *out_bpp = 16u; return PIPE_FORMAT_R32G32B32A32_FLOAT;
    default:   *out_bpp = 0u;  return PIPE_FORMAT_NONE;
    }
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
    if (!binding->bytes || binding->offset > backing.logical_bytes ||
        binding->bytes > backing.logical_bytes - binding->offset ||
        (binding->offset & 3u) != 0u || (binding->bytes & 3u) != 0u ||
        backing.allocated_bytes == 0u || backing.allocated_bytes > UINT32_MAX ||
        binding->offset > UINT32_MAX || binding->bytes > UINT32_MAX)
        return NULL;
    struct pipe_resource templ = {
        .target = PIPE_BUFFER, .format = PIPE_FORMAT_R8_UNORM,
        .width0 = (uint32_t)backing.allocated_bytes, .height0 = 1u, .depth0 = 1u, .array_size = 1u,
        .bind = PIPE_BIND_SHADER_BUFFER | PIPE_BIND_SHARED, .usage = PIPE_USAGE_DEFAULT,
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
        .bind = PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW | PIPE_BIND_SHARED,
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
    int rc = sweetgl_metal_gallium_init_from_screen(screen);
    if (rc == SWEET_MG_OK) {
        rc = sweetgl_metal_gallium_set_resource_hooks(&g_kms_hooks);
    }
    pthread_mutex_unlock(&g_kms_ready_lock);
    return rc;
}

extern uint32_t sweetgl_selftest_state(void);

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
    bool is_init = sweetgl_metal_gallium_is_initialized();
    SweetMetalGalliumStats stats;
    memset(&stats, 0, sizeof(stats));
    int stats_rc = sweetgl_metal_gallium_get_stats(&stats);
    /* Negative Contract-7 / invalid-AIR probe to verify safe fallback-to-GLES without crash. */
    const uint8_t bad_air[4] = { 0x42u, 0x43u, 0x00u, 0x00u };
    const uint32_t lsz[3] = { 1u, 1u, 1u };
    SweetMetalGalliumComputePipeline *pipe = NULL;
    char errbuf[96] = { 0 };
    int probe_rc = sweetgl_metal_air_compute_create_with_fc(
        bad_air, sizeof(bad_air), "smoke_invalid", lsz, NULL, 0u, &pipe, errbuf, sizeof(errbuf));
    if (pipe)
        sweetgl_metal_air_compute_destroy(pipe);
    sweet_drm_log("SWEET GALLIUM M5 SMOKE pol=%d(%s) ready=%d init=%d st_rc=%d drv=%s ref=%u inv=%d probe=%d fb=%llu",
                  (int)pol, pol_name ? pol_name : "?", ready_rc, is_init ? 1 : 0, stats_rc,
                  stats.driver_name[0] ? stats.driver_name : "none",
                  stats.init_refcount, stats.driver_supports_invalidate_resource ? 1 : 0,
                  probe_rc, (unsigned long long)stats.fallback_to_gles_count);
    return NULL;
}

__attribute__((constructor)) static void gallium_m5_smoke_ctor(void)
{
    if (sweetgl_metal_select_backend_policy(NULL) != SWEET_MG_BACKEND_GALLIUM)
        return;
    pthread_t th;
    if (pthread_create(&th, NULL, gallium_m5_smoke_thread, NULL) == 0)
        pthread_detach(th);
}
