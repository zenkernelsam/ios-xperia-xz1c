/* SPDX-License-Identifier: BSD-2-Clause
 * Opt-in GEO_SAFEAREA=1 policy for Xperia XZ1 Compact (360x640@2x / 720x1280).
 *
 * Safety & compatibility invariants:
 *   1) Default OFF: when GEO_SAFEAREA is absent or != "1", 100% pass-through
 *      (identical to georead.dylib rev 4).
 *   2) Active ONLY on exact native 360x640@2x (720x1280) flat display.
 *   3) Narrows UIWindow safeAreaInsets from ghost-notch (38,0,29,0) to
 *      flat-bar (20,0,0,0) -> reclaims 18 pt top + 29 pt bottom = 47 pt (94 px).
 *   4) Optional bottom floor via GEO_SAFEAREA_BOTTOM (default 0, allowed 0..29)
 *      if gesture margin (e.g. 12 pt) is desired later.
 *   5) Returns 0.0 for UIScreen -_displayCornerRadius on flat LCD when active.
 *   6) NEVER touches SBIconListGridLayoutConfiguration.portraitLayoutInsets
 *      (preserves GEO_GRID=1 rows=5 / 17.5 pt widget label clearance).
 */
#pragma once

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SweetGeoSafeInsets {
    double top;
    double left;
    double bottom;
    double right;
} SweetGeoSafeInsets;

static inline bool sweet_geo_safearea_enabled_value(const char *env_val)
{
    return env_val != NULL && strcmp(env_val, "1") == 0;
}

static inline double sweet_geo_safearea_bottom_cap(const char *bottom_env)
{
    if (!bottom_env || !bottom_env[0])
        return 0.0;
    char *end = NULL;
    double val = strtod(bottom_env, &end);
    if (!end || *end != '\0' || !isfinite(val) || val < 0.0 || val > 29.0)
        return 0.0;
    return val;
}

static inline bool sweet_geo_is_native_360x640(double bw, double bh,
                                               double nw, double nh,
                                               double scale)
{
    return isfinite(bw) && isfinite(bh) && isfinite(nw) && isfinite(nh) && isfinite(scale) &&
           fabs(bw - 360.0) < 0.01 && fabs(bh - 640.0) < 0.01 &&
           fabs(nw - 720.0) < 0.01 && fabs(nh - 1280.0) < 0.01 &&
           fabs(scale - 2.0) < 0.01;
}

static inline SweetGeoSafeInsets sweet_geo_safearea_adjust(
    SweetGeoSafeInsets orig,
    bool native_screen,
    const char *geo_safearea_env,
    const char *bottom_env,
    bool *did_adjust)
{
    if (did_adjust)
        *did_adjust = false;
    if (!native_screen || !sweet_geo_safearea_enabled_value(geo_safearea_env))
        return orig;
    if (!isfinite(orig.top) || !isfinite(orig.left) ||
        !isfinite(orig.bottom) || !isfinite(orig.right))
        return orig;

    SweetGeoSafeInsets out = orig;
    const double top_cap = 20.0;
    const double bottom_cap = sweet_geo_safearea_bottom_cap(bottom_env);
    bool changed = false;

    if (out.top > top_cap) {
        out.top = top_cap;
        changed = true;
    }
    if (out.bottom > bottom_cap) {
        out.bottom = bottom_cap;
        changed = true;
    }
    if (did_adjust)
        *did_adjust = changed;
    return out;
}

static inline double sweet_geo_display_corner_radius(
    double orig_radius,
    bool native_screen,
    const char *geo_safearea_env,
    bool *did_adjust)
{
    if (did_adjust)
        *did_adjust = false;
    if (!native_screen || !sweet_geo_safearea_enabled_value(geo_safearea_env))
        return orig_radius;
    if (did_adjust)
        *did_adjust = (orig_radius != 0.0);
    return 0.0;
}

#ifdef __cplusplus
}
#endif
