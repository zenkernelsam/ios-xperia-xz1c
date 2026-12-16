/* SPDX-License-Identifier: BSD-2-Clause
 * Lock Screen (CoverSheet / CoverSheetKit) geometry policy for
 * Sony Xperia XZ1 Compact (lilac, native 360x640@2x = 720x1280 flat LCD).
 *
 * Root causes fixed (verified on Wave 41 silicon GLAYOUT + scanout):
 *   1) Top Date / Time overlap: CSProminentLayoutController falls back on
 *      unmapped 360x640 pt and places subtitle (y=79+5=84 pt, h=26.5 pt)
 *      directly on top of time (y=84 pt, h=100.242 pt).
 *      Fix: subtitle top -> 44.0 pt (24 pt below 20 pt flat status bar),
 *      time top -> >= 86.0 pt (>= 10.5 pt visual gap, 0 overlap).
 *   2) Bottom Flashlight / Camera off-screen: CSQuickActionsView places
 *      quick-action buttons outside 360x640 pt (0 bright pixels in
 *      y=1050..1280 px).
 *      Fix: _insetX = 36.0 pt, _insetY = 36.0 pt, and explicit frame clamp
 *      putting 50x50 pt buttons at (36, 554) and (274, 554) pt
 *      (= [72..172, 1108..1208] px and [548..648, 1108..1208] px), cleanly
 *      above the 627 pt (1254 px) Home indicator bar.
 *
 * Safety & compatibility invariants:
 *   - Active ONLY when GEO_FIX=1, exact native 360x640@2x (720x1280), and
 *     GEO_LOCKSCREEN is absent or "1" (opt-out via GEO_LOCKSCREEN=0).
 *   - Zero cmdline byte overhead (uses existing GEO_FIX=1).
 *   - NEVER modifies SpringBoard Home Screen grid/dock/widget layout.
 */
#pragma once

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SWEET_LS_PANEL_W_PT              360.0
#define SWEET_LS_PANEL_H_PT              640.0
#define SWEET_LS_SCALE                   2.0
#define SWEET_LS_STATUS_BAR_H_PT         20.0
#define SWEET_LS_SUBTITLE_TOP_Y_PT       44.0
#define SWEET_LS_SUBTITLE_DEFAULT_H_PT   26.5
#define SWEET_LS_SUBTITLE_INNER_OFF_PT   5.0
#define SWEET_LS_MIN_DATE_TIME_GAP_PT    10.0
#define SWEET_LS_TIME_TOP_Y_PT           86.0
#define SWEET_LS_TIME_DEFAULT_H_PT       100.242
#define SWEET_LS_COMPLICATION_GAP_PT     8.0
#define SWEET_LS_QUICK_INSET_X_PT        36.0
#define SWEET_LS_QUICK_INSET_Y_PT        36.0
#define SWEET_LS_QUICK_BTN_DEFAULT_PT    50.0
#define SWEET_LS_QUICK_BTN_MIN_PT        36.0
#define SWEET_LS_QUICK_BTN_MAX_PT        64.0
#define SWEET_LS_SIDE_MARGIN_MIN_PT      12.0
#define SWEET_LS_FRAME_EPS_PT            0.5

typedef struct SweetGeoRect {
    double x;
    double y;
    double w;
    double h;
} SweetGeoRect;

static inline int sweet_geo_lockscreen_mode(const char *env_val)
{
    if (!env_val || strcmp(env_val, "1") == 0)
        return 1;
    if (strcmp(env_val, "0") == 0)
        return 0;
    return -1;
}

static inline bool sweet_geo_ls_rect_finite(SweetGeoRect r)
{
    return isfinite(r.x) && isfinite(r.y) && isfinite(r.w) && isfinite(r.h) &&
           fabs(r.x) <= 32768.0 && fabs(r.y) <= 32768.0 &&
           r.w >= 0.0 && r.h >= 0.0 && r.w <= 32768.0 && r.h <= 32768.0;
}

static inline bool sweet_geo_ls_rect_differs(SweetGeoRect a, SweetGeoRect b)
{
    return fabs(a.x - b.x) > SWEET_LS_FRAME_EPS_PT ||
           fabs(a.y - b.y) > SWEET_LS_FRAME_EPS_PT ||
           fabs(a.w - b.w) > SWEET_LS_FRAME_EPS_PT ||
           fabs(a.h - b.h) > SWEET_LS_FRAME_EPS_PT;
}

static inline double sweet_geo_ls_subtitle_top_y(
    double orig_y, bool native_screen, const char *ls_env, bool *did_adjust)
{
    if (did_adjust)
        *did_adjust = false;
    if (!native_screen || sweet_geo_lockscreen_mode(ls_env) != 1)
        return orig_y;
    if (did_adjust)
        *did_adjust = (!isfinite(orig_y) || fabs(orig_y - SWEET_LS_SUBTITLE_TOP_Y_PT) > SWEET_LS_FRAME_EPS_PT);
    return SWEET_LS_SUBTITLE_TOP_Y_PT;
}

static inline double sweet_geo_ls_time_top_y(
    double orig_y, double subtitle_top_y, double subtitle_h,
    bool native_screen, const char *ls_env, bool *did_adjust)
{
    if (did_adjust)
        *did_adjust = false;
    if (!native_screen || sweet_geo_lockscreen_mode(ls_env) != 1)
        return orig_y;
    double sub_y = (isfinite(subtitle_top_y) && subtitle_top_y >= SWEET_LS_STATUS_BAR_H_PT && subtitle_top_y <= 120.0)
                       ? subtitle_top_y
                       : SWEET_LS_SUBTITLE_TOP_Y_PT;
    double sub_h = (isfinite(subtitle_h) && subtitle_h >= 16.0 && subtitle_h <= 60.0)
                       ? subtitle_h
                       : SWEET_LS_SUBTITLE_DEFAULT_H_PT;
    double min_top = sub_y + sub_h + SWEET_LS_SUBTITLE_INNER_OFF_PT + SWEET_LS_MIN_DATE_TIME_GAP_PT;
    double target = (min_top > SWEET_LS_TIME_TOP_Y_PT) ? min_top : SWEET_LS_TIME_TOP_Y_PT;
    if (did_adjust)
        *did_adjust = (!isfinite(orig_y) || fabs(orig_y - target) > SWEET_LS_FRAME_EPS_PT);
    return target;
}

static inline double sweet_geo_ls_complication_top_y(
    double orig_y, double time_top_y, double time_h,
    bool native_screen, const char *ls_env, bool *did_adjust)
{
    if (did_adjust)
        *did_adjust = false;
    if (!native_screen || sweet_geo_lockscreen_mode(ls_env) != 1)
        return orig_y;
    double ty = (isfinite(time_top_y) && time_top_y >= SWEET_LS_TIME_TOP_Y_PT && time_top_y <= 240.0)
                    ? time_top_y
                    : SWEET_LS_TIME_TOP_Y_PT;
    double th = (isfinite(time_h) && time_h >= 40.0 && time_h <= 160.0)
                    ? time_h
                    : SWEET_LS_TIME_DEFAULT_H_PT;
    double min_y = ty + th + SWEET_LS_COMPLICATION_GAP_PT;
    double target = (isfinite(orig_y) && orig_y >= min_y && orig_y <= 460.0) ? orig_y : min_y;
    if (did_adjust)
        *did_adjust = (!isfinite(orig_y) || fabs(orig_y - target) > SWEET_LS_FRAME_EPS_PT);
    return target;
}

static inline double sweet_geo_ls_quick_inset_x(
    double orig_x, bool native_screen, const char *ls_env, bool *did_adjust)
{
    if (did_adjust)
        *did_adjust = false;
    if (!native_screen || sweet_geo_lockscreen_mode(ls_env) != 1)
        return orig_x;
    if (did_adjust)
        *did_adjust = (!isfinite(orig_x) || fabs(orig_x - SWEET_LS_QUICK_INSET_X_PT) > SWEET_LS_FRAME_EPS_PT);
    return SWEET_LS_QUICK_INSET_X_PT;
}

static inline double sweet_geo_ls_quick_inset_y(
    double orig_y, bool native_screen, const char *ls_env, bool *did_adjust)
{
    if (did_adjust)
        *did_adjust = false;
    if (!native_screen || sweet_geo_lockscreen_mode(ls_env) != 1)
        return orig_y;
    if (did_adjust)
        *did_adjust = (!isfinite(orig_y) || fabs(orig_y - SWEET_LS_QUICK_INSET_Y_PT) > SWEET_LS_FRAME_EPS_PT);
    return SWEET_LS_QUICK_INSET_Y_PT;
}

static inline void sweet_geo_ls_layout_header_frames(
    SweetGeoRect container,
    SweetGeoRect sub_in,
    SweetGeoRect time_in,
    bool native_screen,
    const char *ls_env,
    SweetGeoRect *sub_out,
    SweetGeoRect *time_out,
    bool *sub_changed,
    bool *time_changed)
{
    if (sub_out) *sub_out = sub_in;
    if (time_out) *time_out = time_in;
    if (sub_changed) *sub_changed = false;
    if (time_changed) *time_changed = false;
    if (!native_screen || sweet_geo_lockscreen_mode(ls_env) != 1)
        return;
    if (!sweet_geo_ls_rect_finite(container) || container.w < 200.0 || container.h < 200.0)
        return;
    if (!sweet_geo_ls_rect_finite(sub_in) || !sweet_geo_ls_rect_finite(time_in))
        return;
    if (sub_in.w <= 0.0 || sub_in.h <= 0.0 || time_in.w <= 0.0 || time_in.h <= 0.0)
        return;

    SweetGeoRect s = sub_in;
    SweetGeoRect t = time_in;

    s.y = SWEET_LS_SUBTITLE_TOP_Y_PT;
    double max_w = container.w - 2.0 * SWEET_LS_SIDE_MARGIN_MIN_PT;
    if (s.w > max_w)
        s.w = max_w;
    if (s.x < SWEET_LS_SIDE_MARGIN_MIN_PT || s.x + s.w > container.w - SWEET_LS_SIDE_MARGIN_MIN_PT)
        s.x = (container.w - s.w) * 0.5;

    double min_time_y = s.y + s.h + SWEET_LS_SUBTITLE_INNER_OFF_PT + SWEET_LS_MIN_DATE_TIME_GAP_PT;
    t.y = (min_time_y > SWEET_LS_TIME_TOP_Y_PT) ? min_time_y : SWEET_LS_TIME_TOP_Y_PT;
    if (t.w > max_w)
        t.w = max_w;
    if (t.x < SWEET_LS_SIDE_MARGIN_MIN_PT || t.x + t.w > container.w - SWEET_LS_SIDE_MARGIN_MIN_PT)
        t.x = (container.w - t.w) * 0.5;

    if (sub_out) *sub_out = s;
    if (time_out) *time_out = t;
    if (sub_changed) *sub_changed = sweet_geo_ls_rect_differs(sub_in, s);
    if (time_changed) *time_changed = sweet_geo_ls_rect_differs(time_in, t);
}

static inline void sweet_geo_ls_quick_action_frames(
    SweetGeoRect container,
    SweetGeoRect flash_in,
    SweetGeoRect cam_in,
    bool native_screen,
    const char *ls_env,
    SweetGeoRect *flash_out,
    SweetGeoRect *cam_out,
    bool *flash_changed,
    bool *cam_changed)
{
    if (flash_out) *flash_out = flash_in;
    if (cam_out) *cam_out = cam_in;
    if (flash_changed) *flash_changed = false;
    if (cam_changed) *cam_changed = false;
    if (!native_screen || sweet_geo_lockscreen_mode(ls_env) != 1)
        return;
    if (!sweet_geo_ls_rect_finite(container) || container.w < 200.0 || container.h < 200.0)
        return;
    if (!sweet_geo_ls_rect_finite(flash_in) || !sweet_geo_ls_rect_finite(cam_in))
        return;

    double fw = (flash_in.w >= SWEET_LS_QUICK_BTN_MIN_PT && flash_in.w <= SWEET_LS_QUICK_BTN_MAX_PT)
                    ? flash_in.w : SWEET_LS_QUICK_BTN_DEFAULT_PT;
    double fh = (flash_in.h >= SWEET_LS_QUICK_BTN_MIN_PT && flash_in.h <= SWEET_LS_QUICK_BTN_MAX_PT)
                    ? flash_in.h : SWEET_LS_QUICK_BTN_DEFAULT_PT;
    double cw = (cam_in.w >= SWEET_LS_QUICK_BTN_MIN_PT && cam_in.w <= SWEET_LS_QUICK_BTN_MAX_PT)
                    ? cam_in.w : SWEET_LS_QUICK_BTN_DEFAULT_PT;
    double ch = (cam_in.h >= SWEET_LS_QUICK_BTN_MIN_PT && cam_in.h <= SWEET_LS_QUICK_BTN_MAX_PT)
                    ? cam_in.h : SWEET_LS_QUICK_BTN_DEFAULT_PT;

    SweetGeoRect f = {
        container.x + SWEET_LS_QUICK_INSET_X_PT,
        container.y + container.h - SWEET_LS_QUICK_INSET_Y_PT - fh,
        fw,
        fh,
    };
    SweetGeoRect c = {
        container.x + container.w - SWEET_LS_QUICK_INSET_X_PT - cw,
        container.y + container.h - SWEET_LS_QUICK_INSET_Y_PT - ch,
        cw,
        ch,
    };

    if (flash_out) *flash_out = f;
    if (cam_out) *cam_out = c;
    if (flash_changed) *flash_changed = sweet_geo_ls_rect_differs(flash_in, f);
    if (cam_changed) *cam_changed = sweet_geo_ls_rect_differs(cam_in, c);
}

#ifdef __cplusplus
}
#endif
