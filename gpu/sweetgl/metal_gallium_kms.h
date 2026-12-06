/* SPDX-License-Identifier: BSD-2-Clause */
/* M5 KMS zero-copy resource view hooks and lazy Gallium bridge readiness. */
#pragma once

#include "MetalGalliumBridge.h"
#include "MetalDepthAttachment.h"
#include "MetalStencilAttachment.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Returns the process-wide sweet_drm KMS handle view hook table. */
const SweetMetalGalliumResourceHooks *sweetgl_metal_gallium_kms_hooks(void);

/* Lazily initializes MetalGalliumBridge over sweetgl_screen() and binds KMS
 * resource hooks. Never touches eagl.c or st_context current-context state. */
SWEET_METAL_GALLIUM_API int sweetgl_metal_gallium_ensure_ready(void);

/* Native Gallium render-pass clear (color/depth/stencil) without touching GLES/eagl.c.
 * Returns SWEET_MG_OK on success or SWEET_MG_FALLBACK_GLES when unsupported (e.g. MSAA). */
SWEET_METAL_GALLIUM_API int sweetgl_metal_gallium_clear_render(
    const SweetRenderPass *pass,
    const SweetRenderDepthPass *depth,
    const SweetRenderStencilPass *stencil,
    uint32_t samples,
    uint32_t *sequence);

#ifdef __cplusplus
}
#endif
