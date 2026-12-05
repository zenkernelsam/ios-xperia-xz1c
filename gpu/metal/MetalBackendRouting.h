/* SPDX-License-Identifier: BSD-2-Clause */
/* M5 per-pipeline backend routing gate (default GLES; opt-in SWEET_METAL_BACKEND=gallium). */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "../sweetgl/metal_gallium_kms.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Matches NmAirFuncConstType & NM_AIR_FC_MAKE_TYPE in air_to_nir_cabi.h without
 * requiring LLVM or internal compiler headers on the gpu/metal/ side. */
#define SWEET_MTL_FC_MAKE_TYPE(base, comps) \
    (((uint32_t)(base) & 0xFFu) | (((uint32_t)(comps) > 1u) ? (((uint32_t)(comps) & 0xFFu) << 8) : 0u))

typedef enum SweetMetalRoutingDecision {
    SWEET_METAL_ROUTE_GLES          = 0, /* Default policy: zero Gallium calls */
    SWEET_METAL_ROUTE_GALLIUM       = 1, /* Opt-in gallium pipeline created */
    SWEET_METAL_ROUTE_FALLBACK_GLES = 2, /* Contract-7 / bridge fallback to ESSL->GLES3 */
} SweetMetalRoutingDecision;

/* Converts Apple MTLDataType scalar/vector enum values into NmAirFuncConstType.
 * Returns false for unsupported or non-scalar/vector data types. */
static inline bool sweet_metal_mtl_datatype_to_nm_fc_type(uint32_t mtl_type,
                                                          uint32_t *out_nm_type,
                                                          uint32_t *out_bytes)
{
    static const struct {
        uint32_t first;
        uint32_t nm_base;
        uint32_t elem_bytes;
    } k_groups[] = {
        { 3u,  8u, 4u}, /* float1..4  -> NM_AIR_FC_FLOAT  */
        {16u,  9u, 2u}, /* half1..4   -> NM_AIR_FC_HALF   */
        {29u,  6u, 4u}, /* int1..4    -> NM_AIR_FC_INT32  */
        {33u,  7u, 4u}, /* uint1..4   -> NM_AIR_FC_UINT32 */
        {37u,  4u, 2u}, /* short1..4  -> NM_AIR_FC_INT16  */
        {41u,  5u, 2u}, /* ushort1..4 -> NM_AIR_FC_UINT16 */
        {45u,  2u, 1u}, /* char1..4   -> NM_AIR_FC_INT8   */
        {49u,  3u, 1u}, /* uchar1..4  -> NM_AIR_FC_UINT8  */
        {53u,  1u, 1u}, /* bool1..4   -> NM_AIR_FC_BOOL   */
        {81u, 10u, 8u}, /* long1..4   -> NM_AIR_FC_INT64  */
        {85u, 11u, 8u}, /* ulong1..4  -> NM_AIR_FC_UINT64 */
    };
    if (!out_nm_type || !out_bytes)
        return false;
    for (size_t i = 0u; i < sizeof(k_groups) / sizeof(k_groups[0]); ++i) {
        if (mtl_type >= k_groups[i].first && mtl_type < k_groups[i].first + 4u) {
            uint32_t comps = (mtl_type - k_groups[i].first) + 1u;
            *out_nm_type = SWEET_MTL_FC_MAKE_TYPE(k_groups[i].nm_base, comps);
            *out_bytes = k_groups[i].elem_bytes * comps;
            return true;
        }
    }
    return false;
}

typedef struct SweetMetalRoutingOps {
    SweetMetalGalliumBackendPolicy (*select_policy)(const char *env_val);
    int (*ensure_ready)(void);
    int (*compute_create_with_fc)(const uint8_t *air_bytes, size_t air_size,
                                  const char *entry_name, const uint32_t local_size[3],
                                  const SweetMetalFuncConst *fcs, uint32_t fc_count,
                                  SweetMetalGalliumComputePipeline **out_pipeline,
                                  char *error, size_t error_bytes);
    int (*render_create_with_fc)(const uint8_t *vs_bytes, size_t vs_size, const char *vs_name,
                                 const SweetMetalFuncConst *vs_fcs, uint32_t vs_fc_count,
                                 const uint8_t *fs_bytes, size_t fs_size, const char *fs_name,
                                 const SweetMetalFuncConst *fs_fcs, uint32_t fs_fc_count,
                                 const SweetRenderPipelineConfig *config,
                                 SweetMetalGalliumRenderPipeline **out_pipeline,
                                 char *error, size_t error_bytes);
} SweetMetalRoutingOps;

static inline SweetMetalRoutingOps sweet_metal_default_routing_ops(void)
{
    SweetMetalRoutingOps ops = {
        .select_policy = sweetgl_metal_select_backend_policy,
        .ensure_ready = sweetgl_metal_gallium_ensure_ready,
        .compute_create_with_fc = sweetgl_metal_air_compute_create_with_fc,
        .render_create_with_fc = sweetgl_metal_air_render_create_with_fc,
    };
    return ops;
}

static inline SweetMetalRoutingDecision sweet_metal_route_compute(
    const SweetMetalRoutingOps *ops, const char *env_override,
    const uint8_t *air_bytes, size_t air_size, const char *entry_name,
    const uint32_t local_size[3], const SweetMetalFuncConst *fcs, uint32_t fc_count,
    SweetMetalGalliumComputePipeline **out_pipeline, char *error, size_t error_bytes)
{
    if (out_pipeline) *out_pipeline = NULL;
    if (error && error_bytes) error[0] = '\0';
    if (!ops || !ops->select_policy)
        return SWEET_METAL_ROUTE_GLES;
    if (ops->select_policy(env_override) != SWEET_MG_BACKEND_GALLIUM)
        return SWEET_METAL_ROUTE_GLES;
    if (!ops->ensure_ready || !ops->compute_create_with_fc || !out_pipeline)
        return SWEET_METAL_ROUTE_FALLBACK_GLES;
    if (ops->ensure_ready() != SWEET_MG_OK)
        return SWEET_METAL_ROUTE_FALLBACK_GLES;
    int rc = ops->compute_create_with_fc(air_bytes, air_size, entry_name, local_size,
                                         fcs, fc_count, out_pipeline, error, error_bytes);
    if (rc == SWEET_MG_OK && *out_pipeline != NULL)
        return SWEET_METAL_ROUTE_GALLIUM;
    *out_pipeline = NULL;
    return SWEET_METAL_ROUTE_FALLBACK_GLES;
}

static inline SweetMetalRoutingDecision sweet_metal_route_render(
    const SweetMetalRoutingOps *ops, const char *env_override,
    bool eligible_for_gallium,
    const uint8_t *vs_bytes, size_t vs_size, const char *vs_name,
    const SweetMetalFuncConst *vs_fcs, uint32_t vs_fc_count,
    const uint8_t *fs_bytes, size_t fs_size, const char *fs_name,
    const SweetMetalFuncConst *fs_fcs, uint32_t fs_fc_count,
    const SweetRenderPipelineConfig *config,
    SweetMetalGalliumRenderPipeline **out_pipeline, char *error, size_t error_bytes)
{
    if (out_pipeline) *out_pipeline = NULL;
    if (error && error_bytes) error[0] = '\0';
    if (!ops || !ops->select_policy)
        return SWEET_METAL_ROUTE_GLES;
    if (ops->select_policy(env_override) != SWEET_MG_BACKEND_GALLIUM)
        return SWEET_METAL_ROUTE_GLES;
    if (!eligible_for_gallium || !ops->ensure_ready || !ops->render_create_with_fc || !out_pipeline)
        return SWEET_METAL_ROUTE_FALLBACK_GLES;
    if (ops->ensure_ready() != SWEET_MG_OK)
        return SWEET_METAL_ROUTE_FALLBACK_GLES;
    int rc = ops->render_create_with_fc(vs_bytes, vs_size, vs_name, vs_fcs, vs_fc_count,
                                        fs_bytes, fs_size, fs_name, fs_fcs, fs_fc_count,
                                        config, out_pipeline, error, error_bytes);
    if (rc == SWEET_MG_OK && *out_pipeline != NULL)
        return SWEET_METAL_ROUTE_GALLIUM;
    *out_pipeline = NULL;
    return SWEET_METAL_ROUTE_FALLBACK_GLES;
}

#ifdef __cplusplus
}
#endif
