/* tools/sweetgl: msm DRM emulation (sweet_drm.c) and its log. */
#ifndef SWEET_DRM_H
#define SWEET_DRM_H

#include <stdint.h>

/* A "DRM fd" for fd_device_new (dup of /dev/null), or -1 before SweetGPUScatter is ready. */
int sweet_drm_open(void);
int sweet_drm_wait_ready(uint32_t timeout_ms);

/* The kernel's mapping of the bo behind an msm mmap offset (MAP_FAILED if none). */
void *sweet_drm_bo_map(int fd, uint64_t offset);

/* A GEM handle for an IOSurface's memory: 0 or -errno. */
int sweet_drm_import_iosurface(uint32_t surface_id, uint64_t map, uint32_t *handle, uint64_t *size);

/* Exact kernel-verified backing size for a GEM handle (0 if unknown). */
uint64_t sweet_drm_bo_size(uint32_t handle);

/* printf-style line to the kernel log (writes to /dev/null are teed there). */
void sweet_drm_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

int sweet_drm_surface_sync(uint32_t handle);

#endif
