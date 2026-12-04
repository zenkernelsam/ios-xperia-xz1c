/* Host ASan/UBSan unit test for gpu/compat/WallpaperScreenClassShim.m */
#define LILAC_WALLPAPER_SHIM_HOST_TEST 1
#import <Foundation/Foundation.h>
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include "../../gpu/compat/WallpaperScreenClassShim.m"

static int mock_orig_set_errno = 0;

@interface WKWallpaperBundle : NSObject
+ (BOOL)shouldLoadWallpaperBundleAtURL:(NSURL *)url;
@end

@implementation WKWallpaperBundle
+ (BOOL)shouldLoadWallpaperBundleAtURL:(NSURL *)url
{
    int e = errno;
    if (!url || ![url isKindOfClass:[NSURL class]]) {
        errno = mock_orig_set_errno ? mock_orig_set_errno : e;
        return NO;
    }
    NSURL *plist = [url URLByAppendingPathComponent:@"Wallpaper.plist"];
    NSDictionary *dict = [NSDictionary dictionaryWithContentsOfURL:plist];
    if (![dict isKindOfClass:[NSDictionary class]]) {
        errno = mock_orig_set_errno ? mock_orig_set_errno : e;
        return NO;
    }
    NSString *lsc = dict[@"logicalScreenClass"];
    BOOL ok = [lsc isEqualToString:@"360w-640h@2x~iphone"] || [lsc isEqualToString:@"any"];
    errno = mock_orig_set_errno ? mock_orig_set_errno : e;
    return ok;
}
@end

static NSURL *make_bundle_fixture(NSString *root, NSString *name, NSDictionary *plist)
{
    NSString *dir = [root stringByAppendingPathComponent:name];
    NSError *err = nil;
    BOOL ok = [[NSFileManager defaultManager] createDirectoryAtPath:dir
                                        withIntermediateDirectories:YES
                                                         attributes:nil
                                                              error:&err];
    assert(ok && !err);
    if (plist) {
        assert([plist writeToFile:[dir stringByAppendingPathComponent:@"Wallpaper.plist"]
                       atomically:YES]);
    }
    return [NSURL fileURLWithPath:dir];
}

int main(void)
{
    @autoreleasepool {
        NSString *tmp_root = [NSTemporaryDirectory() stringByAppendingPathComponent:
                              [NSString stringWithFormat:@"lilac-wallpaper-shim-test-%d", getpid()]];
        [[NSFileManager defaultManager] removeItemAtPath:tmp_root error:NULL];

        NSURL *u375 = make_bundle_fixture(tmp_root, @"7400.WWDC_2022-375w-812h@3x~iphone.wallpaper",
                                          @{@"logicalScreenClass": @"375w-812h@3x~iphone", @"identifier": @7400});
        NSURL *u375_empty_pt = make_bundle_fixture(tmp_root, @"7401.EmptyPT-375w-812h@3x~iphone.wallpaper",
                                                   @{@"logicalScreenClass": @"375w-812h@3x~iphone", @"productTypes": @[]});
        NSURL *u393 = make_bundle_fixture(tmp_root, @"7400.WWDC_2022-393w-852h@3x~iphone.wallpaper",
                                          @{@"logicalScreenClass": @"393w-852h@3x~iphone", @"identifier": @7400});
        NSURL *u430 = make_bundle_fixture(tmp_root, @"7400.WWDC_2022-430w-932h@3x~iphone.wallpaper",
                                          @{@"logicalScreenClass": @"430w-932h@3x~iphone", @"identifier": @7400});
        NSURL *uany = make_bundle_fixture(tmp_root, @"5010.Multicolored.wallpaper",
                                          @{@"logicalScreenClass": @"any", @"identifier": @5010});
        NSURL *u2x = make_bundle_fixture(tmp_root, @"5020.Native-360w-640h@2x~iphone.wallpaper",
                                         @{@"logicalScreenClass": @"360w-640h@2x~iphone", @"identifier": @5020});
        NSURL *upt = make_bundle_fixture(tmp_root, @"7499.Restricted-375w-812h@3x~iphone.wallpaper",
                                         @{@"logicalScreenClass": @"375w-812h@3x~iphone", @"productTypes": @[@"iPhone15,2"]});
        NSURL *upt_bad = make_bundle_fixture(tmp_root, @"7497.BadPT-375w-812h@3x~iphone.wallpaper",
                                             @{@"logicalScreenClass": @"375w-812h@3x~iphone", @"productTypes": @"iPhone15,2"});
        NSURL *usib375 = make_bundle_fixture(tmp_root, @"7498.Has2x-375w-812h@3x~iphone.wallpaper",
                                             @{@"logicalScreenClass": @"375w-812h@3x~iphone"});
        (void)make_bundle_fixture(tmp_root, @"7498.Has2x-360w-640h@2x~iphone.wallpaper",
                                  @{@"logicalScreenClass": @"360w-640h@2x~iphone"});
        NSURL *umismatch = make_bundle_fixture(tmp_root, @"7496.Mismatch-375w-812h@3x~iphone.wallpaper",
                                               @{@"logicalScreenClass": @"393w-852h@3x~iphone"});
        NSURL *unoplist = make_bundle_fixture(tmp_root, @"7495.NoPlist-375w-812h@3x~iphone.wallpaper", nil);

        /* 1. Non-CollectionsPoster processes must perform zero operations. */
        errno = ENOENT;
        assert(!wk_install_for_process(NULL));
        assert(!wk_install_for_process(""));
        assert(!wk_install_for_process("SpringBoard"));
        assert(!wk_install_for_process("backboardd"));
        assert(!wk_install_for_process("AegirPoster"));
        assert(!wk_install_for_process("CollectionsPosterHelper"));
        assert(errno == ENOENT);
        assert(wk_orig_should_load == NULL);
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:u375] == NO);

        /* 2. CollectionsPoster installs once and is idempotent. */
        errno = EPERM;
        assert(wk_install_for_process("CollectionsPoster"));
        assert(errno == EPERM);
        assert(!wk_install_for_process("CollectionsPoster"));
        assert(errno == EPERM);

        /* 3. @3x 375w-812h allowed when no sibling @2x and no productTypes restriction. */
        errno = EAGAIN;
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:u375] == YES);
        assert(errno == EAGAIN);
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:u375_empty_pt] == YES);
        assert(errno == EAGAIN);

        /* 4. Original errno set by original IMP is preserved on mapped path. */
        mock_orig_set_errno = EBUSY;
        errno = 0;
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:u375] == YES);
        assert(errno == EBUSY);
        mock_orig_set_errno = 0;

        /* 5. Original YES untouched. */
        errno = EACCES;
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:uany] == YES);
        assert(errno == EACCES);
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:u2x] == YES);
        assert(errno == EACCES);

        /* 6. Sibling @2x exists -> rejected (do not override). */
        errno = ENOTDIR;
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:usib375] == NO);
        assert(errno == ENOTDIR);

        /* 7. 393w / 430w rejected. */
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:u393] == NO);
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:u430] == NO);

        /* 8. productTypes restrictions rejected. */
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:upt] == NO);
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:upt_bad] == NO);

        /* 9. Malformed / mismatched / nil / non-NSURL rejected safely. */
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:umismatch] == NO);
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:unoplist] == NO);
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:nil] == NO);
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:(NSURL *)@"not-a-url"] == NO);

        [[NSFileManager defaultManager] removeItemAtPath:tmp_root error:NULL];
        printf("WallpaperScreenClassShim host ASan/UBSan PASS: cases=14 zero_log=1\n");
    }
    return 0;
}
