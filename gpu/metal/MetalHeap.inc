// SPDX-License-Identifier: BSD-2-Clause
// Stage 4 P2: SweetMTLHeap + MTLBinaryArchive / MTLCaptureManager safe stubs
// + defensive SweetMTLDevice entrypoints.
#include "MetalHeapRules.h"
#include "MetalTextureLayoutRules.h"
static inline MTLSizeAndAlign sweet_mtl_size_and_align(NSUInteger size, NSUInteger align){MTLSizeAndAlign r={size,align};return r;}

static NSError *sweet_metal_library_source_error(NSString *detail)
{
    return [NSError errorWithDomain:MTLLibraryErrorDomain
                               code:MTLLibraryErrorCompileFailure
                           userInfo:@{NSLocalizedDescriptionKey: detail ?: @"Runtime MSL source compilation is unavailable on Adreno 540 backend"}];
}

static NSError *sweet_metal_binary_archive_error(NSInteger code, NSString *detail)
{
    return [NSError errorWithDomain:MTLBinaryArchiveDomain
                               code:code
                           userInfo:@{NSLocalizedDescriptionKey: detail ?: @"MTLBinaryArchive is unsupported on Adreno 540 backend"}];
}

static NSError *sweet_metal_capture_error(NSString *detail)
{
    return [NSError errorWithDomain:MTLCaptureErrorDomain
                               code:MTLCaptureErrorNotSupported
                           userInfo:@{NSLocalizedDescriptionKey: detail ?: @"GPU frame capture is unsupported on Adreno 540 backend"}];
}

@interface SweetMTLHeap : NSObject <MTLHeap, SweetMTLHeapInternal> {
@public SweetMTLDevice *_owner;
    NSLock *_lock;
    NSString *_label;
    MTLStorageMode _storageMode;
    MTLCPUCacheMode _cpuCacheMode;
    MTLHazardTrackingMode _hazardTrackingMode;
    MTLResourceOptions _resourceOptions;
    MTLHeapType _heapType;
    MTLPurgeableState _purgeableState;
    SweetMetalHeapPool _pool;
}
- (instancetype)initWithOwner:(SweetMTLDevice *)owner descriptor:(MTLHeapDescriptor *)descriptor;
- (void)sweetMarkAliasableToken:(uint64_t)token;
- (void)sweetReleaseToken:(uint64_t)token;
@end

@implementation SweetMTLHeap
- (instancetype)initWithOwner:(SweetMTLDevice *)owner descriptor:(MTLHeapDescriptor *)descriptor
{
    if(!(self=[super init]))return nil;
    uint64_t alignedSize=0;
    if(!owner || !descriptor ||
        !sweet_metal_heap_descriptor_valid(
            (uint64_t)descriptor.size,
            (uint64_t)descriptor.storageMode,
            (uint64_t)descriptor.cpuCacheMode,
            (uint64_t)descriptor.hazardTrackingMode,
            (uint64_t)descriptor.type,
            &alignedSize) ||
        !_pool.init(alignedSize,(uint64_t)descriptor.type)){
        [self release];return nil;
    }
    _owner=[owner retain];
    _lock=[NSLock new];
    _storageMode=descriptor.storageMode;
    _cpuCacheMode=MTLCPUCacheModeDefaultCache;
    _hazardTrackingMode=descriptor.hazardTrackingMode==MTLHazardTrackingModeDefault?MTLHazardTrackingModeTracked:descriptor.hazardTrackingMode;
    _resourceOptions=((MTLResourceOptions)_storageMode<<MTLResourceStorageModeShift)|
        ((MTLResourceOptions)_hazardTrackingMode<<MTLResourceHazardTrackingModeShift);
    _heapType=descriptor.type;
    _purgeableState=MTLPurgeableStateNonVolatile;
    return self;
}
- (void)dealloc{[_lock release];[_label release];[_owner release];[super dealloc];}
- (id<MTLDevice>)device{return _owner;}
- (NSString *)label{[_lock lock];NSString *v=[[_label retain] autorelease];[_lock unlock];return v;}
- (void)setLabel:(NSString *)label{NSString *next=[label copy];[_lock lock];[_label release];_label=next;[_lock unlock];}
- (MTLStorageMode)storageMode{return _storageMode;}
- (MTLCPUCacheMode)cpuCacheMode{return _cpuCacheMode;}
- (MTLHazardTrackingMode)hazardTrackingMode{return _hazardTrackingMode;}
- (MTLResourceOptions)resourceOptions{return _resourceOptions;}
- (MTLHeapType)type{return _heapType;}
- (NSUInteger)size{return (NSUInteger)_pool.capacity();}
- (NSUInteger)usedSize{[_lock lock];NSUInteger v=(NSUInteger)_pool.used_size();[_lock unlock];return v;}
- (NSUInteger)currentAllocatedSize{[_lock lock];NSUInteger v=(NSUInteger)_pool.current_allocated_size();[_lock unlock];return v;}
- (NSUInteger)maxAvailableSizeWithAlignment:(NSUInteger)alignment
{
    [_lock lock];
    NSUInteger v=(NSUInteger)_pool.max_available_size((uint64_t)alignment);
    [_lock unlock];
    return v;
}
- (MTLPurgeableState)setPurgeableState:(MTLPurgeableState)state
{
    [_lock lock];
    uint64_t next=(uint64_t)_purgeableState;
    uint64_t prev=sweet_metal_heap_purgeable_transition((uint64_t)_purgeableState,(uint64_t)state,&next);
    if(prev)_purgeableState=(MTLPurgeableState)next;
    MTLPurgeableState result=prev?(MTLPurgeableState)prev:_purgeableState;
    [_lock unlock];
    return result;
}
- (void)sweetMarkAliasableToken:(uint64_t)token
{
    if(!token)return;
    [_lock lock];
    (void)_pool.make_aliasable(token);
    [_lock unlock];
}
- (void)sweetReleaseToken:(uint64_t)token
{
    if(!token)return;
    [_lock lock];
    (void)_pool.release_allocation(token);
    [_lock unlock];
}
- (id<MTLBuffer>)newBufferWithLength:(NSUInteger)length options:(MTLResourceOptions)options
{
    uint64_t effectiveOpts=0,offset=0,alignedSize=0,token=0;
    if(!length || !sweet_metal_heap_resource_options_compatible((uint64_t)_storageMode,(uint64_t)_hazardTrackingMode,(uint64_t)options,&effectiveOpts))
        return nil;
    [_lock lock];
    bool ok=_pool.allocate((uint64_t)length,SWEET_MTL_HEAP_ALIGNMENT,&offset,&alignedSize,&token);
    [_lock unlock];
    if(!ok)return nil;
    SweetMTLBuffer *buffer=[[SweetMTLBuffer alloc] initWithOwner:_owner length:length options:(MTLResourceOptions)effectiveOpts heap:self heapOffset:(NSUInteger)offset heapToken:token];
    if(!buffer){[self sweetReleaseToken:token];return nil;}
    [_lock lock];(void)_pool.set_backing_bytes(token,(uint64_t)buffer.allocatedSize);[_lock unlock];
    return buffer;
}
- (id<MTLBuffer>)newBufferWithLength:(NSUInteger)length options:(MTLResourceOptions)options offset:(NSUInteger)offset
{
    uint64_t effectiveOpts=0,alignedSize=0,token=0;
    if(_heapType!=MTLHeapTypePlacement || !length ||
        !sweet_metal_heap_resource_options_compatible((uint64_t)_storageMode,(uint64_t)_hazardTrackingMode,(uint64_t)options,&effectiveOpts))
        return nil;
    [_lock lock];
    bool ok=_pool.allocate_at_offset((uint64_t)offset,(uint64_t)length,SWEET_MTL_HEAP_ALIGNMENT,&alignedSize,&token);
    [_lock unlock];
    if(!ok)return nil;
    SweetMTLBuffer *buffer=[[SweetMTLBuffer alloc] initWithOwner:_owner length:length options:(MTLResourceOptions)effectiveOpts heap:self heapOffset:offset heapToken:token];
    if(!buffer){[self sweetReleaseToken:token];return nil;}
    [_lock lock];(void)_pool.set_backing_bytes(token,(uint64_t)buffer.allocatedSize);[_lock unlock];
    return buffer;
}
- (id<MTLTexture>)newTextureWithDescriptor:(MTLTextureDescriptor *)descriptor
{
#if defined(SWEET_METAL_NO_COMPUTE)
    (void)descriptor;
    return nil;
#else
    if(!descriptor || descriptor.storageMode!=_storageMode)return nil;
    MTLSizeAndAlign req=[_owner heapTextureSizeAndAlignWithDescriptor:descriptor];
    if(!req.size || !req.align)return nil;
    uint64_t offset=0,alignedSize=0,token=0;
    [_lock lock];
    bool ok=_pool.allocate((uint64_t)req.size,(uint64_t)req.align,&offset,&alignedSize,&token);
    [_lock unlock];
    if(!ok)return nil;
    SweetMTLTexture *texture=(SweetMTLTexture *)[_owner newTextureWithDescriptor:descriptor];
    if(!texture){[self sweetReleaseToken:token];return nil;}
    [texture sweetAttachHeap:self offset:(NSUInteger)offset token:token];
    [_lock lock];(void)_pool.set_backing_bytes(token,(uint64_t)texture.allocatedSize);[_lock unlock];
    return texture;
#endif
}
- (id<MTLTexture>)newTextureWithDescriptor:(MTLTextureDescriptor *)descriptor offset:(NSUInteger)offset
{
#if defined(SWEET_METAL_NO_COMPUTE)
    (void)descriptor;(void)offset;
    return nil;
#else
    if(_heapType!=MTLHeapTypePlacement || !descriptor || descriptor.storageMode!=_storageMode)return nil;
    MTLSizeAndAlign req=[_owner heapTextureSizeAndAlignWithDescriptor:descriptor];
    if(!req.size || !req.align)return nil;
    uint64_t alignedSize=0,token=0;
    [_lock lock];
    bool ok=_pool.allocate_at_offset((uint64_t)offset,(uint64_t)req.size,(uint64_t)req.align,&alignedSize,&token);
    [_lock unlock];
    if(!ok)return nil;
    SweetMTLTexture *texture=(SweetMTLTexture *)[_owner newTextureWithDescriptor:descriptor];
    if(!texture){[self sweetReleaseToken:token];return nil;}
    [texture sweetAttachHeap:self offset:offset token:token];
    [_lock lock];(void)_pool.set_backing_bytes(token,(uint64_t)texture.allocatedSize);[_lock unlock];
    return texture;
#endif
}
@end

@interface SweetMTLBinaryArchive : NSObject <MTLBinaryArchive> {
@public SweetMTLDevice *_owner;NSString *_label;
}
- (instancetype)initWithOwner:(SweetMTLDevice *)owner;
@end

@implementation SweetMTLBinaryArchive
- (instancetype)initWithOwner:(SweetMTLDevice *)owner
{
    if(!(self=[super init]))return nil;
    if(!owner){[self release];return nil;}
    _owner=[owner retain];
    return self;
}
- (void)dealloc{[_label release];[_owner release];[super dealloc];}
- (id<MTLDevice>)device{return _owner;}
- (NSString *)label{return _label;}
- (void)setLabel:(NSString *)label{NSString *next=[label copy];[_label release];_label=next;}
- (BOOL)addComputePipelineFunctionsWithDescriptor:(MTLComputePipelineDescriptor *)descriptor error:(NSError **)error
{(void)descriptor;if(error)*error=sweet_metal_binary_archive_error(MTLBinaryArchiveErrorCompilationFailure,@"MTLBinaryArchive compute pipeline caching is unsupported on Adreno 540");return NO;}
- (BOOL)addRenderPipelineFunctionsWithDescriptor:(MTLRenderPipelineDescriptor *)descriptor error:(NSError **)error
{(void)descriptor;if(error)*error=sweet_metal_binary_archive_error(MTLBinaryArchiveErrorCompilationFailure,@"MTLBinaryArchive render pipeline caching is unsupported on Adreno 540");return NO;}
- (BOOL)addTileRenderPipelineFunctionsWithDescriptor:(MTLTileRenderPipelineDescriptor *)descriptor error:(NSError **)error
{(void)descriptor;if(error)*error=sweet_metal_binary_archive_error(MTLBinaryArchiveErrorCompilationFailure,@"MTLBinaryArchive tile pipeline caching is unsupported on Adreno 540");return NO;}
- (BOOL)addFunctionWithDescriptor:(MTLFunctionDescriptor *)descriptor library:(id<MTLLibrary>)library error:(NSError **)error
{(void)descriptor;(void)library;if(error)*error=sweet_metal_binary_archive_error(MTLBinaryArchiveErrorCompilationFailure,@"MTLBinaryArchive function caching is unsupported on Adreno 540");return NO;}
- (BOOL)serializeToURL:(NSURL *)url error:(NSError **)error
{(void)url;if(error)*error=sweet_metal_binary_archive_error(MTLBinaryArchiveErrorInvalidFile,@"MTLBinaryArchive serialization is unsupported on Adreno 540");return NO;}
@end

@interface SweetMTLCaptureScope : NSObject <MTLCaptureScope> {
@public id<MTLDevice> _device;id<MTLCommandQueue> _commandQueue;NSString *_label;
}
- (instancetype)initWithDevice:(id<MTLDevice>)device commandQueue:(id<MTLCommandQueue>)commandQueue;
@end

@implementation SweetMTLCaptureScope
- (instancetype)initWithDevice:(id<MTLDevice>)device commandQueue:(id<MTLCommandQueue>)commandQueue
{
    if(!(self=[super init]))return nil;
    if(!device){[self release];return nil;}
    _device=[device retain];
    _commandQueue=[commandQueue retain];
    return self;
}
- (void)dealloc{[_label release];[_commandQueue release];[_device release];[super dealloc];}
- (id<MTLDevice>)device{return _device;}
- (id<MTLCommandQueue>)commandQueue{return _commandQueue;}
- (NSString *)label{return _label;}
- (void)setLabel:(NSString *)label{NSString *next=[label copy];[_label release];_label=next;}
- (void)beginScope{}
- (void)endScope{}
@end

@interface SweetMTLCaptureManager : NSObject {
@public id<MTLCaptureScope> _defaultCaptureScope;
}
+ (instancetype)sharedCaptureManager;
- (id<MTLCaptureScope>)newCaptureScopeWithDevice:(id<MTLDevice>)device;
- (id<MTLCaptureScope>)newCaptureScopeWithCommandQueue:(id<MTLCommandQueue>)commandQueue;
- (BOOL)supportsDestination:(MTLCaptureDestination)destination;
- (BOOL)startCaptureWithDescriptor:(MTLCaptureDescriptor *)descriptor error:(NSError **)error;
- (void)startCaptureWithDevice:(id<MTLDevice>)device;
- (void)startCaptureWithCommandQueue:(id<MTLCommandQueue>)commandQueue;
- (void)startCaptureWithScope:(id<MTLCaptureScope>)captureScope;
- (void)stopCapture;
- (BOOL)isCapturing;
- (id<MTLCaptureScope>)defaultCaptureScope;
- (void)setDefaultCaptureScope:(id<MTLCaptureScope>)scope;
@end

@implementation SweetMTLCaptureManager
+ (instancetype)sharedCaptureManager
{
    static SweetMTLCaptureManager *shared=nil;
    static dispatch_once_t once;
    dispatch_once(&once,^{shared=[[SweetMTLCaptureManager alloc] init];});
    return shared;
}
- (void)dealloc{[_defaultCaptureScope release];[super dealloc];}
- (id<MTLCaptureScope>)newCaptureScopeWithDevice:(id<MTLDevice>)device
{return [[SweetMTLCaptureScope alloc] initWithDevice:device commandQueue:nil];}
- (id<MTLCaptureScope>)newCaptureScopeWithCommandQueue:(id<MTLCommandQueue>)commandQueue
{return [[SweetMTLCaptureScope alloc] initWithDevice:commandQueue.device commandQueue:commandQueue];}
- (BOOL)supportsDestination:(MTLCaptureDestination)destination{(void)destination;return NO;}
- (BOOL)startCaptureWithDescriptor:(MTLCaptureDescriptor *)descriptor error:(NSError **)error
{(void)descriptor;if(error)*error=sweet_metal_capture_error(@"GPU capture is not supported on Adreno 540 backend");return NO;}
- (void)startCaptureWithDevice:(id<MTLDevice>)device{(void)device;}
- (void)startCaptureWithCommandQueue:(id<MTLCommandQueue>)commandQueue{(void)commandQueue;}
- (void)startCaptureWithScope:(id<MTLCaptureScope>)captureScope{(void)captureScope;}
- (void)stopCapture{}
- (BOOL)isCapturing{return NO;}
- (id<MTLCaptureScope>)defaultCaptureScope{return _defaultCaptureScope;}
- (void)setDefaultCaptureScope:(id<MTLCaptureScope>)scope{[scope retain];[_defaultCaptureScope release];_defaultCaptureScope=scope;}
@end

@interface SweetMTLTextureLayout : NSObject {
@public SweetTextureLayoutPlan _plan;
    BOOL _isHeapOrBufferBacked;
}
- (instancetype)initWithDescriptor:(MTLTextureDescriptor *)descriptor isHeapOrBufferBacked:(BOOL)isHeapOrBufferBacked;
- (NSUInteger)size;
- (NSUInteger)alignment;
- (MTLSize)copyGranularity;
- (NSUInteger)watermark;
- (void)initializeTextureMemory:(void *)memory;
- (void)finalizeTextureMemory:(void *)memory;
- (void)copyFromLinearBytes:(const void *)linearBytes linearOffset:(NSUInteger)linearOffset linearBytesPerRow:(NSUInteger)linearBytesPerRow linearBytesPerImage:(NSUInteger)linearBytesPerImage toTextureMemory:(void *)textureMemory textureSlice:(NSUInteger)textureSlice textureLevel:(NSUInteger)textureLevel textureRegion:(MTLRegion)textureRegion;
- (void)copyFromTextureMemory:(const void *)textureMemory textureSlice:(NSUInteger)textureSlice textureLevel:(NSUInteger)textureLevel textureRegion:(MTLRegion)textureRegion toLinearBytes:(void *)linearBytes linearOffset:(NSUInteger)linearOffset linearBytesPerRow:(NSUInteger)linearBytesPerRow linearBytesPerImage:(NSUInteger)linearBytesPerImage;
@end

@implementation SweetMTLTextureLayout
- (instancetype)initWithDescriptor:(MTLTextureDescriptor *)descriptor isHeapOrBufferBacked:(BOOL)isHeapOrBufferBacked
{
    if(!(self=[super init]))return nil;
    if(!descriptor || !sweet_texture_layout_build(
        (uint32_t)descriptor.textureType,
        (uint32_t)descriptor.pixelFormat,
        (uint64_t)descriptor.width,
        (uint64_t)descriptor.height,
        (uint64_t)(descriptor.depth?descriptor.depth:1),
        (uint64_t)(descriptor.arrayLength?descriptor.arrayLength:1),
        (uint32_t)(descriptor.mipmapLevelCount?descriptor.mipmapLevelCount:1),
        (uint32_t)(descriptor.sampleCount?descriptor.sampleCount:1),
        _plan)){
        [self release];
        return nil;
    }
    _isHeapOrBufferBacked=isHeapOrBufferBacked;
    return self;
}
- (NSUInteger)size{return (NSUInteger)_plan.total_size;}
- (NSUInteger)alignment{return (NSUInteger)_plan.alignment;}
- (MTLSize)copyGranularity{return MTLSizeMake(_plan.block_width,_plan.block_height,1);}
- (NSUInteger)watermark{return 0;}
- (void)initializeTextureMemory:(void *)memory
{
    if(memory && _plan.total_size)memset(memory,0,(size_t)_plan.total_size);
}
- (void)finalizeTextureMemory:(void *)memory{(void)memory;}
- (void)copyFromLinearBytes:(const void *)linearBytes linearOffset:(NSUInteger)linearOffset linearBytesPerRow:(NSUInteger)linearBytesPerRow linearBytesPerImage:(NSUInteger)linearBytesPerImage toTextureMemory:(void *)textureMemory textureSlice:(NSUInteger)textureSlice textureLevel:(NSUInteger)textureLevel textureRegion:(MTLRegion)textureRegion
{
    (void)sweet_texture_layout_copy_from_linear(
        _plan,
        linearBytes,
        (uint64_t)linearOffset,
        (uint64_t)linearBytesPerRow,
        (uint64_t)linearBytesPerImage,
        textureMemory,
        (uint64_t)textureSlice,
        (uint64_t)textureLevel,
        (uint64_t)textureRegion.origin.x,
        (uint64_t)textureRegion.origin.y,
        (uint64_t)textureRegion.origin.z,
        (uint64_t)textureRegion.size.width,
        (uint64_t)textureRegion.size.height,
        (uint64_t)textureRegion.size.depth);
}
- (void)copyFromTextureMemory:(const void *)textureMemory textureSlice:(NSUInteger)textureSlice textureLevel:(NSUInteger)textureLevel textureRegion:(MTLRegion)textureRegion toLinearBytes:(void *)linearBytes linearOffset:(NSUInteger)linearOffset linearBytesPerRow:(NSUInteger)linearBytesPerRow linearBytesPerImage:(NSUInteger)linearBytesPerImage
{
    (void)sweet_texture_layout_copy_to_linear(
        _plan,
        textureMemory,
        (uint64_t)textureSlice,
        (uint64_t)textureLevel,
        (uint64_t)textureRegion.origin.x,
        (uint64_t)textureRegion.origin.y,
        (uint64_t)textureRegion.origin.z,
        (uint64_t)textureRegion.size.width,
        (uint64_t)textureRegion.size.height,
        (uint64_t)textureRegion.size.depth,
        linearBytes,
        (uint64_t)linearOffset,
        (uint64_t)linearBytesPerRow,
        (uint64_t)linearBytesPerImage);
}
@end

@implementation SweetMTLDevice (HeapsAndDefensive)
- (MTLSizeAndAlign)heapBufferSizeAndAlignWithLength:(NSUInteger)length options:(MTLResourceOptions)options
{
    uint64_t size=0,align=0;
    if(!sweet_metal_heap_buffer_size_and_align((uint64_t)length,(uint64_t)options,&size,&align))
        return sweet_mtl_size_and_align(0,0);
    return sweet_mtl_size_and_align((NSUInteger)size,(NSUInteger)align);
}
- (MTLSizeAndAlign)heapTextureSizeAndAlignWithDescriptor:(MTLTextureDescriptor *)desc
{
#if defined(SWEET_METAL_NO_COMPUTE)
    (void)desc;
    return sweet_mtl_size_and_align(0,0);
#else
    if(!desc || !desc.width || !desc.height)return sweet_mtl_size_and_align(0,0);
    if(desc.storageMode!=MTLStorageModeShared && desc.storageMode!=MTLStorageModePrivate)
        return sweet_mtl_size_and_align(0,0);
    bool gallium=sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM;
    uint32_t pixel=sweet_texture_pixel_bytes((uint32_t)desc.pixelFormat),slices=0;
    if(!pixel || desc.sampleCount>4 || !sweet_multisample_count((uint32_t)desc.sampleCount) ||
        !sweet_metal_rt_texture_descriptor_dims_valid((uint32_t)desc.textureType,desc.width,desc.height,desc.depth,desc.arrayLength,(uint32_t)desc.mipmapLevelCount,(uint32_t)desc.sampleCount,gallium,&slices) ||
        !sweet_metal_rt_texture_usage_allowed((uint32_t)desc.usage,gallium))
        return sweet_mtl_size_and_align(0,0);
    if((desc.pixelFormat==MTLPixelFormatDepth32Float || desc.pixelFormat==MTLPixelFormatDepth16Unorm) &&
        (desc.mipmapLevelCount!=1 || !sweet_multisample_count((uint32_t)desc.sampleCount) ||
         !sweet_metal_depth_stencil_usage_allowed((uint32_t)desc.usage) || !sweetgl_metal_depth32_supported()))
        return sweet_mtl_size_and_align(0,0);
    if(desc.pixelFormat==MTLPixelFormatStencil8 &&
        (desc.mipmapLevelCount!=1 || !sweet_multisample_count((uint32_t)desc.sampleCount) ||
         !sweet_metal_depth_stencil_usage_allowed((uint32_t)desc.usage) || !sweetgl_metal_stencil8_supported()))
        return sweet_mtl_size_and_align(0,0);
    uint64_t pitch=((uint64_t)desc.width*pixel+63)&~UINT64_C(63);
    SweetTextureLayout levels[15];uint64_t bytes=0,sliceStride=0,totalBytes=0;
    if(desc.sampleCount>1){uint32_t row=0;
        if(desc.storageMode!=MTLStorageModePrivate || desc.textureType!=MTLTextureType2DMultisample || desc.mipmapLevelCount!=1 ||
            desc.usage!=MTLTextureUsageRenderTarget || !sweetgl_metal_multisample_supported((uint32_t)desc.pixelFormat,(uint32_t)desc.sampleCount) ||
            !sweet_multisample_footprint((uint32_t)desc.width,(uint32_t)desc.height,pixel,(uint32_t)desc.sampleCount,64,(UINT64_C(256)<<20)-64,&row,&bytes))
            return sweet_mtl_size_and_align(0,0);
        bytes+=128;
    }else{
        if(!sweet_texture_chain(desc.width,desc.height,(uint32_t)desc.pixelFormat,0,pitch,(uint32_t)desc.mipmapLevelCount,UINT64_C(256)<<20,levels,bytes))
            return sweet_mtl_size_and_align(0,0);
        uint64_t lvlBytes[15]={};for(uint32_t i=0;i<(uint32_t)desc.mipmapLevelCount;++i)lvlBytes[i]=levels[i].bytes;
        if(!sweet_metal_rt_texture_total_bytes((uint32_t)desc.textureType,desc.depth,desc.arrayLength,lvlBytes,(uint32_t)desc.mipmapLevelCount,UINT64_C(256)<<20,&sliceStride,&totalBytes))
            return sweet_mtl_size_and_align(0,0);
        bytes=totalBytes;
    }
    uint64_t alignedBytes=0;
    if(!sweet_metal_heap_align_up(bytes,SWEET_MTL_HEAP_ALIGNMENT,&alignedBytes) || !alignedBytes || alignedBytes>SWEET_MTL_HEAP_MAX_SIZE)
        return sweet_mtl_size_and_align(0,0);
    return sweet_mtl_size_and_align((NSUInteger)alignedBytes,(NSUInteger)SWEET_MTL_HEAP_ALIGNMENT);
#endif
}
- (id<MTLHeap>)newHeapWithDescriptor:(MTLHeapDescriptor *)descriptor
{
    return [[SweetMTLHeap alloc] initWithOwner:self descriptor:descriptor];
}
- (id<MTLLibrary>)newLibraryWithSource:(NSString *)source options:(MTLCompileOptions *)options error:(NSError **)error
{
    (void)options;
    if(error){
        NSString *msg=(!source || source.length==0)
            ?@"Empty or nil MSL source; runtime MSL compilation is unavailable on Adreno 540 backend"
            :@"Runtime MSL source compilation is unavailable on Adreno 540 backend; provide precompiled AIR/metallib";
        *error=sweet_metal_library_source_error(msg);
    }
    return nil;
}
- (void)newLibraryWithSource:(NSString *)source options:(MTLCompileOptions *)options completionHandler:(MTLNewLibraryCompletionHandler)completionHandler
{
    NSError *err=nil;
    id<MTLLibrary> lib=[self newLibraryWithSource:source options:options error:&err];
    if(completionHandler)completionHandler(lib,err);
    [lib release];
}
- (id<MTLBinaryArchive>)newBinaryArchiveWithDescriptor:(MTLBinaryArchiveDescriptor *)descriptor error:(NSError **)error
{
    if(error){
        *error=sweet_metal_binary_archive_error(
            descriptor?MTLBinaryArchiveErrorCompilationFailure:MTLBinaryArchiveErrorInvalidFile,
            descriptor?@"MTLBinaryArchive is unsupported on Adreno 540 backend; falling back to direct pipeline creation"
                      :@"Invalid nil MTLBinaryArchiveDescriptor");
    }
    return nil;
}
- (BOOL)supportsCounterSampling:(MTLCounterSamplingPoint)samplingPoint
{
    return sweet_metal_device_supports_counter_sampling((uint64_t)samplingPoint)?YES:NO;
}
- (NSArray<id<MTLCounterSet>> *)counterSets
{
    return @[];
}
- (id)newTextureLayoutWithDescriptor:(MTLTextureDescriptor *)descriptor isHeapOrBufferBacked:(BOOL)isHeapOrBufferBacked
{
    return [[SweetMTLTextureLayout alloc] initWithDescriptor:descriptor isHeapOrBufferBacked:isHeapOrBufferBacked];
}
- (id<MTLBuffer>)newBufferWithBytesNoCopy:(void *)pointer length:(NSUInteger)length options:(MTLResourceOptions)options deallocator:(void (^)(void *pointer, NSUInteger length))deallocator
{
    if(!pointer || !length)return nil;
    SweetMTLBuffer *buffer=(SweetMTLBuffer *)[self newBufferWithLength:length options:options];
    if(!buffer)return nil;
    if(!buffer->_backing.contents){[buffer release];return nil;}
    memcpy(buffer->_backing.contents,pointer,length);
    [buffer sweetSetNoCopyPointer:pointer length:length deallocator:deallocator];
    return buffer;
}
- (id<MTLTexture>)newTextureWithBytesNoCopy:(void *)pointer length:(NSUInteger)length descriptor:(MTLTextureDescriptor *)descriptor deallocator:(void (^)(void *pointer, NSUInteger length))deallocator
{
#if defined(SWEET_METAL_NO_COMPUTE)
    (void)pointer;(void)length;(void)descriptor;(void)deallocator;
    return nil;
#else
    if(!pointer || !length || !descriptor)return nil;
    SweetMTLTexture *texture=(SweetMTLTexture *)[self newTextureWithDescriptor:descriptor];
    if(!texture)return nil;
    if(!texture->_buffer || !texture->_buffer->_backing.contents){[texture release];return nil;}
    NSUInteger copyBytes=length<texture->_buffer.length?length:texture->_buffer.length;
    if(copyBytes)memcpy(texture->_buffer->_backing.contents,pointer,copyBytes);
    [texture->_buffer sweetSetNoCopyPointer:pointer length:length deallocator:deallocator];
    return texture;
#endif
}
- (id)newResourceGroupFromResources:(const id<MTLResource> *)resources count:(NSUInteger)count
{
    (void)resources;(void)count;
    return nil;
}
- (id<MTLBuffer>)newBufferWithIOSurface:(IOSurfaceRef)surface
{
    (void)surface;
    return nil;
}
@end
