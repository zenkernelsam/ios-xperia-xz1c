/* SPDX-License-Identifier: BSD-2-Clause
 * Permanent minimal zero-log WallpaperKit logicalScreenClass shim.
 * Scoped strictly to CollectionsPoster: maps lilac 360x640@2x miss on
 * 375w-812h@3x~iphone wallpaper bundles to YES when the original
 * +[WKWallpaperBundle shouldLoadWallpaperBundleAtURL:] returns NO, no sibling
 * -360w-640h@2x~iphone.wallpaper exists, Wallpaper.plist declares
 * logicalScreenClass == "375w-812h@3x~iphone", and productTypes is absent or empty.
 */
#import <Foundation/Foundation.h>
#include <objc/runtime.h>
#include <errno.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

static BOOL (*wk_orig_should_load)(id, SEL, id);

static BOOL wk_should_map_375w_bundle(id url)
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

static BOOL wk_hook_should_load(id self, SEL sel, id url)
{
    int saved = errno;
    int out_e = saved;
    BOOL orig_res = NO;
    BOOL ret = NO;
    bool ok = false;
    @try {
        errno = saved;
        orig_res = wk_orig_should_load(self, sel, url);
        out_e = errno;
        ok = true;
        ret = orig_res;
        if (!orig_res) {
            @autoreleasepool {
                @try {
                    if (wk_should_map_375w_bundle(url)) ret = YES;
                } @catch (id ex) {
                    (void)ex;
                    ret = NO;
                }
            }
        }
        return ret;
    } @finally {
        if (!ok) out_e = errno;
        errno = out_e;
    }
}

static bool wk_is_target_process(const char *progname)
{
    return progname != NULL && strcmp(progname, "CollectionsPoster") == 0;
}

static bool wk_install_for_process(const char *progname)
{
    int saved = errno;
    bool installed = false;
    if (wk_is_target_process(progname)) {
        Class cls = objc_lookUpClass("WKWallpaperBundle");
        if (cls != Nil) {
            SEL sel = sel_registerName("shouldLoadWallpaperBundleAtURL:");
            Method m = class_getClassMethod(cls, sel);
            if (m != NULL && method_getNumberOfArguments(m) == 3) {
                char ret[16] = {0};
                method_getReturnType(m, ret, sizeof(ret));
                if (ret[0] == 'B' || ret[0] == 'c') {
                    IMP orig = method_getImplementation(m);
                    IMP hook = (IMP)wk_hook_should_load;
                    if (orig != NULL && orig != hook) {
                        wk_orig_should_load = (BOOL (*)(id, SEL, id))orig;
                        method_setImplementation(m, hook);
                        installed = true;
                    }
                }
            }
        }
    }
    errno = saved;
    return installed;
}

#if !defined(LILAC_WALLPAPER_SHIM_HOST_TEST)
__attribute__((constructor))
static void wallpaper_screenclass_shim_init(void)
{
    (void)wk_install_for_process(getprogname());
}
#endif
