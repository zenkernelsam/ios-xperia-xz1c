/* SPDX-License-Identifier: BSD-2-Clause */
/* Gallium M7-r1: Cross-platform (iOS ObjC++ & Host C11/C++20) Metal API -> Gallium
 * vertical-slice runtime router with zero-GLES fast path, fixed-function states
 * (blending, write mask, culling, winding, viewport/scissor, Depth32Float),
 * fragment texture/sampler binding, indexed draws (UInt16/UInt32), inline bytes
 * (setVertexBytes/setFragmentBytes <= 4096 B), BGRA8Unorm RT, MTLVertexDescriptor
 * ([[stage_in]]), 2-target MRT, real-system Metal traffic telemetry (M7 SYS),
 * and honest Contract-7 fallback. */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "MetalBackendRouting.h"

#ifdef __cplusplus
#include <atomic>
typedef std::atomic<uint64_t> SweetRtAtomicU64;
#define SWEET_RT_ATOMIC_INC(v) ((v).fetch_add(1u, std::memory_order_relaxed))
#define SWEET_RT_ATOMIC_LOAD(v) ((v).load(std::memory_order_relaxed))
#define SWEET_RT_ATOMIC_STORE(v, x) ((v).store((x), std::memory_order_relaxed))
#define SWEET_RT_ATOMIC_FETCH_OR(v, x) ((v).fetch_or((x), std::memory_order_relaxed))
#else
#include <stdatomic.h>
typedef _Atomic uint64_t SweetRtAtomicU64;
#define SWEET_RT_ATOMIC_INC(v) (atomic_fetch_add_explicit(&(v), 1u, memory_order_relaxed))
#define SWEET_RT_ATOMIC_LOAD(v) (atomic_load_explicit(&(v), memory_order_relaxed))
#define SWEET_RT_ATOMIC_STORE(v, x) (atomic_store_explicit(&(v), (x), memory_order_relaxed))
#define SWEET_RT_ATOMIC_FETCH_OR(v, x) (atomic_fetch_or_explicit(&(v), (x), memory_order_relaxed))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SweetMetalRuntimeStats {
    uint64_t compute_gallium_hits;
    uint64_t compute_gles_hits;
    uint64_t compute_fallbacks;
    uint64_t render_gallium_hits;
    uint64_t render_gles_hits;
    uint64_t render_fallbacks;
    uint64_t render_dynamic_fallbacks;
} SweetMetalRuntimeStats;

typedef struct SweetMetalRuntimeCounters {
    SweetRtAtomicU64 compute_gallium_hits;
    SweetRtAtomicU64 compute_gles_hits;
    SweetRtAtomicU64 compute_fallbacks;
    SweetRtAtomicU64 render_gallium_hits;
    SweetRtAtomicU64 render_gles_hits;
    SweetRtAtomicU64 render_fallbacks;
    SweetRtAtomicU64 render_dynamic_fallbacks;
} SweetMetalRuntimeCounters;

/* M7-r1 categorized fallback reason for real iOS system Metal traffic telemetry. */
typedef enum SweetMetalFallbackReason {
    SWEET_MG_FB_NONE  = 0,
    SWEET_MG_FB_AIR   = 1,
    SWEET_MG_FB_VDESC = 2,
    SWEET_MG_FB_FMT   = 3,
    SWEET_MG_FB_MRT   = 4,
    SWEET_MG_FB_MSAA  = 5,
    SWEET_MG_FB_STEN  = 6,
    SWEET_MG_FB_INST  = 7,
    SWEET_MG_FB_OTHER = 8,
} SweetMetalFallbackReason;

typedef struct SweetMetalSysTelemetryStats {
    uint64_t sc_g;
    uint64_t sc_fb;
    uint64_t sr_g;
    uint64_t sr_fb;
    uint64_t fb_air;
    uint64_t fb_vdesc;
    uint64_t fb_fmt;
    uint64_t fb_mrt;
    uint64_t fb_msaa;
    uint64_t fb_sten;
    uint64_t fb_inst;
    uint64_t fb_other;
} SweetMetalSysTelemetryStats;

typedef struct SweetMetalSysTelemetryCounters {
    SweetRtAtomicU64 sc_g;
    SweetRtAtomicU64 sc_fb;
    SweetRtAtomicU64 sr_g;
    SweetRtAtomicU64 sr_fb;
    SweetRtAtomicU64 fb_air;
    SweetRtAtomicU64 fb_vdesc;
    SweetRtAtomicU64 fb_fmt;
    SweetRtAtomicU64 fb_mrt;
    SweetRtAtomicU64 fb_msaa;
    SweetRtAtomicU64 fb_sten;
    SweetRtAtomicU64 fb_inst;
    SweetRtAtomicU64 fb_other;
    SweetRtAtomicU64 emitted_mask; /* M7-r2: bitmask for {1, 16, 64, 256} thresholds (<= 4 lines/proc) */
} SweetMetalSysTelemetryCounters;

/* Optional kernel/observer log sink exported by sweetgl.dylib (metal_gallium_kms.c). */
SWEET_METAL_GALLIUM_API void sweetgl_metal_gallium_log_sys_line(const char *line);

typedef int (*SweetMetalRtGlesComputeFn)(void *user_data,
                                         const SweetShaderBufferBinding *bindings,
                                         uint32_t count,
                                         const uint32_t groups[3],
                                         const uint32_t local[3],
                                         const uint32_t grid[3],
                                         uint32_t *sequence);

typedef int (*SweetMetalRtGlesRenderFn)(void *user_data,
                                        const SweetRenderPass *pass,
                                        const SweetRenderDraw *draw,
                                        const SweetShaderBufferBinding *buffers,
                                        uint32_t buffer_count,
                                        const SweetShaderTextureBinding *textures,
                                        uint32_t texture_count,
                                        const SweetShaderSamplerBinding *samplers,
                                        uint32_t sampler_count,
                                        uint32_t *sequence);

typedef struct SweetMetalRuntimeOps {
    SweetMetalRoutingOps routing;
    int (*gallium_render_create_with_vdesc)(const uint8_t *vs_bytes, size_t vs_size,
                                            const char *vs_name,
                                            const SweetMetalFuncConst *vs_fcs,
                                            uint32_t vs_fc_count,
                                            const uint8_t *fs_bytes, size_t fs_size,
                                            const char *fs_name,
                                            const SweetMetalFuncConst *fs_fcs,
                                            uint32_t fs_fc_count,
                                            const SweetRenderPipelineConfig *config,
                                            const SweetMetalVertexDescriptor *vertex_desc,
                                            SweetMetalGalliumRenderPipeline **out_pipeline,
                                            char *error,
                                            size_t error_bytes);
    int (*gallium_dispatch_compute)(SweetMetalGalliumComputePipeline *pipeline,
                                    const SweetShaderBufferBinding *bindings,
                                    uint32_t count,
                                    const uint32_t groups[3],
                                    uint32_t *sequence);
    int (*gallium_draw_render)(SweetMetalGalliumRenderPipeline *pipeline,
                               const SweetRenderPass *pass,
                               const SweetRenderDraw *draw,
                               const SweetShaderBufferBinding *buffers,
                               uint32_t buffer_count,
                               const SweetShaderTextureBinding *textures,
                               uint32_t texture_count,
                               const SweetShaderSamplerBinding *samplers,
                               uint32_t sampler_count,
                               uint32_t *sequence);
    int (*gallium_draw_render_depth)(SweetMetalGalliumRenderPipeline *pipeline,
                                     const SweetRenderPass *pass,
                                     const SweetRenderDepthPass *depth,
                                     const SweetRenderDraw *draw,
                                     const SweetShaderBufferBinding *buffers,
                                     uint32_t buffer_count,
                                     const SweetShaderTextureBinding *textures,
                                     uint32_t texture_count,
                                     const SweetShaderSamplerBinding *samplers,
                                     uint32_t sampler_count,
                                     uint32_t *sequence);
    int (*gallium_draw_render_ex)(SweetMetalGalliumRenderPipeline *pipeline,
                                  const SweetRenderPass *pass,
                                  const SweetRenderDepthPass *depth,
                                  const SweetRenderDraw *draw,
                                  const SweetRenderIndexedDraw *indexed,
                                  const SweetShaderBufferBinding *buffers,
                                  uint32_t buffer_count,
                                  const SweetMetalInlineBytes *inline_bytes,
                                  uint32_t inline_bytes_count,
                                  const SweetShaderTextureBinding *textures,
                                  uint32_t texture_count,
                                  const SweetShaderSamplerBinding *samplers,
                                  uint32_t sampler_count,
                                  uint32_t *sequence);
    int (*gallium_draw_render_ds)(SweetMetalGalliumRenderPipeline *pipeline,
                                  const SweetRenderPass *pass,
                                  const SweetRenderDepthPass *depth,
                                  const SweetRenderStencilPass *stencil,
                                  const SweetRenderDraw *draw,
                                  const SweetRenderIndexedDraw *indexed,
                                  const SweetShaderBufferBinding *buffers,
                                  uint32_t buffer_count,
                                  const SweetMetalInlineBytes *inline_bytes,
                                  uint32_t inline_bytes_count,
                                  const SweetShaderTextureBinding *textures,
                                  uint32_t texture_count,
                                  const SweetShaderSamplerBinding *samplers,
                                  uint32_t sampler_count,
                                  uint32_t *sequence);
    int (*gallium_draw_render_msaa)(SweetMetalGalliumRenderPipeline *pipeline,
                                    const SweetRenderPass *pass,
                                    const SweetRenderDepthPass *depth,
                                    const SweetRenderStencilPass *stencil,
                                    const SweetMetalMsaaResolve *msaa,
                                    const SweetRenderDraw *draw,
                                    const SweetRenderIndexedDraw *indexed,
                                    const SweetShaderBufferBinding *buffers,
                                    uint32_t buffer_count,
                                    const SweetMetalInlineBytes *inline_bytes,
                                    uint32_t inline_bytes_count,
                                    const SweetShaderTextureBinding *textures,
                                    uint32_t texture_count,
                                    const SweetShaderSamplerBinding *samplers,
                                    uint32_t sampler_count,
                                    uint32_t *sequence);
    int (*gallium_resolve_msaa)(const SweetShaderTextureBinding *src_msaa,
                                uint32_t sample_count,
                                const SweetShaderTextureBinding *dst_1x,
                                uint32_t *sequence);
    int (*gallium_blit_copy_texture)(const SweetMetalBlitCopyTexture *copy,
                                     uint32_t *sequence);
    int (*gallium_blit_fill_buffer)(const SweetShaderBufferBinding *destination,
                                    uint64_t offset,
                                    uint64_t size,
                                    uint8_t value,
                                    uint32_t *sequence);
    int (*gallium_blit_copy_buffer_to_texture)(const SweetMetalBlitBufferTexture *copy,
                                               uint32_t *sequence);
    int (*gallium_blit_copy_texture_to_buffer)(const SweetMetalBlitBufferTexture *copy,
                                               uint32_t *sequence);
    int (*gallium_blit_generate_mipmaps)(const SweetShaderTextureBinding *texture,
                                         uint32_t *sequence);
    int (*gallium_dispatch_compute_threads)(SweetMetalGalliumComputePipeline *pipeline,
                                            const SweetShaderBufferBinding *bindings,
                                            uint32_t count,
                                            const uint32_t threads[3],
                                            uint32_t *sequence);
    int (*gallium_dispatch_compute_ex)(SweetMetalGalliumComputePipeline *pipeline,
                                       const SweetShaderBufferBinding *bindings,
                                       uint32_t count,
                                       const SweetShaderTextureBinding *textures,
                                       uint32_t texture_count,
                                       const uint32_t groups[3],
                                       uint32_t *sequence);
    int (*gallium_set_threadgroup_memory_length)(SweetMetalGalliumComputePipeline *pipeline,
                                                 uint32_t length,
                                                 uint32_t index);
    int (*gallium_dispatch_compute_indirect)(SweetMetalGalliumComputePipeline *pipeline,
                                             const SweetShaderBufferBinding *bindings,
                                             uint32_t count,
                                             const SweetShaderBufferBinding *indirect_buffer,
                                             uint64_t indirect_buffer_offset,
                                             uint32_t *sequence);
    int (*gallium_draw_render_indirect)(SweetMetalGalliumRenderPipeline *pipeline,
                                        const SweetRenderPass *pass,
                                        const SweetRenderDepthPass *depth,
                                        const SweetRenderStencilPass *stencil,
                                        const SweetMetalMsaaResolve *msaa,
                                        const SweetRenderDraw *draw,
                                        const SweetRenderIndirectDraw *indirect,
                                        const SweetShaderBufferBinding *buffers,
                                        uint32_t buffer_count,
                                        const SweetMetalInlineBytes *inline_bytes,
                                        uint32_t inline_bytes_count,
                                        const SweetShaderTextureBinding *textures,
                                        uint32_t texture_count,
                                        const SweetShaderSamplerBinding *samplers,
                                        uint32_t sampler_count,
                                        uint32_t *sequence);
    int (*gallium_draw_render_depth_bias)(SweetMetalGalliumRenderPipeline *pipeline,
                                          const SweetRenderPass *pass,
                                          const SweetRenderDepthPass *depth,
                                          const SweetRenderStencilPass *stencil,
                                          const SweetMetalMsaaResolve *msaa,
                                          const SweetMetalDepthBiasClip *depth_bias_clip,
                                          const SweetRenderDraw *draw,
                                          const SweetRenderIndexedDraw *indexed,
                                          const SweetShaderBufferBinding *buffers,
                                          uint32_t buffer_count,
                                          const SweetMetalInlineBytes *inline_bytes,
                                          uint32_t inline_bytes_count,
                                          const SweetShaderTextureBinding *textures,
                                          uint32_t texture_count,
                                          const SweetShaderSamplerBinding *samplers,
                                          uint32_t sampler_count,
                                          uint32_t *sequence);
    int (*gallium_draw_render_visibility)(SweetMetalGalliumRenderPipeline *pipeline,
                                          const SweetRenderPass *pass,
                                          const SweetRenderDepthPass *depth,
                                          const SweetRenderStencilPass *stencil,
                                          const SweetMetalMsaaResolve *msaa,
                                          const SweetMetalDepthBiasClip *depth_bias_clip,
                                          const SweetMetalVisibilityResult *visibility,
                                          const SweetRenderDraw *draw,
                                          const SweetRenderIndexedDraw *indexed,
                                          const SweetShaderBufferBinding *buffers,
                                          uint32_t buffer_count,
                                          const SweetMetalInlineBytes *inline_bytes,
                                          uint32_t inline_bytes_count,
                                          const SweetShaderTextureBinding *textures,
                                          uint32_t texture_count,
                                          const SweetShaderSamplerBinding *samplers,
                                          uint32_t sampler_count,
                                          uint32_t *sequence);
    int (*gallium_draw_render_multi_vp)(SweetMetalGalliumRenderPipeline *pipeline,
                                        const SweetRenderPass *pass,
                                        const SweetRenderDepthPass *depth,
                                        const SweetRenderStencilPass *stencil,
                                        const SweetMetalMsaaResolve *msaa,
                                        const SweetMetalDepthBiasClip *depth_bias_clip,
                                        const SweetMetalVisibilityResult *visibility,
                                        const SweetMetalViewportScissorArray *vp_scissor,
                                        const SweetRenderDraw *draw,
                                        const SweetRenderIndexedDraw *indexed,
                                        const SweetShaderBufferBinding *buffers,
                                        uint32_t buffer_count,
                                        const SweetMetalInlineBytes *inline_bytes,
                                        uint32_t inline_bytes_count,
                                        const SweetShaderTextureBinding *textures,
                                        uint32_t texture_count,
                                        const SweetShaderSamplerBinding *samplers,
                                        uint32_t sampler_count,
                                        uint32_t *sequence);
    int (*gallium_get_pipeline_cache_stats)(SweetMetalGalliumPipelineCacheStats *out_stats);
    int (*gallium_set_pipeline_cache_capacity)(uint32_t capacity);
    int (*gallium_memory_barrier)(uint32_t scope_mask,
                                  uint32_t *sequence);
    int (*gallium_texture_barrier)(uint32_t flags,
                                   uint32_t *sequence);
    int (*gallium_fence_signal)(uint32_t fence_id,
                                uint32_t scope_mask,
                                uint32_t *sequence);
    int (*gallium_fence_wait)(uint32_t fence_id,
                              uint32_t scope_mask,
                              uint32_t *sequence);
    int (*gallium_blit_copy_buffer)(const SweetMetalBlitCopyBuffer *copy,
                                    uint32_t *sequence);
} SweetMetalRuntimeOps;

static inline SweetMetalRuntimeOps sweet_metal_rt_default_ops(void)
{
    SweetMetalRuntimeOps ops;
    ops.routing = sweet_metal_default_routing_ops();
    ops.gallium_render_create_with_vdesc = sweetgl_metal_air_render_create_with_vdesc;
    ops.gallium_dispatch_compute = sweetgl_metal_gallium_dispatch_compute;
    ops.gallium_dispatch_compute_threads = sweetgl_metal_gallium_dispatch_compute_threads;
    ops.gallium_dispatch_compute_ex = sweetgl_metal_gallium_dispatch_compute_ex;
    ops.gallium_dispatch_compute_indirect = sweetgl_metal_gallium_dispatch_compute_indirect;
    ops.gallium_set_threadgroup_memory_length = sweetgl_metal_gallium_set_threadgroup_memory_length;
    ops.gallium_draw_render = sweetgl_metal_gallium_draw_render;
    ops.gallium_draw_render_depth = sweetgl_metal_gallium_draw_render_depth;
    ops.gallium_draw_render_ex = sweetgl_metal_gallium_draw_render_ex;
    ops.gallium_draw_render_ds = sweetgl_metal_gallium_draw_render_ds;
    ops.gallium_draw_render_msaa = sweetgl_metal_gallium_draw_render_msaa;
    ops.gallium_draw_render_indirect = sweetgl_metal_gallium_draw_render_indirect;
    ops.gallium_draw_render_depth_bias = sweetgl_metal_gallium_draw_render_depth_bias;
    ops.gallium_draw_render_visibility = sweetgl_metal_gallium_draw_render_visibility;
    ops.gallium_draw_render_multi_vp = sweetgl_metal_gallium_draw_render_multi_vp;
    ops.gallium_get_pipeline_cache_stats = sweetgl_metal_gallium_get_pipeline_cache_stats;
    ops.gallium_set_pipeline_cache_capacity = sweetgl_metal_gallium_set_pipeline_cache_capacity;
    ops.gallium_resolve_msaa = sweetgl_metal_gallium_resolve_msaa;
    ops.gallium_blit_copy_texture = sweetgl_metal_gallium_blit_copy_texture;
    ops.gallium_blit_fill_buffer = sweetgl_metal_gallium_blit_fill_buffer;
    ops.gallium_blit_copy_buffer = sweetgl_metal_gallium_blit_copy_buffer;
    ops.gallium_blit_copy_buffer_to_texture = sweetgl_metal_gallium_blit_copy_buffer_to_texture;
    ops.gallium_blit_copy_texture_to_buffer = sweetgl_metal_gallium_blit_copy_texture_to_buffer;
    ops.gallium_blit_generate_mipmaps = sweetgl_metal_gallium_blit_generate_mipmaps;
    ops.gallium_memory_barrier = sweetgl_metal_gallium_memory_barrier;
    ops.gallium_texture_barrier = sweetgl_metal_gallium_texture_barrier;
    ops.gallium_fence_signal = sweetgl_metal_gallium_fence_signal;
    ops.gallium_fence_wait = sweetgl_metal_gallium_fence_wait;
    return ops;
}

static inline void sweet_metal_rt_counters_reset(SweetMetalRuntimeCounters *c)
{
    if (!c) return;
    SWEET_RT_ATOMIC_STORE(c->compute_gallium_hits, 0u);
    SWEET_RT_ATOMIC_STORE(c->compute_gles_hits, 0u);
    SWEET_RT_ATOMIC_STORE(c->compute_fallbacks, 0u);
    SWEET_RT_ATOMIC_STORE(c->render_gallium_hits, 0u);
    SWEET_RT_ATOMIC_STORE(c->render_gles_hits, 0u);
    SWEET_RT_ATOMIC_STORE(c->render_fallbacks, 0u);
    SWEET_RT_ATOMIC_STORE(c->render_dynamic_fallbacks, 0u);
}

static inline SweetMetalRuntimeStats sweet_metal_rt_counters_snapshot(const SweetMetalRuntimeCounters *c)
{
    SweetMetalRuntimeStats s;
    memset(&s, 0, sizeof(s));
    if (!c) return s;
    s.compute_gallium_hits = SWEET_RT_ATOMIC_LOAD(c->compute_gallium_hits);
    s.compute_gles_hits = SWEET_RT_ATOMIC_LOAD(c->compute_gles_hits);
    s.compute_fallbacks = SWEET_RT_ATOMIC_LOAD(c->compute_fallbacks);
    s.render_gallium_hits = SWEET_RT_ATOMIC_LOAD(c->render_gallium_hits);
    s.render_gles_hits = SWEET_RT_ATOMIC_LOAD(c->render_gles_hits);
    s.render_fallbacks = SWEET_RT_ATOMIC_LOAD(c->render_fallbacks);
    s.render_dynamic_fallbacks = SWEET_RT_ATOMIC_LOAD(c->render_dynamic_fallbacks);
    return s;
}

static inline void sweet_metal_sys_counters_reset(SweetMetalSysTelemetryCounters *c)
{
    if (!c) return;
    SWEET_RT_ATOMIC_STORE(c->sc_g, 0u);
    SWEET_RT_ATOMIC_STORE(c->sc_fb, 0u);
    SWEET_RT_ATOMIC_STORE(c->sr_g, 0u);
    SWEET_RT_ATOMIC_STORE(c->sr_fb, 0u);
    SWEET_RT_ATOMIC_STORE(c->fb_air, 0u);
    SWEET_RT_ATOMIC_STORE(c->fb_vdesc, 0u);
    SWEET_RT_ATOMIC_STORE(c->fb_fmt, 0u);
    SWEET_RT_ATOMIC_STORE(c->fb_mrt, 0u);
    SWEET_RT_ATOMIC_STORE(c->fb_msaa, 0u);
    SWEET_RT_ATOMIC_STORE(c->fb_sten, 0u);
    SWEET_RT_ATOMIC_STORE(c->fb_inst, 0u);
    SWEET_RT_ATOMIC_STORE(c->fb_other, 0u);
    SWEET_RT_ATOMIC_STORE(c->emitted_mask, 0u);
}

static inline void sweet_metal_sys_record_hit(SweetMetalSysTelemetryCounters *c, bool is_compute)
{
    if (!c) return;
    if (is_compute) SWEET_RT_ATOMIC_INC(c->sc_g);
    else SWEET_RT_ATOMIC_INC(c->sr_g);
}

static inline void sweet_metal_sys_record_fallback(SweetMetalSysTelemetryCounters *c,
                                                   bool is_compute,
                                                   SweetMetalFallbackReason reason)
{
    if (!c) return;
    if (is_compute) SWEET_RT_ATOMIC_INC(c->sc_fb);
    else SWEET_RT_ATOMIC_INC(c->sr_fb);
    switch (reason) {
    case SWEET_MG_FB_AIR:   SWEET_RT_ATOMIC_INC(c->fb_air);   break;
    case SWEET_MG_FB_VDESC: SWEET_RT_ATOMIC_INC(c->fb_vdesc); break;
    case SWEET_MG_FB_FMT:   SWEET_RT_ATOMIC_INC(c->fb_fmt);   break;
    case SWEET_MG_FB_MRT:   SWEET_RT_ATOMIC_INC(c->fb_mrt);   break;
    case SWEET_MG_FB_MSAA:  SWEET_RT_ATOMIC_INC(c->fb_msaa);  break;
    case SWEET_MG_FB_STEN:  SWEET_RT_ATOMIC_INC(c->fb_sten);  break;
    case SWEET_MG_FB_INST:  SWEET_RT_ATOMIC_INC(c->fb_inst);  break;
    case SWEET_MG_FB_OTHER:
    default:                SWEET_RT_ATOMIC_INC(c->fb_other); break;
    }
}

static inline SweetMetalSysTelemetryStats sweet_metal_sys_counters_snapshot(const SweetMetalSysTelemetryCounters *c)
{
    SweetMetalSysTelemetryStats s;
    memset(&s, 0, sizeof(s));
    if (!c) return s;
    s.sc_g = SWEET_RT_ATOMIC_LOAD(c->sc_g);
    s.sc_fb = SWEET_RT_ATOMIC_LOAD(c->sc_fb);
    s.sr_g = SWEET_RT_ATOMIC_LOAD(c->sr_g);
    s.sr_fb = SWEET_RT_ATOMIC_LOAD(c->sr_fb);
    s.fb_air = SWEET_RT_ATOMIC_LOAD(c->fb_air);
    s.fb_vdesc = SWEET_RT_ATOMIC_LOAD(c->fb_vdesc);
    s.fb_fmt = SWEET_RT_ATOMIC_LOAD(c->fb_fmt);
    s.fb_mrt = SWEET_RT_ATOMIC_LOAD(c->fb_mrt);
    s.fb_msaa = SWEET_RT_ATOMIC_LOAD(c->fb_msaa);
    s.fb_sten = SWEET_RT_ATOMIC_LOAD(c->fb_sten);
    s.fb_inst = SWEET_RT_ATOMIC_LOAD(c->fb_inst);
    s.fb_other = SWEET_RT_ATOMIC_LOAD(c->fb_other);
    return s;
}

static inline size_t sweet_metal_sys_format_line(const char *mode,
                                                 const SweetMetalSysTelemetryStats *s,
                                                 char *buf,
                                                 size_t buf_bytes)
{
    if (!s || !buf || buf_bytes == 0u) return 0u;
    int n = snprintf(
        buf, buf_bytes,
        "SWEET METAL M7 SYS mode=%s sc_g=%llu sc_fb=%llu sr_g=%llu sr_fb=%llu fb=air:%llu,vdesc:%llu,fmt:%llu,mrt:%llu,msaa:%llu,sten:%llu,inst:%llu,other:%llu",
        mode ? mode : "?",
        (unsigned long long)s->sc_g, (unsigned long long)s->sc_fb,
        (unsigned long long)s->sr_g, (unsigned long long)s->sr_fb,
        (unsigned long long)s->fb_air, (unsigned long long)s->fb_vdesc,
        (unsigned long long)s->fb_fmt, (unsigned long long)s->fb_mrt,
        (unsigned long long)s->fb_msaa, (unsigned long long)s->fb_sten,
        (unsigned long long)s->fb_inst, (unsigned long long)s->fb_other);
    if (n < 0) {
        buf[0] = '\0';
        return 0u;
    }
    return ((size_t)n >= buf_bytes) ? (buf_bytes - 1u) : (size_t)n;
}

/* M7-r2: Sanitize process name to <= 12 safe ASCII chars (basename only). */
static inline void sweet_metal_sys_sanitize_proc_name(const char *raw, char out[13])
{
    if (!out) return;
    const char *base = (raw && raw[0] != '\0') ? raw : "proc";
    const char *slash = strrchr(base, '/');
    if (slash && slash[1] != '\0') base = slash + 1;
    size_t len = 0u;
    for (size_t i = 0u; base[i] != '\0' && len < 12u; ++i) {
        unsigned char ch = (unsigned char)base[i];
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9') || ch == '.' || ch == '_' || ch == '-') {
            out[len++] = (char)ch;
        }
    }
    if (len == 0u) {
        memcpy(out, "proc", 5u);
    } else {
        out[len] = '\0';
    }
}

/* M7-r2: Rate-limited multi-process emission gate.
 * Fires strictly once per power-of-4 threshold {1, 16, 64, 256} (hard cap <= 4 lines/process). */
static inline bool sweet_metal_sys_should_emit(SweetMetalSysTelemetryCounters *c, uint64_t total)
{
    if (!c || total == 0u) return false;
    uint64_t bit = 0u;
    if (total == 1u)        bit = UINT64_C(1) << 0;
    else if (total == 16u)  bit = UINT64_C(1) << 1;
    else if (total == 64u)  bit = UINT64_C(1) << 2;
    else if (total == 256u) bit = UINT64_C(1) << 3;
    else return false;
    uint64_t prev = SWEET_RT_ATOMIC_FETCH_OR(c->emitted_mask, bit);
    return (prev & bit) == 0u;
}

/* M7-r2: Multi-process SWEET METAL M7 SYS formatter with p=<proc12>, strictly <= 180 B. */
static inline size_t sweet_metal_sys_format_line_proc(const char *mode,
                                                      const char *proc_name,
                                                      const SweetMetalSysTelemetryStats *s,
                                                      char *buf,
                                                      size_t buf_bytes)
{
    if (!s || !buf || buf_bytes == 0u) return 0u;
    char p12[13];
    sweet_metal_sys_sanitize_proc_name(proc_name, p12);
    int n = snprintf(
        buf, buf_bytes,
        "SWEET METAL M7 SYS mode=%s p=%s sc_g=%llu sc_fb=%llu sr_g=%llu sr_fb=%llu fb=air:%llu,vdesc:%llu,fmt:%llu,mrt:%llu,msaa:%llu,sten:%llu,inst:%llu,other:%llu",
        mode ? mode : "?", p12,
        (unsigned long long)s->sc_g, (unsigned long long)s->sc_fb,
        (unsigned long long)s->sr_g, (unsigned long long)s->sr_fb,
        (unsigned long long)s->fb_air, (unsigned long long)s->fb_vdesc,
        (unsigned long long)s->fb_fmt, (unsigned long long)s->fb_mrt,
        (unsigned long long)s->fb_msaa, (unsigned long long)s->fb_sten,
        (unsigned long long)s->fb_inst, (unsigned long long)s->fb_other);
    if (n < 0) {
        buf[0] = '\0';
        return 0u;
    }
    return ((size_t)n >= buf_bytes) ? (buf_bytes - 1u) : (size_t)n;
}

/* Computes ceil(threads / local) for MTLComputeCommandEncoder::dispatchThreads:.
 * Returns false on zero dimensions or uint32 overflow. */
static inline bool sweet_metal_rt_threads_to_groups(const uint32_t threads[3],
                                                    const uint32_t local[3],
                                                    uint32_t out_groups[3])
{
    if (!threads || !local || !out_groups) return false;
    for (uint32_t i = 0u; i < 3u; ++i) {
        if (threads[i] == 0u || local[i] == 0u) return false;
        uint64_t g = ((uint64_t)threads[i] + (uint64_t)local[i] - 1u) / (uint64_t)local[i];
        if (g == 0u || g > UINT32_MAX) return false;
        out_groups[i] = (uint32_t)g;
    }
    return true;
}

/* Checks whether a Metal color render target pixel format is supported on M7-r1 Gallium direct path.
 * Includes iOS native CAMetalLayer/IOSurface BGRA8Unorm (80) & BGRA8Unorm_sRGB (81). */
static inline bool sweet_metal_rt_color_target_format_supported(uint32_t mtl_format)
{
    switch (mtl_format) {
    case 10u:  /* MTLPixelFormatR8Unorm */
    case 12u:  /* MTLPixelFormatR8Snorm */
    case 20u:  /* MTLPixelFormatR16Unorm */
    case 25u:  /* MTLPixelFormatR16Float */
    case 30u:  /* MTLPixelFormatRG8Unorm */
    case 53u:  /* MTLPixelFormatR32Uint */
    case 55u:  /* MTLPixelFormatR32Float */
    case 60u:  /* MTLPixelFormatRG16Unorm */
    case 65u:  /* MTLPixelFormatRG16Float */
    case 70u:  /* MTLPixelFormatRGBA8Unorm */
    case 71u:  /* MTLPixelFormatRGBA8Unorm_sRGB */
    case 72u:  /* MTLPixelFormatRGBA8Snorm */
    case 73u:  /* MTLPixelFormatRGBA8Uint */
    case 80u:  /* MTLPixelFormatBGRA8Unorm */
    case 81u:  /* MTLPixelFormatBGRA8Unorm_sRGB */
    case 90u:  /* MTLPixelFormatRGB10A2Unorm */
    case 103u: /* MTLPixelFormatRG32Uint */
    case 110u: /* MTLPixelFormatRGBA16Unorm */
    case 115u: /* MTLPixelFormatRGBA16Float */
    case 125u: /* MTLPixelFormatRGBA32Float */
        return true;
    default:
        return false;
    }
}

/* Checks whether a Metal MTLVertexFormat is supported on M7-r1 Gallium direct path. */
static inline bool sweet_metal_rt_vertex_format_supported(uint32_t mtl_vfmt)
{
    switch (mtl_vfmt) {
    case 7u:  /* UChar2Normalized */
    case 9u:  /* UChar4Normalized */
    case 12u: /* Char4Normalized */
    case 19u: /* UShort2Normalized */
    case 21u: /* UShort4Normalized */
    case 22u: /* Short2Normalized */
    case 24u: /* Short4Normalized */
    case 25u: /* Half2 */
    case 27u: /* Half4 */
    case 28u: /* Float */
    case 29u: /* Float2 */
    case 30u: /* Float3 */
    case 31u: /* Float4 */
    case 32u: /* Int */
    case 33u: /* Int2 */
    case 34u: /* Int3 */
    case 35u: /* Int4 */
    case 36u: /* UInt */
    case 37u: /* UInt2 */
    case 38u: /* UInt3 */
    case 39u: /* UInt4 */
        return true;
    default:
        return false;
    }
}

static inline bool sweet_metal_rt_vertex_desc_eligible(const SweetMetalVertexDescriptor *vd)
{
    if (!vd || (vd->attribute_count == 0u && vd->layout_count == 0u))
        return true;
    if (vd->attribute_count > SWEET_MG_MAX_VERTEX_ATTRIBS ||
        vd->layout_count > SWEET_MG_MAX_VERTEX_LAYOUTS)
        return false;
    for (uint32_t i = 0u; i < vd->layout_count; ++i) {
        const SweetMetalVertexLayout *ly = &vd->layouts[i];
        const bool step_ok = ((ly->step_function == 1u && ly->step_rate == 1u) ||
                              (ly->step_function == 2u && ly->step_rate >= 1u));
        if (ly->buffer_index >= SWEET_MG_MAX_VERTEX_LAYOUTS ||
            ly->stride == 0u || ly->stride > 4096u ||
            !step_ok)
            return false;
    }
    for (uint32_t i = 0u; i < vd->attribute_count; ++i) {
        const SweetMetalVertexAttribute *at = &vd->attributes[i];
        if (at->attrib_index >= SWEET_MG_MAX_VERTEX_ATTRIBS ||
            at->buffer_index >= SWEET_MG_MAX_VERTEX_LAYOUTS ||
            at->offset > 65535u ||
            !sweet_metal_rt_vertex_format_supported(at->format))
            return false;
        bool has_layout = false;
        for (uint32_t j = 0u; j < vd->layout_count; ++j) {
            if (vd->layouts[j].buffer_index == at->buffer_index) {
                has_layout = true;
                break;
            }
        }
        if (!has_layout) return false;
    }
    return true;
}

static inline bool sweet_metal_rt_depth_format_supported(uint32_t mtl_format)
{
    return mtl_format == 250u || mtl_format == 252u || mtl_format == 255u || mtl_format == 260u;
}

static inline bool sweet_metal_rt_stencil_format_supported(uint32_t mtl_format)
{
    return mtl_format == 253u || mtl_format == 255u || mtl_format == 260u;
}

static inline bool sweet_metal_rt_combined_ds_format(uint32_t mtl_format)
{
    return mtl_format == 255u || mtl_format == 260u;
}

/* M9-r1: Recognizes zero-libLLVM AIR/MTLB container magics: raw LLVM bitcode
 * ('B','C',0xC0,0xDE), 20-byte LLVM bitcode wrapper (0xDE,0xC0,0x17,0x0B),
 * direct MTLB ("MTLB"), and universal FAT32 Metal libraries (0xCA,0xFE,0xBA,0xBE). */
static inline bool sweet_metal_rt_air_container_supported(const uint8_t *bytes, size_t size)
{
    if (!bytes || size < 4u) return false;
    if (bytes[0] == 'B' && bytes[1] == 'C' && bytes[2] == 0xC0u && bytes[3] == 0xDEu) return true;
    if (bytes[0] == 0xDEu && bytes[1] == 0xC0u && bytes[2] == 0x17u && bytes[3] == 0x0Bu) return size >= 20u;
    if (bytes[0] == 'M' && bytes[1] == 'T' && bytes[2] == 'L' && bytes[3] == 'B') return size >= 88u;
    if (bytes[0] == 0xCAu && bytes[1] == 0xFEu && bytes[2] == 0xBAu && bytes[3] == 0xBEu) return size >= 28u;
    return false;
}

static inline bool sweet_metal_rt_sample_count_supported(uint32_t raster_samples)
{
    return raster_samples == 1u || raster_samples == 2u || raster_samples == 4u;
}

/* Returns SWEET_MG_FB_NONE when a render pipeline config + optional vertex descriptor is eligible
 * for M8-r1 Gallium direct path; otherwise returns the specific categorized Contract-7 fallback reason. */
static inline SweetMetalFallbackReason sweet_metal_rt_render_pipeline_check_reason(
    const SweetRenderPipelineConfig *config,
    const SweetMetalVertexDescriptor *vertex_desc,
    uint32_t raster_samples,
    uint32_t depth_pixel_format,
    uint32_t stencil_pixel_format)
{
    if (!config) return SWEET_MG_FB_OTHER;
    if (!sweet_metal_rt_sample_count_supported(raster_samples)) return SWEET_MG_FB_MSAA;
    if (depth_pixel_format != 0u && !sweet_metal_rt_depth_format_supported(depth_pixel_format))
        return SWEET_MG_FB_FMT;
    if (stencil_pixel_format != 0u && !sweet_metal_rt_stencil_format_supported(stencil_pixel_format))
        return SWEET_MG_FB_FMT;
    if (depth_pixel_format != 0u && stencil_pixel_format != 0u) {
        if (depth_pixel_format != stencil_pixel_format ||
            !sweet_metal_rt_combined_ds_format(depth_pixel_format))
            return SWEET_MG_FB_STEN;
    }
    uint32_t mask = sweet_render_color_mask(config);
    if (mask == 0u) return SWEET_MG_FB_OTHER;
    if ((mask & ~UINT32_C(0x3)) != 0u) return SWEET_MG_FB_MRT;
    for (unsigned i = 0u; i < 2u; ++i) {
        if ((mask & (1u << i)) == 0u) continue;
        SweetRenderColorConfig cc = sweet_render_color(config, i);
        if (cc.format != 0u && !sweet_metal_rt_color_target_format_supported(cc.format))
            return SWEET_MG_FB_FMT;
        if (cc.write_mask > 0xFu) return SWEET_MG_FB_OTHER;
        if (cc.blend_enabled != 0u) {
            if (cc.source_rgb > 14u || cc.destination_rgb > 14u ||
                cc.source_alpha > 14u || cc.destination_alpha > 14u ||
                cc.operation_rgb > 4u || cc.operation_alpha > 4u)
                return SWEET_MG_FB_OTHER;
        }
    }
    if (vertex_desc && !sweet_metal_rt_vertex_desc_eligible(vertex_desc))
        return SWEET_MG_FB_VDESC;
    return SWEET_MG_FB_NONE;
}

/* Checks whether a Metal render pipeline config is eligible for M7-r1 Gallium direct path. */
static inline bool sweet_metal_rt_render_pipeline_eligible(const SweetRenderPipelineConfig *config,
                                                           uint32_t raster_samples,
                                                           uint32_t depth_pixel_format,
                                                           uint32_t stencil_pixel_format)
{
    return sweet_metal_rt_render_pipeline_check_reason(
        config, NULL, raster_samples, depth_pixel_format, stencil_pixel_format) == SWEET_MG_FB_NONE;
}

/* Checks whether dynamic encoder draw + optional depth/stencil state is compatible with M8-r1 Gallium direct path. */
static inline SweetMetalFallbackReason sweet_metal_rt_render_draw_ds_depth_check_reason(
    const SweetRenderPass *pass,
    const SweetRenderDepthPass *depth,
    const SweetRenderStencilPass *stencil,
    const SweetRenderDraw *draw)
{
    if (!pass || !draw) return SWEET_MG_FB_OTHER;
    uint32_t pass_mask = sweet_render_pass_mask(pass);
    if ((pass_mask & ~UINT32_C(0x3)) != 0u) return SWEET_MG_FB_MRT;
    for (unsigned i = 0u; i < 2u; ++i) {
        if ((pass_mask & (1u << i)) == 0u) continue;
        SweetRenderColorAttachment att = sweet_render_attachment(pass, i);
        if (att.target.format != 0u && !sweet_metal_rt_color_target_format_supported(att.target.format))
            return SWEET_MG_FB_FMT;
    }
    if (draw->cull > 2u || draw->winding > 1u) return SWEET_MG_FB_OTHER;
    if (draw->x < 0.0 || draw->y < 0.0 || draw->width < 0.0 || draw->height < 0.0) return SWEET_MG_FB_OTHER;
    if (draw->znear < 0.0 || draw->znear > 1.0 || draw->zfar < 0.0 || draw->zfar > 1.0) return SWEET_MG_FB_OTHER;
    if (depth) {
        if (!sweet_metal_rt_depth_format_supported(depth->target.format)) return SWEET_MG_FB_FMT;
        if (depth->load_action > 2u || depth->store_action > 1u) return SWEET_MG_FB_OTHER;
        if (!sweet_depth_stencil_valid(&depth->state)) return SWEET_MG_FB_OTHER;
        if ((depth->state.front.enabled != 0u || depth->state.back.enabled != 0u) &&
            !stencil && !sweet_metal_rt_combined_ds_format(depth->target.format))
            return SWEET_MG_FB_STEN;
    }
    if (stencil) {
        if (!sweet_metal_rt_stencil_format_supported(stencil->target.format)) return SWEET_MG_FB_FMT;
        if (stencil->load_action > 2u || stencil->store_action > 1u) return SWEET_MG_FB_OTHER;
        if (!sweet_depth_stencil_valid(&stencil->state)) return SWEET_MG_FB_OTHER;
    }
    if (depth && stencil) {
        if (depth->target.handle != stencil->target.handle ||
            depth->target.format != stencil->target.format ||
            !sweet_metal_rt_combined_ds_format(depth->target.format))
            return SWEET_MG_FB_STEN;
    }
    return SWEET_MG_FB_NONE;
}

static inline SweetMetalFallbackReason sweet_metal_rt_render_draw_depth_check_reason(
    const SweetRenderPass *pass,
    const SweetRenderDepthPass *depth,
    const SweetRenderDraw *draw)
{
    return sweet_metal_rt_render_draw_ds_depth_check_reason(pass, depth, NULL, draw);
}

static inline bool sweet_metal_rt_render_draw_depth_eligible(const SweetRenderPass *pass,
                                                             const SweetRenderDepthPass *depth,
                                                             const SweetRenderDraw *draw)
{
    return sweet_metal_rt_render_draw_depth_check_reason(pass, depth, draw) == SWEET_MG_FB_NONE;
}

static inline bool sweet_metal_rt_render_draw_eligible(const SweetRenderPass *pass,
                                                       const SweetRenderDraw *draw)
{
    return sweet_metal_rt_render_draw_depth_eligible(pass, NULL, draw);
}

/* Checks whether a Metal sampled 2D texture pixel format is supported on M6-r3 Gallium direct path.
 * M12-r2 adds native hardware-decoded ASTC 4x4/8x8 and ETC2/EAC compressed textures (read-only). */
static inline bool sweet_metal_rt_texture_format_supported(uint32_t mtl_format)
{
    switch (mtl_format) {
    case 10u:  /* MTLPixelFormatR8Unorm */
    case 12u:  /* MTLPixelFormatR8Snorm */
    case 20u:  /* MTLPixelFormatR16Unorm */
    case 25u:  /* MTLPixelFormatR16Float */
    case 30u:  /* MTLPixelFormatRG8Unorm */
    case 53u:  /* MTLPixelFormatR32Uint */
    case 55u:  /* MTLPixelFormatR32Float */
    case 60u:  /* MTLPixelFormatRG16Unorm */
    case 65u:  /* MTLPixelFormatRG16Float */
    case 70u:  /* MTLPixelFormatRGBA8Unorm */
    case 71u:  /* MTLPixelFormatRGBA8Unorm_sRGB */
    case 72u:  /* MTLPixelFormatRGBA8Snorm */
    case 73u:  /* MTLPixelFormatRGBA8Uint */
    case 80u:  /* MTLPixelFormatBGRA8Unorm */
    case 81u:  /* MTLPixelFormatBGRA8Unorm_sRGB */
    case 90u:  /* MTLPixelFormatRGB10A2Unorm */
    case 103u: /* MTLPixelFormatRG32Uint */
    case 110u: /* MTLPixelFormatRGBA16Unorm */
    case 115u: /* MTLPixelFormatRGBA16Float */
    case 125u: /* MTLPixelFormatRGBA32Float */
    case 178u: /* MTLPixelFormatEAC_RGBA8 */
    case 180u: /* MTLPixelFormatETC2_RGB8 */
    case 186u: /* MTLPixelFormatASTC_4x4_sRGB */
    case 204u: /* MTLPixelFormatASTC_4x4_LDR */
    case 214u: /* MTLPixelFormatASTC_8x8_LDR */
        return true;
    default:
        return false;
    }
}

/* M14-r2: Legal compatible texture sampler-view format reinterpretation pairs:
 *   - Identical supported format
 *   - RGBA8Unorm (70) <-> RGBA8Unorm_sRGB (71)
 *   - BGRA8Unorm (80) <-> BGRA8Unorm_sRGB (81)
 * Cross-size, compressed, or cross-layout reinterpretation is rejected per Contract-7. */
static inline bool sweet_metal_rt_texture_view_format_compatible(uint32_t base_format, uint32_t view_format)
{
    if (base_format == view_format) {
        return sweet_metal_rt_texture_format_supported(base_format);
    }
    if ((base_format == 70u && view_format == 71u) || (base_format == 71u && view_format == 70u) ||
        (base_format == 80u && view_format == 81u) || (base_format == 81u && view_format == 80u)) {
        return true;
    }
    return false;
}

/* Checks whether an M8-r1 extended draw (depth + stencil + indexed + inline bytes + fragment textures/samplers)
 * is eligible for the zero-GLES Gallium direct path and returns the categorized fallback reason. */
static inline SweetMetalFallbackReason sweet_metal_rt_render_draw_ds_check_reason(
    const SweetRenderPass *pass,
    const SweetRenderDepthPass *depth,
    const SweetRenderStencilPass *stencil,
    const SweetRenderDraw *draw,
    const SweetRenderIndexedDraw *indexed,
    const SweetMetalInlineBytes *inline_bytes,
    uint32_t inline_bytes_count,
    const SweetShaderTextureBinding *textures,
    uint32_t texture_count,
    const SweetShaderSamplerBinding *samplers,
    uint32_t sampler_count)
{
    SweetMetalFallbackReason r = sweet_metal_rt_render_draw_ds_depth_check_reason(pass, depth, stencil, draw);
    if (r != SWEET_MG_FB_NONE) return r;
    if (draw->primitive > 4u) return SWEET_MG_FB_OTHER;
    if (draw->instances == 0u || draw->instances > 65535u) return SWEET_MG_FB_INST;
    if (indexed && indexed->index_buffer_handle != 0u) {
        if ((indexed->index_type & ~SWEET_MG_INDEX_FLAG_NO_PRIMITIVE_RESTART) > 1u || indexed->index_count == 0u)
            return SWEET_MG_FB_OTHER;
        uint64_t idx_size = ((indexed->index_type & SWEET_MG_INDEX_TYPE_MASK) == 0u) ? 2u : 4u;
        if ((indexed->index_buffer_offset % idx_size) != 0u ||
            indexed->index_buffer_offset > UINT32_MAX) return SWEET_MG_FB_OTHER;
    }
    if (inline_bytes_count > 16u || (inline_bytes_count > 0u && !inline_bytes)) return SWEET_MG_FB_OTHER;
    for (uint32_t i = 0u; i < inline_bytes_count; ++i) {
        if (!inline_bytes[i].data || inline_bytes[i].length == 0u ||
            inline_bytes[i].length > SWEET_MG_INLINE_BYTES_MAX) return SWEET_MG_FB_OTHER;
    }
    uint32_t vs_tc = 0u, fs_tc = 0u;
    for (uint32_t i = 0u; i < texture_count; ++i) {
        if (!textures || !sweet_metal_rt_texture_format_supported(textures[i].format))
            return SWEET_MG_FB_FMT;
        if (!sweet_mg_tex_swizzle_valid(textures[i].usage))
            return SWEET_MG_FB_FMT;
        if (textures[i].width == 0u || textures[i].height == 0u || textures[i].stage > 2u ||
            (textures[i].index & SWEET_MG_INDEX_MASK) >= 16u)
            return SWEET_MG_FB_OTHER;
        if (textures[i].stage == 1u) vs_tc++;
        else fs_tc++;
    }
    if (vs_tc > 16u || fs_tc > 16u) return SWEET_MG_FB_OTHER;
    uint32_t vs_sc = 0u, fs_sc = 0u;
    for (uint32_t i = 0u; i < sampler_count; ++i) {
        const uint32_t addr_s = samplers ? samplers[i].address_s : 0u;
        const uint32_t addr_t = samplers ? samplers[i].address_t : 0u;
        const bool addr_s_ok = (addr_s <= 3u || addr_s == 5u);
        const bool addr_t_ok = (addr_t <= 3u || addr_t == 5u);
        if (!samplers || samplers[i].stage > 2u ||
            (samplers[i].index & SWEET_MG_INDEX_MASK) >= 16u ||
            samplers[i].min_filter > 1u || samplers[i].mag_filter > 1u ||
            samplers[i].mip_filter > 2u ||
            !addr_s_ok || !addr_t_ok ||
            sweet_mg_sampler_border_color(samplers[i].normalized) > SWEET_MG_BORDER_COLOR_OPAQUE_WHITE ||
            sweet_mg_sampler_max_anisotropy(samplers[i].normalized) > SWEET_MG_SAMPLER_MAX_ANISOTROPY) return SWEET_MG_FB_OTHER;
        if (samplers[i].stage == 1u) vs_sc++;
        else fs_sc++;
    }
    if (vs_sc > 16u || fs_sc > 16u) return SWEET_MG_FB_OTHER;
    return SWEET_MG_FB_NONE;
}

static inline SweetMetalFallbackReason sweet_metal_rt_render_draw_ex_check_reason(
    const SweetRenderPass *pass,
    const SweetRenderDepthPass *depth,
    const SweetRenderDraw *draw,
    const SweetRenderIndexedDraw *indexed,
    const SweetMetalInlineBytes *inline_bytes,
    uint32_t inline_bytes_count,
    const SweetShaderTextureBinding *textures,
    uint32_t texture_count,
    const SweetShaderSamplerBinding *samplers,
    uint32_t sampler_count)
{
    return sweet_metal_rt_render_draw_ds_check_reason(
        pass, depth, NULL, draw, indexed,
        inline_bytes, inline_bytes_count,
        textures, texture_count, samplers, sampler_count);
}

/* Checks whether an M7-r1 extended draw (indexed + inline bytes + fragment textures/samplers)
 * is eligible for the zero-GLES Gallium direct path. */
static inline bool sweet_metal_rt_render_draw_ex_eligible(const SweetRenderPass *pass,
                                                          const SweetRenderDepthPass *depth,
                                                          const SweetRenderDraw *draw,
                                                          const SweetRenderIndexedDraw *indexed,
                                                          const SweetMetalInlineBytes *inline_bytes,
                                                          uint32_t inline_bytes_count,
                                                          const SweetShaderTextureBinding *textures,
                                                          uint32_t texture_count,
                                                          const SweetShaderSamplerBinding *samplers,
                                                          uint32_t sampler_count)
{
    return sweet_metal_rt_render_draw_ex_check_reason(
        pass, depth, draw, indexed, inline_bytes, inline_bytes_count,
        textures, texture_count, samplers, sampler_count) == SWEET_MG_FB_NONE;
}

/* Converts MetalRender.inc buffer index encoding (VS: 0..7, FS: 8..15) into
 * MetalGalliumBridge encoding (VS: 0..7, FS: index | SWEET_MG_STAGE_FRAGMENT_BIT). */
static inline void sweet_metal_rt_normalize_gallium_buffers(const SweetShaderBufferBinding *in_bufs,
                                                            uint32_t count,
                                                            SweetShaderBufferBinding *out_bufs)
{
    if (!in_bufs || !out_bufs) return;
    for (uint32_t i = 0u; i < count; ++i) {
        out_bufs[i] = in_bufs[i];
        if ((out_bufs[i].index & SWEET_MG_STAGE_FRAGMENT_BIT) == 0u &&
            out_bufs[i].index >= 8u && out_bufs[i].index < 16u) {
            out_bufs[i].index = (out_bufs[i].index - 8u) | SWEET_MG_STAGE_FRAGMENT_BIT;
        }
    }
}

static inline SweetMetalRoutingDecision sweet_metal_rt_compute_prepare(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters, const char *env_override,
    const uint8_t *air_bytes, size_t air_size, const char *entry_name,
    const uint32_t local_size[3], const SweetMetalFuncConst *fcs, uint32_t fc_count,
    SweetMetalGalliumComputePipeline **out_pipeline, char *error, size_t error_bytes)
{
    SweetMetalRoutingDecision dec = sweet_metal_route_compute(
        ops ? &ops->routing : NULL, env_override,
        air_bytes, air_size, entry_name, local_size, fcs, fc_count,
        out_pipeline, error, error_bytes);
    if (dec == SWEET_METAL_ROUTE_FALLBACK_GLES && counters) {
        SWEET_RT_ATOMIC_INC(counters->compute_fallbacks);
    }
    return dec;
}

static inline int sweet_metal_rt_compute_dispatch_groups(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters,
    SweetMetalGalliumComputePipeline *gallium_pipe,
    SweetMetalRtGlesComputeFn gles_fn, void *gles_ud,
    const SweetShaderBufferBinding *bindings, uint32_t count,
    const uint32_t groups[3], const uint32_t local[3], uint32_t *sequence)
{
    if (gallium_pipe && ops && ops->gallium_dispatch_compute) {
        int rc = ops->gallium_dispatch_compute(gallium_pipe, bindings, count, groups, sequence);
        if (rc == SWEET_MG_OK) {
            if (counters) SWEET_RT_ATOMIC_INC(counters->compute_gallium_hits);
            return 0;
        }
        if (counters) SWEET_RT_ATOMIC_INC(counters->compute_fallbacks);
    }
    if (!gles_fn) return SWEET_MG_ERR_GALLIUM;
    uint32_t grid[3] = {
        groups[0] * local[0],
        groups[1] * local[1],
        groups[2] * local[2],
    };
    if (counters) SWEET_RT_ATOMIC_INC(counters->compute_gles_hits);
    return gles_fn(gles_ud, bindings, count, groups, local, grid, sequence);
}

/* M13-r2: Native Compute Storage Texture (texture2d::write -> image_store) eligibility & dispatch. */
static inline bool sweet_metal_rt_storage_image_format_supported(uint32_t mtl_format)
{
    switch (mtl_format) {
    case 10u:  /* MTLPixelFormatR8Unorm */
    case 12u:  /* MTLPixelFormatR8Snorm */
    case 20u:  /* MTLPixelFormatR16Unorm */
    case 25u:  /* MTLPixelFormatR16Float */
    case 53u:  /* MTLPixelFormatR32Uint */
    case 55u:  /* MTLPixelFormatR32Float */
    case 60u:  /* MTLPixelFormatRG16Unorm */
    case 65u:  /* MTLPixelFormatRG16Float */
    case 70u:  /* MTLPixelFormatRGBA8Unorm */
    case 72u:  /* MTLPixelFormatRGBA8Snorm */
    case 73u:  /* MTLPixelFormatRGBA8Uint */
    case 90u:  /* MTLPixelFormatRGB10A2Unorm */
    case 103u: /* MTLPixelFormatRG32Uint */
    case 110u: /* MTLPixelFormatRGBA16Unorm */
    case 115u: /* MTLPixelFormatRGBA16Float */
    case 125u: /* MTLPixelFormatRGBA32Float */
        return true;
    default:
        return false;
    }
}

static inline int sweet_metal_rt_compute_dispatch_groups_ex(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters,
    SweetMetalGalliumComputePipeline *gallium_pipe,
    const SweetShaderBufferBinding *bindings, uint32_t count,
    const SweetShaderTextureBinding *textures, uint32_t texture_count,
    const uint32_t groups[3], uint32_t *sequence)
{
    if (!gallium_pipe || !ops || !ops->gallium_dispatch_compute_ex || !groups)
        return SWEET_MG_FALLBACK_GLES;
    for (uint32_t i = 0u; i < texture_count; ++i) {
        if (!textures || textures[i].handle == 0u ||
            (!sweet_metal_rt_storage_image_format_supported(textures[i].format) &&
             !sweet_metal_rt_texture_format_supported(textures[i].format))) {
            if (counters) SWEET_RT_ATOMIC_INC(counters->compute_fallbacks);
            return SWEET_MG_FALLBACK_GLES;
        }
    }
    int rc = ops->gallium_dispatch_compute_ex(
        gallium_pipe, bindings, count, textures, texture_count, groups, sequence);
    if (rc == SWEET_MG_OK) {
        if (counters) SWEET_RT_ATOMIC_INC(counters->compute_gallium_hits);
        return 0;
    }
    if (counters) SWEET_RT_ATOMIC_INC(counters->compute_fallbacks);
    return rc;
}

static inline int sweet_metal_rt_compute_dispatch_threads(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters,
    SweetMetalGalliumComputePipeline *gallium_pipe,
    SweetMetalRtGlesComputeFn gles_fn, void *gles_ud,
    const SweetShaderBufferBinding *bindings, uint32_t count,
    const uint32_t threads[3], const uint32_t local[3], uint32_t *sequence)
{
    uint32_t groups[3] = { 0u, 0u, 0u };
    if (!sweet_metal_rt_threads_to_groups(threads, local, groups))
        return SWEET_MG_ERR_INVALID_ARG;
    if (gallium_pipe && ops && ops->gallium_dispatch_compute_threads) {
        int rc = ops->gallium_dispatch_compute_threads(gallium_pipe, bindings, count, threads, sequence);
        if (rc == SWEET_MG_OK) {
            if (counters) SWEET_RT_ATOMIC_INC(counters->compute_gallium_hits);
            return 0;
        }
        if (counters) SWEET_RT_ATOMIC_INC(counters->compute_fallbacks);
    } else if (gallium_pipe && ops && ops->gallium_dispatch_compute &&
               (threads[0] % local[0] == 0u) &&
               (threads[1] % local[1] == 0u) &&
               (threads[2] % local[2] == 0u)) {
        int rc = ops->gallium_dispatch_compute(gallium_pipe, bindings, count, groups, sequence);
        if (rc == SWEET_MG_OK) {
            if (counters) SWEET_RT_ATOMIC_INC(counters->compute_gallium_hits);
            return 0;
        }
        if (counters) SWEET_RT_ATOMIC_INC(counters->compute_fallbacks);
    }
    if (!gles_fn) return SWEET_MG_ERR_GALLIUM;
    if (counters) SWEET_RT_ATOMIC_INC(counters->compute_gles_hits);
    return gles_fn(gles_ud, bindings, count, groups, local, threads, sequence);
}

static inline SweetMetalRoutingDecision sweet_metal_rt_render_prepare(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters, const char *env_override,
    uint32_t raster_samples, uint32_t depth_pixel_format, uint32_t stencil_pixel_format,
    const uint8_t *vs_bytes, size_t vs_size, const char *vs_name,
    const SweetMetalFuncConst *vs_fcs, uint32_t vs_fc_count,
    const uint8_t *fs_bytes, size_t fs_size, const char *fs_name,
    const SweetMetalFuncConst *fs_fcs, uint32_t fs_fc_count,
    const SweetRenderPipelineConfig *config,
    SweetMetalGalliumRenderPipeline **out_pipeline, char *error, size_t error_bytes)
{
    bool eligible = sweet_metal_rt_render_pipeline_eligible(
        config, raster_samples, depth_pixel_format, stencil_pixel_format);
    SweetMetalRoutingDecision dec = sweet_metal_route_render(
        ops ? &ops->routing : NULL, env_override, eligible,
        vs_bytes, vs_size, vs_name, vs_fcs, vs_fc_count,
        fs_bytes, fs_size, fs_name, fs_fcs, fs_fc_count,
        config, out_pipeline, error, error_bytes);
    if (dec == SWEET_METAL_ROUTE_FALLBACK_GLES && counters) {
        SWEET_RT_ATOMIC_INC(counters->render_fallbacks);
    }
    return dec;
}

static inline SweetMetalRoutingDecision sweet_metal_rt_render_prepare_vdesc(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters, const char *env_override,
    uint32_t raster_samples, uint32_t depth_pixel_format, uint32_t stencil_pixel_format,
    const uint8_t *vs_bytes, size_t vs_size, const char *vs_name,
    const SweetMetalFuncConst *vs_fcs, uint32_t vs_fc_count,
    const uint8_t *fs_bytes, size_t fs_size, const char *fs_name,
    const SweetMetalFuncConst *fs_fcs, uint32_t fs_fc_count,
    const SweetRenderPipelineConfig *config,
    const SweetMetalVertexDescriptor *vertex_desc,
    SweetMetalGalliumRenderPipeline **out_pipeline, char *error, size_t error_bytes)
{
    if (out_pipeline) *out_pipeline = NULL;
    if (error && error_bytes) error[0] = '\0';
    if (!ops || !ops->routing.select_policy) return SWEET_METAL_ROUTE_GLES;
    if (ops->routing.select_policy(env_override) != SWEET_MG_BACKEND_GALLIUM)
        return SWEET_METAL_ROUTE_GLES;
    SweetMetalFallbackReason reason = sweet_metal_rt_render_pipeline_check_reason(
        config, vertex_desc, raster_samples, depth_pixel_format, stencil_pixel_format);
    if (reason != SWEET_MG_FB_NONE || !ops->routing.ensure_ready || !out_pipeline ||
        (!ops->gallium_render_create_with_vdesc && !ops->routing.render_create_with_fc)) {
        if (counters) SWEET_RT_ATOMIC_INC(counters->render_fallbacks);
        return SWEET_METAL_ROUTE_FALLBACK_GLES;
    }
    if (ops->routing.ensure_ready() != SWEET_MG_OK) {
        if (counters) SWEET_RT_ATOMIC_INC(counters->render_fallbacks);
        return SWEET_METAL_ROUTE_FALLBACK_GLES;
    }
    int rc = ops->gallium_render_create_with_vdesc
        ? ops->gallium_render_create_with_vdesc(
              vs_bytes, vs_size, vs_name, vs_fcs, vs_fc_count,
              fs_bytes, fs_size, fs_name, fs_fcs, fs_fc_count,
              config, vertex_desc, out_pipeline, error, error_bytes)
        : ops->routing.render_create_with_fc(
              vs_bytes, vs_size, vs_name, vs_fcs, vs_fc_count,
              fs_bytes, fs_size, fs_name, fs_fcs, fs_fc_count,
              config, out_pipeline, error, error_bytes);
    if (rc == SWEET_MG_OK && *out_pipeline != NULL)
        return SWEET_METAL_ROUTE_GALLIUM;
    *out_pipeline = NULL;
    if (counters) SWEET_RT_ATOMIC_INC(counters->render_fallbacks);
    return SWEET_METAL_ROUTE_FALLBACK_GLES;
}

static inline int sweet_metal_rt_render_draw_depth(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters,
    SweetMetalGalliumRenderPipeline *gallium_pipe,
    SweetMetalRtGlesRenderFn gles_fn, void *gles_ud,
    const SweetRenderPass *pass, const SweetRenderDepthPass *depth, const SweetRenderDraw *draw,
    const SweetShaderBufferBinding *buffers, uint32_t buffer_count,
    const SweetShaderTextureBinding *textures, uint32_t texture_count,
    const SweetShaderSamplerBinding *samplers, uint32_t sampler_count,
    uint32_t *sequence)
{
    if (gallium_pipe && ops && (ops->gallium_draw_render_depth || (!depth && ops->gallium_draw_render))) {
        if (sweet_metal_rt_render_draw_depth_eligible(pass, depth, draw) && buffer_count <= 16u) {
            SweetShaderBufferBinding norm[16];
            if (buffer_count > 0u && buffers) {
                sweet_metal_rt_normalize_gallium_buffers(buffers, buffer_count, norm);
            }
            int rc = ops->gallium_draw_render_depth
                ? ops->gallium_draw_render_depth(
                      gallium_pipe, pass, depth, draw,
                      (buffer_count > 0u && buffers) ? norm : NULL, buffer_count,
                      textures, texture_count, samplers, sampler_count, sequence)
                : ops->gallium_draw_render(
                      gallium_pipe, pass, draw,
                      (buffer_count > 0u && buffers) ? norm : NULL, buffer_count,
                      textures, texture_count, samplers, sampler_count, sequence);
            if (rc == SWEET_MG_OK) {
                if (counters) SWEET_RT_ATOMIC_INC(counters->render_gallium_hits);
                return 0;
            }
            if (counters) SWEET_RT_ATOMIC_INC(counters->render_fallbacks);
        } else {
            if (counters) SWEET_RT_ATOMIC_INC(counters->render_dynamic_fallbacks);
        }
    }
    if (!gles_fn) return SWEET_MG_ERR_GALLIUM;
    if (counters) SWEET_RT_ATOMIC_INC(counters->render_gles_hits);
    return gles_fn(gles_ud, pass, draw, buffers, buffer_count, textures, texture_count,
                   samplers, sampler_count, sequence);
}

static inline int sweet_metal_rt_render_draw_ds(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters,
    SweetMetalGalliumRenderPipeline *gallium_pipe,
    SweetMetalRtGlesRenderFn gles_fn, void *gles_ud,
    const SweetRenderPass *pass, const SweetRenderDepthPass *depth,
    const SweetRenderStencilPass *stencil,
    const SweetRenderDraw *draw, const SweetRenderIndexedDraw *indexed,
    const SweetShaderBufferBinding *buffers, uint32_t buffer_count,
    const SweetMetalInlineBytes *inline_bytes, uint32_t inline_bytes_count,
    const SweetShaderTextureBinding *textures, uint32_t texture_count,
    const SweetShaderSamplerBinding *samplers, uint32_t sampler_count,
    uint32_t *sequence)
{
    if (gallium_pipe && ops && (ops->gallium_draw_render_ds || (!stencil && ops->gallium_draw_render_ex))) {
        if (sweet_metal_rt_render_draw_ds_check_reason(
                pass, depth, stencil, draw, indexed, inline_bytes, inline_bytes_count,
                textures, texture_count, samplers, sampler_count) == SWEET_MG_FB_NONE &&
            buffer_count <= 16u) {
            SweetShaderBufferBinding norm[16];
            if (buffer_count > 0u && buffers) {
                sweet_metal_rt_normalize_gallium_buffers(buffers, buffer_count, norm);
            }
            int rc = ops->gallium_draw_render_ds
                ? ops->gallium_draw_render_ds(
                      gallium_pipe, pass, depth, stencil, draw, indexed,
                      (buffer_count > 0u && buffers) ? norm : NULL, buffer_count,
                      inline_bytes, inline_bytes_count,
                      textures, texture_count, samplers, sampler_count, sequence)
                : ops->gallium_draw_render_ex(
                      gallium_pipe, pass, depth, draw, indexed,
                      (buffer_count > 0u && buffers) ? norm : NULL, buffer_count,
                      inline_bytes, inline_bytes_count,
                      textures, texture_count, samplers, sampler_count, sequence);
            if (rc == SWEET_MG_OK) {
                if (counters) SWEET_RT_ATOMIC_INC(counters->render_gallium_hits);
                return 0;
            }
            if (counters) SWEET_RT_ATOMIC_INC(counters->render_fallbacks);
        } else {
            if (counters) SWEET_RT_ATOMIC_INC(counters->render_dynamic_fallbacks);
        }
    }
    if (!gles_fn) return SWEET_MG_ERR_GALLIUM;
    if (counters) SWEET_RT_ATOMIC_INC(counters->render_gles_hits);
    return gles_fn(gles_ud, pass, draw, buffers, buffer_count, textures, texture_count,
                   samplers, sampler_count, sequence);
}

static inline SweetMetalFallbackReason sweet_metal_rt_render_draw_msaa_check_reason(
    const SweetRenderPass *pass,
    const SweetRenderDepthPass *depth,
    const SweetRenderStencilPass *stencil,
    const SweetMetalMsaaResolve *msaa,
    const SweetRenderDraw *draw,
    const SweetRenderIndexedDraw *indexed,
    const SweetMetalInlineBytes *inline_bytes,
    uint32_t inline_bytes_count,
    const SweetShaderTextureBinding *textures,
    uint32_t texture_count,
    const SweetShaderSamplerBinding *samplers,
    uint32_t sampler_count)
{
    const uint32_t samples = (msaa && msaa->sample_count != 0u) ? msaa->sample_count : 1u;
    if (!sweet_metal_rt_sample_count_supported(samples)) return SWEET_MG_FB_MSAA;
    if (msaa && msaa->resolve_mask != 0u) {
        if (samples <= 1u || (msaa->resolve_mask & ~UINT32_C(0x3)) != 0u) return SWEET_MG_FB_MSAA;
        for (unsigned slot = 0u; slot < 2u; ++slot) {
            if ((msaa->resolve_mask & (1u << slot)) == 0u) continue;
            if (msaa->resolve_targets[slot].handle == 0u ||
                !sweet_metal_rt_color_target_format_supported(msaa->resolve_targets[slot].format))
                return SWEET_MG_FB_FMT;
        }
    }
    return sweet_metal_rt_render_draw_ds_check_reason(
        pass, depth, stencil, draw, indexed, inline_bytes, inline_bytes_count,
        textures, texture_count, samplers, sampler_count);
}

static inline int sweet_metal_rt_render_draw_msaa(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters,
    SweetMetalGalliumRenderPipeline *gallium_pipe,
    SweetMetalRtGlesRenderFn gles_fn, void *gles_ud,
    const SweetRenderPass *pass, const SweetRenderDepthPass *depth,
    const SweetRenderStencilPass *stencil, const SweetMetalMsaaResolve *msaa,
    const SweetRenderDraw *draw, const SweetRenderIndexedDraw *indexed,
    const SweetShaderBufferBinding *buffers, uint32_t buffer_count,
    const SweetMetalInlineBytes *inline_bytes, uint32_t inline_bytes_count,
    const SweetShaderTextureBinding *textures, uint32_t texture_count,
    const SweetShaderSamplerBinding *samplers, uint32_t sampler_count,
    uint32_t *sequence)
{
    if (gallium_pipe && ops && ops->gallium_draw_render_msaa) {
        if (sweet_metal_rt_render_draw_msaa_check_reason(
                pass, depth, stencil, msaa, draw, indexed, inline_bytes, inline_bytes_count,
                textures, texture_count, samplers, sampler_count) == SWEET_MG_FB_NONE &&
            buffer_count <= 16u) {
            SweetShaderBufferBinding norm[16];
            if (buffer_count > 0u && buffers) {
                sweet_metal_rt_normalize_gallium_buffers(buffers, buffer_count, norm);
            }
            int rc = ops->gallium_draw_render_msaa(
                gallium_pipe, pass, depth, stencil, msaa, draw, indexed,
                (buffer_count > 0u && buffers) ? norm : NULL, buffer_count,
                inline_bytes, inline_bytes_count,
                textures, texture_count, samplers, sampler_count, sequence);
            if (rc == SWEET_MG_OK) {
                if (counters) SWEET_RT_ATOMIC_INC(counters->render_gallium_hits);
                return 0;
            }
            if (counters) SWEET_RT_ATOMIC_INC(counters->render_fallbacks);
        } else {
            if (counters) SWEET_RT_ATOMIC_INC(counters->render_dynamic_fallbacks);
        }
    }
    if (!gles_fn) return SWEET_MG_ERR_GALLIUM;
    if (counters) SWEET_RT_ATOMIC_INC(counters->render_gles_hits);
    return gles_fn(gles_ud, pass, draw, buffers, buffer_count, textures, texture_count,
                   samplers, sampler_count, sequence);
}

static inline int sweet_metal_rt_render_draw_ex(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters,
    SweetMetalGalliumRenderPipeline *gallium_pipe,
    SweetMetalRtGlesRenderFn gles_fn, void *gles_ud,
    const SweetRenderPass *pass, const SweetRenderDepthPass *depth,
    const SweetRenderDraw *draw, const SweetRenderIndexedDraw *indexed,
    const SweetShaderBufferBinding *buffers, uint32_t buffer_count,
    const SweetMetalInlineBytes *inline_bytes, uint32_t inline_bytes_count,
    const SweetShaderTextureBinding *textures, uint32_t texture_count,
    const SweetShaderSamplerBinding *samplers, uint32_t sampler_count,
    uint32_t *sequence)
{
    if (gallium_pipe && ops && ops->gallium_draw_render_ex) {
        if (sweet_metal_rt_render_draw_ex_eligible(
                pass, depth, draw, indexed, inline_bytes, inline_bytes_count,
                textures, texture_count, samplers, sampler_count) &&
            buffer_count <= 16u) {
            SweetShaderBufferBinding norm[16];
            if (buffer_count > 0u && buffers) {
                sweet_metal_rt_normalize_gallium_buffers(buffers, buffer_count, norm);
            }
            int rc = ops->gallium_draw_render_ex(
                gallium_pipe, pass, depth, draw, indexed,
                (buffer_count > 0u && buffers) ? norm : NULL, buffer_count,
                inline_bytes, inline_bytes_count,
                textures, texture_count, samplers, sampler_count, sequence);
            if (rc == SWEET_MG_OK) {
                if (counters) SWEET_RT_ATOMIC_INC(counters->render_gallium_hits);
                return 0;
            }
            if (counters) SWEET_RT_ATOMIC_INC(counters->render_fallbacks);
        } else {
            if (counters) SWEET_RT_ATOMIC_INC(counters->render_dynamic_fallbacks);
        }
    }
    if (!gles_fn) return SWEET_MG_ERR_GALLIUM;
    if (counters) SWEET_RT_ATOMIC_INC(counters->render_gles_hits);
    return gles_fn(gles_ud, pass, draw, buffers, buffer_count, textures, texture_count,
                   samplers, sampler_count, sequence);
}

static inline int sweet_metal_rt_render_draw(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters,
    SweetMetalGalliumRenderPipeline *gallium_pipe,
    SweetMetalRtGlesRenderFn gles_fn, void *gles_ud,
    const SweetRenderPass *pass, const SweetRenderDraw *draw,
    const SweetShaderBufferBinding *buffers, uint32_t buffer_count,
    const SweetShaderTextureBinding *textures, uint32_t texture_count,
    const SweetShaderSamplerBinding *samplers, uint32_t sampler_count,
    uint32_t *sequence)
{
    return sweet_metal_rt_render_draw_depth(
        ops, counters, gallium_pipe, gles_fn, gles_ud,
        pass, NULL, draw, buffers, buffer_count,
        textures, texture_count, samplers, sampler_count, sequence);
}

/* M7-r2: Native Gallium MTLBlitCommandEncoder eligibility & dispatch helpers. */
static inline bool sweet_metal_rt_blit_2d_format_supported(uint32_t mtl_format)
{
    switch (mtl_format) {
    case 10u:  /* MTLPixelFormatR8Unorm */
    case 12u:  /* MTLPixelFormatR8Snorm */
    case 20u:  /* MTLPixelFormatR16Unorm */
    case 25u:  /* MTLPixelFormatR16Float */
    case 30u:  /* MTLPixelFormatRG8Unorm */
    case 53u:  /* MTLPixelFormatR32Uint */
    case 55u:  /* MTLPixelFormatR32Float */
    case 60u:  /* MTLPixelFormatRG16Unorm */
    case 65u:  /* MTLPixelFormatRG16Float */
    case 70u:  /* MTLPixelFormatRGBA8Unorm */
    case 71u:  /* MTLPixelFormatRGBA8Unorm_sRGB */
    case 72u:  /* MTLPixelFormatRGBA8Snorm */
    case 73u:  /* MTLPixelFormatRGBA8Uint */
    case 80u:  /* MTLPixelFormatBGRA8Unorm */
    case 81u:  /* MTLPixelFormatBGRA8Unorm_sRGB */
    case 90u:  /* MTLPixelFormatRGB10A2Unorm */
    case 103u: /* MTLPixelFormatRG32Uint */
    case 110u: /* MTLPixelFormatRGBA16Unorm */
    case 115u: /* MTLPixelFormatRGBA16Float */
    case 125u: /* MTLPixelFormatRGBA32Float */
        return true;
    default:
        return false;
    }
}

static inline bool sweet_metal_rt_blit_copy_texture_eligible(const SweetMetalBlitCopyTexture *copy)
{
    if (!copy || copy->width == 0u || copy->height == 0u || copy->depth == 0u)
        return false;
    if (copy->source.handle == 0u || copy->destination.handle == 0u)
        return false;
    const bool is_3d =
        (sweet_mg_tex_subresource_type(copy->source.reserved) == SWEET_MG_TEX_TYPE_3D ||
         sweet_mg_tex_subresource_type(copy->destination.reserved) == SWEET_MG_TEX_TYPE_3D);
    if (!is_3d) {
        if (copy->depth != 1u || copy->source_z != 0u || copy->destination_z != 0u)
            return false;
    }
    if (copy->source.format != copy->destination.format ||
        !sweet_metal_rt_blit_2d_format_supported(copy->source.format))
        return false;
    return true;
}

static inline int sweet_metal_rt_blit_copy_texture(const SweetMetalRuntimeOps *ops,
                                                   const SweetMetalBlitCopyTexture *copy,
                                                   uint32_t *sequence)
{
    if (!ops || !ops->gallium_blit_copy_texture || !copy)
        return SWEET_MG_FALLBACK_GLES;
    if (!sweet_metal_rt_blit_copy_texture_eligible(copy))
        return SWEET_MG_FALLBACK_GLES;
    return ops->gallium_blit_copy_texture(copy, sequence);
}

static inline int sweet_metal_rt_blit_fill_buffer(const SweetMetalRuntimeOps *ops,
                                                  const SweetShaderBufferBinding *destination,
                                                  uint64_t offset,
                                                  uint64_t size,
                                                  uint8_t value,
                                                  uint32_t *sequence)
{
    if (!ops || !ops->gallium_blit_fill_buffer || !destination || size == 0u)
        return SWEET_MG_FALLBACK_GLES;
    if (offset > destination->bytes || size > destination->bytes - offset)
        return SWEET_MG_ERR_INVALID_ARG;
    if (offset > UINT32_MAX || size > UINT32_MAX || (offset + size) > UINT32_MAX)
        return SWEET_MG_FALLBACK_GLES;
    return ops->gallium_blit_fill_buffer(destination, offset, size, value, sequence);
}

/* M13-r1: Native Gallium Buffer <-> Buffer blit eligibility & dispatch helpers. */
static inline bool sweet_metal_rt_blit_copy_buffer_eligible(const SweetMetalBlitCopyBuffer *copy)
{
    if (!copy || copy->source.handle == 0u || copy->destination.handle == 0u || copy->size == 0u)
        return false;
    if (copy->source_offset > copy->source.bytes || copy->size > copy->source.bytes - copy->source_offset)
        return false;
    if (copy->destination_offset > copy->destination.bytes || copy->size > copy->destination.bytes - copy->destination_offset)
        return false;
    if (copy->source_offset > UINT32_MAX || copy->destination_offset > UINT32_MAX ||
        copy->size > UINT32_MAX ||
        (copy->source_offset + copy->size) > UINT32_MAX ||
        (copy->destination_offset + copy->size) > UINT32_MAX)
        return false;
    return true;
}

static inline int sweet_metal_rt_blit_copy_buffer(const SweetMetalRuntimeOps *ops,
                                                  const SweetMetalBlitCopyBuffer *copy,
                                                  uint32_t *sequence)
{
    if (!ops || !ops->gallium_blit_copy_buffer || !copy)
        return SWEET_MG_FALLBACK_GLES;
    if (copy->source.handle == 0u || copy->destination.handle == 0u || copy->size == 0u)
        return SWEET_MG_ERR_INVALID_ARG;
    if (copy->source_offset > copy->source.bytes || copy->size > copy->source.bytes - copy->source_offset ||
        copy->destination_offset > copy->destination.bytes || copy->size > copy->destination.bytes - copy->destination_offset)
        return SWEET_MG_ERR_INVALID_ARG;
    if (!sweet_metal_rt_blit_copy_buffer_eligible(copy))
        return SWEET_MG_FALLBACK_GLES;
    return ops->gallium_blit_copy_buffer(copy, sequence);
}

/* M13-r1: Render-to-MipLevel / Render-to-ArraySlice & MSAA Resolve-to-Slice/Level descriptor.
 * Zero-initialized fields default to level=0, slice=0, resolve_level=0, resolve_slice=0
 * for 100% backward compatibility with legacy callers. */
typedef struct SweetMetalRenderPassColorAttachmentDesc {
    uint32_t level;
    uint32_t slice;
    uint32_t resolve_level;
    uint32_t resolve_slice;
} SweetMetalRenderPassColorAttachmentDesc;

typedef struct SweetMetalRenderPassDepthAttachmentDesc {
    uint32_t level;
    uint32_t slice;
} SweetMetalRenderPassDepthAttachmentDesc;

typedef struct SweetMetalRenderPassDescriptor {
    SweetMetalRenderPassColorAttachmentDesc color_attachments[8];
    SweetMetalRenderPassDepthAttachmentDesc depth_attachment;
} SweetMetalRenderPassDescriptor;

static inline void sweet_metal_rt_apply_render_pass_descriptor(
    const SweetMetalRenderPassDescriptor *desc,
    SweetRenderPass *pass,
    SweetRenderDepthPass *depth,
    SweetRenderStencilPass *stencil,
    SweetMetalMsaaResolve *msaa)
{
    if (!desc) return;
    if (pass) {
        const uint32_t mask = sweet_render_pass_mask(pass);
        if (mask & 1u) {
            const uint32_t ty0 = sweet_mg_tex_subresource_type(pass->target.reserved);
            pass->target.reserved = sweet_mg_pack_tex_subresource(
                ty0, desc->color_attachments[0].slice, desc->color_attachments[0].level);
        }
        for (uint32_t i = 1u; i < 8u; ++i) {
            if (mask & (1u << i)) {
                const uint32_t tyi = sweet_mg_tex_subresource_type(pass->colors[i - 1u].target.reserved);
                pass->colors[i - 1u].target.reserved = sweet_mg_pack_tex_subresource(
                    tyi, desc->color_attachments[i].slice, desc->color_attachments[i].level);
            }
        }
    }
    if (msaa) {
        for (uint32_t i = 0u; i < 2u; ++i) {
            if ((msaa->resolve_mask & (1u << i)) != 0u) {
                const uint32_t rty = sweet_mg_tex_subresource_type(msaa->resolve_targets[i].reserved);
                msaa->resolve_targets[i].reserved = sweet_mg_pack_tex_subresource(
                    rty, desc->color_attachments[i].resolve_slice, desc->color_attachments[i].resolve_level);
            }
        }
    }
    if (depth) {
        const uint32_t dty = sweet_mg_tex_subresource_type(depth->target.reserved);
        depth->target.reserved = sweet_mg_pack_tex_subresource(
            dty, desc->depth_attachment.slice, desc->depth_attachment.level);
    }
    if (stencil) {
        const uint32_t sty = sweet_mg_tex_subresource_type(stencil->target.reserved);
        stencil->target.reserved = sweet_mg_pack_tex_subresource(
            sty, desc->depth_attachment.slice, desc->depth_attachment.level);
    }
}

/* M8-r1: Native Gallium Buffer <-> 2D Texture blit eligibility & dispatch helpers. */
static inline uint32_t sweet_metal_rt_blit_buf_tex_bpp(uint32_t mtl_format)
{
    switch (mtl_format) {
    case 10u:  return 1u;  /* MTLPixelFormatR8Unorm */
    case 12u:  return 1u;  /* MTLPixelFormatR8Snorm */
    case 20u:  return 2u;  /* MTLPixelFormatR16Unorm */
    case 25u:  return 2u;  /* MTLPixelFormatR16Float */
    case 53u:              /* MTLPixelFormatR32Uint */
    case 55u:              /* MTLPixelFormatR32Float */
    case 60u:              /* MTLPixelFormatRG16Unorm */
    case 65u:  return 4u;  /* MTLPixelFormatRG16Float */
    case 70u:              /* MTLPixelFormatRGBA8Unorm */
    case 71u:              /* MTLPixelFormatRGBA8Unorm_sRGB */
    case 72u:              /* MTLPixelFormatRGBA8Snorm */
    case 73u:              /* MTLPixelFormatRGBA8Uint */
    case 80u:              /* MTLPixelFormatBGRA8Unorm */
    case 81u:              /* MTLPixelFormatBGRA8Unorm_sRGB */
    case 90u:  return 4u;  /* MTLPixelFormatRGB10A2Unorm */
    case 103u:             /* MTLPixelFormatRG32Uint */
    case 110u:             /* MTLPixelFormatRGBA16Unorm */
    case 115u: return 8u;  /* MTLPixelFormatRGBA16Float */
    case 125u: return 16u; /* MTLPixelFormatRGBA32Float */
    default:   return 0u;
    }
}

static inline bool sweet_metal_rt_blit_format_block_info(uint32_t mtl_format,
                                                         uint32_t *out_bw,
                                                         uint32_t *out_bh,
                                                         uint32_t *out_bbytes)
{
    switch (mtl_format) {
    case 178u: *out_bw = 4u; *out_bh = 4u; *out_bbytes = 16u; return true; /* EAC_RGBA8 */
    case 180u: *out_bw = 4u; *out_bh = 4u; *out_bbytes = 8u;  return true; /* ETC2_RGB8 */
    case 186u: *out_bw = 4u; *out_bh = 4u; *out_bbytes = 16u; return true; /* ASTC_4x4_sRGB */
    case 204u: *out_bw = 4u; *out_bh = 4u; *out_bbytes = 16u; return true; /* ASTC_4x4_LDR */
    case 214u: *out_bw = 8u; *out_bh = 8u; *out_bbytes = 16u; return true; /* ASTC_8x8_LDR */
    default: {
        uint32_t bpp = sweet_metal_rt_blit_buf_tex_bpp(mtl_format);
        if (bpp == 0u) return false;
        *out_bw = 1u; *out_bh = 1u; *out_bbytes = bpp; return true;
    }
    }
}

static inline bool sweet_metal_rt_blit_buffer_texture_eligible(const SweetMetalBlitBufferTexture *copy)
{
    if (!copy || copy->buffer.handle == 0u || copy->texture.handle == 0u ||
        copy->width == 0u || copy->height == 0u || copy->depth == 0u)
        return false;
    const bool is_3d = (sweet_mg_tex_subresource_type(copy->texture.reserved) == SWEET_MG_TEX_TYPE_3D);
    if (!is_3d && (copy->depth != 1u || copy->texture_z != 0u))
        return false;
    uint32_t bw = 1u, bh = 1u, bbytes = 0u;
    if (!sweet_metal_rt_blit_format_block_info(copy->texture.format, &bw, &bh, &bbytes) || bbytes == 0u)
        return false;
    if ((bw > 1u && (copy->texture_x % bw) != 0u) ||
        (bh > 1u && (copy->texture_y % bh) != 0u))
        return false;
    uint64_t nblocksx = ((uint64_t)copy->width + (uint64_t)bw - 1u) / (uint64_t)bw;
    uint64_t nblocksy = ((uint64_t)copy->height + (uint64_t)bh - 1u) / (uint64_t)bh;
    uint64_t row_bytes = nblocksx * (uint64_t)bbytes;
    if ((uint64_t)copy->bytes_per_row < row_bytes) return false;
    if (nblocksy > 1u &&
        (uint64_t)copy->bytes_per_row > (UINT64_MAX - row_bytes) / (nblocksy - 1u))
        return false;
    uint64_t slice_span = (nblocksy > 1u ? (nblocksy - 1u) * (uint64_t)copy->bytes_per_row : 0u) + row_bytes;
    if (copy->bytes_per_image != 0u && (uint64_t)copy->bytes_per_image < slice_span) return false;
    uint64_t eff_bpi = copy->bytes_per_image
                           ? (uint64_t)copy->bytes_per_image
                           : (nblocksy * (uint64_t)copy->bytes_per_row);
    if (copy->depth > 1u &&
        (eff_bpi < slice_span ||
         eff_bpi > (UINT64_MAX - slice_span) / (uint64_t)(copy->depth - 1u)))
        return false;
    uint64_t span = (copy->depth > 1u) ? ((uint64_t)(copy->depth - 1u) * eff_bpi + slice_span) : slice_span;
    if (copy->buffer_offset > copy->buffer.bytes || span > copy->buffer.bytes - copy->buffer_offset)
        return false;
    if (copy->buffer_offset > UINT32_MAX || span > UINT32_MAX ||
        copy->buffer_offset + span > UINT32_MAX)
        return false;
    return true;
}

static inline int sweet_metal_rt_blit_copy_buffer_to_texture(const SweetMetalRuntimeOps *ops,
                                                             const SweetMetalBlitBufferTexture *copy,
                                                             uint32_t *sequence)
{
    if (!ops || !ops->gallium_blit_copy_buffer_to_texture || !copy)
        return SWEET_MG_FALLBACK_GLES;
    if (!sweet_metal_rt_blit_buffer_texture_eligible(copy))
        return SWEET_MG_FALLBACK_GLES;
    return ops->gallium_blit_copy_buffer_to_texture(copy, sequence);
}

static inline int sweet_metal_rt_blit_copy_texture_to_buffer(const SweetMetalRuntimeOps *ops,
                                                             const SweetMetalBlitBufferTexture *copy,
                                                             uint32_t *sequence)
{
    if (!ops || !ops->gallium_blit_copy_texture_to_buffer || !copy)
        return SWEET_MG_FALLBACK_GLES;
    uint32_t bw = 1u, bh = 1u, bbytes = 0u;
    if (!sweet_metal_rt_blit_format_block_info(copy->texture.format, &bw, &bh, &bbytes) ||
        bw > 1u || bh > 1u)
        return SWEET_MG_FALLBACK_GLES;
    if (!sweet_metal_rt_blit_buffer_texture_eligible(copy))
        return SWEET_MG_FALLBACK_GLES;
    return ops->gallium_blit_copy_texture_to_buffer(copy, sequence);
}

static inline bool sweet_metal_rt_blit_generate_mipmaps_eligible(const SweetShaderTextureBinding *texture)
{
    if (!texture || texture->handle == 0u) return false;
    if (texture->width == 0u || texture->height == 0u) return false;
    if (!sweet_metal_rt_blit_2d_format_supported(texture->format)) return false;
    return true;
}

static inline int sweet_metal_rt_blit_generate_mipmaps(const SweetMetalRuntimeOps *ops,
                                                       const SweetShaderTextureBinding *texture,
                                                       uint32_t *sequence)
{
    if (!ops || !ops->gallium_blit_generate_mipmaps || !texture)
        return SWEET_MG_FALLBACK_GLES;
    if (!sweet_metal_rt_blit_generate_mipmaps_eligible(texture))
        return SWEET_MG_FALLBACK_GLES;
    return ops->gallium_blit_generate_mipmaps(texture, sequence);
}

/* M10-r1: Native Compute Threadgroup Shared Memory binding (setThreadgroupMemoryLength:atIndex:). */
static inline int sweet_metal_rt_compute_set_threadgroup_memory_length(
    const SweetMetalRuntimeOps *ops,
    SweetMetalGalliumComputePipeline *pipeline,
    uint32_t length,
    uint32_t index)
{
    if (!ops || !ops->gallium_set_threadgroup_memory_length || !pipeline)
        return SWEET_MG_FALLBACK_GLES;
    return ops->gallium_set_threadgroup_memory_length(pipeline, length, index);
}

/* M10-r2: Native Indirect Compute Dispatch (12B MTLDispatchThreadgroupsIndirectArguments). */
static inline bool sweet_metal_rt_compute_dispatch_indirect_eligible(
    const SweetShaderBufferBinding *indirect_buffer,
    uint64_t indirect_buffer_offset)
{
    if (!indirect_buffer || indirect_buffer->handle == 0u) return false;
    if ((indirect_buffer_offset & 3u) != 0u || indirect_buffer_offset > UINT32_MAX) return false;
    if (indirect_buffer->bytes > 0u &&
        (indirect_buffer_offset > indirect_buffer->bytes ||
         12u > indirect_buffer->bytes - indirect_buffer_offset))
        return false;
    return true;
}

static inline int sweet_metal_rt_compute_dispatch_indirect(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters,
    SweetMetalGalliumComputePipeline *gallium_pipe,
    const SweetShaderBufferBinding *bindings, uint32_t count,
    const SweetShaderBufferBinding *indirect_buffer,
    uint64_t indirect_buffer_offset,
    uint32_t *sequence)
{
    if (!sweet_metal_rt_compute_dispatch_indirect_eligible(indirect_buffer, indirect_buffer_offset))
        return SWEET_MG_ERR_INVALID_ARG;
    if (gallium_pipe && ops && ops->gallium_dispatch_compute_indirect) {
        int rc = ops->gallium_dispatch_compute_indirect(
            gallium_pipe, bindings, count, indirect_buffer, indirect_buffer_offset, sequence);
        if (rc == SWEET_MG_OK) {
            if (counters) SWEET_RT_ATOMIC_INC(counters->compute_gallium_hits);
            return 0;
        }
        if (rc == SWEET_MG_ERR_INVALID_ARG) return rc;
        if (counters) SWEET_RT_ATOMIC_INC(counters->compute_fallbacks);
        return rc;
    }
    return SWEET_MG_FALLBACK_GLES;
}

/* M10-r2: Native Indirect Render Draw (non-indexed 16B & indexed 20B indirect args). */
static inline SweetMetalFallbackReason sweet_metal_rt_render_draw_indirect_check_reason(
    const SweetRenderPass *pass,
    const SweetRenderDepthPass *depth,
    const SweetRenderStencilPass *stencil,
    const SweetMetalMsaaResolve *msaa,
    const SweetRenderDraw *draw,
    const SweetRenderIndirectDraw *indirect,
    const SweetMetalInlineBytes *inline_bytes,
    uint32_t inline_bytes_count,
    const SweetShaderTextureBinding *textures,
    uint32_t texture_count,
    const SweetShaderSamplerBinding *samplers,
    uint32_t sampler_count)
{
    if (!indirect || indirect->indirect_buffer.handle == 0u) return SWEET_MG_FB_OTHER;
    if ((indirect->indirect_buffer_offset & 3u) != 0u || indirect->indirect_buffer_offset > UINT32_MAX)
        return SWEET_MG_FB_OTHER;
    const bool is_indexed = (indirect->index_buffer_handle != 0u);
    const uint64_t req_bytes = is_indexed ? 20u : 16u;
    if (indirect->indirect_buffer.bytes > 0u &&
        (indirect->indirect_buffer_offset > indirect->indirect_buffer.bytes ||
         req_bytes > indirect->indirect_buffer.bytes - indirect->indirect_buffer_offset))
        return SWEET_MG_FB_OTHER;
    if (is_indexed) {
        if (indirect->index_type > 1u || indirect->index_buffer_offset > UINT32_MAX)
            return SWEET_MG_FB_OTHER;
        uint64_t idx_sz = (indirect->index_type == 0u) ? 2u : 4u;
        if ((indirect->index_buffer_offset % idx_sz) != 0u) return SWEET_MG_FB_OTHER;
    }
    SweetRenderDraw tmp_draw;
    memset(&tmp_draw, 0, sizeof(tmp_draw));
    if (draw) tmp_draw = *draw;
    if (tmp_draw.instances == 0u) tmp_draw.instances = 1u;
    return sweet_metal_rt_render_draw_msaa_check_reason(
        pass, depth, stencil, msaa, draw ? &tmp_draw : NULL, NULL,
        inline_bytes, inline_bytes_count, textures, texture_count, samplers, sampler_count);
}

static inline int sweet_metal_rt_render_draw_indirect(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters,
    SweetMetalGalliumRenderPipeline *gallium_pipe,
    const SweetRenderPass *pass, const SweetRenderDepthPass *depth,
    const SweetRenderStencilPass *stencil, const SweetMetalMsaaResolve *msaa,
    const SweetRenderDraw *draw, const SweetRenderIndirectDraw *indirect,
    const SweetShaderBufferBinding *buffers, uint32_t buffer_count,
    const SweetMetalInlineBytes *inline_bytes, uint32_t inline_bytes_count,
    const SweetShaderTextureBinding *textures, uint32_t texture_count,
    const SweetShaderSamplerBinding *samplers, uint32_t sampler_count,
    uint32_t *sequence)
{
    if (!indirect || !draw) return SWEET_MG_ERR_INVALID_ARG;
    if (gallium_pipe && ops && ops->gallium_draw_render_indirect && buffer_count <= 16u) {
        SweetShaderBufferBinding norm[16];
        if (buffer_count > 0u && buffers) {
            sweet_metal_rt_normalize_gallium_buffers(buffers, buffer_count, norm);
        }
        int rc = ops->gallium_draw_render_indirect(
            gallium_pipe, pass, depth, stencil, msaa, draw, indirect,
            (buffer_count > 0u && buffers) ? norm : NULL, buffer_count,
            inline_bytes, inline_bytes_count,
            textures, texture_count, samplers, sampler_count, sequence);
        if (rc == SWEET_MG_OK) {
            if (counters) SWEET_RT_ATOMIC_INC(counters->render_gallium_hits);
            return 0;
        }
        if (rc == SWEET_MG_ERR_INVALID_ARG) return rc;
        if (counters) SWEET_RT_ATOMIC_INC(counters->render_fallbacks);
        return rc;
    }
    return SWEET_MG_FALLBACK_GLES;
}

/* M12-r1: Native Multi-Viewport / Multi-Scissor render draw (setViewports:count: / setScissorRects:count:). */
static inline int sweet_metal_rt_render_draw_multi_vp(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters,
    SweetMetalGalliumRenderPipeline *gallium_pipe,
    const SweetRenderPass *pass, const SweetRenderDepthPass *depth,
    const SweetRenderStencilPass *stencil, const SweetMetalMsaaResolve *msaa,
    const SweetMetalDepthBiasClip *depth_bias_clip,
    const SweetMetalVisibilityResult *visibility,
    const SweetMetalViewportScissorArray *vp_scissor,
    const SweetRenderDraw *draw, const SweetRenderIndexedDraw *indexed,
    const SweetShaderBufferBinding *buffers, uint32_t buffer_count,
    const SweetMetalInlineBytes *inline_bytes, uint32_t inline_bytes_count,
    const SweetShaderTextureBinding *textures, uint32_t texture_count,
    const SweetShaderSamplerBinding *samplers, uint32_t sampler_count,
    uint32_t *sequence)
{
    if (!draw) return SWEET_MG_ERR_INVALID_ARG;
    if (gallium_pipe && ops && ops->gallium_draw_render_multi_vp && buffer_count <= 16u) {
        SweetShaderBufferBinding norm[16];
        if (buffer_count > 0u && buffers) {
            sweet_metal_rt_normalize_gallium_buffers(buffers, buffer_count, norm);
        }
        int rc = ops->gallium_draw_render_multi_vp(
            gallium_pipe, pass, depth, stencil, msaa, depth_bias_clip, visibility, vp_scissor, draw, indexed,
            (buffer_count > 0u && buffers) ? norm : NULL, buffer_count,
            inline_bytes, inline_bytes_count,
            textures, texture_count, samplers, sampler_count, sequence);
        if (rc == SWEET_MG_OK) {
            if (counters) SWEET_RT_ATOMIC_INC(counters->render_gallium_hits);
            return 0;
        }
        if (rc == SWEET_MG_ERR_INVALID_ARG) return rc;
        if (counters) SWEET_RT_ATOMIC_INC(counters->render_fallbacks);
        return rc;
    }
    return SWEET_MG_FALLBACK_GLES;
}

/* M11-r1: Native Shadow Depth Bias & Depth Clip Mode render draw. */
static inline int sweet_metal_rt_render_draw_depth_bias(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters,
    SweetMetalGalliumRenderPipeline *gallium_pipe,
    const SweetRenderPass *pass, const SweetRenderDepthPass *depth,
    const SweetRenderStencilPass *stencil, const SweetMetalMsaaResolve *msaa,
    const SweetMetalDepthBiasClip *depth_bias_clip,
    const SweetRenderDraw *draw, const SweetRenderIndexedDraw *indexed,
    const SweetShaderBufferBinding *buffers, uint32_t buffer_count,
    const SweetMetalInlineBytes *inline_bytes, uint32_t inline_bytes_count,
    const SweetShaderTextureBinding *textures, uint32_t texture_count,
    const SweetShaderSamplerBinding *samplers, uint32_t sampler_count,
    uint32_t *sequence)
{
    if (!draw) return SWEET_MG_ERR_INVALID_ARG;
    if (gallium_pipe && ops && ops->gallium_draw_render_depth_bias && buffer_count <= 16u) {
        SweetShaderBufferBinding norm[16];
        if (buffer_count > 0u && buffers) {
            sweet_metal_rt_normalize_gallium_buffers(buffers, buffer_count, norm);
        }
        int rc = ops->gallium_draw_render_depth_bias(
            gallium_pipe, pass, depth, stencil, msaa, depth_bias_clip, draw, indexed,
            (buffer_count > 0u && buffers) ? norm : NULL, buffer_count,
            inline_bytes, inline_bytes_count,
            textures, texture_count, samplers, sampler_count, sequence);
        if (rc == SWEET_MG_OK) {
            if (counters) SWEET_RT_ATOMIC_INC(counters->render_gallium_hits);
            return 0;
        }
        if (rc == SWEET_MG_ERR_INVALID_ARG) return rc;
        if (counters) SWEET_RT_ATOMIC_INC(counters->render_fallbacks);
        return rc;
    }
    return SWEET_MG_FALLBACK_GLES;
}

/* M11-r2: Native Occlusion Queries (setVisibilityResultMode:offset:). */
static inline int sweet_metal_rt_render_draw_visibility(
    const SweetMetalRuntimeOps *ops, SweetMetalRuntimeCounters *counters,
    SweetMetalGalliumRenderPipeline *gallium_pipe,
    const SweetRenderPass *pass, const SweetRenderDepthPass *depth,
    const SweetRenderStencilPass *stencil, const SweetMetalMsaaResolve *msaa,
    const SweetMetalDepthBiasClip *depth_bias_clip,
    const SweetMetalVisibilityResult *visibility,
    const SweetRenderDraw *draw, const SweetRenderIndexedDraw *indexed,
    const SweetShaderBufferBinding *buffers, uint32_t buffer_count,
    const SweetMetalInlineBytes *inline_bytes, uint32_t inline_bytes_count,
    const SweetShaderTextureBinding *textures, uint32_t texture_count,
    const SweetShaderSamplerBinding *samplers, uint32_t sampler_count,
    uint32_t *sequence)
{
    if (!draw) return SWEET_MG_ERR_INVALID_ARG;
    if (gallium_pipe && ops && ops->gallium_draw_render_visibility && buffer_count <= 16u) {
        SweetShaderBufferBinding norm[16];
        if (buffer_count > 0u && buffers) {
            sweet_metal_rt_normalize_gallium_buffers(buffers, buffer_count, norm);
        }
        int rc = ops->gallium_draw_render_visibility(
            gallium_pipe, pass, depth, stencil, msaa, depth_bias_clip, visibility, draw, indexed,
            (buffer_count > 0u && buffers) ? norm : NULL, buffer_count,
            inline_bytes, inline_bytes_count,
            textures, texture_count, samplers, sampler_count, sequence);
        if (rc == SWEET_MG_OK) {
            if (counters) SWEET_RT_ATOMIC_INC(counters->render_gallium_hits);
            return 0;
        }
        if (rc == SWEET_MG_ERR_INVALID_ARG) return rc;
        if (counters) SWEET_RT_ATOMIC_INC(counters->render_fallbacks);
        return rc;
    }
    return SWEET_MG_FALLBACK_GLES;
}

static inline int sweet_metal_rt_get_pipeline_cache_stats(
    const SweetMetalRuntimeOps *ops, SweetMetalGalliumPipelineCacheStats *out_stats)
{
    if (!ops || !ops->gallium_get_pipeline_cache_stats) return SWEET_MG_ERR_NOT_INITIALIZED;
    return ops->gallium_get_pipeline_cache_stats(out_stats);
}

/* M11-r1: Native GPU memory barriers & MTLFence pass synchronization (zero CPU stall). */
static inline int sweet_metal_rt_memory_barrier(const SweetMetalRuntimeOps *ops,
                                                uint32_t scope_mask,
                                                uint32_t *sequence)
{
    if (!ops || !ops->gallium_memory_barrier) return SWEET_MG_FALLBACK_GLES;
    return ops->gallium_memory_barrier(scope_mask, sequence);
}

static inline int sweet_metal_rt_texture_barrier(const SweetMetalRuntimeOps *ops,
                                                 uint32_t flags,
                                                 uint32_t *sequence)
{
    if (!ops || !ops->gallium_texture_barrier) return SWEET_MG_FALLBACK_GLES;
    return ops->gallium_texture_barrier(flags, sequence);
}

static inline int sweet_metal_rt_fence_signal(const SweetMetalRuntimeOps *ops,
                                              uint32_t fence_id,
                                              uint32_t scope_mask,
                                              uint32_t *sequence)
{
    if (!ops || !ops->gallium_fence_signal) return SWEET_MG_FALLBACK_GLES;
    return ops->gallium_fence_signal(fence_id, scope_mask, sequence);
}

static inline int sweet_metal_rt_fence_wait(const SweetMetalRuntimeOps *ops,
                                            uint32_t fence_id,
                                            uint32_t scope_mask,
                                            uint32_t *sequence)
{
    if (!ops || !ops->gallium_fence_wait) return SWEET_MG_FALLBACK_GLES;
    return ops->gallium_fence_wait(fence_id, scope_mask, sequence);
}

static inline size_t sweet_metal_rt_format_stats_line(const char *mode,
                                                      const SweetMetalRuntimeStats *s,
                                                      char *buf,
                                                      size_t buf_bytes)
{
    if (!s || !buf || buf_bytes == 0u) return 0u;
    int n = snprintf(buf, buf_bytes,
                     "SWEET METAL M6 RT mode=%s cg=%llu ce=%llu cfb=%llu rg=%llu re=%llu rfb=%llu rdfb=%llu",
                     mode ? mode : "?",
                     (unsigned long long)s->compute_gallium_hits,
                     (unsigned long long)s->compute_gles_hits,
                     (unsigned long long)s->compute_fallbacks,
                     (unsigned long long)s->render_gallium_hits,
                     (unsigned long long)s->render_gles_hits,
                     (unsigned long long)s->render_fallbacks,
                     (unsigned long long)s->render_dynamic_fallbacks);
    if (n < 0) {
        buf[0] = '\0';
        return 0u;
    }
    return ((size_t)n >= buf_bytes) ? (buf_bytes - 1u) : (size_t)n;
}

/* M15-r1: Runtime MTLFunctionConstantValues -> SweetMetalFuncConst bridge helpers.
 * Supports bool/i8/u8/i16/u16/i32/u32/f16/f32 scalars and 2/3/4-component vectors
 * (Apple MTLDataType ABI enum values) with in-place index overwrite and bounds safety. */
typedef struct SweetMetalFuncConstBag {
    uint32_t count;
    SweetMetalFuncConst items[SWEET_MG_FC_MAX_COUNT];
} SweetMetalFuncConstBag;

static inline void sweet_metal_rt_fc_bag_init(SweetMetalFuncConstBag *bag)
{
    if (!bag) return;
    memset(bag, 0, sizeof(*bag));
}

static inline bool sweet_metal_rt_fc_bag_set_typed(SweetMetalFuncConstBag *bag,
                                                   uint32_t index,
                                                   uint32_t base_type,
                                                   uint32_t comps,
                                                   const void *value_ptr,
                                                   uint32_t byte_size)
{
    if (!bag || !value_ptr || comps < 1u || comps > 4u || byte_size == 0u || byte_size > 32u) {
        return false;
    }
    uint32_t slot = bag->count;
    for (uint32_t i = 0u; i < bag->count; ++i) {
        if (bag->items[i].index == index) {
            slot = i;
            break;
        }
    }
    if (slot >= SWEET_MG_FC_MAX_COUNT) {
        return false;
    }
    SweetMetalFuncConst *dst = &bag->items[slot];
    memset(dst, 0, sizeof(*dst));
    dst->index = index;
    dst->type = SWEET_MG_FC_MAKE_TYPE(base_type, comps);
    dst->size = byte_size;
    memcpy(dst->data, value_ptr, byte_size);
    if (slot == bag->count) {
        bag->count++;
    }
    return true;
}

/* Maps Apple Metal MTLDataType raw values to (SweetMetalFuncConstBaseType, comps, byte_size). */
static inline bool sweet_metal_rt_fc_decode_mtl_type(uint32_t mtl_data_type,
                                                     uint32_t *out_base,
                                                     uint32_t *out_comps,
                                                     uint32_t *out_bytes)
{
    uint32_t base = 0u, comps = 0u, elem_bytes = 0u;
    switch (mtl_data_type) {
    case 3u:  base = SWEET_MG_FC_FLOAT;  comps = 1u; elem_bytes = 4u; break; /* MTLDataTypeFloat */
    case 4u:  base = SWEET_MG_FC_FLOAT;  comps = 2u; elem_bytes = 4u; break; /* MTLDataTypeFloat2 */
    case 5u:  base = SWEET_MG_FC_FLOAT;  comps = 3u; elem_bytes = 4u; break; /* MTLDataTypeFloat3 */
    case 6u:  base = SWEET_MG_FC_FLOAT;  comps = 4u; elem_bytes = 4u; break; /* MTLDataTypeFloat4 */
    case 16u: base = SWEET_MG_FC_HALF;   comps = 1u; elem_bytes = 2u; break; /* MTLDataTypeHalf */
    case 17u: base = SWEET_MG_FC_HALF;   comps = 2u; elem_bytes = 2u; break; /* MTLDataTypeHalf2 */
    case 18u: base = SWEET_MG_FC_HALF;   comps = 3u; elem_bytes = 2u; break; /* MTLDataTypeHalf3 */
    case 19u: base = SWEET_MG_FC_HALF;   comps = 4u; elem_bytes = 2u; break; /* MTLDataTypeHalf4 */
    case 29u: base = SWEET_MG_FC_INT32;  comps = 1u; elem_bytes = 4u; break; /* MTLDataTypeInt */
    case 30u: base = SWEET_MG_FC_INT32;  comps = 2u; elem_bytes = 4u; break; /* MTLDataTypeInt2 */
    case 31u: base = SWEET_MG_FC_INT32;  comps = 3u; elem_bytes = 4u; break; /* MTLDataTypeInt3 */
    case 32u: base = SWEET_MG_FC_INT32;  comps = 4u; elem_bytes = 4u; break; /* MTLDataTypeInt4 */
    case 33u: base = SWEET_MG_FC_UINT32; comps = 1u; elem_bytes = 4u; break; /* MTLDataTypeUInt */
    case 34u: base = SWEET_MG_FC_UINT32; comps = 2u; elem_bytes = 4u; break; /* MTLDataTypeUInt2 */
    case 35u: base = SWEET_MG_FC_UINT32; comps = 3u; elem_bytes = 4u; break; /* MTLDataTypeUInt3 */
    case 36u: base = SWEET_MG_FC_UINT32; comps = 4u; elem_bytes = 4u; break; /* MTLDataTypeUInt4 */
    case 37u: base = SWEET_MG_FC_INT16;  comps = 1u; elem_bytes = 2u; break; /* MTLDataTypeShort */
    case 38u: base = SWEET_MG_FC_INT16;  comps = 2u; elem_bytes = 2u; break; /* MTLDataTypeShort2 */
    case 39u: base = SWEET_MG_FC_INT16;  comps = 3u; elem_bytes = 2u; break; /* MTLDataTypeShort3 */
    case 40u: base = SWEET_MG_FC_INT16;  comps = 4u; elem_bytes = 2u; break; /* MTLDataTypeShort4 */
    case 41u: base = SWEET_MG_FC_UINT16; comps = 1u; elem_bytes = 2u; break; /* MTLDataTypeUShort */
    case 42u: base = SWEET_MG_FC_UINT16; comps = 2u; elem_bytes = 2u; break; /* MTLDataTypeUShort2 */
    case 43u: base = SWEET_MG_FC_UINT16; comps = 3u; elem_bytes = 2u; break; /* MTLDataTypeUShort3 */
    case 44u: base = SWEET_MG_FC_UINT16; comps = 4u; elem_bytes = 2u; break; /* MTLDataTypeUShort4 */
    case 45u: base = SWEET_MG_FC_INT8;   comps = 1u; elem_bytes = 1u; break; /* MTLDataTypeChar */
    case 46u: base = SWEET_MG_FC_INT8;   comps = 2u; elem_bytes = 1u; break; /* MTLDataTypeChar2 */
    case 47u: base = SWEET_MG_FC_INT8;   comps = 3u; elem_bytes = 1u; break; /* MTLDataTypeChar3 */
    case 48u: base = SWEET_MG_FC_INT8;   comps = 4u; elem_bytes = 1u; break; /* MTLDataTypeChar4 */
    case 49u: base = SWEET_MG_FC_UINT8;  comps = 1u; elem_bytes = 1u; break; /* MTLDataTypeUChar */
    case 50u: base = SWEET_MG_FC_UINT8;  comps = 2u; elem_bytes = 1u; break; /* MTLDataTypeUChar2 */
    case 51u: base = SWEET_MG_FC_UINT8;  comps = 3u; elem_bytes = 1u; break; /* MTLDataTypeUChar3 */
    case 52u: base = SWEET_MG_FC_UINT8;  comps = 4u; elem_bytes = 1u; break; /* MTLDataTypeUChar4 */
    case 53u: base = SWEET_MG_FC_BOOL;   comps = 1u; elem_bytes = 1u; break; /* MTLDataTypeBool */
    case 54u: base = SWEET_MG_FC_BOOL;   comps = 2u; elem_bytes = 1u; break; /* MTLDataTypeBool2 */
    case 55u: base = SWEET_MG_FC_BOOL;   comps = 3u; elem_bytes = 1u; break; /* MTLDataTypeBool3 */
    case 56u: base = SWEET_MG_FC_BOOL;   comps = 4u; elem_bytes = 1u; break; /* MTLDataTypeBool4 */
    default: return false;
    }
    if (out_base)  *out_base = base;
    if (out_comps) *out_comps = comps;
    if (out_bytes) *out_bytes = comps * elem_bytes;
    return true;
}

static inline bool sweet_metal_rt_fc_bag_set_mtl(SweetMetalFuncConstBag *bag,
                                                 uint32_t index,
                                                 uint32_t mtl_data_type,
                                                 const void *value_ptr)
{
    uint32_t base = 0u, comps = 0u, bytes = 0u;
    if (!sweet_metal_rt_fc_decode_mtl_type(mtl_data_type, &base, &comps, &bytes)) {
        return false;
    }
    return sweet_metal_rt_fc_bag_set_typed(bag, index, base, comps, value_ptr, bytes);
}

/* M15-r2 runtime MTLLinkedFunctions / [[visible]] static inline bag helper. */
#define SWEET_MG_MAX_LINKED_FUNCTIONS 32u

typedef struct SweetMetalLinkedFunctionBag {
    SweetMetalLinkedFunction items[SWEET_MG_MAX_LINKED_FUNCTIONS];
    uint32_t count;
} SweetMetalLinkedFunctionBag;

static inline void sweet_metal_rt_linked_bag_init(SweetMetalLinkedFunctionBag *bag)
{
    if (!bag) return;
    memset(bag, 0, sizeof(*bag));
}

static inline bool sweet_metal_rt_linked_bag_add(SweetMetalLinkedFunctionBag *bag,
                                                 const char *symbol_name,
                                                 const uint8_t *air_bytes,
                                                 size_t air_size,
                                                 const char *entry_name,
                                                 const SweetMetalFuncConst *func_constants,
                                                 uint32_t func_constant_count)
{
    if (!bag || !symbol_name || symbol_name[0] == '\0' || !air_bytes || air_size == 0u) {
        return false;
    }
    if (bag->count >= SWEET_MG_MAX_LINKED_FUNCTIONS) {
        return false;
    }
    SweetMetalLinkedFunction *dst = &bag->items[bag->count++];
    dst->symbol_name = symbol_name;
    dst->air_bytes = air_bytes;
    dst->air_size = air_size;
    dst->entry_name = entry_name;
    dst->func_constants = func_constants;
    dst->func_constant_count = func_constant_count;
    return true;
}

/* Stage 2A/3 compute encoder slot limits & pure-C binding validation helpers. */
#define SWEET_MTL_COMPUTE_MAX_BUFFERS   16u
#define SWEET_MTL_COMPUTE_MAX_TEXTURES  16u
#define SWEET_MTL_COMPUTE_MAX_SAMPLERS  16u

static inline bool sweet_metal_compute_slot_valid(size_t index, uint32_t max_slots)
{
    return index < (size_t)max_slots;
}

static inline bool sweet_metal_compute_clamp_range(size_t location,
                                                   size_t length,
                                                   uint32_t max_slots,
                                                   uint32_t *out_start,
                                                   uint32_t *out_count)
{
    if (out_start) *out_start = 0u;
    if (out_count) *out_count = 0u;
    if (length == 0u || location >= (size_t)max_slots) {
        return false;
    }
    uint32_t start = (uint32_t)location;
    uint32_t avail = max_slots - start;
    uint32_t count = (length > (size_t)avail) ? avail : (uint32_t)length;
    if (out_start) *out_start = start;
    if (out_count) *out_count = count;
    return count > 0u;
}

/* Validates compute setBytes:length:atIndex: arguments.
 * Returns:
 *   1  -> valid inline bytes (1..SWEET_MG_INLINE_BYTES_MAX); *out_aligned_len is 4-byte aligned.
 *   0  -> length == 0 with valid slot (unbind slot without allocating).
 *  -1  -> out-of-bounds slot, NULL bytes for non-zero length, or length > 4096 B (safely ignore). */
static inline int sweet_metal_compute_inline_bytes_align(const void *bytes,
                                                         size_t length,
                                                         size_t index,
                                                         uint32_t *out_aligned_len)
{
    if (out_aligned_len) *out_aligned_len = 0u;
    if (!sweet_metal_compute_slot_valid(index, SWEET_MTL_COMPUTE_MAX_BUFFERS)) {
        return -1;
    }
    if (length == 0u) {
        return 0;
    }
    if (!bytes || length > (size_t)SWEET_MG_INLINE_BYTES_MAX) {
        return -1;
    }
    if (out_aligned_len) {
        *out_aligned_len = (uint32_t)((length + 3u) & ~(size_t)3u);
    }
    return 1;
}

static inline bool sweet_metal_compute_gles_fallback_allowed(uint32_t buffer_count,
                                                             uint32_t texture_count)
{
    return texture_count == 0u && buffer_count <= 8u;
}

/* Stage 4 P0 Metal runtime helpers:
 *   1) MTLTextureUsageShaderWrite & MTLTextureType2DArray/Cube/3D validation & footprint
 *   2) SweetMTLTexture newTextureViewWithPixelFormat:* validation & M14 swizzle packing
 *   3) Reflection out-pointer safe clearing
 *   4) SweetMTLBlitEncoder synchronizeResource:/synchronizeTexture:slice:level: UMA barrier */
#define SWEET_MTL_TEX_TYPE_1D                   0u
#define SWEET_MTL_TEX_TYPE_1D_ARRAY             1u
#define SWEET_MTL_TEX_TYPE_2D                   2u
#define SWEET_MTL_TEX_TYPE_2D_ARRAY             3u
#define SWEET_MTL_TEX_TYPE_2D_MULTISAMPLE       4u
#define SWEET_MTL_TEX_TYPE_CUBE                 5u
#define SWEET_MTL_TEX_TYPE_CUBE_ARRAY           6u
#define SWEET_MTL_TEX_TYPE_3D                   7u

#define SWEET_MTL_TEX_USAGE_SHADER_READ         UINT32_C(0x0001)
#define SWEET_MTL_TEX_USAGE_SHADER_WRITE        UINT32_C(0x0002)
#define SWEET_MTL_TEX_USAGE_RENDER_TARGET       UINT32_C(0x0004)
#define SWEET_MTL_TEX_USAGE_PIXEL_FORMAT_VIEW   UINT32_C(0x0010)

#define SWEET_MTL_SWIZZLE_ZERO                  0u
#define SWEET_MTL_SWIZZLE_ONE                   1u
#define SWEET_MTL_SWIZZLE_RED                   2u
#define SWEET_MTL_SWIZZLE_GREEN                 3u
#define SWEET_MTL_SWIZZLE_BLUE                  4u
#define SWEET_MTL_SWIZZLE_ALPHA                 5u

static inline bool sweet_metal_rt_texture_type_to_mg(uint32_t mtl_type, uint32_t *out_mg_type)
{
    uint32_t mg = SWEET_MG_TEX_TYPE_2D;
    switch (mtl_type) {
    case SWEET_MTL_TEX_TYPE_2D:
    case SWEET_MTL_TEX_TYPE_2D_MULTISAMPLE:
        mg = SWEET_MG_TEX_TYPE_2D;
        break;
    case SWEET_MTL_TEX_TYPE_2D_ARRAY:
        mg = SWEET_MG_TEX_TYPE_2D_ARRAY;
        break;
    case SWEET_MTL_TEX_TYPE_CUBE:
        mg = SWEET_MG_TEX_TYPE_CUBE;
        break;
    case SWEET_MTL_TEX_TYPE_3D:
        mg = SWEET_MG_TEX_TYPE_3D;
        break;
    default:
        return false;
    }
    if (out_mg_type) *out_mg_type = mg;
    return true;
}

static inline bool sweet_metal_rt_texture_usage_allowed(uint32_t usage, bool gallium_mode)
{
    const uint32_t mask = gallium_mode
        ? (SWEET_MTL_TEX_USAGE_SHADER_READ |
           SWEET_MTL_TEX_USAGE_SHADER_WRITE |
           SWEET_MTL_TEX_USAGE_RENDER_TARGET |
           SWEET_MTL_TEX_USAGE_PIXEL_FORMAT_VIEW)
        : (SWEET_MTL_TEX_USAGE_SHADER_READ |
           SWEET_MTL_TEX_USAGE_RENDER_TARGET);
    return (usage & ~mask) == 0u;
}

static inline uint32_t sweet_metal_rt_texture_total_slices(uint32_t mtl_type, uint32_t array_length)
{
    switch (mtl_type) {
    case SWEET_MTL_TEX_TYPE_CUBE:
        return 6u;
    case SWEET_MTL_TEX_TYPE_2D_ARRAY:
        return array_length;
    case SWEET_MTL_TEX_TYPE_2D:
    case SWEET_MTL_TEX_TYPE_2D_MULTISAMPLE:
    case SWEET_MTL_TEX_TYPE_3D:
        return 1u;
    default:
        return 0u;
    }
}

static inline bool sweet_metal_rt_texture_descriptor_dims_valid(uint32_t mtl_type,
                                                                uint64_t width,
                                                                uint64_t height,
                                                                uint64_t depth,
                                                                uint64_t array_length,
                                                                uint32_t mip_levels,
                                                                uint32_t samples,
                                                                bool gallium_mode,
                                                                uint32_t *out_slices)
{
    if (out_slices) *out_slices = 0u;
    if (!width || !height || !mip_levels || mip_levels > 15u) return false;
    if (samples > 1u) {
        if (mtl_type != SWEET_MTL_TEX_TYPE_2D_MULTISAMPLE ||
            width > 16384u || height > 16384u ||
            depth != 1u || array_length != 1u || mip_levels != 1u) {
            return false;
        }
        if (out_slices) *out_slices = 1u;
        return true;
    }
    if (samples != 1u) return false;
    switch (mtl_type) {
    case SWEET_MTL_TEX_TYPE_2D:
        if (width > 16384u || height > 16384u || depth != 1u || array_length != 1u) return false;
        if (out_slices) *out_slices = 1u;
        return true;
    case SWEET_MTL_TEX_TYPE_2D_ARRAY:
        if (!gallium_mode || width > 16384u || height > 16384u ||
            depth != 1u || array_length < 1u || array_length > 2048u) {
            return false;
        }
        if (out_slices) *out_slices = (uint32_t)array_length;
        return true;
    case SWEET_MTL_TEX_TYPE_CUBE:
        if (!gallium_mode || width > 16384u || width != height ||
            depth != 1u || array_length != 1u) {
            return false;
        }
        if (out_slices) *out_slices = 6u;
        return true;
    case SWEET_MTL_TEX_TYPE_3D:
        if (!gallium_mode || width > 2048u || height > 2048u ||
            depth < 1u || depth > 2048u || array_length != 1u || mip_levels > 12u) {
            return false;
        }
        if (out_slices) *out_slices = 1u;
        return true;
    default:
        return false;
    }
}

static inline bool sweet_metal_rt_texture_total_bytes(uint32_t mtl_type,
                                                      uint64_t depth,
                                                      uint64_t array_length,
                                                      const uint64_t *level_bytes,
                                                      uint32_t level_count,
                                                      uint64_t max_bytes,
                                                      uint64_t *out_slice_stride,
                                                      uint64_t *out_total_bytes)
{
    if (out_slice_stride) *out_slice_stride = 0u;
    if (out_total_bytes) *out_total_bytes = 0u;
    if (!level_bytes || !level_count || level_count > 15u || !max_bytes) return false;
    uint64_t chain = 0u;
    for (uint32_t i = 0u; i < level_count; ++i) {
        if (!level_bytes[i] || level_bytes[i] > max_bytes - chain) return false;
        chain += level_bytes[i];
    }
    uint64_t stride = chain;
    uint64_t total = 0u;
    switch (mtl_type) {
    case SWEET_MTL_TEX_TYPE_2D:
        total = chain;
        break;
    case SWEET_MTL_TEX_TYPE_2D_ARRAY:
        if (array_length < 1u || array_length > 2048u || chain > max_bytes / array_length) return false;
        total = chain * array_length;
        break;
    case SWEET_MTL_TEX_TYPE_CUBE:
        if (chain > max_bytes / 6u) return false;
        total = chain * 6u;
        break;
    case SWEET_MTL_TEX_TYPE_3D: {
        if (depth < 1u || depth > 2048u) return false;
        stride = level_bytes[0];
        for (uint32_t i = 0u; i < level_count; ++i) {
            uint64_t d = depth >> i;
            if (!d) d = 1u;
            if (level_bytes[i] > (max_bytes - total) / d) return false;
            total += level_bytes[i] * d;
        }
        break;
    }
    default:
        return false;
    }
    if (!total || total > max_bytes) return false;
    if (out_slice_stride) *out_slice_stride = stride;
    if (out_total_bytes) *out_total_bytes = total;
    return true;
}

static inline bool sweet_metal_rt_mtl_swizzle_to_mg(uint32_t mtl_swiz, uint32_t *out_mg_swiz)
{
    uint32_t mg = 0u;
    switch (mtl_swiz) {
    case SWEET_MTL_SWIZZLE_ZERO:  mg = SWEET_MG_SWIZZLE_ZERO; break;
    case SWEET_MTL_SWIZZLE_ONE:   mg = SWEET_MG_SWIZZLE_ONE;  break;
    case SWEET_MTL_SWIZZLE_RED:   mg = SWEET_MG_SWIZZLE_R;    break;
    case SWEET_MTL_SWIZZLE_GREEN: mg = SWEET_MG_SWIZZLE_G;    break;
    case SWEET_MTL_SWIZZLE_BLUE:  mg = SWEET_MG_SWIZZLE_B;    break;
    case SWEET_MTL_SWIZZLE_ALPHA: mg = SWEET_MG_SWIZZLE_A;    break;
    default: return false;
    }
    if (out_mg_swiz) *out_mg_swiz = mg;
    return true;
}

/* Returns 0 for default identity swizzle (R,G,B,A) to preserve 100% bitwise compatibility. */
static inline uint32_t sweet_metal_rt_pack_mtl_swizzle(uint32_t r,
                                                       uint32_t g,
                                                       uint32_t b,
                                                       uint32_t a,
                                                       bool *out_valid)
{
    uint32_t mr = 0u, mg = 0u, mb = 0u, ma = 0u;
    if (!sweet_metal_rt_mtl_swizzle_to_mg(r, &mr) ||
        !sweet_metal_rt_mtl_swizzle_to_mg(g, &mg) ||
        !sweet_metal_rt_mtl_swizzle_to_mg(b, &mb) ||
        !sweet_metal_rt_mtl_swizzle_to_mg(a, &ma)) {
        if (out_valid) *out_valid = false;
        return 0u;
    }
    if (out_valid) *out_valid = true;
    if (mr == SWEET_MG_SWIZZLE_R && mg == SWEET_MG_SWIZZLE_G &&
        mb == SWEET_MG_SWIZZLE_B && ma == SWEET_MG_SWIZZLE_A) {
        return 0u;
    }
    return sweet_mg_pack_tex_swizzle(mr, mg, mb, ma);
}

static inline bool sweet_metal_rt_validate_texture_view(uint32_t parent_format,
                                                        uint32_t parent_type,
                                                        uint32_t parent_levels,
                                                        uint32_t parent_slices,
                                                        uint32_t parent_samples,
                                                        bool parent_memoryless,
                                                        uint32_t view_format,
                                                        uint32_t view_type,
                                                        uint64_t level_loc,
                                                        uint64_t level_len,
                                                        uint64_t slice_loc,
                                                        uint64_t slice_len,
                                                        uint32_t swiz_r,
                                                        uint32_t swiz_g,
                                                        uint32_t swiz_b,
                                                        uint32_t swiz_a)
{
    if (parent_memoryless || parent_samples != 1u || !parent_levels || !parent_slices) return false;
    if (!sweet_metal_rt_texture_view_format_compatible(parent_format, view_format)) return false;
    if (!level_len || level_loc >= parent_levels || level_len > parent_levels - level_loc) return false;
    if (!slice_len || slice_loc >= parent_slices || slice_len > parent_slices - slice_loc) return false;
    bool swiz_ok = false;
    (void)sweet_metal_rt_pack_mtl_swizzle(swiz_r, swiz_g, swiz_b, swiz_a, &swiz_ok);
    if (!swiz_ok) return false;
    switch (parent_type) {
    case SWEET_MTL_TEX_TYPE_2D:
        return (view_type == SWEET_MTL_TEX_TYPE_2D || view_type == SWEET_MTL_TEX_TYPE_2D_ARRAY) &&
               slice_loc == 0u && slice_len == 1u;
    case SWEET_MTL_TEX_TYPE_2D_ARRAY:
        if (view_type == SWEET_MTL_TEX_TYPE_2D) return slice_len == 1u;
        return view_type == SWEET_MTL_TEX_TYPE_2D_ARRAY;
    case SWEET_MTL_TEX_TYPE_CUBE:
        if (view_type == SWEET_MTL_TEX_TYPE_CUBE) return slice_loc == 0u && slice_len == 6u;
        if (view_type == SWEET_MTL_TEX_TYPE_2D) return slice_len == 1u;
        return view_type == SWEET_MTL_TEX_TYPE_2D_ARRAY;
    case SWEET_MTL_TEX_TYPE_3D:
        return view_type == SWEET_MTL_TEX_TYPE_3D && slice_loc == 0u && slice_len == 1u;
    default:
        return false;
    }
}

static inline void sweet_metal_rt_clear_out_ptr(void **out_ptr)
{
    if (out_ptr) *out_ptr = NULL;
}

/* Validates SweetMTLBlitEncoder synchronizeResource: / synchronizeTexture:slice:level:.
 * Returns: 1 = valid sync operation, 0 = safe nil no-op, -1 = invalid state/owner/bounds. */
static inline int sweet_metal_rt_blit_sync_validate(bool ended,
                                                    bool has_resource,
                                                    bool same_device,
                                                    bool is_texture,
                                                    uint32_t level,
                                                    uint32_t level_count,
                                                    uint32_t slice,
                                                    uint32_t slice_count)
{
    if (ended) return -1;
    if (!has_resource) return 0;
    if (!same_device) return -1;
    if (is_texture) {
        if (!level_count || level >= level_count) return -1;
        if (!slice_count || slice >= slice_count) return -1;
    }
    return 1;
}

/* Executes a UMA-safe Gallium barrier for blit synchronizeResource / synchronizeTexture.
 * Always returns SWEET_MG_OK on UMA (Adreno 540), setting *sequence=0 when no GPU barrier was needed. */
static inline int sweet_metal_rt_blit_synchronize(const SweetMetalRuntimeOps *ops,
                                                  bool is_texture,
                                                  uint32_t *sequence)
{
    if (sequence) *sequence = 0u;
    if (!ops) return SWEET_MG_OK;
    uint32_t seq = 0u;
    int rc = is_texture
        ? sweet_metal_rt_texture_barrier(ops, 0u, &seq)
        : sweet_metal_rt_memory_barrier(ops, SWEET_MG_BARRIER_SCOPE_ALL, &seq);
    if (rc == SWEET_MG_OK && sequence) {
        *sequence = seq;
    }
    return SWEET_MG_OK;
}

/* Stage 4 P1 Metal runtime helpers:
 *   1) SweetMTLFence validation, monotonic generation, and Gallium barrier
 *   2) SweetMTLEvent / SweetMTLSharedEvent validation, monotonic GPU signal, CPU set, and wait check
 *   3) Multi-plane IOSurface (NV12 / 420v / 420f) plane validation & offset calculation */
#define SWEET_MTL_FMT_R8_UNORM                  10u
#define SWEET_MTL_FMT_RG8_UNORM                 30u
#define SWEET_MTL_FMT_DEPTH16_UNORM             250u

#define SWEET_MTL_FOURCC_420V                   UINT32_C(0x34323076)
#define SWEET_MTL_FOURCC_420F                   UINT32_C(0x34323066)
#define SWEET_MTL_FOURCC_NV12                   UINT32_C(0x4E563132)

typedef struct SweetMetalFenceState {
    uint64_t generation;
    uint32_t last_stages;
} SweetMetalFenceState;

typedef struct SweetMetalEventState {
    uint64_t signaled_value;
    uint64_t last_wait_value;
    bool is_shared;
} SweetMetalEventState;

/* Returns 1 if fence op is valid, 0 otherwise. */
static inline int sweet_metal_rt_fence_validate(bool ended, bool has_fence, bool same_device)
{
    return (!ended && has_fence && same_device) ? 1 : 0;
}

/* Advances fence generation monotonically and records the updated render stage mask. */
static inline uint64_t sweet_metal_rt_fence_update(SweetMetalFenceState *st, uint32_t stages)
{
    if (!st) return 0u;
    st->last_stages = stages;
    st->generation += 1u;
    return st->generation;
}

/* Issues a Gallium GPU memory barrier for sequential Adreno 540 fence ordering.
 * Never stalls CPU; degrades cleanly to SWEET_MG_OK with *sequence=0 when ops is absent. */
static inline int sweet_metal_rt_fence_wait_barrier(const SweetMetalRuntimeOps *ops, uint32_t *sequence)
{
    if (sequence) *sequence = 0u;
    if (!ops) return SWEET_MG_OK;
    uint32_t seq = 0u;
    int rc = sweet_metal_rt_memory_barrier(ops, SWEET_MG_BARRIER_SCOPE_ALL, &seq);
    if (rc == SWEET_MG_OK && sequence) {
        *sequence = seq;
    }
    return SWEET_MG_OK;
}

/* Validates MTLCommandBuffer encodeSignalEvent:value: / encodeWaitForEvent:value:.
 * Metal requires no active encoder and a writable command buffer; non-shared events must match device. */
static inline int sweet_metal_rt_event_validate(bool encoder_open,
                                                bool can_encode,
                                                bool has_event,
                                                bool is_shared,
                                                bool same_device)
{
    if (encoder_open || !can_encode || !has_event) return 0;
    if (!is_shared && !same_device) return 0;
    return 1;
}

/* Metal GPU signal semantics: advances signaled_value monotonically when value > signaled_value. */
static inline uint64_t sweet_metal_rt_event_signal_gpu(SweetMetalEventState *st, uint64_t value)
{
    if (!st) return 0u;
    if (value > st->signaled_value) {
        st->signaled_value = value;
    }
    return st->signaled_value;
}

/* Metal CPU MTLSharedEvent.signaledValue setter semantics: directly assigns signaled_value. */
static inline void sweet_metal_rt_event_set_cpu(SweetMetalEventState *st, uint64_t value)
{
    if (!st) return;
    st->signaled_value = value;
}

static inline bool sweet_metal_rt_event_wait_satisfied(const SweetMetalEventState *st, uint64_t value)
{
    return st && st->signaled_value >= value;
}

static inline int sweet_metal_rt_event_barrier(const SweetMetalRuntimeOps *ops, uint32_t *sequence)
{
    return sweet_metal_rt_fence_wait_barrier(ops, sequence);
}

static inline bool sweet_metal_rt_iosurface_fourcc_is_biplanar_420(uint32_t fourcc)
{
    return fourcc == SWEET_MTL_FOURCC_420V ||
           fourcc == SWEET_MTL_FOURCC_420F ||
           fourcc == SWEET_MTL_FOURCC_NV12;
}

/* Validates single-plane (plane_count == 0) and bi-planar 420 YUV (NV12 / 420v / 420f) IOSurface
 * plane bindings for -[MTLDevice newTextureWithDescriptor:iosurface:plane:].
 * Computes 64B-aligned byte offset of plane_base relative to surface_base. */
static inline bool sweet_metal_rt_iosurface_plane_validate(uint32_t surface_fourcc,
                                                           size_t plane_count,
                                                           size_t plane,
                                                           uint32_t mtl_format,
                                                           uint32_t desc_width,
                                                           uint32_t desc_height,
                                                           uint32_t plane_width,
                                                           uint32_t plane_height,
                                                           uint32_t plane_bpe,
                                                           uint64_t plane_pitch,
                                                           uintptr_t surface_base,
                                                           uintptr_t plane_base,
                                                           uint64_t alloc_size,
                                                           uint32_t expected_pixel_bytes,
                                                           uint64_t *out_plane_offset)
{
    if (out_plane_offset) *out_plane_offset = 0u;
    if (!expected_pixel_bytes || !desc_width || !desc_height ||
        desc_width > 16384u || desc_height > 16384u ||
        desc_width != plane_width || desc_height != plane_height ||
        plane_bpe != expected_pixel_bytes || !surface_base || !plane_base || !alloc_size) {
        return false;
    }
    if (plane_count == 0u) {
        if (plane != 0u || plane_base != surface_base) return false;
    } else {
        if (plane >= plane_count || plane_count < 2u ||
            !sweet_metal_rt_iosurface_fourcc_is_biplanar_420(surface_fourcc)) {
            return false;
        }
        if (plane == 0u) {
            if (mtl_format != SWEET_MTL_FMT_R8_UNORM || plane_bpe != 1u) return false;
        } else if (plane == 1u) {
            if (mtl_format != SWEET_MTL_FMT_RG8_UNORM || plane_bpe != 2u) return false;
        } else {
            return false;
        }
    }
    if (plane_base < surface_base) return false;
    uint64_t plane_offset = (uint64_t)(plane_base - surface_base);
    if (((uint64_t)surface_base & 63u) != 0u || ((uint64_t)plane_base & 63u) != 0u ||
        (plane_offset & 63u) != 0u || (plane_pitch & 63u) != 0u ||
        plane_pitch > UINT32_MAX ||
        plane_pitch < (uint64_t)desc_width * (uint64_t)expected_pixel_bytes) {
        return false;
    }
    if ((uint64_t)desc_height > (UINT64_C(256) << 20) / plane_pitch) return false;
    uint64_t plane_bytes = plane_pitch * (uint64_t)desc_height;
    if (plane_offset > alloc_size || plane_bytes > alloc_size - plane_offset) return false;
    if (out_plane_offset) *out_plane_offset = plane_offset;
    return true;
}

#ifdef __cplusplus
}
#endif
