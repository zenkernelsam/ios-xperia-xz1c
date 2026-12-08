#include "MetalTextureLayoutRules.h"
#include "MetalTextureRules.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

static int g_checks = 0;
#define CHECK(cond) do { assert(cond); ++g_checks; } while (0)

int main() {
    // 1. Standard BGRA8Unorm 2D mipmapped layout matches SweetTextureRules 64B pitch contract
    {
        SweetTextureLayoutPlan plan = {};
        CHECK(sweet_texture_layout_build(2, 80, 100, 64, 1, 1, 3, 1, plan));
        CHECK(plan.alignment == 64u);
        CHECK((plan.alignment & (plan.alignment - 1u)) == 0u);
        CHECK(plan.alignment >= sizeof(void *));
        CHECK(plan.block_width == 1u && plan.block_height == 1u && plan.block_bytes == 4u);
        CHECK(!plan.compressed);
        CHECK(plan.level_count == 3u && plan.slice_count == 1u);

        SweetTextureLayout legacy[15];
        uint64_t legacy_bytes = 0;
        uint64_t pitch0 = (100u * 4u + 63u) & ~UINT64_C(63);
        CHECK(sweet_texture_chain(100, 64, 80, 0, pitch0, 3, UINT64_C(256) << 20, legacy, legacy_bytes));
        for (uint32_t i = 0; i < 3; ++i) {
            CHECK(plan.levels[i].width == legacy[i].width);
            CHECK(plan.levels[i].height == legacy[i].height);
            CHECK(plan.levels[i].pitch == legacy[i].pitch);
            CHECK(plan.levels[i].offset == legacy[i].offset);
            CHECK(plan.levels[i].bytes == legacy[i].bytes);
        }
        CHECK(plan.total_size >= legacy_bytes);

        std::vector<uint8_t> tex_mem(plan.total_size, 0xCC);
        for (uint32_t lv = 0; lv < 3; ++lv) {
            uint32_t w = plan.levels[lv].width, h = plan.levels[lv].height;
            std::vector<uint8_t> src(w * h * 4u);
            for (size_t i = 0; i < src.size(); ++i) src[i] = static_cast<uint8_t>((i * 17u + lv * 31u + 3u) & 0xFFu);
            CHECK(sweet_texture_layout_copy_from_linear(
                plan, src.data(), 0, w * 4u, 0, tex_mem.data(), 0, lv, 0, 0, 0, w, h, 1));
            std::vector<uint8_t> dst(w * h * 4u, 0);
            CHECK(sweet_texture_layout_copy_to_linear(
                plan, tex_mem.data(), 0, lv, 0, 0, 0, w, h, 1, dst.data(), 0, w * 4u, 0));
            CHECK(dst == src);
        }
    }

    // 2. CoreUI ASTC 4x4 sRGB (186) & 8x8 sRGB/LDR (194, 204, 212) row-band copy simulation
    {
        const uint32_t astc_fmts[4] = {186u, 194u, 204u, 212u};
        const uint32_t bw_exp[4] = {4u, 8u, 4u, 8u};
        const uint32_t bh_exp[4] = {4u, 8u, 4u, 8u};
        for (int k = 0; k < 4; ++k) {
            SweetTextureLayoutPlan plan = {};
            CHECK(sweet_texture_layout_build(2, astc_fmts[k], 77, 53, 1, 1, 1, 1, plan));
            CHECK(plan.compressed);
            CHECK(plan.block_width == bw_exp[k] && plan.block_height == bh_exp[k] && plan.block_bytes == 16u);
            uint32_t bx = (77u + bw_exp[k] - 1u) / bw_exp[k];
            uint32_t by = (53u + bh_exp[k] - 1u) / bh_exp[k];
            CHECK(plan.levels[0].blocks_x == bx && plan.levels[0].blocks_y == by);
            uint32_t linear_bpr = bx * 16u;
            std::vector<uint8_t> tex_mem(plan.total_size, 0);
            std::vector<uint8_t> full_linear(linear_bpr * by);
            for (size_t i = 0; i < full_linear.size(); ++i) full_linear[i] = static_cast<uint8_t>((i * 29u + k) & 0xFFu);

            for (uint32_t row_blk = 0; row_blk < by; ++row_blk) {
                uint32_t oy = row_blk * bh_exp[k];
                uint32_t rh = (oy + bh_exp[k] <= 53u) ? bh_exp[k] : (53u - oy);
                CHECK(sweet_texture_layout_copy_from_linear(
                    plan, full_linear.data() + row_blk * linear_bpr, 0, linear_bpr, 0,
                    tex_mem.data(), 0, 0, 0, oy, 0, 77u, rh, 1u));
            }
            std::vector<uint8_t> readback(linear_bpr * by, 0);
            CHECK(sweet_texture_layout_copy_to_linear(
                plan, tex_mem.data(), 0, 0, 0, 0, 0, 77u, 53u, 1u,
                readback.data(), 0, linear_bpr, 0));
            CHECK(readback == full_linear);
        }
    }

    // 3. ETC2 / EAC / Cube / 3D support
    {
        SweetTextureLayoutPlan p_etc2 = {}, p_cube = {}, p_3d = {};
        CHECK(sweet_texture_layout_build(3, 178, 32, 32, 1, 4, 2, 1, p_etc2));
        CHECK(p_etc2.slice_count == 4u && p_etc2.level_count == 2u);
        CHECK(sweet_texture_layout_build(5, 115, 16, 16, 1, 1, 2, 1, p_cube));
        CHECK(p_cube.slice_count == 6u && p_cube.block_bytes == 8u);
        CHECK(sweet_texture_layout_build(7, 70, 8, 8, 4, 1, 2, 1, p_3d));
        CHECK(p_3d.levels[0].depth == 4u && p_3d.levels[1].depth == 2u);

        std::vector<uint8_t> mem3d(p_3d.total_size, 0);
        std::vector<uint8_t> vol(8u * 8u * 4u * 4u);
        for (size_t i = 0; i < vol.size(); ++i) vol[i] = static_cast<uint8_t>(i & 0xFFu);
        CHECK(sweet_texture_layout_copy_from_linear(
            p_3d, vol.data(), 0, 8u * 4u, 8u * 8u * 4u, mem3d.data(), 0, 0, 0, 0, 0, 8, 8, 4));
        std::vector<uint8_t> vol_out(vol.size(), 0);
        CHECK(sweet_texture_layout_copy_to_linear(
            p_3d, mem3d.data(), 0, 0, 0, 0, 0, 8, 8, 4, vol_out.data(), 0, 8u * 4u, 8u * 8u * 4u));
        CHECK(vol_out == vol);
    }

    // 4. Negative & boundary safety checks (zero UB / OOB)
    {
        SweetTextureLayoutPlan bad = {};
        CHECK(!sweet_texture_layout_build(2, 0, 64, 64, 1, 1, 1, 1, bad));
        CHECK(!sweet_texture_layout_build(2, 80, 0, 64, 1, 1, 1, 1, bad));
        CHECK(!sweet_texture_layout_build(2, 80, 64, 64, 1, 1, 10, 1, bad));
        CHECK(!sweet_texture_layout_build(99, 80, 64, 64, 1, 1, 1, 1, bad));
        CHECK(!sweet_texture_layout_build(2, 80, 16384, 16384, 1, 1, 1, 1, bad));

        SweetTextureLayoutPlan ok = {};
        CHECK(sweet_texture_layout_build(2, 186, 16, 16, 1, 1, 1, 1, ok));
        std::vector<uint8_t> buf(ok.total_size, 0);
        std::vector<uint8_t> src(256, 0xAB);
        CHECK(!sweet_texture_layout_copy_from_linear(ok, nullptr, 0, 64, 0, buf.data(), 0, 0, 0, 0, 0, 16, 16, 1));
        CHECK(!sweet_texture_layout_copy_from_linear(ok, src.data(), 0, 64, 0, nullptr, 0, 0, 0, 0, 0, 16, 16, 1));
        CHECK(!sweet_texture_layout_copy_from_linear(ok, src.data(), 0, 64, 0, buf.data(), 0, 0, 2, 0, 0, 4, 4, 1));
        CHECK(!sweet_texture_layout_copy_from_linear(ok, src.data(), 0, 64, 0, buf.data(), 0, 0, 12, 0, 0, 8, 4, 1));
        CHECK(!sweet_texture_layout_copy_from_linear(ok, src.data(), 0, 64, 0, buf.data(), 1, 0, 0, 0, 0, 16, 16, 1));
        CHECK(!sweet_texture_layout_copy_from_linear(ok, src.data(), 0, 64, 0, buf.data(), 0, 1, 0, 0, 0, 16, 16, 1));
        CHECK(!sweet_texture_layout_copy_from_linear(ok, src.data(), 0, 16, 0, buf.data(), 0, 0, 0, 0, 0, 16, 16, 1));
    }

    std::printf("ALL_TESTS_PASSED checks=%d\n", g_checks);
    return 0;
}
