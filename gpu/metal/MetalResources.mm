// SPDX-License-Identifier: BSD-2-Clause
// Native device/resource conventions adapted from ios_sagit QcomMTL.mm.
#import "MetalResources.h"
#include "MetalDeviceLimits16.h"
#include "MetalDeviceCapabilities.h"
#include "MetalGalliumConfig.h"
#include "MetalBufferRules.h"
#include "MetalStage5SPIRules.h"
#include "../sweetgl/MetalBackingRules.h"
#include "../sweetgl/MetalBlitPlan.h"
#include <objc/runtime.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <dlfcn.h>
#if !defined(SWEET_METAL_HOST_TEST)
#include <IOKit/IOKitLib.h>
#endif
extern "C" bool sweetgl_init(void);

#if defined(SWEET_METAL_HOST_TEST)
#define SWEET_MTL_BASE NSObject
#else
@interface _MTLDevice : NSObject
- (void)initLimits;
- (void)initFeatureQueries;
@end
#define SWEET_MTL_BASE _MTLDevice
#endif
@class SweetMTLBuffer,SweetMTLHeap;
@protocol SweetMTLHeapInternal <NSObject>
- (void)sweetMarkAliasableToken:(uint64_t)token;
- (void)sweetReleaseToken:(uint64_t)token;
@end
@interface SweetMTLDevice : SWEET_MTL_BASE <MTLDevice> {
@public NSLock *_resourceLock;NSUInteger _allocatedBytes;SweetMTLDeviceLimits16 _sweetLimits;uint64_t _registryID;
}
- (instancetype)initBackend;
@end
@interface SweetMTLBuffer : NSObject <MTLBuffer> {
@public SweetMTLDevice *_owner;SweetMetalBacking _backing;MTLResourceOptions _options;NSString *_label;
    id<MTLHeap, SweetMTLHeapInternal> _heap;NSUInteger _heapOffset;uint64_t _heapToken;BOOL _aliasable;MTLPurgeableState _purgeableState;
    void *_noCopyPointer;NSUInteger _noCopyLength;void (^_noCopyDeallocator)(void *, NSUInteger);
}
- (instancetype)initWithOwner:(SweetMTLDevice *)owner length:(NSUInteger)length options:(MTLResourceOptions)options;
- (instancetype)initWithOwner:(SweetMTLDevice *)owner length:(NSUInteger)length options:(MTLResourceOptions)options heap:(SweetMTLHeap *)heap heapOffset:(NSUInteger)heapOffset heapToken:(uint64_t)heapToken;
- (void)sweetSetNoCopyPointer:(void *)pointer length:(NSUInteger)length deallocator:(void (^)(void *, NSUInteger))deallocator;
@end
@class SweetMTLCommandQueue;
@interface SweetMTLDevice (CommandQueues)
- (id<MTLCommandQueue>)newCommandQueue;
- (id<MTLCommandQueue>)newCommandQueueWithMaxCommandBufferCount:(NSUInteger)count;
- (id<MTLFence>)newFence;
- (id<MTLEvent>)newEvent;
- (id<MTLSharedEvent>)newSharedEvent;
- (id<MTLSharedEvent>)newSharedEventWithHandle:(MTLSharedEventHandle *)sharedEventHandle;
@end

static bool native_base_available(void)
{
#if defined(SWEET_METAL_HOST_TEST)
    return true;
#else
    Class base=objc_lookUpClass("_MTLDevice");Protocol *spi=objc_getProtocol("MTLDeviceSPI");
    Ivar ivar=base?class_getInstanceVariable(base,"_limits"):NULL;
    Method initializer=base?class_getInstanceMethod(base,sel_registerName("initWithAcceleratorPort:")):NULL;
    char type[16]={0};if(initializer)method_getArgumentType(initializer,2,type,sizeof(type));
    NSUInteger bytes=0,alignment=0;if(ivar)NSGetSizeAndAlignment(ivar_getTypeEncoding(ivar),&bytes,&alignment);
    auto os=NSProcessInfo.processInfo.operatingSystemVersion;
    if(os.majorVersion!=16 || !spi || !ivar || !initializer || method_getNumberOfArguments(initializer)!=3 ||
        strcmp(type,@encode(uint32_t)) || bytes!=264 || alignment!=8)return false;
    Class device=objc_lookUpClass("SweetMTLDevice");
    if(!device || class_getSuperclass(device)!=base)return false;
    if(!class_conformsToProtocol(device,spi))class_addProtocol(device,spi);
    return class_conformsToProtocol(device,spi);
#endif
}

@implementation SweetMTLDevice
- (instancetype)initBackend
{
    if(!(self=[super init]))return nil;
    if(!native_base_available() || !sweetgl_init()){[self release];return nil;}
#if !defined(SWEET_METAL_HOST_TEST)
    io_iterator_t devices=0;io_service_t service=0,other=0;
    auto match=IOServiceMatching("SweetGPUScatter");
    if(match && !IOServiceGetMatchingServices(kIOMainPortDefault,match,&devices)){service=IOIteratorNext(devices);other=IOIteratorNext(devices);IOObjectRelease(devices);}
    kern_return_t identity=service && !other?IORegistryEntryGetRegistryEntryID(service,&_registryID):kIOReturnNotFound;
    if(service)IOObjectRelease(service);if(other)IOObjectRelease(other);
    if(identity || !_registryID){[self release];return nil;}
#endif
    _resourceLock=[NSLock new];[self initLimits];
#if !defined(SWEET_METAL_HOST_TEST)
    [super initFeatureQueries];
#endif
    return self;
}
- (void)dealloc{[_resourceLock release];[super dealloc];}
- (void)initLimits
{
    SweetMTLDeviceLimits16 limits={};
    sweet_metal_device_fill_fd540_limits(&limits);
    _sweetLimits=limits;
}
- (const SweetMTLDeviceLimits16 *)limits{return &_sweetLimits;}
- (const SweetMTLTargetDeviceInfo *)targetDeviceInfo{return sweet_metal_device_target_info();}
- (NSUInteger)featureProfile{return NSUIntegerMax;}
- (NSString *)name{return @"Adreno 540 (SweetScatter)";}
- (uint64_t)registryID{return _registryID;}
- (NSString *)vendorName{return @"Qualcomm";}
- (NSString *)productName{return self.name;}
- (uint64_t)dedicatedMemorySize{return 0;}
- (uint64_t)sharedMemorySize{return NSProcessInfo.processInfo.physicalMemory;}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=device selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
- (BOOL)hasUnifiedMemory{return YES;}
- (BOOL)isLowPower{return NO;}
- (BOOL)isHeadless{return NO;}
- (BOOL)isRemovable{return NO;}
- (BOOL)supportsFamily:(MTLGPUFamily)family{return sweet_metal_device_supports_gpu_family((int64_t)family)?YES:NO;}
- (BOOL)supportsFeatureSet:(MTLFeatureSet)set{return sweet_metal_device_supports_feature_set((uint64_t)set)?YES:NO;}
- (BOOL)supportsVertexAmplificationCount:(NSUInteger)count{return count==1;}
- (BOOL)supportsExtendedXR10Formats{return sweet_metal_device_supports_extended_xr10_formats()?YES:NO;}
- (MTLReadWriteTextureTier)readWriteTextureSupport{return MTLReadWriteTextureTierNone;}
- (BOOL)supports32BitFloatFiltering{return NO;}
- (MTLSize)maxThreadsPerThreadgroup{return MTLSizeMake(SWEET_MTL_FD540_MAX_THREADS_X,SWEET_MTL_FD540_MAX_THREADS_Y,SWEET_MTL_FD540_MAX_THREADS_Z);}
- (NSUInteger)maxThreadgroupMemoryLength{return _sweetLimits.maxComputeThreadgroupMemory;}
- (NSUInteger)maxBufferLength{return _sweetLimits.maxBufferLength;}
- (NSUInteger)currentAllocatedSize{[_resourceLock lock];NSUInteger n=_allocatedBytes;[_resourceLock unlock];return n;}
- (id<MTLBuffer>)newBufferWithLength:(NSUInteger)length options:(MTLResourceOptions)options
{return [[SweetMTLBuffer alloc] initWithOwner:self length:length options:options];}
- (id<MTLBuffer>)newBufferWithBytes:(const void *)bytes length:(NSUInteger)length options:(MTLResourceOptions)options
{
    if(!bytes)return nil;
    id<MTLBuffer> buffer=[self newBufferWithLength:length options:options];
    if(buffer){void *target=buffer.contents;if(!target){[buffer release];return nil;}memcpy(target,bytes,length);}
    return buffer;
}
@end

@implementation SweetMTLBuffer
- (instancetype)initWithOwner:(SweetMTLDevice *)owner length:(NSUInteger)length options:(MTLResourceOptions)options
{
    return [self initWithOwner:owner length:length options:options heap:nil heapOffset:0 heapToken:0];
}
- (instancetype)initWithOwner:(SweetMTLDevice *)owner length:(NSUInteger)length options:(MTLResourceOptions)options heap:(SweetMTLHeap *)heap heapOffset:(NSUInteger)heapOffset heapToken:(uint64_t)heapToken
{
    if(!(self=[super init]))return nil;
    MTLResourceOptions backingOpts=heap?(options&~MTLResourceStorageModeMask):options;
    if(!owner || !sweet_metal_shared_options(backingOpts) || !sweet_metal_backing_span(length)){[self release];return nil;}
    if(sweetgl_metal_buffer_allocate(length,&_backing)){[self release];return nil;}
    if(!sweet_metal_backing_valid(&_backing) || _backing.logical_bytes!=length){
        (void)sweetgl_metal_buffer_release(_backing.handle);memset(&_backing,0,sizeof(_backing));[self release];return nil;}
    _owner=[owner retain];
    // The current mapper provides cached CPU pages. Treat WriteCombined as
    // an optimization request and report the actual DefaultCache backing.
    _options=options&~MTLResourceCPUCacheModeMask;
    _heap=[(id<MTLHeap, SweetMTLHeapInternal>)heap retain];
    _heapOffset=heap?heapOffset:0;
    _heapToken=heap?heapToken:0;
    _purgeableState=MTLPurgeableStateNonVolatile;
    [_owner->_resourceLock lock];_owner->_allocatedBytes+=_backing.allocated_bytes;[_owner->_resourceLock unlock];
    return self;
}
- (void)sweetSetNoCopyPointer:(void *)pointer length:(NSUInteger)length deallocator:(void (^)(void *, NSUInteger))deallocator
{
    if(_noCopyDeallocator){[_noCopyDeallocator release];_noCopyDeallocator=nil;}
    _noCopyPointer=pointer;_noCopyLength=length;
    if(deallocator)_noCopyDeallocator=[deallocator copy];
}
- (void)dealloc
{
    if(_noCopyDeallocator){_noCopyDeallocator(_noCopyPointer,_noCopyLength);[_noCopyDeallocator release];_noCopyDeallocator=nil;}
    if(_heap && _heapToken)[_heap sweetReleaseToken:_heapToken];
    if(_backing.handle){int status=sweetgl_metal_buffer_release(_backing.handle);
        if(!status){[_owner->_resourceLock lock];_owner->_allocatedBytes-=_backing.allocated_bytes;[_owner->_resourceLock unlock];}
        else fprintf(stderr,"SWEET METAL resource release failed handle=%u status=%d\n",_backing.handle,status);}
    [_heap release];[_label release];[_owner release];[super dealloc];
}
- (id<MTLDevice>)device{return _owner;}
- (NSUInteger)length{return _backing.logical_bytes;}
- (NSUInteger)allocatedSize{return _backing.allocated_bytes;}
- (uint64_t)gpuAddress{return _backing.gpu_address;}
- (void *)contents{return self.storageMode==MTLStorageModePrivate?NULL:(sweetgl_metal_buffer_synchronize(_backing.handle)?NULL:_backing.contents);}
- (MTLStorageMode)storageMode{return (MTLStorageMode)((_options&MTLResourceStorageModeMask)>>MTLResourceStorageModeShift);}
- (MTLCPUCacheMode)cpuCacheMode{return (MTLCPUCacheMode)(_options&15);}
- (MTLHazardTrackingMode)hazardTrackingMode{return (_options&MTLResourceHazardTrackingModeMask)?(MTLHazardTrackingMode)((_options&MTLResourceHazardTrackingModeMask)>>MTLResourceHazardTrackingModeShift):MTLHazardTrackingModeTracked;}
- (MTLResourceOptions)resourceOptions{return _options;}
- (id<MTLHeap>)heap{return (id<MTLHeap>)_heap;}
- (NSUInteger)heapOffset{return _heap?_heapOffset:0;}
- (BOOL)isAliasable{return _aliasable;}
- (void)makeAliasable
{
    if(!_heap || _aliasable)return;
    _aliasable=YES;
    [_heap sweetMarkAliasableToken:_heapToken];
}
- (MTLPurgeableState)setPurgeableState:(MTLPurgeableState)state
{
    if(state==MTLPurgeableStateKeepCurrent)return _purgeableState;
    if(state!=MTLPurgeableStateNonVolatile && state!=MTLPurgeableStateVolatile && state!=MTLPurgeableStateEmpty)return _purgeableState;
    MTLPurgeableState prev=_purgeableState;
    _purgeableState=state;
    return prev;
}
- (NSString *)label{return _label;}
- (void)setLabel:(NSString *)label{NSString *next=[label copy];[_label release];_label=next;}
- (void)didModifyRange:(NSRange)range{(void)range;}
- (void)addDebugMarker:(NSString *)marker range:(NSRange)range{(void)marker;(void)range;}
- (void)removeAllDebugMarkers{}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=buffer selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
@end

#include "MetalCommandQueue.inc"
#if !defined(SWEET_METAL_NO_COMPUTE)
#include "MetalCompute.inc"
#include "MetalDepthStencilState.inc"
#include "MetalRender.inc"
#endif
#include "MetalHeap.inc"

@implementation SweetMTLDevice (CommandQueues)
- (id<MTLCommandQueue>)newCommandQueue{return [[SweetMTLCommandQueue alloc] initWithDevice:self];}
- (id<MTLCommandQueue>)newCommandQueueWithMaxCommandBufferCount:(NSUInteger)count
{return [[SweetMTLCommandQueue alloc] initWithDevice:self maximumBuffers:count];}
- (id<MTLFence>)newFence{return [[SweetMTLFence alloc] initWithOwner:self];}
- (id<MTLEvent>)newEvent{return [[SweetMTLEvent alloc] initWithOwner:self];}
- (id<MTLSharedEvent>)newSharedEvent{return [[SweetMTLSharedEvent alloc] initWithOwner:self];}
- (id<MTLSharedEvent>)newSharedEventWithHandle:(MTLSharedEventHandle *)sharedEventHandle{(void)sharedEventHandle;return nil;}
@end
#if !defined(SWEET_METAL_NO_COMPUTE)
@implementation SweetMTLDevice (ComputePipelines)
- (id<MTLLibrary>)newLibraryWithURL:(NSURL *)url error:(NSError **)error
{
    if(error)*error=nil;NSNumber *size=nil;NSError *readError=nil;
    if(!url.isFileURL || ![url getResourceValue:&size forKey:NSURLFileSizeKey error:&readError] ||
        !size || size.unsignedLongLongValue==0 || size.unsignedLongLongValue>GPU::Compiler::LibraryArchive::MaxBytes){
        if(error)*error=readError?:metal_compile_error("A local AIR/MTLB library of at most 64MiB is required");return nil;}
    NSData *bytes=[NSData dataWithContentsOfURL:url options:NSDataReadingMappedIfSafe error:&readError];
    if(!bytes || bytes.length!=size.unsignedLongLongValue){if(error)*error=readError?:metal_compile_error("AIR file size changed while reading");return nil;}
    return [[SweetMTLLibrary alloc] initWithOwner:self bytes:bytes error:error];
}
- (id<MTLLibrary>)newLibraryWithFile:(NSString *)filepath error:(NSError **)error
{
    if(error)*error=nil;
    if(!filepath || !filepath.length){if(error)*error=metal_compile_error("Metal library file path required");return nil;}
    return [self newLibraryWithURL:[NSURL fileURLWithPath:filepath] error:error];
}
- (id<MTLLibrary>)newDefaultLibrary{return [self newDefaultLibraryWithBundle:[NSBundle mainBundle] error:nullptr];}
- (id<MTLLibrary>)newDefaultLibraryWithBundle:(NSBundle *)bundle error:(NSError **)error
{
    if(error)*error=nil;NSString *path=[bundle pathForResource:@"default" ofType:@"metallib"];
    if(!path){if(error)*error=metal_compile_error("Default metallib absent in bundle");return nil;}
    return [self newLibraryWithURL:[NSURL fileURLWithPath:path] error:error];
}
- (id<MTLLibrary>)newLibraryWithData:(dispatch_data_t)data error:(NSError **)error
{
    if(error)*error=nil;if(!data)return nil;const void *bytes=NULL;size_t length=0;
    dispatch_data_t mapped=dispatch_data_create_map(data,&bytes,&length);if(!mapped)return nil;
    if(!length || length>GPU::Compiler::LibraryArchive::MaxBytes){
        if(error)*error=metal_compile_error("A local AIR/MTLB library of at most 64MiB is required");
        dispatch_release(mapped);return nil;
    }
    NSData *source=[NSData dataWithBytes:bytes length:length];auto library=[[SweetMTLLibrary alloc] initWithOwner:self bytes:source error:error];
    dispatch_release(mapped);return library;
}
- (id<MTLComputePipelineState>)newComputePipelineStateWithFunction:(id<MTLFunction>)function error:(NSError **)error
{
    if(error)*error=nil;if(function.device!=self)return nil;auto pipeline=[[SweetMTLComputePipeline alloc] initWithFunction:(SweetMTLFunction *)function];
    if(!pipeline && error)*error=metal_queue_error(@"Compute kernel required");return pipeline;
}
- (id<MTLComputePipelineState>)newComputePipelineStateWithFunction:(id<MTLFunction>)function options:(MTLPipelineOption)options reflection:(MTLAutoreleasedComputePipelineReflection *)reflection error:(NSError **)error
{
    (void)options;
    if(reflection)*reflection=nil;
    return [self newComputePipelineStateWithFunction:function error:error];
}
- (id<MTLComputePipelineState>)newComputePipelineStateWithDescriptor:(MTLComputePipelineDescriptor *)descriptor error:(NSError **)error
{
    return [self newComputePipelineStateWithDescriptor:descriptor options:MTLPipelineOptionNone reflection:nil error:error];
}
- (id<MTLComputePipelineState>)newComputePipelineStateWithDescriptor:(MTLComputePipelineDescriptor *)descriptor options:(MTLPipelineOption)options reflection:(MTLAutoreleasedComputePipelineReflection *)reflection error:(NSError **)error
{
    (void)options;
    if(reflection)*reflection=nil;
    if(error)*error=nil;
    if(!descriptor || !descriptor.computeFunction){
        if(error)*error=metal_queue_error(@"Compute pipeline descriptor and function required");
        return nil;
    }
    if(descriptor.computeFunction.device!=self)return nil;
    auto pipeline=[[SweetMTLComputePipeline alloc] initWithFunction:(SweetMTLFunction *)descriptor.computeFunction label:descriptor.label];
    if(!pipeline && error)*error=metal_queue_error(@"Compute kernel required");
    return pipeline;
}
- (void)newComputePipelineStateWithFunction:(id<MTLFunction>)function completionHandler:(MTLNewComputePipelineStateCompletionHandler)completionHandler
{
    NSError *err=nil;id<MTLComputePipelineState> p=[self newComputePipelineStateWithFunction:function error:&err];
    if(completionHandler)completionHandler(p,err);
    [p release];
}
- (void)newComputePipelineStateWithFunction:(id<MTLFunction>)function options:(MTLPipelineOption)options completionHandler:(MTLNewComputePipelineStateWithReflectionCompletionHandler)completionHandler
{
    NSError *err=nil;MTLAutoreleasedComputePipelineReflection refl=nil;
    id<MTLComputePipelineState> p=[self newComputePipelineStateWithFunction:function options:options reflection:&refl error:&err];
    if(completionHandler)completionHandler(p,refl,err);
    [p release];
}
- (void)newComputePipelineStateWithDescriptor:(MTLComputePipelineDescriptor *)descriptor options:(MTLPipelineOption)options completionHandler:(MTLNewComputePipelineStateWithReflectionCompletionHandler)completionHandler
{
    NSError *err=nil;MTLAutoreleasedComputePipelineReflection refl=nil;
    id<MTLComputePipelineState> p=[self newComputePipelineStateWithDescriptor:descriptor options:options reflection:&refl error:&err];
    if(completionHandler)completionHandler(p,refl,err);
    [p release];
}
@end
#endif

#if !defined(SWEET_METAL_NO_COMPUTE)
@implementation SweetMTLBuffer (Textures)
- (id<MTLTexture>)newTextureWithDescriptor:(MTLTextureDescriptor *)descriptor offset:(NSUInteger)offset bytesPerRow:(NSUInteger)pitch
{return descriptor.storageMode==MTLStorageModeShared?[[SweetMTLTexture alloc] initWithBuffer:self descriptor:descriptor offset:offset pitch:pitch]:nil;}
@end
@implementation SweetMTLDevice (Rendering)
- (BOOL)supportsTextureSampleCount:(NSUInteger)count
{return count==1 || ((count==2 || count==4) && sweetgl_metal_multisample_supported((uint32_t)MTLPixelFormatBGRA8Unorm,(uint32_t)count));}
- (id<MTLTexture>)newTextureWithDescriptor:(MTLTextureDescriptor *)descriptor
{
    if(!descriptor || !descriptor.width || !descriptor.height)return nil;
    if(descriptor.storageMode==MTLStorageModeMemoryless)return [[SweetMTLTexture alloc] initMemorylessWithOwner:self descriptor:descriptor];
    bool gallium=sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM;
    uint32_t pixel=sweet_texture_pixel_bytes((uint32_t)descriptor.pixelFormat),slices=0;
    if(!pixel || descriptor.sampleCount>4 || !sweet_multisample_count((uint32_t)descriptor.sampleCount) ||
        !sweet_metal_rt_texture_descriptor_dims_valid((uint32_t)descriptor.textureType,descriptor.width,descriptor.height,descriptor.depth,descriptor.arrayLength,(uint32_t)descriptor.mipmapLevelCount,(uint32_t)descriptor.sampleCount,gallium,&slices) ||
        !sweet_metal_rt_texture_usage_allowed((uint32_t)descriptor.usage,gallium))return nil;
    if((descriptor.pixelFormat==MTLPixelFormatDepth32Float || descriptor.pixelFormat==MTLPixelFormatDepth16Unorm) && (descriptor.mipmapLevelCount!=1 || !sweet_multisample_count((uint32_t)descriptor.sampleCount) ||
        !sweet_metal_depth_stencil_usage_allowed((uint32_t)descriptor.usage) || !sweetgl_metal_depth32_supported()))return nil;
    if(descriptor.pixelFormat==MTLPixelFormatStencil8 && (descriptor.mipmapLevelCount!=1 || !sweet_multisample_count((uint32_t)descriptor.sampleCount) ||
        !sweet_metal_depth_stencil_usage_allowed((uint32_t)descriptor.usage) || !sweetgl_metal_stencil8_supported()))return nil;
    uint64_t pitch=(descriptor.width*pixel+63)&~UINT64_C(63);
    SweetTextureLayout levels[15];uint64_t bytes=0,sliceStride=0,totalBytes=0;
    if(descriptor.sampleCount>1){uint32_t row=0;
        if(descriptor.storageMode!=MTLStorageModePrivate || descriptor.textureType!=MTLTextureType2DMultisample || descriptor.mipmapLevelCount!=1 ||
            descriptor.usage!=MTLTextureUsageRenderTarget || !sweetgl_metal_multisample_supported((uint32_t)descriptor.pixelFormat,(uint32_t)descriptor.sampleCount) ||
            !sweet_multisample_footprint((uint32_t)descriptor.width,(uint32_t)descriptor.height,pixel,(uint32_t)descriptor.sampleCount,64,(UINT64_C(256)<<20)-64,&row,&bytes))return nil;
        pitch=row;
    }else{
        if(!sweet_texture_chain(descriptor.width,descriptor.height,(uint32_t)descriptor.pixelFormat,0,pitch,(uint32_t)descriptor.mipmapLevelCount,UINT64_C(256)<<20,levels,bytes))return nil;
        uint64_t lvlBytes[15]={};for(uint32_t i=0;i<(uint32_t)descriptor.mipmapLevelCount;++i)lvlBytes[i]=levels[i].bytes;
        if(!sweet_metal_rt_texture_total_bytes((uint32_t)descriptor.textureType,descriptor.depth,descriptor.arrayLength,lvlBytes,(uint32_t)descriptor.mipmapLevelCount,UINT64_C(256)<<20,&sliceStride,&totalBytes))return nil;
        bytes=totalBytes;
    }
    uint64_t offset=descriptor.sampleCount>1?64:0;if(offset)bytes+=128;
    auto buffer=(SweetMTLBuffer *)[self newBufferWithLength:bytes options:descriptor.resourceOptions&~MTLResourceStorageModeMask];
    auto texture=buffer?[[SweetMTLTexture alloc] initWithBuffer:buffer descriptor:descriptor offset:offset pitch:pitch]:nil;
    [buffer release];return texture;
}
- (id<MTLTexture>)newTextureWithDescriptor:(MTLTextureDescriptor *)descriptor iosurface:(IOSurfaceRef)surface plane:(NSUInteger)plane
{return [[SweetMTLTexture alloc] initWithOwner:self descriptor:descriptor surface:surface plane:plane];}
- (id<MTLSamplerState>)newSamplerStateWithDescriptor:(MTLSamplerDescriptor *)descriptor
{return [[SweetMTLSampler alloc] initWithOwner:self descriptor:descriptor];}
- (id<MTLRenderPipelineState>)newRenderPipelineStateWithDescriptor:(MTLRenderPipelineDescriptor *)descriptor error:(NSError **)error
{
    if(error)*error=nil;
    return [[SweetMTLRenderPipeline alloc] initWithOwner:self descriptor:descriptor error:error];
}
- (id<MTLRenderPipelineState>)newRenderPipelineStateWithDescriptor:(MTLRenderPipelineDescriptor *)descriptor options:(MTLPipelineOption)options reflection:(MTLAutoreleasedRenderPipelineReflection *)reflection error:(NSError **)error
{
    (void)options;
    if(reflection)*reflection=nil;
    return [self newRenderPipelineStateWithDescriptor:descriptor error:error];
}
- (void)newRenderPipelineStateWithDescriptor:(MTLRenderPipelineDescriptor *)descriptor completionHandler:(MTLNewRenderPipelineStateCompletionHandler)completionHandler
{
    NSError *err=nil;id<MTLRenderPipelineState> p=[self newRenderPipelineStateWithDescriptor:descriptor error:&err];
    if(completionHandler)completionHandler(p,err);
    [p release];
}
- (void)newRenderPipelineStateWithDescriptor:(MTLRenderPipelineDescriptor *)descriptor options:(MTLPipelineOption)options completionHandler:(MTLNewRenderPipelineStateWithReflectionCompletionHandler)completionHandler
{
    NSError *err=nil;MTLAutoreleasedRenderPipelineReflection refl=nil;
    id<MTLRenderPipelineState> p=[self newRenderPipelineStateWithDescriptor:descriptor options:options reflection:&refl error:&err];
    if(completionHandler)completionHandler(p,refl,err);
    [p release];
}
@end
#endif

id<MTLDevice> SweetMTLCreateDevice(NSError **error)
{
    if(error)*error=nil;
    id<MTLDevice> device=[[SweetMTLDevice alloc] initBackend];
    if(!device && error)*error=[NSError errorWithDomain:MTLCommandBufferErrorDomain code:MTLCommandBufferErrorInvalidResource
        userInfo:@{NSLocalizedDescriptionKey:@"Native iOS16 Metal ABI or SweetScatter backend unavailable"}];
    return device;
}

BOOL SweetMTLCommandResult(id<MTLCommandBuffer> commands,uint32_t *sequence,uint32_t *operations)
{
    if(sequence)*sequence=0;if(operations)*operations=0;
    if(!sequence || !operations || ![commands isKindOfClass:[SweetMTLCommandBuffer class]] ||
        commands.status!=MTLCommandBufferStatusCompleted || commands.error)return NO;
    auto buffer=(SweetMTLCommandBuffer *)commands;
    *sequence=[buffer sweetCompletedSequence];*operations=(uint32_t)[buffer sweetGPUOperations];
    return *sequence && *operations;
}

id<MTLBuffer> SweetMTLRetainMemorylessPassBuffer(id<MTLRenderCommandEncoder> encoder,uint32_t slot,SweetMTLMemorylessPassInfo *info)
{
    if(info)memset(info,0,sizeof(*info));
#if !defined(SWEET_METAL_NO_COMPUTE)
    if(info && [encoder isKindOfClass:[SweetMTLRenderEncoder class]])return [(SweetMTLRenderEncoder *)encoder retainMemorylessPassBuffer:slot info:info];
#endif
    return nil;
}
id<MTLBuffer> SweetMTLRetainMultisampleTextureBuffer(id<MTLTexture> input,SweetMTLMultisampleTextureInfo *info)
{
    if(info)memset(info,0,sizeof(*info));
#if !defined(SWEET_METAL_NO_COMPUTE)
    auto texture=(SweetMTLTexture *)input;
    if(info && [texture isKindOfClass:[SweetMTLTexture class]] && !texture->_memorylessOwner && texture.sampleCount>1 && texture->_buffer){
        auto backing=texture->_buffer->_backing;
        *info={(uint64_t)(uintptr_t)texture,backing.gpu_address,backing.logical_bytes,texture->_layout.offset,backing.handle,
            (uint32_t)texture.width,(uint32_t)texture.height,texture->_layout.pitch,(uint32_t)texture.pixelFormat,(uint32_t)texture.sampleCount,{0,0}};
        return [texture->_buffer retain];}
#endif
    return nil;
}
BOOL SweetMTLSetDiagnosticSampleMask(id<MTLRenderCommandEncoder> input,uint32_t mask)
{
#if !defined(SWEET_METAL_NO_COMPUTE)
    if([input isKindOfClass:[SweetMTLRenderEncoder class]])return [(SweetMTLRenderEncoder *)input setDiagnosticSampleMask:mask];
#endif
    return NO;
}
id<MTLBuffer> SweetMTLRetainResolveTextureBuffer(id<MTLTexture> input,SweetMTLMultisampleTextureInfo *info)
{
    if(info)memset(info,0,sizeof(*info));
#if !defined(SWEET_METAL_NO_COMPUTE)
    auto texture=(SweetMTLTexture *)input;
    if(info && [texture isKindOfClass:[SweetMTLTexture class]] && !texture->_memorylessOwner && !texture->_surface && texture.sampleCount==1 &&
        texture.mipmapLevelCount==1 && (texture.usage&MTLTextureUsageRenderTarget) && texture->_buffer){
        auto backing=texture->_buffer->_backing;
        *info={(uint64_t)(uintptr_t)texture,backing.gpu_address,backing.logical_bytes,texture->_layout.offset,backing.handle,
            (uint32_t)texture.width,(uint32_t)texture.height,texture->_layout.pitch,(uint32_t)texture.pixelFormat,1,{0,0}};
        return [texture->_buffer retain];}
#endif
    return nil;
}

id<MTLDevice> SweetMTLCreateRegisteredDevice(NSError **error)
{
    if(error)*error=nil;
#if defined(SWEET_METAL_HOST_TEST)
    if(error)*error=metal_queue_error(@"Host resource fixture cannot register as a native Metal device");return nil;
#else
    if(!sweet_gallium_cfg_process_allowed(getprogname(),nullptr)){if(error)*error=metal_queue_error(@"Process is not allowlisted in /dev/sglram/gallium.cfg");return nil;}
    using AddDevice=void (*)(id<MTLDevice>);
    void *framework=dlopen("/System/Library/Frameworks/Metal.framework/Metal",RTLD_NOW|RTLD_NOLOAD);
    auto add=framework?reinterpret_cast<AddDevice>(dlsym(framework,"MTLAddDevice")):nullptr;
    if(framework)dlclose(framework);
    if(!add){if(error)*error=metal_queue_error(@"Original iOS16 MTLAddDevice unavailable");return nil;}
    static id<MTLDevice> registered=nil;static NSError *registrationError=nil;static dispatch_once_t once;
    dispatch_once(&once,^{
        // Initialize the original framework's registry through its public
        // discovery entry before MTLAddDevice requires _deviceArray to exist.
        id<MTLDevice> existing=MTLCreateSystemDefaultDevice();
        if(existing){registrationError=[metal_queue_error(@"Another original Metal device is already present") retain];[existing release];return;}
        NSError *failure=nil;registered=SweetMTLCreateDevice(&failure);
        if(!registered){registrationError=[failure retain];return;}
        if(![(id)registered conformsToProtocol:objc_getProtocol("MTLDeviceSPI")]){registrationError=[metal_queue_error(@"Native device SPI absent") retain];[registered release];registered=nil;return;}
        add(registered);
    });
    if(!registered){if(error)*error=[[registrationError retain] autorelease];return nil;}
    id<MTLDevice> result=MTLCreateSystemDefaultDevice();
    if(result!=registered){[result release];if(error)*error=metal_queue_error(@"Original system default device differs from registered backend");return nil;}
    return result;
#endif
}
