// SPDX-License-Identifier: BSD-2-Clause
// Linear texture layout engine for MTLTextureLayout SPI (QuartzCore / CoreUI / ImageIO).
// Supports standard uncompressed pixel formats and ASTC / ETC2 / EAC / PVRTC / BC blocks.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static constexpr uint64_t SWEET_MTL_TEXTURE_LAYOUT_ALIGNMENT = 64u;
static constexpr uint64_t SWEET_MTL_TEXTURE_LAYOUT_MAX_BYTES = (UINT64_C(256) << 20);
static constexpr uint32_t SWEET_MTL_TEXTURE_LAYOUT_MAX_LEVELS = 15u;

struct SweetTextureFormatMetrics {
    uint32_t block_width = 0;
    uint32_t block_height = 0;
    uint32_t block_bytes = 0;
    bool compressed = false;
};

struct SweetTextureLayoutLevel {
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t depth = 0;
    uint32_t blocks_x = 0;
    uint32_t blocks_y = 0;
    uint32_t pitch = 0;
    uint64_t slice_image_bytes = 0;
    uint64_t offset = 0;
    uint64_t bytes = 0;
};

struct SweetTextureLayoutPlan {
    uint32_t pixel_format = 0;
    uint32_t texture_type = 0;
    uint32_t block_width = 1;
    uint32_t block_height = 1;
    uint32_t block_bytes = 0;
    bool compressed = false;
    uint32_t level_count = 0;
    uint32_t slice_count = 0;
    uint64_t alignment = SWEET_MTL_TEXTURE_LAYOUT_ALIGNMENT;
    uint64_t slice_stride = 0;
    uint64_t total_size = 0;
    SweetTextureLayoutLevel levels[SWEET_MTL_TEXTURE_LAYOUT_MAX_LEVELS];
};

inline bool sweet_texture_layout_format_metrics(uint32_t fmt, SweetTextureFormatMetrics &out)
{
    out = {};
    switch (fmt) {
        case 1:
        case 10: case 11: case 12: case 13: case 14:
        case 253:
            out = {1, 1, 1, false}; return true;
        case 20: case 22: case 23: case 24: case 25:
        case 30: case 31: case 32: case 33: case 34:
        case 40: case 41: case 42: case 43:
        case 250:
            out = {1, 1, 2, false}; return true;
        case 53: case 54: case 55:
        case 60: case 62: case 63: case 64: case 65:
        case 70: case 71: case 72: case 73: case 74:
        case 80: case 81:
        case 90: case 91: case 92: case 93: case 94:
        case 252: case 255:
        case 550: case 551: case 554: case 555:
            out = {1, 1, 4, false}; return true;
        case 103: case 104: case 105:
        case 110: case 112: case 113: case 114: case 115:
        case 260:
        case 552: case 553:
            out = {1, 1, 8, false}; return true;
        case 123: case 124: case 125:
            out = {1, 1, 16, false}; return true;
        case 130: case 131: case 140: case 141:
            out = {4, 4, 8, true}; return true;
        case 132: case 133: case 134: case 135:
        case 142: case 143: case 150: case 151: case 152: case 153:
            out = {4, 4, 16, true}; return true;
        case 160: case 161: case 164: case 165:
            out = {8, 4, 8, true}; return true;
        case 162: case 163: case 166: case 167:
            out = {4, 4, 8, true}; return true;
        case 170: case 172: case 180: case 181: case 182: case 183:
            out = {4, 4, 8, true}; return true;
        case 174: case 176: case 178: case 179:
            out = {4, 4, 16, true}; return true;
        case 186: case 204: case 222: out = {4, 4, 16, true}; return true;
        case 187: case 205: case 223: out = {5, 4, 16, true}; return true;
        case 188: case 206: case 224: out = {5, 5, 16, true}; return true;
        case 189: case 207: case 225: out = {6, 5, 16, true}; return true;
        case 190: case 208: case 226: out = {6, 6, 16, true}; return true;
        case 192: case 210: case 228: out = {8, 5, 16, true}; return true;
        case 193: case 211: case 229: out = {8, 6, 16, true}; return true;
        case 194: case 212: case 230: out = {8, 8, 16, true}; return true;
        case 195: case 213: case 231: out = {10, 5, 16, true}; return true;
        case 196: case 214: case 232: out = {10, 6, 16, true}; return true;
        case 197: case 215: case 233: out = {10, 8, 16, true}; return true;
        case 198: case 216: case 234: out = {10, 10, 16, true}; return true;
        case 199: case 217: case 235: out = {12, 10, 16, true}; return true;
        case 200: case 218: case 236: out = {12, 12, 16, true}; return true;
        default:
            return false;
    }
}

inline bool sweet_texture_layout_align_up(uint64_t value, uint64_t align, uint64_t &out)
{
    if (!align || (align & (align - 1u)) != 0u) return false;
    if (value > UINT64_MAX - (align - 1u)) return false;
    out = (value + (align - 1u)) & ~(align - 1u);
    return true;
}

inline bool sweet_texture_layout_build(
    uint32_t texture_type,
    uint32_t pixel_format,
    uint64_t width,
    uint64_t height,
    uint64_t depth,
    uint64_t array_length,
    uint32_t mipmap_level_count,
    uint32_t sample_count,
    SweetTextureLayoutPlan &plan)
{
    plan = {};
    SweetTextureFormatMetrics fm = {};
    if (!sweet_texture_layout_format_metrics(pixel_format, fm)) return false;
    if (!width || !height || !depth || !array_length || !mipmap_level_count ||
        width > 16384u || height > 16384u || depth > 2048u || array_length > 2048u ||
        mipmap_level_count > SWEET_MTL_TEXTURE_LAYOUT_MAX_LEVELS ||
        (sample_count != 1u && sample_count != 2u && sample_count != 4u)) {
        return false;
    }

    uint64_t slices = 1u;
    bool is_3d = false;
    switch (texture_type) {
        case 0u: case 2u: case 4u: slices = 1u; break;
        case 1u: case 3u: slices = array_length; break;
        case 5u: slices = 6u; break;
        case 6u:
            if (array_length > UINT64_MAX / 6u) return false;
            slices = array_length * 6u;
            break;
        case 7u:
            slices = 1u;
            is_3d = true;
            break;
        default:
            return false;
    }
    if (slices == 0u || slices > 12288u) return false;

    uint64_t max_dim = width > height ? width : height;
    if (is_3d && depth > max_dim) max_dim = depth;
    uint32_t max_levels = 1u;
    while (max_dim > 1u) { max_dim >>= 1u; ++max_levels; }
    if (mipmap_level_count > max_levels) return false;

    uint64_t offset = 0u;
    uint64_t w = width, h = height, d = is_3d ? depth : 1u;
    for (uint32_t lvl = 0u; lvl < mipmap_level_count; ++lvl) {
        uint64_t bx = (w + fm.block_width - 1u) / fm.block_width;
        uint64_t by = (h + fm.block_height - 1u) / fm.block_height;
        uint64_t row_bytes = bx * fm.block_bytes * (uint64_t)sample_count;
        uint64_t pitch = 0u;
        if (!sweet_texture_layout_align_up(row_bytes, SWEET_MTL_TEXTURE_LAYOUT_ALIGNMENT, pitch) ||
            !pitch || pitch > UINT32_MAX) {
            return false;
        }
        if (by > SWEET_MTL_TEXTURE_LAYOUT_MAX_BYTES / pitch) return false;
        uint64_t img_bytes = pitch * by;
        if (d > SWEET_MTL_TEXTURE_LAYOUT_MAX_BYTES / img_bytes) return false;
        uint64_t lvl_bytes = img_bytes * d;
        if (lvl_bytes > SWEET_MTL_TEXTURE_LAYOUT_MAX_BYTES - offset) return false;

        plan.levels[lvl].width = (uint32_t)w;
        plan.levels[lvl].height = (uint32_t)h;
        plan.levels[lvl].depth = (uint32_t)d;
        plan.levels[lvl].blocks_x = (uint32_t)bx;
        plan.levels[lvl].blocks_y = (uint32_t)by;
        plan.levels[lvl].pitch = (uint32_t)pitch;
        plan.levels[lvl].slice_image_bytes = img_bytes;
        plan.levels[lvl].offset = offset;
        plan.levels[lvl].bytes = lvl_bytes;

        offset += lvl_bytes;
        w = w > 1u ? (w >> 1u) : 1u;
        h = h > 1u ? (h >> 1u) : 1u;
        if (is_3d) d = d > 1u ? (d >> 1u) : 1u;
    }

    uint64_t slice_stride = 0u;
    if (!sweet_texture_layout_align_up(offset, SWEET_MTL_TEXTURE_LAYOUT_ALIGNMENT, slice_stride) || !slice_stride) {
        return false;
    }
    if (slices > SWEET_MTL_TEXTURE_LAYOUT_MAX_BYTES / slice_stride) return false;
    uint64_t total = slice_stride * slices;
    uint64_t aligned_total = 0u;
    if (!sweet_texture_layout_align_up(total, SWEET_MTL_TEXTURE_LAYOUT_ALIGNMENT, aligned_total) ||
        !aligned_total || aligned_total > SWEET_MTL_TEXTURE_LAYOUT_MAX_BYTES) {
        return false;
    }

    plan.pixel_format = pixel_format;
    plan.texture_type = texture_type;
    plan.block_width = fm.block_width;
    plan.block_height = fm.block_height;
    plan.block_bytes = fm.block_bytes;
    plan.compressed = fm.compressed;
    plan.level_count = mipmap_level_count;
    plan.slice_count = (uint32_t)slices;
    plan.alignment = SWEET_MTL_TEXTURE_LAYOUT_ALIGNMENT;
    plan.slice_stride = slice_stride;
    plan.total_size = aligned_total;
    return true;
}

inline bool sweet_texture_layout_copy_from_linear(
    const SweetTextureLayoutPlan &plan,
    const void *linear_bytes,
    uint64_t linear_offset,
    uint64_t linear_bytes_per_row,
    uint64_t linear_bytes_per_image,
    void *texture_memory,
    uint64_t texture_slice,
    uint64_t texture_level,
    uint64_t origin_x,
    uint64_t origin_y,
    uint64_t origin_z,
    uint64_t region_w,
    uint64_t region_h,
    uint64_t region_d)
{
    if (!linear_bytes || !texture_memory) return false;
    if (texture_slice >= plan.slice_count || texture_level >= plan.level_count) return false;
    if (region_w == 0u || region_h == 0u || region_d == 0u) return true;

    const SweetTextureLayoutLevel &lv = plan.levels[texture_level];
    if (origin_x > lv.width || region_w > lv.width - origin_x ||
        origin_y > lv.height || region_h > lv.height - origin_y ||
        origin_z > lv.depth || region_d > lv.depth - origin_z) {
        return false;
    }
    if ((origin_x % plan.block_width) != 0u || (origin_y % plan.block_height) != 0u) return false;

    uint64_t bx = origin_x / plan.block_width;
    uint64_t by = origin_y / plan.block_height;
    uint64_t bw = (region_w + plan.block_width - 1u) / plan.block_width;
    uint64_t bh = (region_h + plan.block_height - 1u) / plan.block_height;
    uint64_t copy_row_bytes = bw * plan.block_bytes;
    uint64_t src_bpr = linear_bytes_per_row ? linear_bytes_per_row : copy_row_bytes;
    if (src_bpr < copy_row_bytes) return false;
    uint64_t src_bpi = linear_bytes_per_image ? linear_bytes_per_image : (src_bpr * bh);
    if (region_d > 1u && src_bpi < src_bpr * bh) return false;

    uint64_t base_dst = texture_slice * plan.slice_stride + lv.offset;
    const uint8_t *src_base = static_cast<const uint8_t *>(linear_bytes) + linear_offset;
    uint8_t *dst_base = static_cast<uint8_t *>(texture_memory);

    for (uint64_t z = 0u; z < region_d; ++z) {
        uint64_t z_dst = base_dst + (origin_z + z) * lv.slice_image_bytes;
        const uint8_t *z_src = src_base + z * src_bpi;
        for (uint64_t r = 0u; r < bh; ++r) {
            uint64_t row_off = z_dst + (by + r) * lv.pitch + bx * plan.block_bytes;
            if (row_off > plan.total_size || copy_row_bytes > plan.total_size - row_off) return false;
            memcpy(dst_base + row_off, z_src + r * src_bpr, (size_t)copy_row_bytes);
        }
    }
    return true;
}

inline bool sweet_texture_layout_copy_to_linear(
    const SweetTextureLayoutPlan &plan,
    const void *texture_memory,
    uint64_t texture_slice,
    uint64_t texture_level,
    uint64_t origin_x,
    uint64_t origin_y,
    uint64_t origin_z,
    uint64_t region_w,
    uint64_t region_h,
    uint64_t region_d,
    void *linear_bytes,
    uint64_t linear_offset,
    uint64_t linear_bytes_per_row,
    uint64_t linear_bytes_per_image)
{
    if (!linear_bytes || !texture_memory) return false;
    if (texture_slice >= plan.slice_count || texture_level >= plan.level_count) return false;
    if (region_w == 0u || region_h == 0u || region_d == 0u) return true;

    const SweetTextureLayoutLevel &lv = plan.levels[texture_level];
    if (origin_x > lv.width || region_w > lv.width - origin_x ||
        origin_y > lv.height || region_h > lv.height - origin_y ||
        origin_z > lv.depth || region_d > lv.depth - origin_z) {
        return false;
    }
    if ((origin_x % plan.block_width) != 0u || (origin_y % plan.block_height) != 0u) return false;

    uint64_t bx = origin_x / plan.block_width;
    uint64_t by = origin_y / plan.block_height;
    uint64_t bw = (region_w + plan.block_width - 1u) / plan.block_width;
    uint64_t bh = (region_h + plan.block_height - 1u) / plan.block_height;
    uint64_t copy_row_bytes = bw * plan.block_bytes;
    uint64_t dst_bpr = linear_bytes_per_row ? linear_bytes_per_row : copy_row_bytes;
    if (dst_bpr < copy_row_bytes) return false;
    uint64_t dst_bpi = linear_bytes_per_image ? linear_bytes_per_image : (dst_bpr * bh);
    if (region_d > 1u && dst_bpi < dst_bpr * bh) return false;

    uint64_t base_src = texture_slice * plan.slice_stride + lv.offset;
    const uint8_t *src_base = static_cast<const uint8_t *>(texture_memory);
    uint8_t *dst_base = static_cast<uint8_t *>(linear_bytes) + linear_offset;

    for (uint64_t z = 0u; z < region_d; ++z) {
        uint64_t z_src = base_src + (origin_z + z) * lv.slice_image_bytes;
        uint8_t *z_dst = dst_base + z * dst_bpi;
        for (uint64_t r = 0u; r < bh; ++r) {
            uint64_t row_off = z_src + (by + r) * lv.pitch + bx * plan.block_bytes;
            if (row_off > plan.total_size || copy_row_bytes > plan.total_size - row_off) return false;
            memcpy(z_dst + r * dst_bpr, src_base + row_off, (size_t)copy_row_bytes);
        }
    }
    return true;
}
