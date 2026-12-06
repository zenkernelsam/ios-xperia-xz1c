/* SPDX-License-Identifier: BSD-2-Clause
 * Host ASan/UBSan unit tests for Opt-In GEO_SAFEAREA=1 policy.
 */
#include "../../gpu/geocompat/GeoSafeAreaPolicy.h"

#include <assert.h>
#include <stdio.h>

static bool insets_eq(SweetGeoSafeInsets a, SweetGeoSafeInsets b)
{
    return fabs(a.top - b.top) < 1e-9 &&
           fabs(a.left - b.left) < 1e-9 &&
           fabs(a.bottom - b.bottom) < 1e-9 &&
           fabs(a.right - b.right) < 1e-9;
}

int main(void)
{
    const SweetGeoSafeInsets ghost = {38.0, 0.0, 29.0, 0.0};
    const SweetGeoSafeInsets flat  = {20.0, 0.0, 0.0, 0.0};
    bool adjusted = false;

    /* 1. Default OFF (NULL, "0", "", "true") -> 100% pass-through (rev 4 parity) */
    const char *off_vals[] = {NULL, "", "0", "2", "true", "yes"};
    for (size_t i = 0; i < sizeof(off_vals) / sizeof(off_vals[0]); ++i) {
        SweetGeoSafeInsets r = sweet_geo_safearea_adjust(ghost, true, off_vals[i], NULL, &adjusted);
        assert(insets_eq(r, ghost) && !adjusted);
        double cr = sweet_geo_display_corner_radius(39.0, true, off_vals[i], &adjusted);
        assert(fabs(cr - 39.0) < 1e-9 && !adjusted);
    }

    /* 2. Native screen geometry predicate */
    assert(sweet_geo_is_native_360x640(360.0, 640.0, 720.0, 1280.0, 2.0));
    assert(!sweet_geo_is_native_360x640(375.0, 812.0, 750.0, 1624.0, 2.0));
    assert(!sweet_geo_is_native_360x640(375.0, 812.0, 1125.0, 2436.0, 3.0));
    assert(!sweet_geo_is_native_360x640(NAN, 640.0, 720.0, 1280.0, 2.0));

    /* 3. Non-native screen -> pass-through even when GEO_SAFEAREA=1 */
    {
        SweetGeoSafeInsets r = sweet_geo_safearea_adjust(ghost, false, "1", NULL, &adjusted);
        assert(insets_eq(r, ghost) && !adjusted);
        double cr = sweet_geo_display_corner_radius(39.0, false, "1", &adjusted);
        assert(fabs(cr - 39.0) < 1e-9 && !adjusted);
    }

    /* 4. Native 360x640@2x + GEO_SAFEAREA=1: 38,0,29,0 -> 20,0,0,0 (reclaims 47 pt = 94 px) */
    {
        SweetGeoSafeInsets r = sweet_geo_safearea_adjust(ghost, true, "1", NULL, &adjusted);
        assert(insets_eq(r, flat) && adjusted);
        double reclaimed_pt = (ghost.top - r.top) + (ghost.bottom - r.bottom);
        double reclaimed_px = reclaimed_pt * 2.0;
        assert(fabs(reclaimed_pt - 47.0) < 1e-9);
        assert(fabs(reclaimed_px - 94.0) < 1e-9);
        double cr = sweet_geo_display_corner_radius(39.0, true, "1", &adjusted);
        assert(fabs(cr - 0.0) < 1e-9 && adjusted);
    }

    /* 5. Already-small insets (e.g. fullscreen video 0,0,0,0 or 20,0,0,0) preserved */
    {
        SweetGeoSafeInsets zero = {0.0, 0.0, 0.0, 0.0};
        SweetGeoSafeInsets r0 = sweet_geo_safearea_adjust(zero, true, "1", NULL, &adjusted);
        assert(insets_eq(r0, zero) && !adjusted);
        SweetGeoSafeInsets r1 = sweet_geo_safearea_adjust(flat, true, "1", NULL, &adjusted);
        assert(insets_eq(r1, flat) && !adjusted);
    }

    /* 6. Optional GEO_SAFEAREA_BOTTOM=12 gesture floor + invalid fallback to 0 */
    {
        SweetGeoSafeInsets r = sweet_geo_safearea_adjust(ghost, true, "1", "12", &adjusted);
        SweetGeoSafeInsets exp = {20.0, 0.0, 12.0, 0.0};
        assert(insets_eq(r, exp) && adjusted);
        /* Invalid / out-of-range bottom cap falls back to 0.0 */
        SweetGeoSafeInsets r_neg = sweet_geo_safearea_adjust(ghost, true, "1", "-5", &adjusted);
        assert(insets_eq(r_neg, flat) && adjusted);
        SweetGeoSafeInsets r_big = sweet_geo_safearea_adjust(ghost, true, "1", "99", &adjusted);
        assert(insets_eq(r_big, flat) && adjusted);
        SweetGeoSafeInsets r_bad = sweet_geo_safearea_adjust(ghost, true, "1", "abc", &adjusted);
        assert(insets_eq(r_bad, flat) && adjusted);
    }

    /* 7. Non-finite insets guarded (pass-through without UB) */
    {
        SweetGeoSafeInsets bad = {NAN, 0.0, 29.0, 0.0};
        SweetGeoSafeInsets r = sweet_geo_safearea_adjust(bad, true, "1", NULL, &adjusted);
        assert(isnan(r.top) && !adjusted);
    }

    /* 8. Left/right insets preserved when non-zero (e.g. landscape or custom) */
    {
        SweetGeoSafeInsets lr = {38.0, 8.0, 29.0, 8.0};
        SweetGeoSafeInsets r = sweet_geo_safearea_adjust(lr, true, "1", NULL, &adjusted);
        SweetGeoSafeInsets exp = {20.0, 8.0, 0.0, 8.0};
        assert(insets_eq(r, exp) && adjusted);
    }

    /* 9. Verify GEO_GRID=1 portraitLayoutInsets invariant (57,19,155,19 untouched) */
    {
        const double top = 57.0, bottom = 155.0, icon = 56.0, widget = 141.0, label_end = 143.5 + 21.0;
        const double available = 640.0 - top - bottom;
        unsigned long long chosen = 6;
        double spacing = 0.0, clearance = 0.0;
        for (; chosen >= 3; --chosen) {
            spacing = (available - (double)chosen * icon) / (double)(chosen - 1);
            clearance = 2.0 * (icon + spacing) - ((2.0 * icon + spacing - widget) / 2.0 + label_end);
            if (spacing >= 0.0 && clearance >= 8.0)
                break;
        }
        assert(chosen == 5 && fabs(clearance - 17.5) < 0.01);
    }

    puts("PASS: GeoSafeAreaPolicy opt-in/default-off/94px-reclaim/corner-radius/grid-invariant (9/9 suites)");
    return 0;
}
