// SPDX-License-Identifier: BSD-2-Clause
// Offline host ASan/UBSan unit test for ram-r14 Stage 5 Metal SPI rules & selector coverage.
#include "../../gpu/metal/MetalStage5SPIRules.h"
#include <assert.h>
#include <fstream>
#include <stdio.h>
#include <string>

static std::string read_all(const char *path)
{
    std::ifstream ifs(path);
    assert(ifs.good());
    return std::string((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
}

static void test_threadgroup_memory_rules(void)
{
    assert(sweet_metal_threadgroup_memory_valid(0, 0, SWEET_MTL_FD540_MAX_THREADGROUP_MEM_BYTES));
    assert(sweet_metal_threadgroup_memory_valid(16, 0, SWEET_MTL_FD540_MAX_THREADGROUP_MEM_BYTES));
    assert(sweet_metal_threadgroup_memory_valid(32768, 30, SWEET_MTL_FD540_MAX_THREADGROUP_MEM_BYTES));
    assert(!sweet_metal_threadgroup_memory_valid(8, 0, SWEET_MTL_FD540_MAX_THREADGROUP_MEM_BYTES));
    assert(!sweet_metal_threadgroup_memory_valid(32784, 0, SWEET_MTL_FD540_MAX_THREADGROUP_MEM_BYTES));
    assert(!sweet_metal_threadgroup_memory_valid(16, 31, SWEET_MTL_FD540_MAX_THREADGROUP_MEM_BYTES));
}

static void test_blit_rules(void)
{
    assert(sweet_metal_blit_options_supported(0));
    assert(!sweet_metal_blit_options_supported(1));
    assert(!sweet_metal_blit_options_supported(4));

    uint32_t w = 0, h = 0, d = 0;
    assert(sweet_metal_blit_full_texture_dims(256, 128, 1, 256, 128, 1, 0, 0, &w, &h, &d));
    assert(w == 256 && h == 128 && d == 1);
    assert(sweet_metal_blit_full_texture_dims(256, 128, 1, 128, 64, 1, 2, 1, &w, &h, &d));
    assert(w == 64 && h == 32 && d == 1);
    assert(sweet_metal_blit_full_texture_dims(4, 2, 1, 4, 2, 1, 4, 4, &w, &h, &d));
    assert(w == 1 && h == 1 && d == 1);
    assert(!sweet_metal_blit_full_texture_dims(0, 128, 1, 256, 128, 1, 0, 0, &w, &h, &d));
    assert(!sweet_metal_blit_full_texture_dims(256, 128, 1, 256, 128, 1, 15, 0, &w, &h, &d));
}

static void test_render_and_depth_rules(void)
{
    assert(sweet_metal_render_buffer_offset_valid(1024, 0, 0));
    assert(sweet_metal_render_buffer_offset_valid(1024, 1020, 7));
    assert(!sweet_metal_render_buffer_offset_valid(1024, 1024, 0));
    assert(!sweet_metal_render_buffer_offset_valid(1024, 2, 0));
    assert(!sweet_metal_render_buffer_offset_valid(1024, 0, 8));

    assert(sweet_metal_render_viewport_count_valid(1));
    assert(sweet_metal_render_viewport_count_valid(16));
    assert(!sweet_metal_render_viewport_count_valid(0));
    assert(!sweet_metal_render_viewport_count_valid(17));

    assert(sweet_metal_depth_stencil_usage_allowed(SWEET_MTL_USAGE_RENDER_TARGET));
    assert(sweet_metal_depth_stencil_usage_allowed(SWEET_MTL_USAGE_RENDER_TARGET | SWEET_MTL_USAGE_SHADER_READ));
    assert(!sweet_metal_depth_stencil_usage_allowed(0));
    assert(!sweet_metal_depth_stencil_usage_allowed(SWEET_MTL_USAGE_SHADER_READ));
    assert(!sweet_metal_depth_stencil_usage_allowed(SWEET_MTL_USAGE_RENDER_TARGET | (1u << 1)));
}

static void test_selector_presence(void)
{
    std::string res = read_all("gpu/metal/MetalResources.mm");
    assert(res.find("didModifyRange:") != std::string::npos);
    assert(res.find("addDebugMarker:") != std::string::npos);
    assert(res.find("removeAllDebugMarkers") != std::string::npos);
    assert(res.find("class=buffer selector=%s") != std::string::npos);
    assert(res.find("newComputePipelineStateWithFunction:(id<MTLFunction>)function completionHandler:") != std::string::npos);
    assert(res.find("newRenderPipelineStateWithDescriptor:(MTLRenderPipelineDescriptor *)descriptor completionHandler:") != std::string::npos);

    std::string cq = read_all("gpu/metal/MetalCommandQueue.inc");
    assert(cq.find("computeCommandEncoderWithDispatchType:") != std::string::npos);
    assert(cq.find("computeCommandEncoderWithDescriptor:") != std::string::npos);
    assert(cq.find("blitCommandEncoderWithDescriptor:") != std::string::npos);
    assert(cq.find("commitAndWaitUntilCompleted") != std::string::npos);
    assert(cq.find("optimizeContentsForGPUAccess:") != std::string::npos);
    assert(cq.find("copyFromTexture:(id<MTLTexture>)sourceTexture toTexture:") != std::string::npos);
    assert(cq.find("options:(MTLBlitOption)options") != std::string::npos);

    std::string comp = read_all("gpu/metal/MetalCompute.inc");
    assert(comp.find("setThreadgroupMemoryLength:") != std::string::npos);
    assert(comp.find("memoryBarrierWithScope:") != std::string::npos);
    assert(comp.find("useHeap:") != std::string::npos);
    assert(comp.find("pushDebugGroup:") != std::string::npos);

    std::string ren = read_all("gpu/metal/MetalRender.inc");
    assert(ren.find("setVertexBufferOffset:") != std::string::npos);
    assert(ren.find("setFragmentBufferOffset:") != std::string::npos);
    assert(ren.find("setViewports:") != std::string::npos);
    assert(ren.find("setScissorRects:") != std::string::npos);
    assert(ren.find("setDepthBias:") != std::string::npos);
    assert(ren.find("setDepthClipMode:") != std::string::npos);
    assert(ren.find("setTriangleFillMode:") != std::string::npos);
    assert(ren.find("class=render_encoder selector=%s") != std::string::npos);
}

int main(void)
{
    test_threadgroup_memory_rules();
    test_blit_rules();
    test_render_and_depth_rules();
    test_selector_presence();
    printf("PASS test_ram_r14_stage5_spi_asan (4/4 test groups)\n");
    return 0;
}
