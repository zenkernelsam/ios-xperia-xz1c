/* SPDX-License-Identifier: BSD-2-Clause */
/* Conservative, hardware-honest Adreno 540 (FD540) capability and limits declarations
 * backed by M5..M13 zero-fallback live verification on Sony Xperia XZ1 Compact (lilac).
 * Does NOT claim unsupported Apple3+ / tile-shader / tessellation / Metal3 features. */
#pragma once

#include "MetalDeviceLimits16.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SWEET_MTL_FD540_MAX_THREADS_X      512u
#define SWEET_MTL_FD540_MAX_THREADS_Y      512u
#define SWEET_MTL_FD540_MAX_THREADS_Z      64u
#define SWEET_MTL_FD540_MAX_TOTAL_THREADS  512u
#define SWEET_MTL_FD540_MAX_TGMEM_BYTES    32768u
#define SWEET_MTL_FD540_MAX_BUFFER_BYTES   (UINT64_C(256) << 20)

/* Matches iOS 16 <Metal/MTLDevice.h> MTLGPUFamily numeric values. */
static inline bool sweet_metal_device_supports_gpu_family(int64_t family)
{
    switch (family) {
    case 1001: /* MTLGPUFamilyApple1  */
    case 1002: /* MTLGPUFamilyApple2  */
    case 1003: /* MTLGPUFamilyApple3  */
    case 3001: /* MTLGPUFamilyCommon1 */
    case 3002: /* MTLGPUFamilyCommon2 */
        return true;
    default:
        return false;
    }
}

/* Adreno 540 does not expose Metal timestamp/stage counter sampling points. */
static inline bool sweet_metal_device_supports_counter_sampling(uint64_t sampling_point)
{
    (void)sampling_point;
    return false;
}

/* Matches iOS 16 <Metal/MTLDevice.h> MTLFeatureSet numeric values. */
static inline bool sweet_metal_device_supports_feature_set(uint64_t feature_set)
{
    switch (feature_set) {
    case 0u: /* MTLFeatureSet_iOS_GPUFamily1_v1 */
    case 1u: /* MTLFeatureSet_iOS_GPUFamily2_v1 */
    case 2u: /* MTLFeatureSet_iOS_GPUFamily1_v2 */
    case 3u: /* MTLFeatureSet_iOS_GPUFamily2_v2 */
    case 5u: /* MTLFeatureSet_iOS_GPUFamily1_v3 */
    case 6u: /* MTLFeatureSet_iOS_GPUFamily2_v3 */
    case 8u: /* MTLFeatureSet_iOS_GPUFamily1_v4 */
    case 9u: /* MTLFeatureSet_iOS_GPUFamily2_v4 */
        return true;
    default:
        return false;
    }
}

static inline void sweet_metal_device_fill_fd540_limits(SweetMTLDeviceLimits16 *limits)
{
    if (!limits)
        return;
    memset(limits, 0, sizeof(*limits));
    limits->maxFramebufferStorageBits                = 128u; /* 4 x 32-bit RGBA8 */
    limits->linearTextureArrayAlignmentBytes         = 64u;
    limits->linearTextureArrayAlignmentSlice         = 64u;
    limits->maxColorAttachments                      = 4u;
    limits->maxVertexAttributes                      = 16u;
    limits->maxVertexBuffers                         = 16u;
    limits->maxVertexTextures                        = 16u;
    limits->maxVertexSamplers                        = 16u;
    limits->maxVertexInlineDataSize                  = 4096u;
    limits->maxInterpolants                          = 16u;
    limits->maxFragmentBuffers                       = 16u;
    limits->maxFragmentTextures                      = 16u;
    limits->maxFragmentSamplers                      = 16u;
    limits->maxFragmentInlineDataSize                = 4096u;
    limits->maxComputeBuffers                        = 16u;
    limits->maxComputeTextures                       = 16u;
    limits->maxComputeSamplers                       = 16u;
    limits->maxComputeInlineDataSize                 = 4096u;
    limits->maxComputeLocalMemorySizes               = SWEET_MTL_FD540_MAX_TGMEM_BYTES;
    limits->maxTotalComputeThreadsPerThreadgroup     = SWEET_MTL_FD540_MAX_TOTAL_THREADS;
    limits->maxComputeThreadgroupMemory              = SWEET_MTL_FD540_MAX_TGMEM_BYTES;
    limits->maxLineWidth                             = 1.0f;
    limits->maxPointSize                             = 511.0f;
    limits->maxVisibilityQueryOffset                 = 65536u;
    limits->minConstantBufferAlignmentBytes          = 64u;
    limits->minBufferNoCopyAlignmentBytes            = 16384u;
    limits->maxTextureWidth1D                        = 16384u;
    limits->maxTextureWidth2D                        = 16384u;
    limits->maxTextureHeight2D                       = 16384u;
    limits->maxTextureWidth3D                        = 2048u;
    limits->maxTextureHeight3D                       = 2048u;
    limits->maxTextureDepth3D                        = 2048u;
    limits->maxTextureDimensionCube                  = 16384u;
    limits->maxTextureLayers                         = 2048u;
    limits->linearTextureAlignmentBytes              = 64u;
    limits->iosurfaceTextureAlignmentBytes           = 64u;
    limits->iosurfaceReadOnlyTextureAlignmentBytes   = 64u;
    limits->deviceLinearTextureAlignmentBytes        = 64u;
    limits->deviceLinearReadOnlyTextureAlignmentBytes = 64u;
    limits->maxFunctionConstantIndices               = 65536u;
    limits->maxComputeThreadgroupMemoryAlignmentBytes = 16u;
    limits->maxInterpolatedComponents                = 60u;
    limits->maxViewportCount                         = 16u;
    limits->maxVertexAmplificationFactor             = 1u;
    limits->maxVertexAmplificationCount              = 1u;
    limits->maxConstantBufferArguments               = 16u;
    limits->maxBufferLength                          = SWEET_MTL_FD540_MAX_BUFFER_BYTES;
}

#ifdef __cplusplus
}
#endif
