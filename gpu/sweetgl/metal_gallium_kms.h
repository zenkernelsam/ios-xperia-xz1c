/* SPDX-License-Identifier: BSD-2-Clause */
/* M5 KMS zero-copy resource view hooks and lazy Gallium bridge readiness. */
#pragma once

#include "MetalGalliumBridge.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Returns the process-wide sweet_drm KMS handle view hook table. */
const SweetMetalGalliumResourceHooks *sweetgl_metal_gallium_kms_hooks(void);

/* Lazily initializes MetalGalliumBridge over sweetgl_screen() and binds KMS
 * resource hooks. Never touches eagl.c or st_context current-context state. */
SWEET_METAL_GALLIUM_API int sweetgl_metal_gallium_ensure_ready(void);

#ifdef __cplusplus
}
#endif
