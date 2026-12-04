/* SPDX-License-Identifier: BSD-2-Clause
 * Read-only observer for CollectionsPoster (wallpaper 7400) rendering,
 * image decoding, CoreAnimation package loading, Metal, and PUIImageEncoder.
 * Strictly preserves all original arguments, returns, errors, exceptions,
 * errno, and cache/UI policy. Every emitted line stays <= 180 bytes so that
 * with kernel "|CollectionsPoster| " (20 B) prefix it stays <= 200 B (< 255 B).
 */
#pragma once
#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import <Metal/Metal.h>
#include <ImageIO/ImageIO.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef void (*SweetCPEmit)(const char *, ...);

enum {
    CP_MTL_QUEUE = 0,
    CP_MTL_PIPE,
    CP_MTL_LIB_URL,
    CP_MTL_LIB_BND,
    CP_MTL_TEX,
    CP_MTL_TEX_SURF,
    CP_MTL_COMMIT,
    CP_MTL_WAIT,
    CP_CA_PKG,
    CP_CI_CG,
    CP_UIIMG_CLS,
    CP_UIIMG_INIT,
    CP_PR_BG,
    CP_PR_FG,
    CP_PR_FLT,
    CP_PUI_SAVE,
    CP_PUI_WRLD,
    CP_PUI_LOAD,
#if defined(SWEET_WALLPAPER_SCREENCLASS_SHIM)
    CP_WK_SHOULD_LOAD,
#endif
    CP_OBJC_API_COUNT,
    CP_MTL_DEV = CP_OBJC_API_COUNT,
    CP_CGIMGSRC,
    CP_API_COUNT
};

enum { CP_PER_API_MAX = 16 };

static SweetCPEmit cp_emit;
static IMP cp_orig[CP_API_COUNT];
static atomic_uint cp_calls[CP_API_COUNT];
static atomic_uint cp_seq;

static void cp_tail_n(const char *src, char *out, size_t max_chars)
{
    out[0] = 0;
    if (!src || !*src) { strcpy(out, "nil"); return; }
    size_t len = strlen(src);
    const char *start = len > max_chars ? src + (len - max_chars) : src;
    size_t n = strlen(start);
    if (n > max_chars) n = max_chars;
    for (size_t i = 0; i < n; ++i) {
        unsigned char c = (unsigned char)start[i];
        out[i] = (c < 33 || c > 126 || c == '"') ? '_' : (char)c;
    }
    out[n] = 0;
}

static void cp_tail(const char *src, char out[65])
{
    cp_tail_n(src, out, 64);
}

static void cp_ns_tail(id obj, char out[65])
{
    if (!obj) { strcpy(out, "nil"); return; }
    @try {
        if ([obj isKindOfClass:[NSString class]]) {
            cp_tail([(NSString *)obj UTF8String], out);
            return;
        }
        if ([obj isKindOfClass:[NSURL class]]) {
            NSString *p = [(NSURL *)obj path];
            cp_tail(p ? [p UTF8String] : NULL, out);
            return;
        }
        if ([obj isKindOfClass:[NSBundle class]]) {
            NSString *p = [(NSBundle *)obj bundlePath];
            cp_tail(p ? [p UTF8String] : NULL, out);
            return;
        }
        cp_tail(object_getClassName(obj), out);
    } @catch (id e) {
        (void)e;
        strcpy(out, "err");
    }
}

static unsigned cp_take_slot(unsigned api, unsigned *out_n)
{
    unsigned n = atomic_fetch_add_explicit(&cp_calls[api], 1, memory_order_relaxed) + 1;
    if (out_n) *out_n = n;
    if (n > CP_PER_API_MAX) return 0;
    return atomic_fetch_add_explicit(&cp_seq, 1, memory_order_relaxed) + 1;
}

static void cp_probe_cgimage(CGImageRef cg, unsigned *out_w, unsigned *out_h,
                             unsigned *out_bpc, unsigned *out_bpp,
                             unsigned *out_sample_nz, unsigned *out_sample_n)
{
    *out_w = *out_h = *out_bpc = *out_bpp = *out_sample_nz = *out_sample_n = 0;
    if (!cg) return;
    *out_w = (unsigned)CGImageGetWidth(cg);
    *out_h = (unsigned)CGImageGetHeight(cg);
    *out_bpc = (unsigned)CGImageGetBitsPerComponent(cg);
    *out_bpp = (unsigned)CGImageGetBitsPerPixel(cg);
    CGDataProviderRef prov = CGImageGetDataProvider(cg);
    if (!prov) return;
    CFDataRef data = CGDataProviderCopyData(prov);
    if (!data) return;
    const uint8_t *bytes = CFDataGetBytePtr(data);
    CFIndex len = CFDataGetLength(data);
    if (bytes && len > 0) {
        unsigned step = len > 4096 ? (unsigned)(len / 4096) : 1;
        unsigned nz = 0, total = 0;
        for (CFIndex i = 0; i < len && total < 4096; i += step) {
            if (bytes[i] != 0) ++nz;
            ++total;
        }
        *out_sample_nz = nz;
        *out_sample_n = total;
    }
    CFRelease(data);
}

static CGImageRef cp_uiimage_cg(id img)
{
    if (!img) return NULL;
    SEL s = sel_registerName("CGImage");
    if (![img respondsToSelector:s]) return NULL;
    return ((CGImageRef (*)(id, SEL))objc_msgSend)(img, s);
}

/* 1. Metal hooks */
static id cp_hook_mtl_queue(id self, SEL sel)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_MTL_QUEUE, &n);
    id res = nil; bool ok = false;
    @try {
        errno = saved;
        res = ((id (*)(id, SEL))cp_orig[CP_MTL_QUEUE])(self, sel);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) cp_emit("SWEET CP MTL_QUEUE pid=%d c=%u n=%u nil=%u ok=%u",
                          getpid(), call, n, res == nil, ok);
        errno = out_e;
    }
}

static id cp_hook_mtl_pipe(id self, SEL sel, id desc, NSError **err)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_MTL_PIPE, &n);
    id res = nil; bool ok = false;
    @try {
        errno = saved;
        res = ((id (*)(id, SEL, id, NSError **))cp_orig[CP_MTL_PIPE])(self, sel, desc, err);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            long long code = (err && *err) ? (long long)[*err code] : 0;
            cp_emit("SWEET CP MTL_PIPE pid=%d c=%u n=%u nil=%u err=%lld ok=%u",
                    getpid(), call, n, res == nil, code, ok);
        }
        errno = out_e;
    }
}

static id cp_hook_mtl_lib_url(id self, SEL sel, id url, NSError **err)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_MTL_LIB_URL, &n);
    id res = nil; bool ok = false;
    @try {
        errno = saved;
        res = ((id (*)(id, SEL, id, NSError **))cp_orig[CP_MTL_LIB_URL])(self, sel, url, err);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            char tail[65]; cp_ns_tail(url, tail);
            long long code = (err && *err) ? (long long)[*err code] : 0;
            cp_emit("SWEET CP MTL_LIB pid=%d c=%u n=%u k=url nil=%u err=%lld ok=%u p=%s",
                    getpid(), call, n, res == nil, code, ok, tail);
        }
        errno = out_e;
    }
}

static id cp_hook_mtl_lib_bnd(id self, SEL sel, id bundle, NSError **err)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_MTL_LIB_BND, &n);
    id res = nil; bool ok = false;
    @try {
        errno = saved;
        res = ((id (*)(id, SEL, id, NSError **))cp_orig[CP_MTL_LIB_BND])(self, sel, bundle, err);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            char tail[65]; cp_ns_tail(bundle, tail);
            long long code = (err && *err) ? (long long)[*err code] : 0;
            cp_emit("SWEET CP MTL_LIB pid=%d c=%u n=%u k=bnd nil=%u err=%lld ok=%u p=%s",
                    getpid(), call, n, res == nil, code, ok, tail);
        }
        errno = out_e;
    }
}

static id cp_hook_mtl_tex(id self, SEL sel, id desc)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_MTL_TEX, &n);
    id res = nil; bool ok = false;
    @try {
        errno = saved;
        res = ((id (*)(id, SEL, id))cp_orig[CP_MTL_TEX])(self, sel, desc);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            unsigned long w = 0, h = 0, fmt = 0;
            @try {
                if (desc) {
                    w = (unsigned long)((NSUInteger (*)(id, SEL))objc_msgSend)(desc, sel_registerName("width"));
                    h = (unsigned long)((NSUInteger (*)(id, SEL))objc_msgSend)(desc, sel_registerName("height"));
                    fmt = (unsigned long)((NSUInteger (*)(id, SEL))objc_msgSend)(desc, sel_registerName("pixelFormat"));
                }
            } @catch (id e) { (void)e; }
            cp_emit("SWEET CP MTL_TEX pid=%d c=%u n=%u w=%lu h=%lu fmt=%lu nil=%u ok=%u",
                    getpid(), call, n, w, h, fmt, res == nil, ok);
        }
        errno = out_e;
    }
}

static id cp_hook_mtl_tex_surf(id self, SEL sel, id desc, void *surf, NSUInteger plane)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_MTL_TEX_SURF, &n);
    id res = nil; bool ok = false;
    @try {
        errno = saved;
        res = ((id (*)(id, SEL, id, void *, NSUInteger))cp_orig[CP_MTL_TEX_SURF])(self, sel, desc, surf, plane);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            unsigned long w = 0, h = 0, fmt = 0;
            @try {
                if (desc) {
                    w = (unsigned long)((NSUInteger (*)(id, SEL))objc_msgSend)(desc, sel_registerName("width"));
                    h = (unsigned long)((NSUInteger (*)(id, SEL))objc_msgSend)(desc, sel_registerName("height"));
                    fmt = (unsigned long)((NSUInteger (*)(id, SEL))objc_msgSend)(desc, sel_registerName("pixelFormat"));
                }
            } @catch (id e) { (void)e; }
            cp_emit("SWEET CP MTL_TEXS pid=%d c=%u n=%u w=%lu h=%lu fmt=%lu pl=%lu nil=%u ok=%u",
                    getpid(), call, n, w, h, fmt, (unsigned long)plane, res == nil, ok);
        }
        errno = out_e;
    }
}

static void cp_hook_mtl_commit(id self, SEL sel)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_MTL_COMMIT, &n);
    bool ok = false;
    @try {
        errno = saved;
        ((void (*)(id, SEL))cp_orig[CP_MTL_COMMIT])(self, sel);
        ok = true;
    } @finally {
        int out_e = errno;
        if (call) cp_emit("SWEET CP MTL_CMT pid=%d c=%u n=%u cb=%012llx ok=%u",
                          getpid(), call, n, (unsigned long long)(uintptr_t)self, ok);
        errno = out_e;
    }
}

static void cp_hook_mtl_wait(id self, SEL sel)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_MTL_WAIT, &n);
    bool ok = false;
    @try {
        errno = saved;
        ((void (*)(id, SEL))cp_orig[CP_MTL_WAIT])(self, sel);
        ok = true;
    } @finally {
        int out_e = errno;
        if (call) {
            unsigned long st = 0; long long ec = 0;
            @try {
                st = (unsigned long)((NSUInteger (*)(id, SEL))objc_msgSend)(self, sel_registerName("status"));
                NSError *e = ((NSError *(*)(id, SEL))objc_msgSend)(self, sel_registerName("error"));
                if (e) ec = (long long)[e code];
            } @catch (id ex) { (void)ex; }
            cp_emit("SWEET CP MTL_WAIT pid=%d c=%u n=%u st=%lu err=%lld ok=%u",
                    getpid(), call, n, st, ec, ok);
        }
        errno = out_e;
    }
}

/* 2. CoreAnimation CAPackage hook */
static id cp_hook_ca_pkg(id self, SEL sel, id url, id type, id opts, NSError **err)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_CA_PKG, &n);
    id res = nil; bool ok = false;
    @try {
        errno = saved;
        res = ((id (*)(id, SEL, id, id, id, NSError **))cp_orig[CP_CA_PKG])(self, sel, url, type, opts, err);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            char tail[65]; cp_ns_tail(url, tail);
            long long code = (err && *err) ? (long long)[*err code] : 0;
            unsigned rl_nil = 1, subs = 0;
            @try {
                if (res && [res respondsToSelector:sel_registerName("rootLayer")]) {
                    id rl = ((id (*)(id, SEL))objc_msgSend)(res, sel_registerName("rootLayer"));
                    rl_nil = (rl == nil);
                    if (rl && [rl respondsToSelector:sel_registerName("sublayers")]) {
                        NSArray *arr = ((NSArray *(*)(id, SEL))objc_msgSend)(rl, sel_registerName("sublayers"));
                        subs = (unsigned)[arr count];
                    }
                }
            } @catch (id ex) { (void)ex; }
            cp_emit("SWEET CP CAPKG pid=%d c=%u n=%u nil=%u rnil=%u sub=%u err=%lld ok=%u p=%s",
                    getpid(), call, n, res == nil, rl_nil, subs, code, ok, tail);
        }
        errno = out_e;
    }
}

/* 3. CoreImage CIContext hook */
static CGImageRef cp_hook_ci_cg(id self, SEL sel, id image, CGRect rect)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_CI_CG, &n);
    CGImageRef res = NULL; bool ok = false;
    @try {
        errno = saved;
        res = ((CGImageRef (*)(id, SEL, id, CGRect))cp_orig[CP_CI_CG])(self, sel, image, rect);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            unsigned w = 0, h = 0, bpc = 0, bpp = 0, nz = 0, sn = 0;
            if (res) cp_probe_cgimage(res, &w, &h, &bpc, &bpp, &nz, &sn);
            cp_emit("SWEET CP CI_CG pid=%d c=%u n=%u rw=%d rh=%d nil=%u w=%u h=%u nz=%u/%u ok=%u",
                    getpid(), call, n, (int)rect.size.width, (int)rect.size.height,
                    res == NULL, w, h, nz, sn, ok);
        }
        errno = out_e;
    }
}

/* 4. UIImage loading hooks */
static id cp_hook_uiimg_cls(id self, SEL sel, id path)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_UIIMG_CLS, &n);
    id res = nil; bool ok = false;
    @try {
        errno = saved;
        res = ((id (*)(id, SEL, id))cp_orig[CP_UIIMG_CLS])(self, sel, path);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            char tail[65]; cp_ns_tail(path, tail);
            unsigned w = 0, h = 0, bpc = 0, bpp = 0, nz = 0, sn = 0;
            CGImageRef cg = cp_uiimage_cg(res);
            if (cg) cp_probe_cgimage(cg, &w, &h, &bpc, &bpp, &nz, &sn);
            cp_emit("SWEET CP UIIMG pid=%d c=%u n=%u k=cls nil=%u w=%u h=%u nz=%u/%u ok=%u p=%s",
                    getpid(), call, n, res == nil, w, h, nz, sn, ok, tail);
        }
        errno = out_e;
    }
}

static id cp_hook_uiimg_init(id self, SEL sel, id path)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_UIIMG_INIT, &n);
    id res = nil; bool ok = false;
    @try {
        errno = saved;
        res = ((id (*)(id, SEL, id))cp_orig[CP_UIIMG_INIT])(self, sel, path);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            char tail[65]; cp_ns_tail(path, tail);
            unsigned w = 0, h = 0, bpc = 0, bpp = 0, nz = 0, sn = 0;
            CGImageRef cg = cp_uiimage_cg(res);
            if (cg) cp_probe_cgimage(cg, &w, &h, &bpc, &bpp, &nz, &sn);
            cp_emit("SWEET CP UIIMG pid=%d c=%u n=%u k=ini nil=%u w=%u h=%u nz=%u/%u ok=%u p=%s",
                    getpid(), call, n, res == nil, w, h, nz, sn, ok, tail);
        }
        errno = out_e;
    }
}

/* 5. PRRenderer hooks */
static id cp_hook_pr_view(id self, SEL sel, unsigned api, const char *tag)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(api, &n);
    id res = nil; bool ok = false;
    @try {
        errno = saved;
        res = ((id (*)(id, SEL))cp_orig[api])(self, sel);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            unsigned sub = 0;
            @try {
                if (res && [res respondsToSelector:sel_registerName("subviews")]) {
                    NSArray *arr = ((NSArray *(*)(id, SEL))objc_msgSend)(res, sel_registerName("subviews"));
                    sub = (unsigned)[arr count];
                }
            } @catch (id ex) { (void)ex; }
            cp_emit("SWEET CP PRVIEW pid=%d c=%u n=%u k=%s nil=%u sub=%u ok=%u",
                    getpid(), call, n, tag, res == nil, sub, ok);
        }
        errno = out_e;
    }
}

static id cp_hook_pr_bg(id self, SEL sel) { return cp_hook_pr_view(self, sel, CP_PR_BG, "bg"); }
static id cp_hook_pr_fg(id self, SEL sel) { return cp_hook_pr_view(self, sel, CP_PR_FG, "fg"); }
static id cp_hook_pr_flt(id self, SEL sel) { return cp_hook_pr_view(self, sel, CP_PR_FLT, "flt"); }

/* 6. PUIImageEncoder hooks */
static id cp_hook_pui_save(id self, SEL sel, id img, NSError **err)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_PUI_SAVE, &n);
    id res = nil; bool ok = false;
    @try {
        errno = saved;
        res = ((id (*)(id, SEL, id, NSError **))cp_orig[CP_PUI_SAVE])(self, sel, img, err);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            unsigned w = 0, h = 0, bpc = 0, bpp = 0, nz = 0, sn = 0;
            CGImageRef cg = cp_uiimage_cg(img);
            if (cg) cp_probe_cgimage(cg, &w, &h, &bpc, &bpp, &nz, &sn);
            long long code = (err && *err) ? (long long)[*err code] : 0;
            cp_emit("SWEET CP PUI_SAVE pid=%d c=%u n=%u w=%u h=%u nz=%u/%u nil=%u err=%lld ok=%u",
                    getpid(), call, n, w, h, nz, sn, res == nil, code, ok);
        }
        errno = out_e;
    }
}

static id cp_hook_pui_wrld(id self, SEL sel, id img, NSError **err)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_PUI_WRLD, &n);
    id res = nil; bool ok = false;
    @try {
        errno = saved;
        res = ((id (*)(id, SEL, id, NSError **))cp_orig[CP_PUI_WRLD])(self, sel, img, err);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            unsigned w = 0, h = 0, bpc = 0, bpp = 0, nz = 0, sn = 0;
            CGImageRef cg = cp_uiimage_cg(img);
            if (cg) cp_probe_cgimage(cg, &w, &h, &bpc, &bpp, &nz, &sn);
            long long code = (err && *err) ? (long long)[*err code] : 0;
            cp_emit("SWEET CP PUI_WRLD pid=%d c=%u n=%u w=%u h=%u nz=%u/%u nil=%u err=%lld ok=%u",
                    getpid(), call, n, w, h, nz, sn, res == nil, code, ok);
        }
        errno = out_e;
    }
}

static id cp_hook_pui_load(id self, SEL sel, NSError **err)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_PUI_LOAD, &n);
    id res = nil; bool ok = false;
    @try {
        errno = saved;
        res = ((id (*)(id, SEL, NSError **))cp_orig[CP_PUI_LOAD])(self, sel, err);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            unsigned w = 0, h = 0, bpc = 0, bpp = 0, nz = 0, sn = 0;
            CGImageRef cg = cp_uiimage_cg(res);
            if (cg) cp_probe_cgimage(cg, &w, &h, &bpc, &bpp, &nz, &sn);
            long long code = (err && *err) ? (long long)[*err code] : 0;
            cp_emit("SWEET CP PUI_LOAD pid=%d c=%u n=%u w=%u h=%u nz=%u/%u nil=%u err=%lld ok=%u",
                    getpid(), call, n, w, h, nz, sn, res == nil, code, ok);
        }
        errno = out_e;
    }
}

#if defined(SWEET_WALLPAPER_SCREENCLASS_SHIM)
/* 6b. Minimal-scope WallpaperKit logicalScreenClass shim (CollectionsPoster only):
 * Maps lilac 360x640@2x miss on 375w-812h@3x~iphone bundles (e.g. wallpaper 7400)
 * to YES when original +[WKWallpaperBundle shouldLoadWallpaperBundleAtURL:] returns NO,
 * no sibling 360w-640h@2x~iphone bundle exists, Wallpaper.plist declares
 * logicalScreenClass == "375w-812h@3x~iphone", and productTypes is absent/empty.
 * Keeps 393w-852h@3x and 430w-932h@3x rejected (no duplicate identifier collision)
 * and leaves georead.dylib 720x1280@2x geometry untouched.
 */
static BOOL cp_should_map_375w_bundle(id url)
{
    if (!url || ![url isKindOfClass:[NSURL class]]) return NO;
    NSString *path = [(NSURL *)url path];
    NSString *target_suffix = @"-375w-812h@3x~iphone.wallpaper";
    if (!path || ![path hasSuffix:target_suffix]) return NO;
    if ([path length] <= [target_suffix length]) return NO;
    NSString *prefix = [path substringToIndex:[path length] - [target_suffix length]];
    NSString *at2x = [prefix stringByAppendingString:@"-360w-640h@2x~iphone.wallpaper"];
    if ([[NSFileManager defaultManager] fileExistsAtPath:at2x]) return NO;
    NSURL *plist_url = [(NSURL *)url URLByAppendingPathComponent:@"Wallpaper.plist"];
    if (!plist_url) return NO;
    NSDictionary *plist = [NSDictionary dictionaryWithContentsOfURL:plist_url];
    if (![plist isKindOfClass:[NSDictionary class]]) return NO;
    id lsc = [plist objectForKey:@"logicalScreenClass"];
    if (![lsc isKindOfClass:[NSString class]]) return NO;
    if (![(NSString *)lsc isEqualToString:@"375w-812h@3x~iphone"]) return NO;
    id pts = [plist objectForKey:@"productTypes"];
    if (pts != nil && (![pts isKindOfClass:[NSArray class]] || [(NSArray *)pts count] > 0)) {
        return NO;
    }
    return YES;
}

static BOOL cp_hook_wk_should_load(id self, SEL sel, id url)
{
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_WK_SHOULD_LOAD, &n);
    int out_e = saved;
    BOOL orig_res = NO;
    BOOL ret = NO;
    BOOL mapped = NO;
    bool ok = false;
    @try {
        errno = saved;
        orig_res = ((BOOL (*)(id, SEL, id))cp_orig[CP_WK_SHOULD_LOAD])(self, sel, url);
        out_e = errno;
        ok = true;
        ret = orig_res;
        if (!orig_res) {
            @try {
                mapped = cp_should_map_375w_bundle(url);
                if (mapped) ret = YES;
            } @catch (id ex) {
                (void)ex;
                mapped = NO;
                ret = NO;
            }
        }
        return ret;
    } @finally {
        if (!ok) out_e = errno;
        if (call) {
            char tail[65]; cp_ns_tail(url, tail);
            cp_emit("SWEET CP WK_LOAD pid=%d c=%u n=%u orig=%u ret=%u map=%u ok=%u p=%s",
                    getpid(), call, n, orig_res ? 1u : 0u, ret ? 1u : 0u, mapped ? 1u : 0u, ok, tail);
        }
        errno = out_e;
    }
}
#endif

/* 7. C-level interpose hooks: MTLCreateSystemDefaultDevice & CGImageSourceCreateImageAtIndex */
static id<MTLDevice> cp_interpose_mtl_default_device(void)
{
    if (!cp_emit) return MTLCreateSystemDefaultDevice();
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_MTL_DEV, &n);
    id<MTLDevice> res = nil;
    bool ok = false;
    @try {
        errno = saved;
        res = MTLCreateSystemDefaultDevice();
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            char cls[49];
            cp_tail_n(res ? object_getClassName(res) : "nil", cls, 48);
            cp_emit("SWEET CP MTL_DEV pid=%d c=%u n=%u nil=%u cls=%s ok=%u",
                    getpid(), call, n, res == nil, cls, ok);
        }
        errno = out_e;
    }
}

static CGImageRef cp_interpose_cgimgsrc_create(CGImageSourceRef isrc, size_t index, CFDictionaryRef options)
{
    if (!cp_emit) return CGImageSourceCreateImageAtIndex(isrc, index, options);
    int saved = errno;
    unsigned n = 0;
    unsigned call = cp_take_slot(CP_CGIMGSRC, &n);
    CGImageRef res = NULL;
    bool ok = false;
    @try {
        errno = saved;
        res = CGImageSourceCreateImageAtIndex(isrc, index, options);
        ok = true;
        return res;
    } @finally {
        int out_e = errno;
        if (call) {
            int st = isrc ? (int)CGImageSourceGetStatus(isrc) : -99;
            unsigned long cnt = isrc ? (unsigned long)CGImageSourceGetCount(isrc) : 0;
            char uti[33];
            CFStringRef uti_ref = isrc ? CGImageSourceGetType(isrc) : NULL;
            cp_tail_n(uti_ref ? [(__bridge NSString *)uti_ref UTF8String] : NULL, uti, 32);
            unsigned w = 0, h = 0, bpc = 0, bpp = 0, nz = 0, sn = 0;
            if (res) cp_probe_cgimage(res, &w, &h, &bpc, &bpp, &nz, &sn);
            cp_emit("SWEET CP CGIMGSRC pid=%d c=%u n=%u i=%lu st=%d cnt=%lu nil=%u w=%u h=%u nz=%u/%u ok=%u t=%s",
                    getpid(), call, n, (unsigned long)index, st, cnt,
                    res == NULL, w, h, nz, sn, ok, uti);
        }
        errno = out_e;
    }
}

_Static_assert(__builtin_types_compatible_p(__typeof__(&cp_interpose_mtl_default_device), __typeof__(&MTLCreateSystemDefaultDevice)), "MTLCreateSystemDefaultDevice ABI differs");
_Static_assert(__builtin_types_compatible_p(__typeof__(&cp_interpose_cgimgsrc_create), __typeof__(&CGImageSourceCreateImageAtIndex)), "CGImageSourceCreateImageAtIndex ABI differs");

#if !defined(LILAC_CP_HOST_TEST)
#define SWEET_CP_INTERPOSE(replacement, replacee) \
    __attribute__((used, section("__DATA,__interpose"))) \
    static const struct { const void *to; const void *from; } cp_pair_##replacee = \
        {(const void *)(uintptr_t)&replacement, (const void *)(uintptr_t)&replacee}
SWEET_CP_INTERPOSE(cp_interpose_mtl_default_device, MTLCreateSystemDefaultDevice);
SWEET_CP_INTERPOSE(cp_interpose_cgimgsrc_create, CGImageSourceCreateImageAtIndex);
#undef SWEET_CP_INTERPOSE
#endif

static bool cp_install_one(Class cls, bool is_class_method, const char *sel_name,
                           unsigned api, IMP hook, unsigned expected_args,
                           char expected_ret)
{
    if (!cls) return false;
    SEL sel = sel_registerName(sel_name);
    Method m = is_class_method ? class_getClassMethod(cls, sel) : class_getInstanceMethod(cls, sel);
    if (!m) return false;
    if (method_getNumberOfArguments(m) != expected_args) return false;
    char ret[16] = {0};
    method_getReturnType(m, ret, sizeof(ret));
    if (expected_ret == 'B') {
        if (ret[0] != 'B' && ret[0] != 'c') return false;
    } else if (expected_ret != '*' && ret[0] != expected_ret) {
        return false;
    }
    IMP orig = method_getImplementation(m);
    if (!orig || orig == hook) return false;
    cp_orig[api] = orig;
    method_setImplementation(m, hook);
    return true;
}

static unsigned collections_poster_observe(SweetCPEmit emit)
{
    cp_emit = emit;
    const char *probe_classes[] = {
        "SweetMTLDevice", "SweetMTLCommandBuffer", "CAPackage", "CIContext",
        "UIImage", "PRRenderer", "PUIImageEncoder", "WKLayeredAnimationWallpaper"
#if defined(SWEET_WALLPAPER_SCREENCLASS_SHIM)
        , "WKWallpaperBundle"
#endif
    };
    for (unsigned i = 0; i < sizeof(probe_classes) / sizeof(probe_classes[0]); ++i) {
        Class c = objc_lookUpClass(probe_classes[i]);
        cp_emit("SWEET CP CLASS pid=%d name=%s present=%u", getpid(), probe_classes[i], c != Nil);
    }

    Class mtl_dev = objc_lookUpClass("SweetMTLDevice");
    Class mtl_cb  = objc_lookUpClass("SweetMTLCommandBuffer");
    Class ca_pkg  = objc_lookUpClass("CAPackage");
    Class ci_ctx  = objc_lookUpClass("CIContext");
    Class ui_img  = objc_lookUpClass("UIImage");
    Class pr_ren  = objc_lookUpClass("PRRenderer");
    Class pui_enc = objc_lookUpClass("PUIImageEncoder");

    unsigned installed = 0;
    installed += cp_install_one(mtl_dev, false, "newCommandQueue", CP_MTL_QUEUE, (IMP)cp_hook_mtl_queue, 2, '@');
    installed += cp_install_one(mtl_dev, false, "newRenderPipelineStateWithDescriptor:error:", CP_MTL_PIPE, (IMP)cp_hook_mtl_pipe, 4, '@');
    installed += cp_install_one(mtl_dev, false, "newLibraryWithURL:error:", CP_MTL_LIB_URL, (IMP)cp_hook_mtl_lib_url, 4, '@');
    installed += cp_install_one(mtl_dev, false, "newDefaultLibraryWithBundle:error:", CP_MTL_LIB_BND, (IMP)cp_hook_mtl_lib_bnd, 4, '@');
    installed += cp_install_one(mtl_dev, false, "newTextureWithDescriptor:", CP_MTL_TEX, (IMP)cp_hook_mtl_tex, 3, '@');
    installed += cp_install_one(mtl_dev, false, "newTextureWithDescriptor:iosurface:plane:", CP_MTL_TEX_SURF, (IMP)cp_hook_mtl_tex_surf, 5, '@');
    installed += cp_install_one(mtl_cb,  false, "commit", CP_MTL_COMMIT, (IMP)cp_hook_mtl_commit, 2, 'v');
    installed += cp_install_one(mtl_cb,  false, "waitUntilCompleted", CP_MTL_WAIT, (IMP)cp_hook_mtl_wait, 2, 'v');
    installed += cp_install_one(ca_pkg,  true,  "packageWithContentsOfURL:type:options:error:", CP_CA_PKG, (IMP)cp_hook_ca_pkg, 6, '@');
    installed += cp_install_one(ci_ctx,  false, "createCGImage:fromRect:", CP_CI_CG, (IMP)cp_hook_ci_cg, 4, '^');
    installed += cp_install_one(ui_img,  true,  "imageWithContentsOfFile:", CP_UIIMG_CLS, (IMP)cp_hook_uiimg_cls, 3, '@');
    installed += cp_install_one(ui_img,  false, "initWithContentsOfFile:", CP_UIIMG_INIT, (IMP)cp_hook_uiimg_init, 3, '@');
    installed += cp_install_one(pr_ren,  false, "backgroundView", CP_PR_BG, (IMP)cp_hook_pr_bg, 2, '@');
    installed += cp_install_one(pr_ren,  false, "foregroundView", CP_PR_FG, (IMP)cp_hook_pr_fg, 2, '@');
    installed += cp_install_one(pr_ren,  false, "floatingView", CP_PR_FLT, (IMP)cp_hook_pr_flt, 2, '@');
    unsigned pui_hits = 0;
    pui_hits += cp_install_one(pui_enc, false, "saveUIImage:error:", CP_PUI_SAVE, (IMP)cp_hook_pui_save, 4, '@');
    pui_hits += cp_install_one(pui_enc, false, "writeThenLoadUIImage:error:", CP_PUI_WRLD, (IMP)cp_hook_pui_wrld, 4, '@');
    pui_hits += cp_install_one(pui_enc, false, "createUIImageWithError:", CP_PUI_LOAD, (IMP)cp_hook_pui_load, 3, '@');
    installed += pui_hits;
#if defined(SWEET_WALLPAPER_SCREENCLASS_SHIM)
    Class wk_bnd = objc_lookUpClass("WKWallpaperBundle");
    installed += cp_install_one(wk_bnd, true, "shouldLoadWallpaperBundleAtURL:", CP_WK_SHOULD_LOAD, (IMP)cp_hook_wk_should_load, 3, 'B');
#endif

    if (pui_enc && pui_hits == 0) {
        unsigned mcount = 0;
        Method *mlist = class_copyMethodList(pui_enc, &mcount);
        for (unsigned i = 0; i < mcount && i < 8; ++i) {
            char mname[65];
            cp_tail(sel_getName(method_getName(mlist[i])), mname);
            cp_emit("SWEET CP PUI_METH pid=%d i=%u sel=%s", getpid(), i, mname);
        }
        free(mlist);
    }

#if defined(SWEET_WALLPAPER_SCREENCLASS_SHIM)
    cp_emit("SWEET CP CONFIG pid=%d rev=3 installed=%u expected=%u interpose=2 max_per_api=%u ro=0 shim=1",
            getpid(), installed, (unsigned)CP_OBJC_API_COUNT, (unsigned)CP_PER_API_MAX);
#else
    cp_emit("SWEET CP CONFIG pid=%d rev=2 installed=%u expected=%u interpose=2 max_per_api=%u ro=1",
            getpid(), installed, (unsigned)CP_OBJC_API_COUNT, (unsigned)CP_PER_API_MAX);
#endif
    return installed;
}
