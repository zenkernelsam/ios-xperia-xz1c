// SPDX-License-Identifier: BSD-2-Clause
// Stage 5 / ram-r14 pure C/C++ validation helpers for Metal SPI selectors
// exercised by iOS 16 stock apps (MPS, CoreImage, QuartzCore, WebCore, Maps).
#pragma once
#include <stdint.h>

static constexpr uint64_t SWEET_MTL_MAX_THREADGROUP_MEM_SLOTS = 31u;
static constexpr uint64_t SWEET_MTL_FD540_MAX_THREADGROUP_MEM_BYTES = 32768u;
static constexpr uint64_t SWEET_MTL_RENDER_MAX_BUFFERS = 8u;
static constexpr uint64_t SWEET_MTL_RENDER_MAX_VIEWPORTS = 16u;
static constexpr uint32_t SWEET_MTL_USAGE_SHADER_READ = 1u << 0;
static constexpr uint32_t SWEET_MTL_USAGE_RENDER_TARGET = 1u << 2;

static inline bool sweet_metal_threadgroup_memory_valid(uint64_t length, uint64_t index, uint64_t max_bytes)
{
    if (index >= SWEET_MTL_MAX_THREADGROUP_MEM_SLOTS)
        return false;
    if (length > max_bytes)
        return false;
    if ((length & 15u) != 0u)
        return false;
    return true;
}

static inline bool sweet_metal_blit_options_supported(uint64_t options)
{
    // MTLBlitOptionNone (0) is universally supported on linear FD540 surfaces.
    return options == 0u;
}

static inline bool sweet_metal_blit_full_texture_dims(
    uint64_t src_w, uint64_t src_h, uint64_t src_d,
    uint64_t dst_w, uint64_t dst_h, uint64_t dst_d,
    uint32_t src_level, uint32_t dst_level,
    uint32_t *out_w, uint32_t *out_h, uint32_t *out_d)
{
    if (!out_w || !out_h || !out_d || !src_w || !src_h || !src_d || !dst_w || !dst_h || !dst_d)
        return false;
    if (src_level >= 15u || dst_level >= 15u)
        return false;
    uint64_t sw = src_w >> src_level; if (sw == 0u) sw = 1u;
    uint64_t sh = src_h >> src_level; if (sh == 0u) sh = 1u;
    uint64_t sd = src_d >> src_level; if (sd == 0u) sd = 1u;
    uint64_t dw = dst_w >> dst_level; if (dw == 0u) dw = 1u;
    uint64_t dh = dst_h >> dst_level; if (dh == 0u) dh = 1u;
    uint64_t dd = dst_d >> dst_level; if (dd == 0u) dd = 1u;
    uint64_t mw = sw < dw ? sw : dw;
    uint64_t mh = sh < dh ? sh : dh;
    uint64_t md = sd < dd ? sd : dd;
    if (mw > UINT32_MAX || mh > UINT32_MAX || md > UINT32_MAX)
        return false;
    *out_w = (uint32_t)mw;
    *out_h = (uint32_t)mh;
    *out_d = (uint32_t)md;
    return true;
}

static inline bool sweet_metal_render_buffer_offset_valid(uint64_t buffer_len, uint64_t offset, uint64_t index)
{
    if (index >= SWEET_MTL_RENDER_MAX_BUFFERS)
        return false;
    if (offset >= buffer_len || (offset & 3u) != 0u)
        return false;
    return true;
}

static inline bool sweet_metal_render_viewport_count_valid(uint64_t count)
{
    return count >= 1u && count <= SWEET_MTL_RENDER_MAX_VIEWPORTS;
}

static inline bool sweet_metal_depth_stencil_usage_allowed(uint32_t usage)
{
    // Depth/stencil attachments must include RenderTarget; allow optional ShaderRead
    // for shadow-map sampling (Maps/VectorKit, SceneKit, WebCore) while rejecting
    // ShaderRead-only or ShaderWrite/PixelFormatView combinations.
    const uint32_t allowed = SWEET_MTL_USAGE_RENDER_TARGET | SWEET_MTL_USAGE_SHADER_READ;
    return (usage & SWEET_MTL_USAGE_RENDER_TARGET) != 0u && (usage & ~allowed) == 0u;
}

static constexpr uint64_t SWEET_MTL_FD540_MAX_ANISOTROPY = 16u;
static constexpr uint32_t SWEET_MTL_BORDER_COLOR_MAX = 2u;

static inline bool sweet_metal_sampler_address_mode_supported(uint32_t mode, bool gallium)
{
    // 0=ClampToEdge, 1=MirrorClampToEdge, 2=Repeat, 3=MirrorRepeat;
    // 5=ClampToBorderColor is natively supported on FD540 Gallium (M12-r2b).
    if (mode <= 3u)
        return true;
    return gallium && mode == 5u;
}

static inline bool sweet_metal_sampler_anisotropy_valid(uint64_t max_anisotropy, bool gallium)
{
    if (gallium)
        return max_anisotropy >= 1u && max_anisotropy <= SWEET_MTL_FD540_MAX_ANISOTROPY;
    return max_anisotropy == 1u;
}

static inline bool sweet_metal_sampler_border_color_valid(uint32_t border_color)
{
    // 0=TransparentBlack, 1=OpaqueBlack, 2=OpaqueWhite.
    return border_color <= SWEET_MTL_BORDER_COLOR_MAX;
}

static inline uint32_t sweet_metal_sampler_pack_normalized(uint32_t border_color, uint32_t max_anisotropy)
{
    // Bit-identical to sweet_mg_pack_sampler_ext(1, border_color, max_anisotropy);
    // preserves exact legacy normalized=1u when border_color==0 && max_anisotropy<=1.
    if (border_color == 0u && max_anisotropy <= 1u)
        return 1u;
    return 1u | ((border_color & 0xFu) << 4u) | ((max_anisotropy & 0xFFu) << 8u);
}

static inline bool sweet_metal_sampler_lod_clamp_valid(float lod_min, float lod_max)
{
    // Reject NaN/Inf and inverted clamp intervals.
    return (lod_min == lod_min) && (lod_max == lod_max) &&
           (lod_min - lod_min == 0.0f) && (lod_max - lod_max == 0.0f) &&
           (lod_min <= lod_max);
}
