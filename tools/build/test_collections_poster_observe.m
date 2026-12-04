/* Host ASan/UBSan test for CollectionsPosterObserve.h (including <= 180 B line limit). */
#define LILAC_CP_HOST_TEST 1
#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import <Metal/Metal.h>
#include <ImageIO/ImageIO.h>
#include <assert.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "../../gpu/diagnostics/CollectionsPosterObserve.h"

static unsigned emitted_lines;
static size_t max_line_len;

static void host_emit(const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    assert(n > 0 && n < (int)sizeof(buf));
    /* Hard line length budget: <= 180 bytes so kernel prefix stays <= 200 B (< 255 B). */
    assert((size_t)n <= 180);
    if ((size_t)n > max_line_len) max_line_len = (size_t)n;
    ++emitted_lines;
    printf("%s\n", buf);
}

static CGImageRef make_test_cgimage(unsigned w, unsigned h, uint8_t fill)
{
    size_t bpr = w * 4;
    uint8_t *buf = calloc(h, bpr);
    assert(buf);
    memset(buf, fill, h * bpr);
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx = CGBitmapContextCreate(buf, w, h, 8, bpr, cs,
                                             kCGImageAlphaPremultipliedLast);
    CGImageRef cg = CGBitmapContextCreateImage(ctx);
    CGContextRelease(ctx);
    CGColorSpaceRelease(cs);
    free(buf);
    return cg;
}

@interface MockTexDesc : NSObject
- (NSUInteger)width;
- (NSUInteger)height;
- (NSUInteger)pixelFormat;
@end
@implementation MockTexDesc
- (NSUInteger)width { return 720; }
- (NSUInteger)height { return 1280; }
- (NSUInteger)pixelFormat { return 80; }
@end

@interface SweetMTLDevice : NSObject
- (id)newCommandQueue;
- (id)newRenderPipelineStateWithDescriptor:(id)d error:(NSError **)e;
- (id)newLibraryWithURL:(NSURL *)u error:(NSError **)e;
- (id)newDefaultLibraryWithBundle:(NSBundle *)b error:(NSError **)e;
- (id)newTextureWithDescriptor:(id)d;
- (id)newTextureWithDescriptor:(id)d iosurface:(void *)s plane:(NSUInteger)p;
@end
@implementation SweetMTLDevice
- (id)newCommandQueue { return @"q"; }
- (id)newRenderPipelineStateWithDescriptor:(id)d error:(NSError **)e {
    if (!d && e) *e = [NSError errorWithDomain:@"M" code:42 userInfo:nil];
    return d ? @"pipe" : nil;
}
- (id)newLibraryWithURL:(NSURL *)u error:(NSError **)e { (void)u; (void)e; return @"libu"; }
- (id)newDefaultLibraryWithBundle:(NSBundle *)b error:(NSError **)e { (void)b; (void)e; return @"libb"; }
- (id)newTextureWithDescriptor:(id)d { (void)d; return @"tex"; }
- (id)newTextureWithDescriptor:(id)d iosurface:(void *)s plane:(NSUInteger)p { (void)d; (void)s; (void)p; return @"texs"; }
@end

@interface SweetMTLCommandBuffer : NSObject
- (void)commit;
- (void)waitUntilCompleted;
- (NSUInteger)status;
- (NSError *)error;
@end
@implementation SweetMTLCommandBuffer
- (void)commit {}
- (void)waitUntilCompleted {}
- (NSUInteger)status { return 4; }
- (NSError *)error { return nil; }
@end

@interface MockLayer : NSObject
- (NSArray *)sublayers;
@end
@implementation MockLayer
- (NSArray *)sublayers { return @[@"a", @"b", @"c"]; }
@end

@interface CAPackage : NSObject
+ (id)packageWithContentsOfURL:(NSURL *)u type:(NSString *)t options:(NSDictionary *)o error:(NSError **)e;
- (id)rootLayer;
@end
@implementation CAPackage
+ (id)packageWithContentsOfURL:(NSURL *)u type:(NSString *)t options:(NSDictionary *)o error:(NSError **)e {
    (void)u; (void)t; (void)o; (void)e;
    return [CAPackage new];
}
- (id)rootLayer { return [MockLayer new]; }
@end

@interface CIContext : NSObject
- (CGImageRef)createCGImage:(id)img fromRect:(CGRect)r;
@end
@implementation CIContext
- (CGImageRef)createCGImage:(id)img fromRect:(CGRect)r {
    (void)img;
    return make_test_cgimage((unsigned)r.size.width, (unsigned)r.size.height, 0x7f);
}
@end

@interface UIImage : NSObject { @public CGImageRef _cg; }
+ (id)imageWithContentsOfFile:(NSString *)p;
- (id)initWithContentsOfFile:(NSString *)p;
- (CGImageRef)CGImage;
@end
@implementation UIImage
+ (id)imageWithContentsOfFile:(NSString *)p { (void)p; UIImage *i = [UIImage new]; i->_cg = make_test_cgimage(8, 8, 0xaa); return i; }
- (id)initWithContentsOfFile:(NSString *)p { (void)p; self = [super init]; _cg = make_test_cgimage(4, 4, 0x00); return self; }
- (CGImageRef)CGImage { return _cg; }
- (void)dealloc { if (_cg) CGImageRelease(_cg); [super dealloc]; }
@end

@interface PRRenderer : NSObject
- (id)backgroundView;
- (id)foregroundView;
- (id)floatingView;
@end
@implementation PRRenderer
- (id)backgroundView { return @"bg"; }
- (id)foregroundView { return @"fg"; }
- (id)floatingView { return @"flt"; }
@end

@interface PUIImageEncoder : NSObject
- (id)saveUIImage:(id)img error:(NSError **)e;
- (id)writeThenLoadUIImage:(id)img error:(NSError **)e;
- (id)createUIImageWithError:(NSError **)e;
@end
@implementation PUIImageEncoder
- (id)saveUIImage:(id)img error:(NSError **)e { (void)img; (void)e; return @"/tmp/out.atx"; }
- (id)writeThenLoadUIImage:(id)img error:(NSError **)e { (void)e; return img; }
- (id)createUIImageWithError:(NSError **)e { (void)e; return [UIImage imageWithContentsOfFile:@"/tmp/a.heic"]; }
@end

#if defined(SWEET_WALLPAPER_SCREENCLASS_SHIM)
@interface WKWallpaperBundle : NSObject
+ (BOOL)shouldLoadWallpaperBundleAtURL:(NSURL *)url;
@end
@implementation WKWallpaperBundle
+ (BOOL)shouldLoadWallpaperBundleAtURL:(NSURL *)url {
    int e = errno;
    if (!url) return NO;
    NSURL *plist = [url URLByAppendingPathComponent:@"Wallpaper.plist"];
    NSDictionary *dict = [NSDictionary dictionaryWithContentsOfURL:plist];
    errno = e;
    if (![dict isKindOfClass:[NSDictionary class]]) return NO;
    NSString *lsc = dict[@"logicalScreenClass"];
    BOOL ok = [lsc isEqualToString:@"360w-640h@2x~iphone"] || [lsc isEqualToString:@"any"];
    errno = e; return ok;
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
    if (plist) assert([plist writeToFile:[dir stringByAppendingPathComponent:@"Wallpaper.plist"] atomically:YES]);
    return [NSURL fileURLWithPath:dir];
}
#endif

int main(void)
{
    @autoreleasepool {
        unsigned installed = collections_poster_observe(host_emit);
        assert(installed == CP_OBJC_API_COUNT);

        SweetMTLDevice *dev = [SweetMTLDevice new];
        errno = ENOENT;
        assert([[dev newCommandQueue] isEqual:@"q"]);
        assert(errno == ENOENT);
        NSError *err = nil;
        assert([dev newRenderPipelineStateWithDescriptor:nil error:&err] == nil && err.code == 42);
        assert([[dev newLibraryWithURL:[NSURL fileURLWithPath:@"/System/Library/VeryLongPath/7400.WWDC_2022/default.metallib"] error:NULL] isEqual:@"libu"]);
        assert([[dev newDefaultLibraryWithBundle:[NSBundle mainBundle] error:NULL] isEqual:@"libb"]);
        MockTexDesc *td = [MockTexDesc new];
        assert([[dev newTextureWithDescriptor:td] isEqual:@"tex"]);
        assert([[dev newTextureWithDescriptor:td iosurface:(void *)0x1234 plane:0] isEqual:@"texs"]);

        SweetMTLCommandBuffer *cb = [SweetMTLCommandBuffer new];
        [cb commit];
        [cb waitUntilCompleted];

        NSURL *caurl = [NSURL fileURLWithPath:@"/Library/Wallpaper/Collections/iOS_16~iphone.wallpaperCollection/Wallpapers/7400.WWDC_2022-375w-812h@3x~iphone.wallpaper/7400.WWDC_2022_Background-375w-812h@3x~iphone.ca"];
        id pkg = [CAPackage packageWithContentsOfURL:caurl type:@"com.apple.coreanimation-bundle" options:nil error:NULL];
        assert(pkg != nil);

        CIContext *ci = [CIContext new];
        CGImageRef ci_cg = [ci createCGImage:@"in" fromRect:CGRectMake(0, 0, 16, 16)];
        assert(ci_cg != NULL);
        CGImageRelease(ci_cg);

        UIImage *u1 = [UIImage imageWithContentsOfFile:@"/Library/Wallpaper/Collections/7400/Head.HEIC"];
        UIImage *u2 = [[UIImage alloc] initWithContentsOfFile:@"/Library/Wallpaper/Collections/7400/Body.HEIC"];
        assert(u1 && u2);

        PRRenderer *pr = [PRRenderer new];
        assert([[pr backgroundView] isEqual:@"bg"]);
        assert([[pr foregroundView] isEqual:@"fg"]);
        assert([[pr floatingView] isEqual:@"flt"]);

        PUIImageEncoder *enc = [PUIImageEncoder new];
        assert([[enc saveUIImage:u1 error:NULL] isEqual:@"/tmp/out.atx"]);
        assert([enc writeThenLoadUIImage:u2 error:NULL] == u2);
        id loaded = [enc createUIImageWithError:NULL];
        assert(loaded != nil);

        /* Exercise C-level interpose wrappers (MTLCreateSystemDefaultDevice & CGImageSourceCreateImageAtIndex). */
        id<MTLDevice> mdev = cp_interpose_mtl_default_device();
        (void)mdev;

        CGImageRef src_cg = make_test_cgimage(12, 10, 0x55);
        CFMutableDataRef png_data = CFDataCreateMutable(NULL, 0);
        CGImageDestinationRef dst = CGImageDestinationCreateWithData(png_data, CFSTR("public.png"), 1, NULL);
        assert(dst);
        CGImageDestinationAddImage(dst, src_cg, NULL);
        assert(CGImageDestinationFinalize(dst));
        CFRelease(dst);
        CGImageRelease(src_cg);
        CGImageSourceRef isrc = CGImageSourceCreateWithData(png_data, NULL);
        assert(isrc);
        CGImageRef decoded = cp_interpose_cgimgsrc_create(isrc, 0, NULL);
        assert(decoded != NULL && CGImageGetWidth(decoded) == 12 && CGImageGetHeight(decoded) == 10);
        CGImageRelease(decoded);
        CFRelease(isrc);
        CFRelease(png_data);

#if defined(SWEET_WALLPAPER_SCREENCLASS_SHIM)
        NSString *tmp_root = [NSTemporaryDirectory() stringByAppendingPathComponent:
                              [NSString stringWithFormat:@"lilac-wk-shim-%d", getpid()]];
        [[NSFileManager defaultManager] removeItemAtPath:tmp_root error:NULL];
        NSURL *u375 = make_bundle_fixture(tmp_root, @"7400.WWDC_2022-375w-812h@3x~iphone.wallpaper",
                                          @{@"logicalScreenClass": @"375w-812h@3x~iphone", @"identifier": @7400});
        NSURL *u393 = make_bundle_fixture(tmp_root, @"7400.WWDC_2022-393w-852h@3x~iphone.wallpaper",
                                          @{@"logicalScreenClass": @"393w-852h@3x~iphone", @"identifier": @7400});
        NSURL *u430 = make_bundle_fixture(tmp_root, @"7400.WWDC_2022-430w-932h@3x~iphone.wallpaper",
                                          @{@"logicalScreenClass": @"430w-932h@3x~iphone", @"identifier": @7400});
        NSURL *uany = make_bundle_fixture(tmp_root, @"5010.Multicolored.wallpaper",
                                          @{@"logicalScreenClass": @"any", @"identifier": @5010});
        NSURL *upt = make_bundle_fixture(tmp_root, @"7499.Restricted-375w-812h@3x~iphone.wallpaper",
                                         @{@"logicalScreenClass": @"375w-812h@3x~iphone", @"productTypes": @[@"iPhone15,2"]});
        NSURL *usib375 = make_bundle_fixture(tmp_root, @"7498.Has2x-375w-812h@3x~iphone.wallpaper",
                                             @{@"logicalScreenClass": @"375w-812h@3x~iphone"});
        (void)make_bundle_fixture(tmp_root, @"7498.Has2x-360w-640h@2x~iphone.wallpaper",
                                  @{@"logicalScreenClass": @"360w-640h@2x~iphone"});
        errno = EAGAIN;
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:u375] == YES);
        assert(errno == EAGAIN);
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:u393] == NO);
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:u430] == NO);
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:uany] == YES);
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:upt] == NO);
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:usib375] == NO);
        assert([WKWallpaperBundle shouldLoadWallpaperBundleAtURL:nil] == NO);
        [[NSFileManager defaultManager] removeItemAtPath:tmp_root error:NULL];
#endif
        /* Verify per-API cap at 16 does not crash or emit unbounded lines. */
        unsigned before_burst = emitted_lines;
        for (unsigned i = 0; i < 25; ++i) (void)[dev newCommandQueue];
        assert(emitted_lines - before_burst == 15);

        printf("CollectionsPoster observer host PASS: lines=%u max_len=%zu installed=%u\n",
               emitted_lines, max_line_len, installed);
    }
    return 0;
}
