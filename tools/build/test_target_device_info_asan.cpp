
#include "MetalDeviceCapabilities.h"
#include "MetalQueueState.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

static int g_checks = 0;
#define CHECK(cond) do { assert(cond); ++g_checks; } while (0)

int main() {
    // 1. Regression test for SpringBoard Stage 3 SIGSEGV far=0x10
    const SweetMTLTargetDeviceInfo *info = sweet_metal_device_target_info();
    CHECK(info != nullptr);
    CHECK(info == sweet_metal_device_target_info());

    const uint8_t *raw = reinterpret_cast<const uint8_t *>(info);
    uint32_t drv_ver = 0;
    std::memcpy(&drv_ver, raw + 0x08, sizeof(drv_ver));
    CHECK(drv_ver == info->driverVersion);
    CHECK(drv_ver == 0u);

    const char *dev_name_at_0x10 = nullptr;
    std::memcpy(&dev_name_at_0x10, raw + 0x10, sizeof(dev_name_at_0x10));
    CHECK(dev_name_at_0x10 != nullptr);
    CHECK(dev_name_at_0x10 == info->deviceName);
    CHECK(std::strcmp(dev_name_at_0x10, "Adreno_540_SweetScatter") == 0);

    size_t name_len = std::strlen(dev_name_at_0x10);
    CHECK(name_len > 0 && name_len < 64);
    for (size_t i = 0; i < name_len; ++i) {
        char c = dev_name_at_0x10[i];
        CHECK(c != ' ' && c != '/' && c != '\\' && c != '\t' && c != '\n');
    }

    char path_buf[256] = {};
    int n = std::snprintf(path_buf, sizeof(path_buf), "%s/pipelines.%s",
                          "/System/Library/PrivateFrameworks/SiriUICore.framework/OrbViewPipelines",
                          dev_name_at_0x10);
    CHECK(n > 0 && static_cast<size_t>(n) < sizeof(path_buf));
    CHECK(std::strstr(path_buf, "pipelines.Adreno_540_SweetScatter") != nullptr);

    // 2. Existing FD540 limits & capabilities regression checks
    SweetMTLDeviceLimits16 limits = {};
    sweet_metal_device_fill_fd540_limits(&limits);
    CHECK(limits.maxColorAttachments == 4u);
    CHECK(limits.maxBufferLength == SWEET_MTL_FD540_MAX_BUFFER_BYTES);
    CHECK(limits.maxComputeThreadgroupMemory == SWEET_MTL_FD540_MAX_TGMEM_BYTES);
    CHECK(sweet_metal_device_supports_gpu_family(1001));
    CHECK(sweet_metal_device_supports_gpu_family(1003));
    CHECK(!sweet_metal_device_supports_gpu_family(1004));
    CHECK(sweet_metal_device_supports_feature_set(0u));
    CHECK(!sweet_metal_device_supports_counter_sampling(0u));

    // 3. Existing QueueSPIState & CommandBufferSPIState regression checks
    SweetMetal::QueueSPIState qspi;
    CHECK(qspi.gpuPriority == SweetMetal::kGPUPriorityNormal);
    CHECK(qspi.setGPUPriority(4u, 1u));
    CHECK(qspi.gpuPriority == 4u && qspi.gpuPriorityOffset == 1u);
    CHECK(!qspi.setGPUPriority(6u, 0u));
    CHECK(qspi.gpuPriority == 4u);
    qspi.setBackgroundTrackingPID(-5);
    CHECK(qspi.backgroundTrackingPID == 0);

    SweetMetal::CommandBufferSPIState cbspi;
    cbspi.setResourceGroupCount(100u);
    CHECK(cbspi.resourceGroupCount == SweetMetal::kMaxResourceGroups);
    cbspi.dropResourceGroups(10u);
    CHECK(cbspi.resourceGroupCount == SweetMetal::kMaxResourceGroups - 10u);

    std::printf("ALL_TESTS_PASSED checks=%d\n", g_checks);
    return 0;
}
