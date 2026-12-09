// SPDX-License-Identifier: BSD-2-Clause
// Offline host ASan/UBSan unit test for ram-r15 Stage 6 Metal SPI fixes & selector coverage.
#include "../../gpu/metal/MetalStage5SPIRules.h"
#include <assert.h>
#include <cmath>
#include <fstream>
#include <limits>
#include <stdio.h>
#include <string>

static std::string read_all(const char *path)
{
    std::ifstream ifs(path);
    assert(ifs.good());
    return std::string((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
}

static void test_sampler_rules(void)
{
    for (uint32_t m = 0; m <= 3; ++m) {
        assert(sweet_metal_sampler_address_mode_supported(m, false));
        assert(sweet_metal_sampler_address_mode_supported(m, true));
    }
    assert(!sweet_metal_sampler_address_mode_supported(4, false));
    assert(!sweet_metal_sampler_address_mode_supported(4, true));
    assert(!sweet_metal_sampler_address_mode_supported(5, false));
    assert(sweet_metal_sampler_address_mode_supported(5, true));
    assert(!sweet_metal_sampler_address_mode_supported(6, true));

    assert(sweet_metal_sampler_anisotropy_valid(1, false));
    assert(!sweet_metal_sampler_anisotropy_valid(2, false));
    assert(!sweet_metal_sampler_anisotropy_valid(0, true));
    assert(sweet_metal_sampler_anisotropy_valid(1, true));
    assert(sweet_metal_sampler_anisotropy_valid(8, true));
    assert(sweet_metal_sampler_anisotropy_valid(16, true));
    assert(!sweet_metal_sampler_anisotropy_valid(17, true));

    assert(sweet_metal_sampler_border_color_valid(0));
    assert(sweet_metal_sampler_border_color_valid(1));
    assert(sweet_metal_sampler_border_color_valid(2));
    assert(!sweet_metal_sampler_border_color_valid(3));

    /* Exact ABI parity with MetalGalliumBridge.h sweet_mg_pack_sampler_ext */
    assert(sweet_metal_sampler_pack_normalized(0, 1) == 1u);
    assert(sweet_metal_sampler_pack_normalized(0, 8) == (1u | (8u << 8u)));
    assert(sweet_metal_sampler_pack_normalized(2, 16) == (1u | (2u << 4u) | (16u << 8u)));
    assert(sweet_metal_sampler_pack_normalized(1, 1) == (1u | (1u << 4u) | (1u << 8u)));

    assert(sweet_metal_sampler_lod_clamp_valid(0.0f, 16.0f));
    assert(sweet_metal_sampler_lod_clamp_valid(2.5f, 2.5f));
    assert(!sweet_metal_sampler_lod_clamp_valid(4.0f, 2.0f));
    assert(!sweet_metal_sampler_lod_clamp_valid(std::numeric_limits<float>::quiet_NaN(), 1.0f));
    assert(!sweet_metal_sampler_lod_clamp_valid(0.0f, std::numeric_limits<float>::infinity()));
}

static void test_stage6_source_fixes(void)
{
    std::string ren = read_all("gpu/metal/MetalRender.inc");
    /* P0 bug fix: render encoder depth/stencil attachment must use sweet_metal_depth_stencil_usage_allowed */
    assert(ren.find("depth.usage==MTLTextureUsageRenderTarget") == std::string::npos);
    assert(ren.find("stencil.usage==MTLTextureUsageRenderTarget") == std::string::npos);
    assert(ren.find("sweet_metal_depth_stencil_usage_allowed((uint32_t)depth.usage)") != std::string::npos);
    assert(ren.find("sweet_metal_depth_stencil_usage_allowed((uint32_t)stencil.usage)") != std::string::npos);

    /* P0/P1 fix: SweetMTLSampler anisotropy + ClampToBorderColor + DNR */
    assert(ren.find("sweet_metal_sampler_address_mode_supported") != std::string::npos);
    assert(ren.find("sweet_metal_sampler_anisotropy_valid") != std::string::npos);
    assert(ren.find("sweet_metal_sampler_pack_normalized") != std::string::npos);
    assert(ren.find("class=sampler selector=%s") != std::string::npos);

    /* P1 fix: RenderEncoder sampler LOD clamp selectors */
    assert(ren.find("setVertexSamplerState:(id<MTLSamplerState>)sampler lodMinClamp:(float)lodMinClamp lodMaxClamp:(float)lodMaxClamp atIndex:(NSUInteger)index") != std::string::npos);
    assert(ren.find("setFragmentSamplerState:(id<MTLSamplerState>)sampler lodMinClamp:(float)lodMinClamp lodMaxClamp:(float)lodMaxClamp atIndex:(NSUInteger)index") != std::string::npos);
    assert(ren.find("setVertexSamplerStates:(const id<MTLSamplerState> *)samplers lodMinClamps:") != std::string::npos);
    assert(ren.find("setFragmentSamplerStates:(const id<MTLSamplerState> *)samplers lodMinClamps:") != std::string::npos);

    /* P1 fix: ComputeEncoder sampler LOD clamp & stageInRegion selectors */
    std::string comp = read_all("gpu/metal/MetalCompute.inc");
    assert(comp.find("setSamplerState:(id<MTLSamplerState>)sampler lodMinClamp:(float)lodMinClamp lodMaxClamp:(float)lodMaxClamp atIndex:(NSUInteger)index") != std::string::npos);
    assert(comp.find("setSamplerStates:(const id<MTLSamplerState> *)samplers lodMinClamps:") != std::string::npos);
    assert(comp.find("setStageInRegion:(MTLRegion)region") != std::string::npos);

    /* P1 fix: DepthStencilState DNR diagnostic */
    std::string ds = read_all("gpu/metal/MetalDepthStencilState.inc");
    assert(ds.find("class=depth_stencil selector=%s") != std::string::npos);
}

int main(void)
{
    test_sampler_rules();
    test_stage6_source_fixes();
    printf("PASS test_ram_r15_stage6_spi_asan (2/2 test groups)\n");
    return 0;
}
