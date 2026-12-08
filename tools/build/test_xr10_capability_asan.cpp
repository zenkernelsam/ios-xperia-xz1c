// SPDX-License-Identifier: BSD-2-Clause
// Host ASan+UBSan regression test for AegirPoster Stage 4 sig 6 fix:
// QuartzCore -[CAMetalLayer setPixelFormat:] -> layer_private_check_pixel_format()
// raises CAMetalLayerInvalid ("unsupported extended range format") if
// -[MTLDevice supportsExtendedXR10Formats] returns NO for XR10 formats (552-555).
#include "MetalDeviceCapabilities.h"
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
    // 1. Device capability must report XR10 support so CAMetalLayer accepts 552..555
    CHECK(sweet_metal_device_supports_extended_xr10_formats() == true);

    // 2. Conservative non-XR10 capability boundaries remain intact
    CHECK(sweet_metal_device_supports_gpu_family(1001) == true);  // Apple1
    CHECK(sweet_metal_device_supports_gpu_family(1003) == true);  // Apple3
    CHECK(sweet_metal_device_supports_gpu_family(1006) == false); // Apple6
    CHECK(sweet_metal_device_supports_counter_sampling(0) == false);
    const SweetMTLTargetDeviceInfo *info = sweet_metal_device_target_info();
    CHECK(info != nullptr && info->deviceName != nullptr && std::strcmp(info->deviceName, "Adreno_540_SweetScatter") == 0);

    // 3. All four extended XR10 formats (BGRA10_XR[552], BGRA10_XR_sRGB[553],
    //    BGR10_XR[554], BGR10_XR_sRGB[555]) must be backed by both MetalTextureRules.h
    //    and MetalTextureLayoutRules.h with lossless linear round-trip copy.
    const uint32_t xr_formats[4] = {552u, 553u, 554u, 555u};
    const uint32_t expected_bpe[4] = {8u, 8u, 4u, 4u};
    for (int i = 0; i < 4; ++i) {
        const uint32_t fmt = xr_formats[i];
        const uint32_t bpe = expected_bpe[i];
        CHECK(sweet_texture_pixel_bytes(fmt) == bpe);

        const uint64_t w = 720u, h = 1280u;
        const uint64_t pitch = (w * bpe + 63u) & ~UINT64_C(63);
        SweetTextureLayout layout = {};
        CHECK(sweet_texture_layout(w, h, fmt, 0u, pitch, UINT64_C(256) << 20, layout));
        CHECK(layout.width == w && layout.height == h && layout.bytes_per_pixel == bpe);
        CHECK((layout.pitch & 63u) == 0u && layout.bytes == pitch * h);

        SweetTextureLayout levels[15];
        uint64_t chain_bytes = 0;
        CHECK(sweet_texture_chain(w, h, fmt, 0u, pitch, 1u, UINT64_C(256) << 20, levels, chain_bytes));
        CHECK(chain_bytes == layout.bytes);

        // Small 32x16 XR10 texture layout + linear copy round-trip
        SweetTextureLayoutPlan plan = {};
        CHECK(sweet_texture_layout_build(2u, fmt, 32u, 16u, 1u, 1u, 1u, 1u, plan));
        CHECK(!plan.compressed && plan.block_bytes == bpe);
        CHECK(plan.alignment == 64u && plan.total_size >= 32u * 16u * bpe);

        std::vector<uint8_t> tex_mem(plan.total_size, 0xA5u);
        std::vector<uint8_t> src(32u * 16u * bpe);
        for (size_t k = 0; k < src.size(); ++k)
            src[k] = static_cast<uint8_t>((k * 23u + static_cast<size_t>(i) * 7u + 1u) & 0xFFu);
        CHECK(sweet_texture_layout_copy_from_linear(
            plan, src.data(), 0u, 32u * bpe, 0u, tex_mem.data(), 0u, 0u, 0u, 0u, 0u, 32u, 16u, 1u));
        std::vector<uint8_t> dst(src.size(), 0u);
        CHECK(sweet_texture_layout_copy_to_linear(
            plan, tex_mem.data(), 0u, 0u, 0u, 0u, 0u, 32u, 16u, 1u, dst.data(), 0u, 32u * bpe, 0u));
        CHECK(dst == src);
    }

    std::printf("test_xr10_capability_asan: PASS (%d checks)\n", g_checks);
    return 0;
}
