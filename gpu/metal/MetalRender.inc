// SPDX-License-Identifier: BSD-2-Clause
// Native Metal objects over the existing linear resource and Mesa contract.
#include "MetalTextureRules.h"
#include "NativePresentation16.h"
#include <cmath>
#include "../sweetgl/XRColourShader.h"
#include "../sweetgl/MetalMultisampleAPI.h"
#include "../sweetgl/metal_gallium_kms.h"
#include "../sweetgl/MultisampleLayout.h"
#include <IOSurface/IOSurfaceRef.h>
static constexpr uint32_t kSweetMtlPixelFormatDepth24UnormStencil8=255u;
static inline bool sweet_is_combined_ds_format(MTLPixelFormat f){return (uint32_t)f==kSweetMtlPixelFormatDepth24UnormStencil8 || f==MTLPixelFormatDepth32Float_Stencil8;}
static inline bool sweet_is_depth_format(MTLPixelFormat f){return f==MTLPixelFormatDepth16Unorm || f==MTLPixelFormatDepth32Float || sweet_is_combined_ds_format(f);}
static inline bool sweet_is_stencil_format(MTLPixelFormat f){return f==MTLPixelFormatStencil8 || sweet_is_combined_ds_format(f);}
static inline bool sweet_is_ds_format(MTLPixelFormat f){return sweet_is_depth_format(f) || sweet_is_stencil_format(f);}
@interface SweetMTLTexture : NSObject <MTLTexture> {
@public SweetMTLBuffer *_buffer;SweetTextureLayout _layout;MTLPixelFormat _format;MTLTextureUsage _usage;NSString *_label;
    IOSurfaceRef _surface;NSUInteger _surfacePlane;SweetMTLDevice *_surfaceOwner;SweetMetalBacking _surfaceBacking;MTLResourceOptions _surfaceOptions;
    SweetMTLBuffer *_mipBuffer;SweetTextureLayout _levels[15];uint32_t _levelCount;
    SweetMTLDevice *_memorylessOwner;
    uint32_t _samples;
    bool _drawable,_framebufferOnly;
    MTLTextureType _textureType;uint32_t _depth,_arrayLength;uint64_t _sliceStride;
    SweetMTLTexture *_parentTexture;uint32_t _parentRelativeLevel,_parentRelativeSlice;
    MTLTextureSwizzleChannels _swizzle;
    id<MTLHeap, SweetMTLHeapInternal> _heap;NSUInteger _heapOffset;uint64_t _heapToken;BOOL _aliasable;MTLPurgeableState _purgeableState;
}
- (void)sweetAttachHeap:(SweetMTLHeap *)heap offset:(NSUInteger)offset token:(uint64_t)token;
- (instancetype)initWithBuffer:(SweetMTLBuffer *)buffer descriptor:(MTLTextureDescriptor *)descriptor offset:(NSUInteger)offset pitch:(NSUInteger)pitch;
- (instancetype)initWithOwner:(SweetMTLDevice *)owner descriptor:(MTLTextureDescriptor *)descriptor surface:(IOSurfaceRef)surface plane:(NSUInteger)plane;
- (instancetype)initMemorylessWithOwner:(SweetMTLDevice *)owner descriptor:(MTLTextureDescriptor *)descriptor;
- (instancetype)initViewWithParent:(SweetMTLTexture *)parent pixelFormat:(MTLPixelFormat)pixelFormat textureType:(MTLTextureType)textureType levels:(NSRange)levelRange slices:(NSRange)sliceRange swizzle:(MTLTextureSwizzleChannels)swizzle;
- (SweetMTLTexture *)newMemorylessPassBackingForDevice:(SweetMTLDevice *)owner;
- (SweetMetalBacking)sweetBacking;
- (void *)synchronizedContents;
- (SweetTextureLayout)layoutForLevel:(NSUInteger)level;
- (void *)synchronizedContentsForLevel:(NSUInteger)level;
- (SweetShaderTextureBinding)bindingForIndex:(unsigned)index stage:(unsigned)stage;
@end
@interface SweetMTLSampler : NSObject <MTLSamplerState> {
@public SweetMTLDevice *_owner;SweetShaderSamplerBinding _binding;NSString *_label;
}
- (instancetype)initWithOwner:(SweetMTLDevice *)owner descriptor:(MTLSamplerDescriptor *)descriptor;
@end
@interface SweetMTLRenderPipeline : NSObject <MTLRenderPipelineState> {
@public SweetMTLDevice *_owner;SweetMTLFunction *_vertex,*_fragment;SweetMetalProgram *_program;
    SweetMetalGalliumRenderPipeline *_galliumProgram;
    MTLRenderPipelineDescriptor *_descriptor;MTLPixelFormat _depthFormat,_stencilFormat;uint32_t _samples;
    uint32_t _vertexBufferMask,_fragmentBufferMask;
}
- (instancetype)initWithOwner:(SweetMTLDevice *)owner descriptor:(MTLRenderPipelineDescriptor *)descriptor error:(NSError **)error;
@end
@interface SweetMTLRenderEncoder : NSObject <MTLRenderCommandEncoder> {
    SweetMTLCommandBuffer *_commands;SweetMTLTexture *_target;NSArray *_targets;SweetMTLRenderPipeline *_pipeline;
    NSMutableDictionary *_vertexBuffers,*_fragmentBuffers,*_vertexTextures,*_fragmentTextures,*_vertexSamplers,*_fragmentSamplers;
    SweetRenderPass _pass;SweetRenderDraw _draw;SweetRenderDepthPass _depthPass;SweetMTLTexture *_depthTarget;SweetDepthStencilState _depthState;
    SweetRenderStencilPass _stencilPass;SweetMTLTexture *_stencilTarget;
    NSArray *_memorylessBindings;
    NSArray *_resolveOperations;uint32_t _samples,_sampleMask;
    BOOL _ended,_drew;NSString *_label;
}
- (instancetype)initWithCommands:(SweetMTLCommandBuffer *)commands descriptor:(MTLRenderPassDescriptor *)descriptor;
- (id<MTLBuffer>)retainMemorylessPassBuffer:(uint32_t)slot info:(SweetMTLMemorylessPassInfo *)info;
- (BOOL)setDiagnosticSampleMask:(uint32_t)mask;
@end

@implementation SweetMTLTexture
- (instancetype)initMemorylessWithOwner:(SweetMTLDevice *)owner descriptor:(MTLTextureDescriptor *)d
{
    if(!(self=[super init]))return nil;
    bool depth=d && sweet_is_depth_format(d.pixelFormat),stencil=d && sweet_is_stencil_format(d.pixelFormat);
    unsigned pixel=d?sweet_texture_pixel_bytes((uint32_t)d.pixelFormat):0;uint64_t bytes=0;
    unsigned samples=d && d.sampleCount<=4?(unsigned)d.sampleCount:0;
    SweetNativeTextureFlags flags;
    uint64_t pitch=d?((uint64_t)d.width*pixel*samples+63)&~UINT64_C(63):0;
    if(!owner || !d || !pixel || d.width>16384 || d.height>16384 || d.storageMode!=MTLStorageModeMemoryless || d.textureType!=(samples>1?MTLTextureType2DMultisample:MTLTextureType2D) ||
        d.depth!=1 || d.arrayLength!=1 || !sweet_multisample_count(samples) || d.mipmapLevelCount!=1 || d.usage!=MTLTextureUsageRenderTarget ||
        !sweet_metal_shared_options(d.resourceOptions&~MTLResourceStorageModeMask) || !sweet_native_texture_flags(d,false,flags) ||
        (samples==1 && ((depth && !sweetgl_metal_depth32_supported()) || (stencil && !sweetgl_metal_stencil8_supported()))) ||
        (samples>1 && !sweetgl_metal_multisample_supported((uint32_t)d.pixelFormat,samples)) ||
        (samples==1 && !sweet_texture_chain(d.width,d.height,(uint32_t)d.pixelFormat,0,pitch,1,(UINT64_C(256)<<20)-128,_levels,bytes)) ||
        (samples>1 && !sweet_multisample_layout((uint32_t)d.width,(uint32_t)d.height,pixel,samples,(uint32_t)pitch,0,(UINT64_C(256)<<20)-128))){
        [self release];return nil;}
    if(samples>1)_levels[0]={(uint32_t)d.width,(uint32_t)d.height,(uint32_t)pitch,pixel*samples,0,pitch*d.height};
    _samples=samples;_framebufferOnly=true;
    _textureType=samples>1?MTLTextureType2DMultisample:MTLTextureType2D;_depth=1;_arrayLength=1;_sliceStride=_levels[0].bytes;
    _swizzle=MTLTextureSwizzleChannelsDefault;
    _memorylessOwner=[owner retain];_layout=_levels[0];_levelCount=1;_format=d.pixelFormat;_usage=d.usage;
    _surfaceOptions=(d.resourceOptions&~(MTLResourceCPUCacheModeMask|MTLResourceHazardTrackingModeMask))|MTLResourceHazardTrackingModeTracked;return self;
}
- (SweetMTLTexture *)newMemorylessPassBackingForDevice:(SweetMTLDevice *)owner
{
    if(!_memorylessOwner || owner!=_memorylessOwner)return nil;
    // No backing is shared between encoders, even when one public transient
    // texture is reused on concurrent queues. All draws in this pass retain
    // this one private page until its actual fences retire.
    auto d=[MTLTextureDescriptor new];d.width=_layout.width;d.height=_layout.height;d.pixelFormat=_format;
    d.sampleCount=_samples;d.textureType=_samples>1?MTLTextureType2DMultisample:MTLTextureType2D;
    d.usage=MTLTextureUsageRenderTarget;d.resourceOptions=(_surfaceOptions&~MTLResourceStorageModeMask)|MTLResourceStorageModePrivate;
    auto buffer=(SweetMTLBuffer *)[owner newBufferWithLength:_layout.bytes+128 options:_surfaceOptions&~MTLResourceStorageModeMask];
    auto texture=buffer?[[SweetMTLTexture alloc] initWithBuffer:buffer descriptor:d offset:64 pitch:_layout.pitch]:nil;
    [buffer release];[d release];return texture;
}
- (instancetype)initWithBuffer:(SweetMTLBuffer *)buffer descriptor:(MTLTextureDescriptor *)d offset:(NSUInteger)offset pitch:(NSUInteger)pitch
{
    if(!(self=[super init]))return nil;
    uint64_t total=0,sliceStride=0,totalBytes=0;uint32_t slices=0;
    bool gallium=sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM;
    bool depth=d && sweet_is_depth_format(d.pixelFormat);
    bool stencil=d && sweet_is_stencil_format(d.pixelFormat);
    unsigned samples=d && d.sampleCount<=4?(unsigned)d.sampleCount:0;bool multisample=samples==2 || samples==4;
    SweetNativeTextureFlags flags;
    bool dimsOk=d && sweet_metal_rt_texture_descriptor_dims_valid((uint32_t)d.textureType,d.width,d.height,d.depth,d.arrayLength,(uint32_t)d.mipmapLevelCount,samples,gallium,&slices);
    if(![buffer isKindOfClass:[SweetMTLBuffer class]] || !d || !dimsOk || pitch>UINT32_MAX ||
        !sweet_multisample_count(samples) || !sweet_metal_shared_options(d.resourceOptions&~MTLResourceStorageModeMask) || !sweet_native_texture_flags(d,false,flags) ||
        (d.storageMode!=MTLStorageModeShared && d.storageMode!=MTLStorageModePrivate) ||
        (multisample && (d.storageMode!=MTLStorageModePrivate || d.mipmapLevelCount!=1 || d.usage!=MTLTextureUsageRenderTarget || !sweetgl_metal_multisample_supported((uint32_t)d.pixelFormat,samples))) ||
        !sweet_metal_rt_texture_usage_allowed((uint32_t)d.usage,gallium) ||
        (depth && (d.textureType!=MTLTextureType2D || d.mipmapLevelCount!=1 || !sweet_metal_depth_stencil_usage_allowed((uint32_t)d.usage) || !sweetgl_metal_depth32_supported())) ||
        (stencil && (d.textureType!=MTLTextureType2D || d.mipmapLevelCount!=1 || !sweet_metal_depth_stencil_usage_allowed((uint32_t)d.usage) || !sweetgl_metal_stencil8_supported())) ||
        (!multisample && !sweet_texture_chain(d.width,d.height,(uint32_t)d.pixelFormat,offset,pitch,(uint32_t)d.mipmapLevelCount,buffer.length,_levels,total)) ||
        (multisample && !sweet_multisample_layout((uint32_t)d.width,(uint32_t)d.height,sweet_texture_pixel_bytes((uint32_t)d.pixelFormat),samples,(uint32_t)pitch,offset,buffer.length))){
        [self release];return nil;}
    if(!multisample){
        uint64_t lvlBytes[15]={};for(uint32_t i=0;i<(uint32_t)d.mipmapLevelCount;++i)lvlBytes[i]=_levels[i].bytes;
        if(offset>buffer.length || !sweet_metal_rt_texture_total_bytes((uint32_t)d.textureType,d.depth,d.arrayLength,lvlBytes,(uint32_t)d.mipmapLevelCount,buffer.length-offset,&sliceStride,&totalBytes)){
            [self release];return nil;}
    }else{
        _levels[0]={(uint32_t)d.width,(uint32_t)d.height,(uint32_t)pitch,sweet_texture_pixel_bytes((uint32_t)d.pixelFormat)*samples,offset,pitch*d.height};
        sliceStride=_levels[0].bytes;
    }
    _samples=samples;_framebufferOnly=flags.framebufferOnly;
    _textureType=d.textureType;_depth=(uint32_t)d.depth;_arrayLength=(uint32_t)d.arrayLength;_sliceStride=sliceStride;
    _swizzle=MTLTextureSwizzleChannelsDefault;
    _layout=_levels[0];_levelCount=(uint32_t)d.mipmapLevelCount;_buffer=[buffer retain];_format=d.pixelFormat;_usage=d.usage;_surfaceOptions=d.resourceOptions&~MTLResourceCPUCacheModeMask;return self;
}
- (instancetype)initWithOwner:(SweetMTLDevice *)owner descriptor:(MTLTextureDescriptor *)d surface:(IOSurfaceRef)surface plane:(NSUInteger)plane
{
    if(!(self=[super init]))return nil;
    if(surface)_surface=(IOSurfaceRef)CFRetain(surface);
    SweetNativeTextureFlags flags;
    bool gallium=sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM;
    unsigned pixel=d?sweet_texture_pixel_bytes((uint32_t)d.pixelFormat):0;
    size_t planeCount=surface?IOSurfaceGetPlaneCount(surface):0;
    bool multiPlane=planeCount>0;
    uint32_t surfaceFourCC=surface?IOSurfaceGetPixelFormat(surface):0;
    uint64_t capacity=surface?IOSurfaceGetAllocSize(surface):0,planeOffset=0;
    uintptr_t surfaceBase=surface?(uintptr_t)IOSurfaceGetBaseAddress(surface):0;
    uint32_t planeW=0,planeH=0,planeBpe=0;uint64_t pitch=0;uintptr_t planeBase=0;
    if(surface && (!multiPlane || plane<planeCount)){
        planeW=(uint32_t)(multiPlane?IOSurfaceGetWidthOfPlane(surface,plane):IOSurfaceGetWidth(surface));
        planeH=(uint32_t)(multiPlane?IOSurfaceGetHeightOfPlane(surface,plane):IOSurfaceGetHeight(surface));
        planeBpe=(uint32_t)(multiPlane?IOSurfaceGetBytesPerElementOfPlane(surface,plane):IOSurfaceGetBytesPerElement(surface));
        pitch=(uint64_t)(multiPlane?IOSurfaceGetBytesPerRowOfPlane(surface,plane):IOSurfaceGetBytesPerRow(surface));
        planeBase=(uintptr_t)(multiPlane?IOSurfaceGetBaseAddressOfPlane(surface,plane):IOSurfaceGetBaseAddress(surface));
    }
    bool valid=owner && d && !sweet_is_ds_format(d.pixelFormat) && surface &&
        d.textureType==MTLTextureType2D && d.depth==1 && d.arrayLength==1 && d.sampleCount==1 &&
        (multiPlane?d.mipmapLevelCount==1:d.mipmapLevelCount<=15) &&
        (d.storageMode==MTLStorageModeShared || d.storageMode==MTLStorageModePrivate) &&
        sweet_metal_shared_options(d.resourceOptions&~MTLResourceStorageModeMask) && sweet_native_texture_flags(d,true,flags) &&
        (!multiPlane || !flags.drawable) &&
        sweet_metal_rt_texture_usage_allowed((uint32_t)d.usage,gallium) &&
        sweet_metal_rt_iosurface_plane_validate(surfaceFourCC,planeCount,plane,(uint32_t)d.pixelFormat,
            (uint32_t)d.width,(uint32_t)d.height,planeW,planeH,planeBpe,pitch,surfaceBase,planeBase,capacity,pixel,&planeOffset);
    if(valid){uint64_t total=0;
        valid=sweet_texture_chain(d.width,d.height,(uint32_t)d.pixelFormat,planeOffset,pitch,(uint32_t)d.mipmapLevelCount,multiPlane?capacity:(UINT64_C(256)<<20),_levels,total) &&
            planeOffset<=capacity && _levels[0].bytes<=capacity-planeOffset;
        if(valid){_layout=_levels[0];_levelCount=(uint32_t)d.mipmapLevelCount;}
        if(valid && flags.drawable)valid=d.mipmapLevelCount==1 && (d.pixelFormat==MTLPixelFormatRGBA8Unorm || d.pixelFormat==MTLPixelFormatRGBA8Unorm_sRGB ||
            d.pixelFormat==MTLPixelFormatBGRA8Unorm || d.pixelFormat==MTLPixelFormatBGRA8Unorm_sRGB);
        if(valid && flags.drawable)valid=surfaceFourCC==
            (d.pixelFormat==MTLPixelFormatBGRA8Unorm || d.pixelFormat==MTLPixelFormatBGRA8Unorm_sRGB?UINT32_C(0x42475241):UINT32_C(0x52474241));
        if(valid && ((d.usage&MTLTextureUsageRenderTarget) || flags.drawable)){auto lock=IOSurfaceLock(surface,0,nullptr);valid=lock==KERN_SUCCESS;
            if(valid)valid=IOSurfaceUnlock(surface,0,nullptr)==KERN_SUCCESS;}
        if(valid)valid=sweetgl_metal_surface_import(IOSurfaceGetID(surface),surfaceBase,planeOffset+_layout.bytes,&_surfaceBacking)==0 &&
            sweet_metal_surface_backing_valid(&_surfaceBacking);
        if(valid && _levelCount>1){_mipBuffer=(SweetMTLBuffer *)[owner newBufferWithLength:total-_layout.bytes options:d.resourceOptions&~MTLResourceStorageModeMask];valid=_mipBuffer!=nil;
            if(valid)for(unsigned level=1;level<_levelCount;++level)_levels[level].offset-=_layout.bytes;}}
    if(!valid){if(_surfaceBacking.handle)(void)sweetgl_metal_buffer_release(_surfaceBacking.handle);memset(&_surfaceBacking,0,sizeof(_surfaceBacking));
        fprintf(stderr,"SWEET METAL IOSURFACE rejected id=%u plane=%lu format=%lu width=%lu height=%lu\n",surface?IOSurfaceGetID(surface):0,(unsigned long)plane,(unsigned long)(d?d.pixelFormat:0),(unsigned long)(d?d.width:0),(unsigned long)(d?d.height:0));[self release];return nil;}
    _surfacePlane=plane;_surfaceOwner=[owner retain];_format=d.pixelFormat;_usage=d.usage;_surfaceOptions=d.resourceOptions&~MTLResourceCPUCacheModeMask;_samples=1;
    _textureType=MTLTextureType2D;_depth=1;_arrayLength=1;_sliceStride=_layout.bytes;_swizzle=MTLTextureSwizzleChannelsDefault;
    _drawable=flags.drawable;_framebufferOnly=flags.framebufferOnly;
    [_surfaceOwner->_resourceLock lock];_surfaceOwner->_allocatedBytes+=_surfaceBacking.allocated_bytes;[_surfaceOwner->_resourceLock unlock];
    return self;
}
- (instancetype)initViewWithParent:(SweetMTLTexture *)parent pixelFormat:(MTLPixelFormat)pixelFormat textureType:(MTLTextureType)textureType levels:(NSRange)levelRange slices:(NSRange)sliceRange swizzle:(MTLTextureSwizzleChannels)swizzle
{
    if(!(self=[super init]))return nil;
    if(![parent isKindOfClass:[SweetMTLTexture class]]){[self release];return nil;}
    uint32_t parentSlices=sweet_metal_rt_texture_total_slices((uint32_t)parent.textureType,(uint32_t)parent.arrayLength);
    if(!sweet_metal_rt_validate_texture_view((uint32_t)parent.pixelFormat,(uint32_t)parent.textureType,(uint32_t)parent.mipmapLevelCount,parentSlices,
        (uint32_t)parent.sampleCount,parent->_memorylessOwner!=nil,(uint32_t)pixelFormat,(uint32_t)textureType,
        levelRange.location,levelRange.length,sliceRange.location,sliceRange.length,
        (uint32_t)swizzle.red,(uint32_t)swizzle.green,(uint32_t)swizzle.blue,(uint32_t)swizzle.alpha)){
        [self release];return nil;}
    _parentTexture=[parent retain];
    _parentRelativeLevel=parent->_parentRelativeLevel+(uint32_t)levelRange.location;
    _parentRelativeSlice=parent->_parentRelativeSlice+(uint32_t)sliceRange.location;
    _format=pixelFormat;_textureType=textureType;_usage=parent->_usage;_surfaceOptions=parent->_surfaceOptions;
    _samples=parent->_samples;_framebufferOnly=parent->_framebufferOnly;_drawable=false;
    _depth=(textureType==MTLTextureType3D)?(uint32_t)((parent.depth>>levelRange.location)?(parent.depth>>levelRange.location):1):1;
    _arrayLength=(textureType==MTLTextureType2DArray)?(uint32_t)sliceRange.length:1;
    _sliceStride=parent->_sliceStride;_swizzle=swizzle;_levelCount=(uint32_t)levelRange.length;
    uint64_t sliceBias=(parent->_surface==nullptr && sliceRange.location)?(uint64_t)sliceRange.location*parent->_sliceStride:0;
    for(uint32_t i=0;i<_levelCount;++i){
        _levels[i]=parent->_levels[levelRange.location+i];
        _levels[i].offset+=sliceBias;
    }
    _layout=_levels[0];
    return self;
}
- (id<MTLTexture>)newTextureViewWithPixelFormat:(MTLPixelFormat)pixelFormat
{
    uint32_t totalSlices=sweet_metal_rt_texture_total_slices((uint32_t)self.textureType,(uint32_t)self.arrayLength);
    return [[SweetMTLTexture alloc] initViewWithParent:self pixelFormat:pixelFormat textureType:self.textureType
        levels:NSMakeRange(0,_levelCount) slices:NSMakeRange(0,totalSlices) swizzle:_swizzle];
}
- (id<MTLTexture>)newTextureViewWithPixelFormat:(MTLPixelFormat)pixelFormat textureType:(MTLTextureType)textureType levels:(NSRange)levelRange slices:(NSRange)sliceRange
{
    return [[SweetMTLTexture alloc] initViewWithParent:self pixelFormat:pixelFormat textureType:textureType
        levels:levelRange slices:sliceRange swizzle:_swizzle];
}
- (id<MTLTexture>)newTextureViewWithPixelFormat:(MTLPixelFormat)pixelFormat textureType:(MTLTextureType)textureType levels:(NSRange)levelRange slices:(NSRange)sliceRange swizzle:(MTLTextureSwizzleChannels)swizzle
{
    return [[SweetMTLTexture alloc] initViewWithParent:self pixelFormat:pixelFormat textureType:textureType
        levels:levelRange slices:sliceRange swizzle:swizzle];
}
- (void)dealloc{if(!_parentTexture && _surfaceBacking.handle){int status=sweetgl_metal_buffer_release(_surfaceBacking.handle);
        if(!status){[_surfaceOwner->_resourceLock lock];_surfaceOwner->_allocatedBytes-=_surfaceBacking.allocated_bytes;[_surfaceOwner->_resourceLock unlock];}
        else fprintf(stderr,"SWEET METAL IOSURFACE release failed handle=%u status=%d\n",_surfaceBacking.handle,status);}
    if(_heap && _heapToken)[_heap sweetReleaseToken:_heapToken];
    if(_surface)CFRelease(_surface);[_heap release];[_parentTexture release];[_surfaceOwner release];[_memorylessOwner release];[_mipBuffer release];[_buffer release];[_label release];[super dealloc];}
- (SweetMetalBacking)sweetBacking{return _parentTexture?[_parentTexture sweetBacking]:_memorylessOwner?SweetMetalBacking{}:_surface?_surfaceBacking:_buffer->_backing;}
- (void *)synchronizedContents{return _parentTexture?[_parentTexture synchronizedContents]:_memorylessOwner?nullptr:_surface?(sweetgl_metal_buffer_synchronize(_surfaceBacking.handle)?nullptr:_surfaceBacking.contents):_buffer.contents;}
- (SweetTextureLayout)layoutForLevel:(NSUInteger)level
{if(level>=_levelCount)[NSException raise:NSInvalidArgumentException format:@"Metal mipmap level outside texture"];return _levels[level];}
- (void *)synchronizedContentsForLevel:(NSUInteger)level
{(void)[self layoutForLevel:level];return _parentTexture?[_parentTexture synchronizedContentsForLevel:_parentRelativeLevel+level]:(_surface && level?_mipBuffer.contents:[self synchronizedContents]);}
- (id<MTLDevice>)device{return _parentTexture?_parentTexture.device:_memorylessOwner?_memorylessOwner:_surface?_surfaceOwner:_buffer.device;}
- (id<MTLBuffer>)buffer{return _parentTexture?_parentTexture.buffer:(_memorylessOwner || _framebufferOnly || self.storageMode==MTLStorageModePrivate?nil:_buffer);}
- (IOSurfaceRef)iosurface{return _parentTexture?_parentTexture.iosurface:_surface;}
- (NSUInteger)iosurfacePlane{return _parentTexture?_parentTexture.iosurfacePlane:_surfacePlane;}
- (NSUInteger)bufferOffset{return _layout.offset;}
- (NSUInteger)bufferBytesPerRow{return _memorylessOwner?0:_layout.pitch;}
- (NSUInteger)width{return _layout.width;}
- (NSUInteger)height{return _layout.height;}
- (NSUInteger)depth{return _depth?_depth:1;}
- (NSUInteger)arrayLength{return _arrayLength?_arrayLength:1;}
- (NSUInteger)mipmapLevelCount{return _levelCount;}
- (NSUInteger)sampleCount{return _samples;}
- (MTLTextureType)textureType{return _textureType?_textureType:(_samples>1?MTLTextureType2DMultisample:MTLTextureType2D);}
- (MTLPixelFormat)pixelFormat{return _format;}
- (MTLTextureUsage)usage{return _usage;}
- (MTLStorageMode)storageMode{return (MTLStorageMode)((_surfaceOptions&MTLResourceStorageModeMask)>>MTLResourceStorageModeShift);}
- (MTLCPUCacheMode)cpuCacheMode{return MTLCPUCacheModeDefaultCache;}
- (MTLHazardTrackingMode)hazardTrackingMode{return _parentTexture?_parentTexture.hazardTrackingMode:_memorylessOwner?MTLHazardTrackingModeTracked:_surface?MTLHazardTrackingModeTracked:_buffer.hazardTrackingMode;}
- (MTLResourceOptions)resourceOptions{return _surfaceOptions;}
- (void)sweetAttachHeap:(SweetMTLHeap *)heap offset:(NSUInteger)offset token:(uint64_t)token
{
    if(_heap && _heapToken)[_heap sweetReleaseToken:_heapToken];
    id<MTLHeap, SweetMTLHeapInternal> nextHeap=(id<MTLHeap, SweetMTLHeapInternal>)[heap retain];[_heap release];_heap=nextHeap;
    _heapOffset=heap?offset:0;_heapToken=heap?token:0;_aliasable=NO;
    if(!_purgeableState)_purgeableState=MTLPurgeableStateNonVolatile;
}
- (id<MTLHeap>)heap{return _parentTexture?_parentTexture.heap:(id<MTLHeap>)_heap;}
- (NSUInteger)heapOffset{return _parentTexture?_parentTexture.heapOffset:(_heap?_heapOffset:0);}
- (id<MTLTexture>)parentTexture{return _parentTexture;}
- (NSUInteger)parentRelativeLevel{return _parentRelativeLevel;}
- (NSUInteger)parentRelativeSlice{return _parentRelativeSlice;}
- (MTLTextureSwizzleChannels)swizzle{return _swizzle;}
- (BOOL)isAliasable{return _parentTexture?_parentTexture.isAliasable:_aliasable;}
- (void)makeAliasable
{
    if(_parentTexture || !_heap || _aliasable)return;
    _aliasable=YES;
    [_heap sweetMarkAliasableToken:_heapToken];
}
- (MTLPurgeableState)setPurgeableState:(MTLPurgeableState)state
{
    if(!_purgeableState)_purgeableState=MTLPurgeableStateNonVolatile;
    if(state==MTLPurgeableStateKeepCurrent)return _purgeableState;
    if(state!=MTLPurgeableStateNonVolatile && state!=MTLPurgeableStateVolatile && state!=MTLPurgeableStateEmpty)return _purgeableState;
    MTLPurgeableState prev=_purgeableState;
    _purgeableState=state;
    return prev;
}
- (BOOL)allowGPUOptimizedContents{return NO;}
- (NSUInteger)allocatedSize{return _parentTexture?0:_memorylessOwner?0:_surface?_surfaceBacking.allocated_bytes+_mipBuffer.allocatedSize:_buffer.allocatedSize;}
- (BOOL)framebufferOnly{return _framebufferOnly;}
- (BOOL)isFramebufferOnly{return [self framebufferOnly];}
- (BOOL)isDrawable{return _drawable;}
- (NSUInteger)rotation{return 0;}
- (NSUInteger)protectionOptions{return 0;}
- (NSString *)label{return _label;}
- (void)setLabel:(NSString *)label{NSString *next=[label copy];[_label release];_label=next;}
- (void)replaceRegion:(MTLRegion)region mipmapLevel:(NSUInteger)level withBytes:(const void *)bytes bytesPerRow:(NSUInteger)pitch
{
    uint64_t offset=0,span=0;SweetTextureLayout layout=[self layoutForLevel:level];
    if(self.storageMode!=MTLStorageModeShared || _framebufferOnly || region.origin.z || region.size.depth!=1 || !sweet_texture_region(layout,region.origin.x,region.origin.y,region.size.width,region.size.height,pitch,offset,span) ||
        (span && (!bytes || span>UINTPTR_MAX-(uintptr_t)bytes)))[NSException raise:NSInvalidArgumentException format:@"Invalid Metal texture upload region/stride"];
    if(!span)return;unsigned char *target=(unsigned char *)[self synchronizedContentsForLevel:level];if(!target)[NSException raise:NSInternalInconsistencyException format:@"Texture backing synchronization failed"];
    IOSurfaceRef surf=self.iosurface;
    if(surf && !level && !_parentRelativeLevel && IOSurfaceLock(surf,0,nullptr)!=KERN_SUCCESS)[NSException raise:NSInternalInconsistencyException format:@"Original IOSurface write lock failed"];
    for(NSUInteger row=0;row<region.size.height;++row)memcpy(target+offset+row*layout.pitch,(const unsigned char *)bytes+row*pitch,region.size.width*layout.bytes_per_pixel);
    if(surf && !level && !_parentRelativeLevel && IOSurfaceUnlock(surf,0,nullptr)!=KERN_SUCCESS)[NSException raise:NSInternalInconsistencyException format:@"Original IOSurface write unlock failed"];
}
- (void)getBytes:(void *)bytes bytesPerRow:(NSUInteger)pitch fromRegion:(MTLRegion)region mipmapLevel:(NSUInteger)level
{
    uint64_t offset=0,span=0;SweetTextureLayout layout=[self layoutForLevel:level];
    if(self.storageMode!=MTLStorageModeShared || _framebufferOnly || region.origin.z || region.size.depth!=1 || !sweet_texture_region(layout,region.origin.x,region.origin.y,region.size.width,region.size.height,pitch,offset,span) ||
        (span && (!bytes || span>UINTPTR_MAX-(uintptr_t)bytes)))[NSException raise:NSInvalidArgumentException format:@"Invalid Metal texture read region/stride"];
    if(!span)return;const unsigned char *source=(const unsigned char *)[self synchronizedContentsForLevel:level];if(!source)[NSException raise:NSInternalInconsistencyException format:@"Texture backing synchronization failed"];
    IOSurfaceRef surf=self.iosurface;
    if(surf && !level && !_parentRelativeLevel && IOSurfaceLock(surf,kIOSurfaceLockReadOnly,nullptr)!=KERN_SUCCESS)[NSException raise:NSInternalInconsistencyException format:@"Original IOSurface read lock failed"];
    for(NSUInteger row=0;row<region.size.height;++row)memcpy((unsigned char *)bytes+row*pitch,source+offset+row*layout.pitch,region.size.width*layout.bytes_per_pixel);
    if(surf && !level && !_parentRelativeLevel && IOSurfaceUnlock(surf,kIOSurfaceLockReadOnly,nullptr)!=KERN_SUCCESS)[NSException raise:NSInternalInconsistencyException format:@"Original IOSurface read unlock failed"];
}
- (void)replaceRegion:(MTLRegion)region mipmapLevel:(NSUInteger)level slice:(NSUInteger)slice withBytes:(const void *)bytes bytesPerRow:(NSUInteger)pitch bytesPerImage:(NSUInteger)imagePitch
{
    uint32_t totalSlices=sweet_metal_rt_texture_total_slices((uint32_t)self.textureType,(uint32_t)self.arrayLength);
    SweetTextureLayout layout=[self layoutForLevel:level];
    uint64_t offset=0,span=0;
    if(self.storageMode!=MTLStorageModeShared || _framebufferOnly || slice>=totalSlices ||
        !sweet_texture_region(layout,region.origin.x,region.origin.y,region.size.width,region.size.height,pitch,offset,span) ||
        (imagePitch && imagePitch<span))[NSException raise:NSInvalidArgumentException format:@"Invalid texture slice/image stride"];
    if(slice==0 && region.origin.z==0 && region.size.depth==1){[self replaceRegion:region mipmapLevel:level withBytes:bytes bytesPerRow:pitch];return;}
    uint64_t lvlDepth=(self.depth>>level)?(self.depth>>level):1;
    if(region.origin.z>lvlDepth || region.size.depth>lvlDepth-region.origin.z || (region.size.depth>1 && !imagePitch))
        [NSException raise:NSInvalidArgumentException format:@"Invalid 3D texture depth region"];
    if(!span || !region.size.depth)return;
    unsigned char *target=(unsigned char *)[self synchronizedContentsForLevel:level];
    if(!target)[NSException raise:NSInternalInconsistencyException format:@"Texture backing synchronization failed"];
    uint64_t sliceOffset=slice*_sliceStride;
    for(NSUInteger z=0;z<region.size.depth;++z){
        uint64_t zOff=sliceOffset+(region.origin.z+z)*layout.bytes;
        const unsigned char *srcPlane=(const unsigned char *)bytes+z*imagePitch;
        for(NSUInteger row=0;row<region.size.height;++row)
            memcpy(target+offset+zOff+row*layout.pitch,srcPlane+row*pitch,region.size.width*layout.bytes_per_pixel);
    }
}
- (void)getBytes:(void *)bytes bytesPerRow:(NSUInteger)pitch bytesPerImage:(NSUInteger)imagePitch fromRegion:(MTLRegion)region mipmapLevel:(NSUInteger)level slice:(NSUInteger)slice
{
    uint32_t totalSlices=sweet_metal_rt_texture_total_slices((uint32_t)self.textureType,(uint32_t)self.arrayLength);
    SweetTextureLayout layout=[self layoutForLevel:level];
    uint64_t offset=0,span=0;
    if(self.storageMode!=MTLStorageModeShared || _framebufferOnly || slice>=totalSlices ||
        !sweet_texture_region(layout,region.origin.x,region.origin.y,region.size.width,region.size.height,pitch,offset,span) ||
        (imagePitch && imagePitch<span))[NSException raise:NSInvalidArgumentException format:@"Invalid texture slice/image stride"];
    if(slice==0 && region.origin.z==0 && region.size.depth==1){[self getBytes:bytes bytesPerRow:pitch fromRegion:region mipmapLevel:level];return;}
    uint64_t lvlDepth=(self.depth>>level)?(self.depth>>level):1;
    if(region.origin.z>lvlDepth || region.size.depth>lvlDepth-region.origin.z || (region.size.depth>1 && !imagePitch))
        [NSException raise:NSInvalidArgumentException format:@"Invalid 3D texture depth region"];
    if(!span || !region.size.depth)return;
    const unsigned char *source=(const unsigned char *)[self synchronizedContentsForLevel:level];
    if(!source)[NSException raise:NSInternalInconsistencyException format:@"Texture backing synchronization failed"];
    uint64_t sliceOffset=slice*_sliceStride;
    for(NSUInteger z=0;z<region.size.depth;++z){
        uint64_t zOff=sliceOffset+(region.origin.z+z)*layout.bytes;
        unsigned char *dstPlane=(unsigned char *)bytes+z*imagePitch;
        for(NSUInteger row=0;row<region.size.height;++row)
            memcpy(dstPlane+row*pitch,source+offset+zOff+row*layout.pitch,region.size.width*layout.bytes_per_pixel);
    }
}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=texture selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
- (SweetShaderTextureBinding)bindingForIndex:(unsigned)index stage:(unsigned)stage
{
    if(_memorylessOwner)return {};
    SweetShaderTextureBinding binding={[self sweetBacking].handle,index,stage,_layout.width,_layout.height,_layout.pitch,(uint32_t)_format,(uint32_t)_usage,_layout.offset};
    binding.mip_count=_levelCount;
    uint32_t mgType=SWEET_MG_TEX_TYPE_2D;
    (void)sweet_metal_rt_texture_type_to_mg((uint32_t)self.textureType,&mgType);
    if(mgType!=SWEET_MG_TEX_TYPE_2D || _parentRelativeSlice || _parentRelativeLevel)
        binding.reserved=sweet_mg_pack_tex_subresource(mgType,_parentRelativeSlice,_parentRelativeLevel);
    bool swizOk=false;
    uint32_t swizBits=sweet_metal_rt_pack_mtl_swizzle((uint32_t)_swizzle.red,(uint32_t)_swizzle.green,(uint32_t)_swizzle.blue,(uint32_t)_swizzle.alpha,&swizOk);
    if(swizOk && swizBits)binding.usage|=swizBits;
    SweetMTLTexture *root=self;while(root->_parentTexture)root=root->_parentTexture;
    uint32_t mipHandle=root->_surface?root->_mipBuffer->_backing.handle:root->_buffer->_backing.handle;
    for(unsigned level=1;level<_levelCount;++level){auto layout=_levels[level];binding.mips[level-1]={mipHandle,layout.width,layout.height,layout.pitch,layout.offset};}
    return binding;
}
@end

#include "MetalPresentation.inc"
#include "MetalMemoryless.inc"
#include "MetalMultisample.inc"

@implementation SweetMTLSampler
- (instancetype)initWithOwner:(SweetMTLDevice *)owner descriptor:(MTLSamplerDescriptor *)d
{
    if(!(self=[super init]))return nil;
    bool gallium=sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM;
    uint32_t sMode=d?(uint32_t)d.sAddressMode:0u,tMode=d?(uint32_t)d.tAddressMode:0u;
    uint32_t borderColor=(d && (sMode==5u || tMode==5u))?(uint32_t)d.borderColor:0u;
    if(!owner || !d || d.minFilter>MTLSamplerMinMagFilterLinear || d.magFilter>MTLSamplerMinMagFilterLinear || d.mipFilter>MTLSamplerMipFilterLinear ||
        !sweet_metal_sampler_address_mode_supported(sMode,gallium) || !sweet_metal_sampler_address_mode_supported(tMode,gallium) ||
        !sweet_metal_sampler_border_color_valid(borderColor) ||
        !d.normalizedCoordinates || d.compareFunction!=MTLCompareFunctionNever ||
        !sweet_metal_sampler_anisotropy_valid((uint64_t)d.maxAnisotropy,gallium) ||
        !sweet_metal_sampler_lod_clamp_valid(d.lodMinClamp,d.lodMaxClamp)){[self release];return nil;}
    uint32_t packedNorm=gallium?sweet_metal_sampler_pack_normalized(borderColor,(uint32_t)d.maxAnisotropy):1u;
    _owner=[owner retain];_binding={0,0,(uint32_t)d.minFilter,(uint32_t)d.magFilter,(uint32_t)d.mipFilter,sMode,tMode,packedNorm,d.lodMinClamp,d.lodMaxClamp};
    _label=[d.label copy];return self;
}
- (void)dealloc{[_owner release];[_label release];[super dealloc];}
- (id<MTLDevice>)device{return _owner;}
- (NSString *)label{return _label;}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=sampler selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
@end

static bool render_entry(SweetMTLFunction *function,unsigned stage,GPU::Compiler::Entry &entry,std::string &error)
{
    if(![function isKindOfClass:[SweetMTLFunction class]] || function->_stage!=stage){error="Wrong AIR graphics stage";return false;}
    // This native function owns an immutable library slice and constant-value
    // snapshot. Cache only successful translations, with a per-function lock;
    // different specializations never share an entry or a transient failure.
    std::lock_guard<std::mutex> lock(function->_graphicsMutex);
    if(function->_graphicsEntry){entry=*function->_graphicsEntry;
        fprintf(stderr,"SWEET AIR GRAPHICS cache=hit stage=%u name=%s bytes=%lu\n",stage,function->_name.UTF8String,(unsigned long)entry.glsl.size());return true;}
    NSData *source=function->_airData;std::vector<GPU::Compiler::Entry> entries;
    if(!source || !GPU::Compiler::lowerAIR(source.bytes,source.length,entries,error,function->_name.UTF8String,function->_constants) || entries.size()!=1)return false;
    function->_graphicsEntry=std::make_unique<GPU::Compiler::Entry>(std::move(entries[0]));entry=*function->_graphicsEntry;
    fprintf(stderr,"SWEET AIR GRAPHICS cache=miss stage=%u name=%s bytes=%lu\n",stage,function->_name.UTF8String,(unsigned long)entry.glsl.size());return true;
}
@implementation SweetMTLRenderPipeline
- (instancetype)initWithOwner:(SweetMTLDevice *)owner descriptor:(MTLRenderPipelineDescriptor *)d error:(NSError **)error
{
    if(!(self=[super init]))return nil;std::string diagnostic;
    if(!owner || !d){if(error)*error=metal_compile_error("Render descriptor and device required");[self release];return nil;}
    auto vertex=(SweetMTLFunction *)d.vertexFunction,fragment=(SweetMTLFunction *)d.fragmentFunction;
    auto color=d.colorAttachments[0];bool valid=owner && d && [vertex isKindOfClass:[SweetMTLFunction class]] && [fragment isKindOfClass:[SweetMTLFunction class]] && vertex.device==owner && fragment.device==owner && d.rasterSampleCount<=4 && sweet_multisample_count((uint32_t)d.rasterSampleCount) &&
        (d.depthAttachmentPixelFormat==MTLPixelFormatInvalid || (sweet_is_depth_format(d.depthAttachmentPixelFormat) && sweetgl_metal_depth32_supported())) &&
        (d.stencilAttachmentPixelFormat==MTLPixelFormatInvalid || (sweet_is_stencil_format(d.stencilAttachmentPixelFormat) && sweetgl_metal_stencil8_supported())) &&
        !d.alphaToCoverageEnabled && !d.alphaToOneEnabled && d.rasterizationEnabled &&
        !sweet_is_ds_format(color.pixelFormat) && sweet_texture_pixel_bytes((uint32_t)color.pixelFormat);
    SweetRenderPipelineConfig config={};
    if(valid)for(unsigned i=0;i<8;++i){auto c=d.colorAttachments[i];if(c.pixelFormat==MTLPixelFormatInvalid)continue;
        if(sweet_is_ds_format(c.pixelFormat) || !sweet_texture_pixel_bytes((uint32_t)c.pixelFormat)){valid=false;break;}config.color_mask|=1u<<i;
        if(d.rasterSampleCount>1 && !sweetgl_metal_multisample_supported((uint32_t)c.pixelFormat,(uint32_t)d.rasterSampleCount)){valid=false;break;}
        SweetRenderColorConfig state={(uint32_t)c.pixelFormat,(uint32_t)c.blendingEnabled,(uint32_t)c.sourceRGBBlendFactor,(uint32_t)c.destinationRGBBlendFactor,(uint32_t)c.rgbBlendOperation,
            (uint32_t)c.sourceAlphaBlendFactor,(uint32_t)c.destinationAlphaBlendFactor,(uint32_t)c.alphaBlendOperation,(uint32_t)c.writeMask};
        if(state.source_rgb>14 || state.destination_rgb>14 || state.source_alpha>14 || state.destination_alpha>14 || state.operation_rgb>4 || state.operation_alpha>4 || state.write_mask>15){valid=false;diagnostic="Unsupported color attachment blend/mask";break;}
        if(i)config.colors[i-1]=state;
    }
    if(valid && d.rasterSampleCount>1)valid=
        (d.depthAttachmentPixelFormat==MTLPixelFormatInvalid || sweetgl_metal_multisample_supported((uint32_t)d.depthAttachmentPixelFormat,(uint32_t)d.rasterSampleCount)) &&
        (d.stencilAttachmentPixelFormat==MTLPixelFormatInvalid || sweetgl_metal_multisample_supported((uint32_t)d.stencilAttachmentPixelFormat,(uint32_t)d.rasterSampleCount));
    config.format=(uint32_t)color.pixelFormat;
    config.blend_enabled=color.blendingEnabled;config.source_rgb=(uint32_t)color.sourceRGBBlendFactor;config.destination_rgb=(uint32_t)color.destinationRGBBlendFactor;config.operation_rgb=(uint32_t)color.rgbBlendOperation;
    config.source_alpha=(uint32_t)color.sourceAlphaBlendFactor;config.destination_alpha=(uint32_t)color.destinationAlphaBlendFactor;config.operation_alpha=(uint32_t)color.alphaBlendOperation;config.write_mask=(uint32_t)color.writeMask;
    if(config.source_rgb>14 || config.destination_rgb>14 || config.source_alpha>14 || config.destination_alpha>14 || config.operation_rgb>4 || config.operation_alpha>4 || config.write_mask>15)valid=false;
    char message[4096]={0};
    uint32_t vdesc_buf_mask=0u;
    if(valid && vertex->_stage==1 && fragment->_stage==2 && sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM){
        SweetMetalVertexDescriptor vdesc={};bool has_vdesc=false,vd_extract_ok=true;
        MTLVertexDescriptor *mvd=d.vertexDescriptor;
        if(mvd){
            for(unsigned ai=0;ai<SWEET_MG_MAX_VERTEX_ATTRIBS;++ai){
                MTLVertexAttributeDescriptor *ad=mvd.attributes[ai];
                if(!ad || ad.format==MTLVertexFormatInvalid)continue;
                has_vdesc=true;
                if(ad.bufferIndex>=SWEET_MG_MAX_VERTEX_LAYOUTS || ad.offset>65535u){vd_extract_ok=false;break;}
                vdesc.attributes[vdesc.attribute_count++]={ai,(uint32_t)ad.format,(uint32_t)ad.offset,(uint32_t)ad.bufferIndex};
                vdesc_buf_mask|=(1u<<(uint32_t)ad.bufferIndex);
            }
            for(unsigned li=0;vd_extract_ok && li<SWEET_MG_MAX_VERTEX_LAYOUTS;++li){
                MTLVertexBufferLayoutDescriptor *ld=mvd.layouts[li];
                if(!ld || !ld.stride)continue;
                has_vdesc=true;
                vdesc.layouts[vdesc.layout_count++]={li,(uint32_t)ld.stride,(uint32_t)ld.stepFunction,(uint32_t)ld.stepRate};
            }
        }
        SweetMetalFallbackReason reason=vd_extract_ok?
            sweet_metal_rt_render_pipeline_check_reason(&config,has_vdesc?&vdesc:nullptr,(uint32_t)d.rasterSampleCount,(uint32_t)d.depthAttachmentPixelFormat,(uint32_t)d.stencilAttachmentPixelFormat):
            SWEET_MG_FB_VDESC;
        NSData *vs_src=vertex->_airData,*fs_src=fragment->_airData;
        std::vector<SweetMetalFuncConst> vs_fcs,fs_fcs;bool fc_ok=(reason==SWEET_MG_FB_NONE) && vs_src && fs_src;
        for(const auto &c:vertex->_constants){if(!fc_ok)break;uint32_t nt=0,nb=0;if(!sweet_metal_mtl_datatype_to_nm_fc_type(c.type,&nt,&nb) || nb>32){fc_ok=false;reason=SWEET_MG_FB_AIR;break;}SweetMetalFuncConst fc={};fc.index=c.index;fc.type=nt;fc.size=nb;memcpy(fc.data,c.bytes.data(),nb);vs_fcs.push_back(fc);}
        for(const auto &c:fragment->_constants){if(!fc_ok)break;uint32_t nt=0,nb=0;if(!sweet_metal_mtl_datatype_to_nm_fc_type(c.type,&nt,&nb) || nb>32){fc_ok=false;reason=SWEET_MG_FB_AIR;break;}SweetMetalFuncConst fc={};fc.index=c.index;fc.type=nt;fc.size=nb;memcpy(fc.data,c.bytes.data(),nb);fs_fcs.push_back(fc);}
        int gcr=SWEET_MG_OK;
        if(fc_ok && sweetgl_metal_gallium_ensure_ready()==SWEET_MG_OK){
            gcr=sweetgl_metal_air_render_create_with_vdesc((const uint8_t *)vs_src.bytes,vs_src.length,vertex->_name.UTF8String,
                vs_fcs.empty()?nullptr:vs_fcs.data(),(uint32_t)vs_fcs.size(),(const uint8_t *)fs_src.bytes,fs_src.length,fragment->_name.UTF8String,
                fs_fcs.empty()?nullptr:fs_fcs.data(),(uint32_t)fs_fcs.size(),&config,has_vdesc?&vdesc:nullptr,&_galliumProgram,message,sizeof(message));
            if(gcr!=SWEET_MG_OK || !_galliumProgram){_galliumProgram=nullptr;reason=SWEET_MG_FB_AIR;}
        }else if(reason==SWEET_MG_FB_NONE){reason=SWEET_MG_FB_OTHER;gcr=-1;}else{gcr=-(int)reason;}
        if(!_galliumProgram){
            uint32_t fb_fmt=0u;for(unsigned ci=0;ci<8u;++ci){if(!(config.color_mask&(1u<<ci)))continue;uint32_t cf=ci?config.colors[ci-1u].format:config.format;if(cf){fb_fmt=cf;break;}}
            sweet_metal_m7_fb_maybe_log('R',gcr,fb_fmt,vertex->_name.UTF8String,fragment->_name.UTF8String,message);
            sweet_metal_sys_record_fallback(&g_sweet_metal_sys_counters,false,reason);sweet_metal_sys_maybe_log();
        }
    }
    if(valid && !_galliumProgram){
        GPU::Compiler::Entry vs,fs;std::string vertex_source,fragment_source;
        if(d.vertexDescriptor.layouts[0].stride)valid=false;
        if(valid)valid=render_entry(vertex,1,vs,diagnostic) && render_entry(fragment,2,fs,diagnostic);
        if(valid)valid=!(vs.reflection.attributeMask || fs.reflection.framebufferMask || vs.reflection.writeMask) &&
            SweetAIR::graphicsESSL(vs.glsl,1,vs.reflection,vertex_source,diagnostic) && SweetAIR::graphicsESSL(fs.glsl,2,fs.reflection,fragment_source,diagnostic);
        if(valid)for(unsigned i=0;i<fs.reflection.varyingCount;++i){bool found=false;auto &input=fs.reflection.varyings[i];
            for(unsigned j=0;j<vs.reflection.varyingCount;++j){auto &output=vs.reflection.varyings[j];if(!memcmp(input.semantic,output.semantic,sizeof(input.semantic)) && input.components==output.components && input.mode==output.mode){found=true;break;}}
            if(!found){valid=false;diagnostic="AIR vertex/fragment varyings disagree";break;}}
        config.vertex_buffers=vs.reflection.bufferMask;config.fragment_buffers=fs.reflection.bufferMask;
        config.fragment_writes=fs.reflection.writeMask;config.vertex_texture_slots=vs.reflection.textureBindings;config.fragment_texture_slots=fs.reflection.textureBindings;
        if(valid){uint32_t outputs=0;for(unsigned i=0;i<8;++i){std::string name=i?"_qcolor"+std::to_string(i):"_qcolor";
                if(fragment_source.find("layout(location="+std::to_string(i)+") out vec4 "+name+";")!=std::string::npos)outputs|=1u<<i;}
            if(!outputs || (outputs&~config.color_mask)){valid=false;diagnostic="Actual AIR color outputs require matching attachment formats";}}
        if(valid)_program=d.rasterSampleCount>1?
            sweetgl_metal_render_create_multisample(vertex_source.c_str(),fragment_source.c_str(),&config,(uint32_t)d.rasterSampleCount,message,sizeof(message)):
            sweetgl_metal_render_create(vertex_source.c_str(),fragment_source.c_str(),&config,message,sizeof(message));
    }
    if(!_program && !_galliumProgram){if(diagnostic.empty())diagnostic=message;if(diagnostic.empty())diagnostic="Render descriptor or actual AIR interface is unsupported";
        if(error)*error=metal_compile_error(diagnostic);[self release];return nil;}
    _vertexBufferMask=config.vertex_buffers|vdesc_buf_mask;_fragmentBufferMask=config.fragment_buffers;
    _owner=[owner retain];_vertex=[vertex retain];_fragment=[fragment retain];_descriptor=[d copy];_depthFormat=d.depthAttachmentPixelFormat;_stencilFormat=d.stencilAttachmentPixelFormat;_samples=(uint32_t)d.rasterSampleCount;return self;
}
- (void)dealloc{if(_galliumProgram)sweetgl_metal_air_render_destroy(_galliumProgram);sweetgl_metal_program_destroy(_program);[_owner release];[_vertex release];[_fragment release];[_descriptor release];[super dealloc];}
- (id<MTLDevice>)device{return _owner;}
- (NSString *)label{return _descriptor.label;}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=render_pipeline selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
@end

@implementation SweetMTLRenderEncoder
- (instancetype)initWithCommands:(SweetMTLCommandBuffer *)commands descriptor:(MTLRenderPassDescriptor *)d
{
    if(!(self=[super init]))return nil;
    auto resolved=memoryless_pass_descriptor(commands,d,&_memorylessBindings);
    if(!resolved || !multisample_pass_resolves(commands,resolved,&_resolveOperations)){[resolved release];[self release];return nil;}d=resolved;auto target=(SweetMTLTexture *)d.colorAttachments[0].texture;
    bool valid=d && [target isKindOfClass:[SweetMTLTexture class]] && target.device==commands.device && (!target.usage || (target.usage&MTLTextureUsageRenderTarget)) &&
        !d.colorAttachments[0].resolveTexture && d.colorAttachments[0].level==0 &&
        d.colorAttachments[0].slice==0 && d.colorAttachments[0].depthPlane==0 && d.colorAttachments[0].loadAction<=MTLLoadActionClear &&
        d.colorAttachments[0].storeAction<=MTLStoreActionStore;
    _samples=valid?(uint32_t)target.sampleCount:1;_sampleMask=UINT32_MAX;valid=valid && sweet_multisample_count(_samples);
    NSMutableArray *targets=[NSMutableArray new];
    if(valid)for(unsigned i=0;i<8;++i){auto a=d.colorAttachments[i];auto texture=(SweetMTLTexture *)a.texture;
        [targets addObject:texture?texture:(id)[NSNull null]];if(!texture)continue;
        valid=[texture isKindOfClass:[SweetMTLTexture class]] && !sweet_is_ds_format(texture.pixelFormat) && texture.device==commands.device && (!texture.usage || (texture.usage&MTLTextureUsageRenderTarget)) &&
            texture.width==target.width && texture.height==target.height && texture.sampleCount==_samples && !a.resolveTexture && !a.level && !a.slice && !a.depthPlane && a.loadAction<=MTLLoadActionClear && a.storeAction<=MTLStoreActionStore;
        if(!valid)break;
        for(unsigned j=0;j<i && valid;++j){id previous=targets[j];if(previous==[NSNull null])continue;auto other=(SweetMTLTexture *)previous;
            if(texture==other || (texture->_surface && texture->_surface==other->_surface))valid=false;
            else if([texture sweetBacking].handle==[other sweetBacking].handle){uint64_t a0=texture->_layout.offset,a1=a0+texture->_layout.bytes,b0=other->_layout.offset,b1=b0+other->_layout.bytes;
                if(a0<b1 && b0<a1)valid=false;}}
        if(!valid)break;_pass.color_mask|=1u<<i;
        if(i){auto binding=[texture bindingForIndex:i stage:0];_pass.colors[i-1]={binding,(uint32_t)a.loadAction,(uint32_t)a.storeAction,{a.clearColor.red,a.clearColor.green,a.clearColor.blue,a.clearColor.alpha}};}
    }
    auto depth=(SweetMTLTexture *)d.depthAttachment.texture;
    if(valid && depth){auto a=d.depthAttachment;
        valid=[depth isKindOfClass:[SweetMTLTexture class]] && depth.device==commands.device && sweet_is_depth_format(depth.pixelFormat) &&
            sweet_metal_depth_stencil_usage_allowed((uint32_t)depth.usage) && depth.width==target.width && depth.height==target.height && depth.sampleCount==_samples && !depth->_surface && depth.mipmapLevelCount==1 &&
            !a.resolveTexture && !a.level && !a.slice && !a.depthPlane && a.loadAction<=MTLLoadActionClear && a.storeAction<=MTLStoreActionStore &&
            std::isfinite(a.clearDepth) && a.clearDepth>=0 && a.clearDepth<=1;
        for(id item in targets)if(valid && item!=[NSNull null]){auto color=(SweetMTLTexture *)item;
            if([color sweetBacking].handle==[depth sweetBacking].handle){uint64_t begin=color->_layout.offset,end=begin+color->_layout.bytes;
                if(begin<depth->_layout.offset+depth->_layout.bytes && depth->_layout.offset<end)valid=false;}}
        if(valid){_depthPass.target=[depth bindingForIndex:0 stage:0];_depthPass.load_action=(uint32_t)a.loadAction;
            _depthPass.store_action=(uint32_t)a.storeAction;_depthPass.clear_depth=a.clearDepth;_depthTarget=[depth retain];}
    }
    auto stencil=(SweetMTLTexture *)d.stencilAttachment.texture;
    if(valid && stencil){auto a=d.stencilAttachment;
        valid=[stencil isKindOfClass:[SweetMTLTexture class]] && stencil.device==commands.device && sweet_is_stencil_format(stencil.pixelFormat) &&
            sweet_metal_depth_stencil_usage_allowed((uint32_t)stencil.usage) && stencil.width==target.width && stencil.height==target.height && stencil.sampleCount==_samples && !stencil->_surface && stencil.mipmapLevelCount==1 &&
            !a.resolveTexture && !a.level && !a.slice && !a.depthPlane && a.loadAction<=MTLLoadActionClear && a.storeAction<=MTLStoreActionStore;
        for(id item in targets)if(valid && item!=[NSNull null]){auto color=(SweetMTLTexture *)item;
            if([color sweetBacking].handle==[stencil sweetBacking].handle){uint64_t begin=color->_layout.offset,end=begin+color->_layout.bytes;
                if(begin<stencil->_layout.offset+stencil->_layout.bytes && stencil->_layout.offset<end)valid=false;}}
        bool sameCombinedDS=(depth && depth==stencil && sweet_is_combined_ds_format(depth.pixelFormat));
        if(valid && depth && !sameCombinedDS && [depth sweetBacking].handle==[stencil sweetBacking].handle &&
            depth->_layout.offset<stencil->_layout.offset+stencil->_layout.bytes && stencil->_layout.offset<depth->_layout.offset+depth->_layout.bytes)valid=false;
        if(valid){_stencilPass.target=[stencil bindingForIndex:0 stage:0];_stencilPass.load_action=(uint32_t)a.loadAction;
            _stencilPass.store_action=(uint32_t)a.storeAction;_stencilPass.clear_stencil=a.clearStencil&255u;_stencilTarget=[stencil retain];}
    }
    if(!valid){[targets release];[resolved release];[self release];return nil;}_targets=[targets copy];[targets release];_commands=[commands retain];_target=[target retain];
    auto attachment=d.colorAttachments[0];_pass.target=[target bindingForIndex:0 stage:0];_pass.load_action=(uint32_t)attachment.loadAction;_pass.store_action=(uint32_t)attachment.storeAction;
    _pass.clear[0]=attachment.clearColor.red;_pass.clear[1]=attachment.clearColor.green;_pass.clear[2]=attachment.clearColor.blue;_pass.clear[3]=attachment.clearColor.alpha;
    _draw={(uint32_t)MTLPrimitiveTypeTriangle,0,0,1,(uint32_t)MTLCullModeNone,(uint32_t)MTLWindingClockwise,0,0,(double)target.width,(double)target.height,0,1,0,0,(uint32_t)target.width,(uint32_t)target.height};
    _depthState=sweet_depth_stencil_default();
    _vertexBuffers=[NSMutableDictionary new];_fragmentBuffers=[NSMutableDictionary new];_vertexTextures=[NSMutableDictionary new];_fragmentTextures=[NSMutableDictionary new];_vertexSamplers=[NSMutableDictionary new];_fragmentSamplers=[NSMutableDictionary new];[resolved release];return self;
}
- (void)dealloc{[_commands release];[_target release];[_targets release];[_depthTarget release];[_stencilTarget release];[_memorylessBindings release];[_resolveOperations release];[_pipeline release];[_vertexBuffers release];[_fragmentBuffers release];[_vertexTextures release];[_fragmentTextures release];[_vertexSamplers release];[_fragmentSamplers release];[_label release];[super dealloc];}
- (id<MTLBuffer>)retainMemorylessPassBuffer:(uint32_t)slot info:(SweetMTLMemorylessPassInfo *)info
{
    if(_ended || !info || slot>9)return nil;
    for(NSDictionary *entry in _memorylessBindings)if([entry[@"slot"] unsignedIntValue]==slot){
        auto texture=(SweetMTLTexture *)entry[@"private"];auto publicTexture=(SweetMTLTexture *)entry[@"public"];
        if(!texture->_buffer || texture.device!=self.device || publicTexture.device!=self.device)return nil;
        auto backing=texture->_buffer->_backing;
        *info={ [entry[@"pass"] unsignedLongLongValue],(uint64_t)(uintptr_t)publicTexture,backing.gpu_address,backing.logical_bytes,
            slot,backing.handle,(uint32_t)texture.width,(uint32_t)texture.height,texture->_layout.pitch,(uint32_t)texture->_layout.offset,(uint32_t)texture.pixelFormat,0};
        return [texture->_buffer retain];
    }return nil;
}
- (id<MTLDevice>)device{return _commands.device;}
- (BOOL)setDiagnosticSampleMask:(uint32_t)mask
{if(_ended || _samples==1 || (mask&~((1u<<_samples)-1u)))return NO;_sampleMask=mask;return YES;}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=render_encoder selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
- (NSString *)label{return _label;}
- (void)setLabel:(NSString *)label{NSString *next=[label copy];[_label release];_label=next;}
- (void)setRenderPipelineState:(id<MTLRenderPipelineState>)pipeline
{if(_ended || ![pipeline isKindOfClass:[SweetMTLRenderPipeline class]] || pipeline.device!=self.device)[NSException raise:NSInvalidArgumentException format:@"Invalid Metal render pipeline owner"];
    [pipeline retain];[_pipeline release];_pipeline=(SweetMTLRenderPipeline *)pipeline;}
- (void)setDepthStencilState:(id<MTLDepthStencilState>)state
{
    if(_ended || (state && (![state isKindOfClass:[SweetMTLDepthStencilState class]] || state.device!=self.device)))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal depth/stencil state owner"];
    uint32_t front=_depthState.front_reference,back=_depthState.back_reference;
    _depthState=state?((SweetMTLDepthStencilState *)state)->_state:sweet_depth_stencil_default();
    _depthState.front_reference=front;_depthState.back_reference=back;
}
- (void)setStencilReferenceValue:(uint32_t)value{[self setStencilFrontReferenceValue:value backReferenceValue:value];}
- (void)setStencilFrontReferenceValue:(uint32_t)front backReferenceValue:(uint32_t)back
{if(_ended)[NSException raise:NSInvalidArgumentException format:@"Metal render encoder ended"];
    _depthState.front_reference=front&255u;_depthState.back_reference=back&255u;}
- (void)setBlendColorRed:(float)red green:(float)green blue:(float)blue alpha:(float)alpha
{if(_ended || !std::isfinite(red) || !std::isfinite(green) || !std::isfinite(blue) || !std::isfinite(alpha))[NSException raise:NSInvalidArgumentException format:@"Invalid blend constant"];
    _draw.blend_color[0]=red;_draw.blend_color[1]=green;_draw.blend_color[2]=blue;_draw.blend_color[3]=alpha;}
- (void)setBuffer:(id<MTLBuffer>)buffer offset:(NSUInteger)offset index:(NSUInteger)index dictionary:(NSMutableDictionary *)dictionary
{
    if(_ended || index>=8 || (buffer && (![buffer isKindOfClass:[SweetMTLBuffer class]] || buffer.device!=self.device || offset>=buffer.length || (offset&3))))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal render buffer range/owner"];
    @autoreleasepool{if(buffer)dictionary[@(index)]=@{@"buffer":buffer,@"offset":@(offset)};else [dictionary removeObjectForKey:@(index)];}
}
- (void)setVertexBuffer:(id<MTLBuffer>)buffer offset:(NSUInteger)offset atIndex:(NSUInteger)index{[self setBuffer:buffer offset:offset index:index dictionary:_vertexBuffers];}
- (void)setFragmentBuffer:(id<MTLBuffer>)buffer offset:(NSUInteger)offset atIndex:(NSUInteger)index{[self setBuffer:buffer offset:offset index:index dictionary:_fragmentBuffers];}
- (void)setVertexBufferOffset:(NSUInteger)offset atIndex:(NSUInteger)index
{
    if(_ended)[NSException raise:NSInvalidArgumentException format:@"Metal render encoder ended"];
    NSDictionary *entry=_vertexBuffers[@(index)];
    if(entry)[self setVertexBuffer:entry[@"buffer"] offset:offset atIndex:index];
}
- (void)setFragmentBufferOffset:(NSUInteger)offset atIndex:(NSUInteger)index
{
    if(_ended)[NSException raise:NSInvalidArgumentException format:@"Metal render encoder ended"];
    NSDictionary *entry=_fragmentBuffers[@(index)];
    if(entry)[self setFragmentBuffer:entry[@"buffer"] offset:offset atIndex:index];
}
- (void)setVertexBuffers:(const id<MTLBuffer> *)buffers offsets:(const NSUInteger *)offsets withRange:(NSRange)range
{
    if(_ended || !buffers || !offsets || range.location>=8 || range.length>8-range.location)return;
    for(NSUInteger i=0;i<range.length;++i)[self setVertexBuffer:buffers[i] offset:offsets[i] atIndex:range.location+i];
}
- (void)setFragmentBuffers:(const id<MTLBuffer> *)buffers offsets:(const NSUInteger *)offsets withRange:(NSRange)range
{
    if(_ended || !buffers || !offsets || range.location>=8 || range.length>8-range.location)return;
    for(NSUInteger i=0;i<range.length;++i)[self setFragmentBuffer:buffers[i] offset:offsets[i] atIndex:range.location+i];
}
- (void)setBytes:(const void *)bytes length:(NSUInteger)length index:(NSUInteger)index dictionary:(NSMutableDictionary *)dictionary
{
    if(_ended || index>=8 || !bytes || !length || length>SWEET_MG_INLINE_BYTES_MAX)
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal inline bytes range/index"];
    NSUInteger allocLen=(length+3u)&~NSUInteger(3u);
    uint8_t padded[SWEET_MG_INLINE_BYTES_MAX];
    memset(padded,0,allocLen);
    memcpy(padded,bytes,length);
    id<MTLBuffer> tmp=[self.device newBufferWithBytes:padded length:allocLen options:MTLResourceStorageModeShared];
    if(!tmp)[NSException raise:NSInternalInconsistencyException format:@"Metal inline bytes allocation failed"];
    [self setBuffer:tmp offset:0 index:index dictionary:dictionary];
    [tmp release];
}
- (void)setVertexBytes:(const void *)bytes length:(NSUInteger)length atIndex:(NSUInteger)index{[self setBytes:bytes length:length index:index dictionary:_vertexBuffers];}
- (void)setFragmentBytes:(const void *)bytes length:(NSUInteger)length atIndex:(NSUInteger)index{[self setBytes:bytes length:length index:index dictionary:_fragmentBuffers];}
- (void)setTexture:(id<MTLTexture>)texture index:(NSUInteger)index dictionary:(NSMutableDictionary *)dictionary
{if(_ended || index>=16 || (texture && (![texture isKindOfClass:[SweetMTLTexture class]] || texture.device!=self.device || texture.storageMode==MTLStorageModeMemoryless || (texture.usage && !(texture.usage&MTLTextureUsageShaderRead)))))
    [NSException raise:NSInvalidArgumentException format:@"Invalid Metal render texture owner/usage"];
    if(texture)dictionary[@(index)]=texture;else [dictionary removeObjectForKey:@(index)];}
- (void)setVertexTexture:(id<MTLTexture>)texture atIndex:(NSUInteger)index{[self setTexture:texture index:index dictionary:_vertexTextures];}
- (void)setFragmentTexture:(id<MTLTexture>)texture atIndex:(NSUInteger)index{[self setTexture:texture index:index dictionary:_fragmentTextures];}
- (void)setVertexTextures:(const id<MTLTexture> *)textures withRange:(NSRange)range
{
    if(_ended || !textures || range.location>=16 || range.length>16-range.location)return;
    for(NSUInteger i=0;i<range.length;++i)[self setVertexTexture:textures[i] atIndex:range.location+i];
}
- (void)setFragmentTextures:(const id<MTLTexture> *)textures withRange:(NSRange)range
{
    if(_ended || !textures || range.location>=16 || range.length>16-range.location)return;
    for(NSUInteger i=0;i<range.length;++i)[self setFragmentTexture:textures[i] atIndex:range.location+i];
}
- (void)setSampler:(id<MTLSamplerState>)sampler index:(NSUInteger)index dictionary:(NSMutableDictionary *)dictionary
{if(_ended || index>=8 || (sampler && (![sampler isKindOfClass:[SweetMTLSampler class]] || sampler.device!=self.device)))
    [NSException raise:NSInvalidArgumentException format:@"Invalid Metal sampler owner/index"];
    if(sampler)dictionary[@(index)]=sampler;else [dictionary removeObjectForKey:@(index)];}
- (void)setVertexSamplerState:(id<MTLSamplerState>)sampler atIndex:(NSUInteger)index{[self setSampler:sampler index:index dictionary:_vertexSamplers];}
- (void)setFragmentSamplerState:(id<MTLSamplerState>)sampler atIndex:(NSUInteger)index{[self setSampler:sampler index:index dictionary:_fragmentSamplers];}
- (void)setVertexSamplerStates:(const id<MTLSamplerState> *)samplers withRange:(NSRange)range
{
    if(_ended || !samplers || range.location>=8 || range.length>8-range.location)return;
    for(NSUInteger i=0;i<range.length;++i)[self setVertexSamplerState:samplers[i] atIndex:range.location+i];
}
- (void)setFragmentSamplerStates:(const id<MTLSamplerState> *)samplers withRange:(NSRange)range
{
    if(_ended || !samplers || range.location>=8 || range.length>8-range.location)return;
    for(NSUInteger i=0;i<range.length;++i)[self setFragmentSamplerState:samplers[i] atIndex:range.location+i];
}
- (void)setVertexSamplerState:(id<MTLSamplerState>)sampler lodMinClamp:(float)lodMinClamp lodMaxClamp:(float)lodMaxClamp atIndex:(NSUInteger)index
{
    if(!sweet_metal_sampler_lod_clamp_valid(lodMinClamp,lodMaxClamp))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal vertex sampler LOD clamp"];
    [self setVertexSamplerState:sampler atIndex:index];
}
- (void)setFragmentSamplerState:(id<MTLSamplerState>)sampler lodMinClamp:(float)lodMinClamp lodMaxClamp:(float)lodMaxClamp atIndex:(NSUInteger)index
{
    if(!sweet_metal_sampler_lod_clamp_valid(lodMinClamp,lodMaxClamp))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal fragment sampler LOD clamp"];
    [self setFragmentSamplerState:sampler atIndex:index];
}
- (void)setVertexSamplerStates:(const id<MTLSamplerState> *)samplers lodMinClamps:(const float *)lodMinClamps lodMaxClamps:(const float *)lodMaxClamps withRange:(NSRange)range
{
    if(_ended || !samplers || !lodMinClamps || !lodMaxClamps || range.location>=8 || range.length>8-range.location)return;
    for(NSUInteger i=0;i<range.length;++i)[self setVertexSamplerState:samplers[i] lodMinClamp:lodMinClamps[i] lodMaxClamp:lodMaxClamps[i] atIndex:range.location+i];
}
- (void)setFragmentSamplerStates:(const id<MTLSamplerState> *)samplers lodMinClamps:(const float *)lodMinClamps lodMaxClamps:(const float *)lodMaxClamps withRange:(NSRange)range
{
    if(_ended || !samplers || !lodMinClamps || !lodMaxClamps || range.location>=8 || range.length>8-range.location)return;
    for(NSUInteger i=0;i<range.length;++i)[self setFragmentSamplerState:samplers[i] lodMinClamp:lodMinClamps[i] lodMaxClamp:lodMaxClamps[i] atIndex:range.location+i];
}
- (void)useResource:(id<MTLResource>)resource usage:(MTLResourceUsage)usage stages:(MTLRenderStages)stages{(void)resource;(void)usage;(void)stages;}
- (void)useResources:(const id<MTLResource> *)resources count:(NSUInteger)count usage:(MTLResourceUsage)usage stages:(MTLRenderStages)stages{(void)resources;(void)count;(void)usage;(void)stages;}
- (void)useHeap:(id<MTLHeap>)heap{(void)heap;}
- (void)useHeaps:(const id<MTLHeap> *)heaps count:(NSUInteger)count{(void)heaps;(void)count;}
- (void)useHeap:(id<MTLHeap>)heap stages:(MTLRenderStages)stages{(void)heap;(void)stages;}
- (void)useHeaps:(const id<MTLHeap> *)heaps count:(NSUInteger)count stages:(MTLRenderStages)stages{(void)heaps;(void)count;(void)stages;}
- (void)memoryBarrierWithScope:(MTLBarrierScope)scope afterStages:(MTLRenderStages)after beforeStages:(MTLRenderStages)before{(void)scope;(void)after;(void)before;}
- (void)memoryBarrierWithResources:(const id<MTLResource> *)resources count:(NSUInteger)count afterStages:(MTLRenderStages)after beforeStages:(MTLRenderStages)before{(void)resources;(void)count;(void)after;(void)before;}
- (void)pushDebugGroup:(NSString *)string{(void)string;}
- (void)popDebugGroup{}
- (void)insertDebugSignpost:(NSString *)string{(void)string;}
- (void)setViewport:(MTLViewport)v
{if(_ended || !std::isfinite(v.originX) || !std::isfinite(v.originY) || !std::isfinite(v.width) || !std::isfinite(v.height) ||
    !std::isfinite(v.znear) || !std::isfinite(v.zfar) || v.znear<0 || v.znear>1 || v.zfar<0 || v.zfar>1 ||
    v.originX<0 || v.originY<0 || v.originX>_target.width || v.width>_target.width-v.originX ||
    v.originY>_target.height || v.height>_target.height-v.originY || v.width<=0 || v.height<=0 ||
    v.originX!=std::floor(v.originX) || v.originY!=std::floor(v.originY) || v.width!=std::floor(v.width) || v.height!=std::floor(v.height))
    [NSException raise:NSInvalidArgumentException format:@"Invalid Metal viewport"];
    _draw.x=v.originX;_draw.y=v.originY;_draw.width=v.width;_draw.height=v.height;_draw.znear=v.znear;_draw.zfar=v.zfar;}
- (void)setScissorRect:(MTLScissorRect)r
{if(_ended || r.x>_target.width || r.width>_target.width-r.x || r.y>_target.height || r.height>_target.height-r.y)[NSException raise:NSInvalidArgumentException format:@"Metal scissor outside target"];
    _draw.scissor_x=(uint32_t)r.x;_draw.scissor_y=(uint32_t)r.y;_draw.scissor_width=(uint32_t)r.width;_draw.scissor_height=(uint32_t)r.height;}
- (void)setCullMode:(MTLCullMode)cull{if(_ended || cull>MTLCullModeBack)[NSException raise:NSInvalidArgumentException format:@"Invalid cull state"];_draw.cull=(uint32_t)cull;}
- (void)setFrontFacingWinding:(MTLWinding)winding{if(_ended || winding>MTLWindingCounterClockwise)[NSException raise:NSInvalidArgumentException format:@"Invalid winding state"];_draw.winding=(uint32_t)winding;}
- (void)setViewports:(const MTLViewport *)viewports count:(NSUInteger)count
{
    if(_ended || !viewports || !sweet_metal_render_viewport_count_valid((uint64_t)count))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal viewports array"];
    [self setViewport:viewports[0]];
}
- (void)setScissorRects:(const MTLScissorRect *)scissorRects count:(NSUInteger)count
{
    if(_ended || !scissorRects || !sweet_metal_render_viewport_count_valid((uint64_t)count))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal scissor rects array"];
    [self setScissorRect:scissorRects[0]];
}
- (void)setDepthBias:(float)depthBias slopeScale:(float)slopeScale clamp:(float)clamp
{
    if(_ended || !std::isfinite(depthBias) || !std::isfinite(slopeScale) || !std::isfinite(clamp))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal depth bias state"];
}
- (void)setDepthClipMode:(MTLDepthClipMode)depthClipMode
{
    if(_ended || depthClipMode>MTLDepthClipModeClamp)
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal depth clip mode"];
}
- (void)setTriangleFillMode:(MTLTriangleFillMode)fillMode
{
    if(_ended || fillMode>MTLTriangleFillModeLines)
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal triangle fill mode"];
}
- (void)setVisibilityResultMode:(MTLVisibilityResultMode)mode offset:(NSUInteger)offset
{
    (void)mode;(void)offset;
    if(_ended)[NSException raise:NSInvalidArgumentException format:@"Metal render encoder ended"];
}
- (void)drawPrimitives:(MTLPrimitiveType)primitive vertexStart:(NSUInteger)start vertexCount:(NSUInteger)count instanceCount:(NSUInteger)instances baseInstance:(NSUInteger)baseInstance
{
    if(_ended || !_pipeline || primitive>MTLPrimitiveTypeTriangleStrip || !count || start>1048576 || count>1048576-start || !instances || instances>65535 || count>16777216/instances || baseInstance>UINT32_MAX)
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal draw range/state"];
    if(_pipeline->_depthFormat!=(_depthTarget?_depthTarget.pixelFormat:MTLPixelFormatInvalid))
        [NSException raise:NSInvalidArgumentException format:@"Metal pipeline depth format differs from attachment"];
    if(_pipeline->_stencilFormat!=(_stencilTarget?_stencilTarget.pixelFormat:MTLPixelFormatInvalid))
        [NSException raise:NSInvalidArgumentException format:@"Metal pipeline stencil format differs from attachment"];
    if(_pipeline->_samples!=_samples)[NSException raise:NSInvalidArgumentException format:@"Metal pipeline samples differ from attachments"];
    if(!sweet_depth_stencil_valid(&_depthState))[NSException raise:NSInvalidArgumentException format:@"Invalid depth/stencil state snapshot"];
    _depthPass.state=_depthState;
    _stencilPass.state=_depthState;
    _draw.primitive=(uint32_t)primitive;_draw.first=(uint32_t)start;_draw.count=(uint32_t)count;_draw.instances=(uint32_t)instances;
    @autoreleasepool{NSData *pass=[NSData dataWithBytes:&_pass length:sizeof(_pass)],*draw=[NSData dataWithBytes:&_draw length:sizeof(_draw)];
        if(![_commands appendOperation:@{@"renderPipeline":_pipeline,@"target":_target,@"targets":_targets,@"pass":pass,@"draw":draw,@"baseInstance":@((uint32_t)baseInstance),@"memoryless":_memorylessBindings,@"samples":@(_samples),@"sampleMask":@(_sampleMask),
            @"depthTarget":_depthTarget?(id)_depthTarget:[NSNull null],@"depthPass":[NSData dataWithBytes:&_depthPass length:sizeof(_depthPass)],
            @"stencilTarget":_stencilTarget?(id)_stencilTarget:[NSNull null],@"stencilPass":[NSData dataWithBytes:&_stencilPass length:sizeof(_stencilPass)],
            @"vertexBuffers":[NSDictionary dictionaryWithDictionary:_vertexBuffers],@"fragmentBuffers":[NSDictionary dictionaryWithDictionary:_fragmentBuffers],
            @"vertexTextures":[NSDictionary dictionaryWithDictionary:_vertexTextures],@"fragmentTextures":[NSDictionary dictionaryWithDictionary:_fragmentTextures],
            @"vertexSamplers":[NSDictionary dictionaryWithDictionary:_vertexSamplers],@"fragmentSamplers":[NSDictionary dictionaryWithDictionary:_fragmentSamplers]}])
            [NSException raise:NSInternalInconsistencyException format:@"Render command buffer no longer writable"];}
    _drew=YES;_pass.load_action=MTLLoadActionLoad;for(unsigned i=1;i<8;++i)_pass.colors[i-1].load_action=MTLLoadActionLoad;
    if(_depthTarget)_depthPass.load_action=MTLLoadActionLoad;
    if(_stencilTarget)_stencilPass.load_action=MTLLoadActionLoad;
}
- (void)drawPrimitives:(MTLPrimitiveType)primitive vertexStart:(NSUInteger)start vertexCount:(NSUInteger)count instanceCount:(NSUInteger)instances{[self drawPrimitives:primitive vertexStart:start vertexCount:count instanceCount:instances baseInstance:0];}
- (void)drawPrimitives:(MTLPrimitiveType)p vertexStart:(NSUInteger)start vertexCount:(NSUInteger)count{[self drawPrimitives:p vertexStart:start vertexCount:count instanceCount:1 baseInstance:0];}
- (void)drawIndexedPrimitives:(MTLPrimitiveType)primitive indexCount:(NSUInteger)indexCount indexType:(MTLIndexType)indexType indexBuffer:(id<MTLBuffer>)indexBuffer indexBufferOffset:(NSUInteger)indexBufferOffset instanceCount:(NSUInteger)instances baseVertex:(NSInteger)baseVertex baseInstance:(NSUInteger)baseInstance
{
    uint64_t idxSize=(indexType==MTLIndexTypeUInt16)?2u:(indexType==MTLIndexTypeUInt32?4u:0u);
    if(_ended || !_pipeline || primitive>MTLPrimitiveTypeTriangleStrip || !indexCount || indexCount>1048576 || !idxSize || !instances || instances>65535 || indexCount>16777216/instances ||
        ![indexBuffer isKindOfClass:[SweetMTLBuffer class]] || indexBuffer.device!=self.device || (indexBufferOffset&(idxSize-1u)) ||
        indexBufferOffset>indexBuffer.length || (uint64_t)indexCount*idxSize>indexBuffer.length-indexBufferOffset)
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal indexed draw range/buffer"];
    if(_pipeline->_depthFormat!=(_depthTarget?_depthTarget.pixelFormat:MTLPixelFormatInvalid))
        [NSException raise:NSInvalidArgumentException format:@"Metal pipeline depth format differs from attachment"];
    if(_pipeline->_stencilFormat!=(_stencilTarget?_stencilTarget.pixelFormat:MTLPixelFormatInvalid))
        [NSException raise:NSInvalidArgumentException format:@"Metal pipeline stencil format differs from attachment"];
    if(_pipeline->_samples!=_samples)[NSException raise:NSInvalidArgumentException format:@"Metal pipeline samples differ from attachments"];
    if(!sweet_depth_stencil_valid(&_depthState))[NSException raise:NSInvalidArgumentException format:@"Invalid depth/stencil state snapshot"];
    _depthPass.state=_depthState;_stencilPass.state=_depthState;
    _draw.primitive=(uint32_t)primitive;_draw.first=0u;_draw.count=(uint32_t)indexCount;_draw.instances=(uint32_t)instances;
    SweetRenderIndexedDraw indexed={((SweetMTLBuffer *)indexBuffer)->_backing.handle,(uint32_t)indexType,(uint64_t)indexBufferOffset,(uint32_t)indexCount,(int32_t)baseVertex,(uint32_t)baseInstance};
    @autoreleasepool{NSData *pass=[NSData dataWithBytes:&_pass length:sizeof(_pass)],*draw=[NSData dataWithBytes:&_draw length:sizeof(_draw)],*idxData=[NSData dataWithBytes:&indexed length:sizeof(indexed)];
        if(![_commands appendOperation:@{@"renderPipeline":_pipeline,@"target":_target,@"targets":_targets,@"pass":pass,@"draw":draw,@"indexBuffer":indexBuffer,@"indexed":idxData,@"memoryless":_memorylessBindings,@"samples":@(_samples),@"sampleMask":@(_sampleMask),
            @"depthTarget":_depthTarget?(id)_depthTarget:[NSNull null],@"depthPass":[NSData dataWithBytes:&_depthPass length:sizeof(_depthPass)],
            @"stencilTarget":_stencilTarget?(id)_stencilTarget:[NSNull null],@"stencilPass":[NSData dataWithBytes:&_stencilPass length:sizeof(_stencilPass)],
            @"vertexBuffers":[NSDictionary dictionaryWithDictionary:_vertexBuffers],@"fragmentBuffers":[NSDictionary dictionaryWithDictionary:_fragmentBuffers],
            @"vertexTextures":[NSDictionary dictionaryWithDictionary:_vertexTextures],@"fragmentTextures":[NSDictionary dictionaryWithDictionary:_fragmentTextures],
            @"vertexSamplers":[NSDictionary dictionaryWithDictionary:_vertexSamplers],@"fragmentSamplers":[NSDictionary dictionaryWithDictionary:_fragmentSamplers]}])
            [NSException raise:NSInternalInconsistencyException format:@"Render command buffer no longer writable"];}
    _drew=YES;_pass.load_action=MTLLoadActionLoad;for(unsigned i=1;i<8;++i)_pass.colors[i-1].load_action=MTLLoadActionLoad;
    if(_depthTarget)_depthPass.load_action=MTLLoadActionLoad;
    if(_stencilTarget)_stencilPass.load_action=MTLLoadActionLoad;
}
- (void)drawIndexedPrimitives:(MTLPrimitiveType)p indexCount:(NSUInteger)c indexType:(MTLIndexType)t indexBuffer:(id<MTLBuffer>)b indexBufferOffset:(NSUInteger)o instanceCount:(NSUInteger)n
{[self drawIndexedPrimitives:p indexCount:c indexType:t indexBuffer:b indexBufferOffset:o instanceCount:n baseVertex:0 baseInstance:0];}
- (void)drawIndexedPrimitives:(MTLPrimitiveType)p indexCount:(NSUInteger)c indexType:(MTLIndexType)t indexBuffer:(id<MTLBuffer>)b indexBufferOffset:(NSUInteger)o
{[self drawIndexedPrimitives:p indexCount:c indexType:t indexBuffer:b indexBufferOffset:o instanceCount:1 baseVertex:0 baseInstance:0];}
- (void)updateFence:(id<MTLFence>)fence afterStages:(MTLRenderStages)stages
{
    @autoreleasepool{
        if(!sweet_metal_rt_fence_validate(_ended?true:false,[fence isKindOfClass:[SweetMTLFence class]]?true:false,fence.device==self.device) ||
            ![_commands appendOperation:@{@"fenceUpdate":@YES,@"fence":fence,@"stages":@((uint32_t)stages)}])
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal render updateFence state/owner"];
    }
}
- (void)waitForFence:(id<MTLFence>)fence beforeStages:(MTLRenderStages)stages
{
    @autoreleasepool{
        if(!sweet_metal_rt_fence_validate(_ended?true:false,[fence isKindOfClass:[SweetMTLFence class]]?true:false,fence.device==self.device) ||
            ![_commands appendOperation:@{@"fenceWait":@YES,@"fence":fence,@"stages":@((uint32_t)stages)}])
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal render waitForFence state/owner"];
    }
}
- (void)endEncoding
{
    if(_ended)[NSException raise:NSInternalInconsistencyException format:@"Metal render encoder already ended"];
    bool clear=false;for(unsigned i=0;i<8;++i)if(_pass.color_mask&(1u<<i))clear|=sweet_render_attachment(&_pass,i).load_action==MTLLoadActionClear;
    clear|=_depthTarget && _depthPass.load_action==MTLLoadActionClear;
    clear|=_stencilTarget && _stencilPass.load_action==MTLLoadActionClear;
    if(!_drew && clear){@autoreleasepool{
        if(![_commands appendOperation:@{@"renderClear":@YES,@"target":_target,@"targets":_targets,@"pass":[NSData dataWithBytes:&_pass length:sizeof(_pass)],@"memoryless":_memorylessBindings,@"samples":@(_samples),
            @"depthTarget":_depthTarget?(id)_depthTarget:[NSNull null],@"depthPass":[NSData dataWithBytes:&_depthPass length:sizeof(_depthPass)],
            @"stencilTarget":_stencilTarget?(id)_stencilTarget:[NSNull null],@"stencilPass":[NSData dataWithBytes:&_stencilPass length:sizeof(_stencilPass)]}])
            [NSException raise:NSInternalInconsistencyException format:@"Render clear command buffer not writable"];}}
    for(NSDictionary *resolve in _resolveOperations)if(![_commands appendOperation:resolve])
        [NSException raise:NSInternalInconsistencyException format:@"Metal resolve command buffer not writable"];
    _ended=YES;[_vertexBuffers removeAllObjects];[_fragmentBuffers removeAllObjects];[_vertexTextures removeAllObjects];[_fragmentTextures removeAllObjects];[_vertexSamplers removeAllObjects];[_fragmentSamplers removeAllObjects];[_pipeline release];_pipeline=nil;[_target release];_target=nil;[_targets release];_targets=nil;[_depthTarget release];_depthTarget=nil;[_stencilTarget release];_stencilTarget=nil;[_memorylessBindings release];_memorylessBindings=nil;[_resolveOperations release];_resolveOperations=nil;[_commands finishEncoder];
}
@end
static id<MTLRenderCommandEncoder> create_render_encoder(SweetMTLCommandBuffer *commands,MTLRenderPassDescriptor *descriptor)
{return [[[SweetMTLRenderEncoder alloc] initWithCommands:commands descriptor:descriptor] autorelease];}
static NSError *execute_metal_render(NSDictionary *operation,id<MTLDevice> device,uint32_t *sequence)
{
    if(operation[@"multisampleResolve"]){
        if(sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM && sweetgl_metal_gallium_ensure_ready()==SWEET_MG_OK){
            NSData *rdata=operation[@"resolveRequest"];SweetMultisampleResolve req={};
            if([rdata isKindOfClass:[NSData class]] && rdata.length==sizeof(req)){
                memcpy(&req,rdata.bytes,sizeof(req));
                if(!req.aspect && sweet_metal_rt_sample_count_supported(req.samples) && req.samples>1u &&
                   sweet_metal_rt_color_target_format_supported(req.source.format) && req.source.format==req.target.format){
                    if(sweetgl_metal_gallium_resolve_msaa(&req.source,req.samples,&req.target,sequence)==SWEET_MG_OK)
                        return publish_metal_render_surfaces(operation,device,*sequence);
                }
            }
        }
        NSError *failure=execute_multisample_resolve(operation,device,sequence);return failure?:publish_metal_render_surfaces(operation,device,*sequence);
    }
    if(!memoryless_operation_valid(operation,device))return metal_queue_error(@"Transient attachment snapshot or owner differs");
    auto target=(SweetMTLTexture *)operation[@"target"];NSData *passData=operation[@"pass"],*drawData=operation[@"draw"];
    if(![target isKindOfClass:[SweetMTLTexture class]] || target.device!=device || passData.length!=sizeof(SweetRenderPass))return metal_queue_error(@"Render target/pass owner or ABI invalid");
    SweetRenderPass pass;memcpy(&pass,passData.bytes,sizeof(pass));
    unsigned samples=[operation[@"samples"] unsignedIntValue];if(!sweet_multisample_count(samples) || target.sampleCount!=samples)return metal_queue_error(@"Render sample snapshot differs from original texture");
    NSArray *targets=operation[@"targets"];if(targets.count!=8 || pass.reserved || !pass.color_mask || (pass.color_mask&~255u))return metal_queue_error(@"Render attachment snapshot count/mask invalid");
    for(unsigned i=0;i<8;++i){id object=targets[i];bool absent=object==[NSNull null];if(absent!=( !(pass.color_mask&(1u<<i))))return metal_queue_error(@"Render attachment mask differs from retained targets");if(absent)continue;
        auto texture=(SweetMTLTexture *)object;if(![texture isKindOfClass:[SweetMTLTexture class]] || texture.device!=device || texture.sampleCount!=samples)return metal_queue_error(@"Render attachment owner or samples invalid");
        auto actual=[texture bindingForIndex:i stage:0];auto saved=sweet_render_attachment(&pass,i);if(memcmp(&actual,&saved.target,sizeof(actual)))return metal_queue_error(@"Render target snapshot differs from retained backing");}
    id retainedDepth=operation[@"depthTarget"];SweetMTLTexture *depth=retainedDepth==[NSNull null]?nil:(SweetMTLTexture *)retainedDepth;
    NSData *depthData=operation[@"depthPass"];SweetRenderDepthPass depthPass={};
    if(!retainedDepth || depthData.length!=sizeof(depthPass))return metal_queue_error(@"Render depth snapshot missing or ABI invalid");
    memcpy(&depthPass,depthData.bytes,sizeof(depthPass));
    if(depth){if(![depth isKindOfClass:[SweetMTLTexture class]] || depth.device!=device || !sweet_is_depth_format(depth.pixelFormat) || depth.sampleCount!=samples)
            return metal_queue_error(@"Render depth attachment owner or format invalid");
        auto actual=[depth bindingForIndex:0 stage:0];if(memcmp(&actual,&depthPass.target,sizeof(actual)))return metal_queue_error(@"Render depth snapshot differs from original retained backing");}
    else if(depthPass.target.handle)return metal_queue_error(@"Unexpected depth backing without retained attachment");
    id retainedStencil=operation[@"stencilTarget"];SweetMTLTexture *stencil=retainedStencil==[NSNull null]?nil:(SweetMTLTexture *)retainedStencil;
    NSData *stencilData=operation[@"stencilPass"];SweetRenderStencilPass stencilPass={};
    if(!retainedStencil || stencilData.length!=sizeof(stencilPass))return metal_queue_error(@"Render stencil snapshot missing or ABI invalid");
    memcpy(&stencilPass,stencilData.bytes,sizeof(stencilPass));
    if(stencil){if(![stencil isKindOfClass:[SweetMTLTexture class]] || stencil.device!=device || !sweet_is_stencil_format(stencil.pixelFormat) || stencil.sampleCount!=samples)
            return metal_queue_error(@"Render stencil attachment owner or format invalid");
        auto actual=[stencil bindingForIndex:0 stage:0];if(memcmp(&actual,&stencilPass.target,sizeof(actual)))return metal_queue_error(@"Render stencil snapshot differs from original retained backing");}
    else if(stencilPass.target.handle)return metal_queue_error(@"Unexpected stencil backing without retained attachment");
    if(operation[@"renderClear"]){
        if(sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM && sweetgl_metal_gallium_ensure_ready()==SWEET_MG_OK){
            int grc=sweetgl_metal_gallium_clear_render(&pass,depth?&depthPass:nullptr,stencil?&stencilPass:nullptr,samples,sequence);
            if(grc==SWEET_MG_OK){
                SWEET_RT_ATOMIC_INC(g_sweet_metal_rt_counters.render_gallium_hits);
                sweet_metal_sys_record_hit(&g_sweet_metal_sys_counters,false);sweet_metal_sys_maybe_log();
                return publish_metal_render_surfaces(operation,device,*sequence);
            }
        }
        int error=samples>1?sweetgl_metal_render_clear_multisample(&pass,depth?&depthPass:nullptr,stencil?&stencilPass:nullptr,samples,sequence):stencil?sweetgl_metal_render_clear_stencil(&pass,depth?&depthPass:nullptr,&stencilPass,sequence):
            depth?sweetgl_metal_render_clear_depth(&pass,&depthPass,sequence):sweetgl_metal_render_clear(&pass,sequence);return error?metal_queue_error(@"GPU render clear failed"):publish_metal_render_surfaces(operation,device,*sequence);}
    auto pipeline=(SweetMTLRenderPipeline *)operation[@"renderPipeline"];if(![pipeline isKindOfClass:[SweetMTLRenderPipeline class]] || pipeline.device!=device || drawData.length!=sizeof(SweetRenderDraw))return metal_queue_error(@"Render pipeline/draw ABI invalid");
    if(pipeline->_depthFormat!=(depth?depth.pixelFormat:MTLPixelFormatInvalid))return metal_queue_error(@"Render depth pipeline/pass format differs");
    if(pipeline->_stencilFormat!=(stencil?stencil.pixelFormat:MTLPixelFormatInvalid))return metal_queue_error(@"Render stencil pipeline/pass format differs");
    if(pipeline->_samples!=samples)return metal_queue_error(@"Render raster sample count differs from pass");
    SweetRenderDraw draw;memcpy(&draw,drawData.bytes,sizeof(draw));SweetShaderBufferBinding buffers[16]={};SweetShaderTextureBinding textures[32]={};SweetShaderSamplerBinding samplers[16]={};unsigned n=0,t=0,s=0;
    for(unsigned stage=1;stage<=2;++stage){NSDictionary *bindings=operation[stage==1?@"vertexBuffers":@"fragmentBuffers"];
        bool gallium_only=(pipeline->_galliumProgram!=nullptr && pipeline->_program==nullptr);
        uint32_t required=stage==1?pipeline->_vertexBufferMask:pipeline->_fragmentBufferMask,selected=0;
        for(NSNumber *key in bindings){NSDictionary *binding=bindings[key];auto buffer=(SweetMTLBuffer *)binding[@"buffer"];uint64_t offset=[binding[@"offset"] unsignedLongLongValue];
            if(key.unsignedLongLongValue>=8)return metal_queue_error(@"Render buffer index exceeds the shader namespace");
            // Metal retains encoder bindings when the pipeline changes. Only
            // inputs reflected by this immutable pipeline are consumed by its
            // draw; leave unused bindings in the retained command snapshot.
            uint32_t bit=1u<<key.unsignedIntValue;if(!gallium_only && !(required&bit))continue;
            if(n>=16 || ![buffer isKindOfClass:[SweetMTLBuffer class]] || buffer.device!=device ||
                offset>=buffer.length)return metal_queue_error(@"Render buffer owner/range invalid");
            for(id object in targets)if(object!=[NSNull null] && buffer->_backing.handle==[(SweetMTLTexture *)object sweetBacking].handle)return metal_queue_error(@"Render buffer aliases a color target");
            if(depth && buffer->_backing.handle==[depth sweetBacking].handle)return metal_queue_error(@"Render buffer aliases depth target");
            if(stencil && buffer->_backing.handle==[stencil sweetBacking].handle)return metal_queue_error(@"Render buffer aliases stencil target");
            buffers[n++]={buffer->_backing.handle,key.unsignedIntValue+(stage==2?8:0),offset,buffer.length-offset};selected|=bit;}
        if(!gallium_only && selected!=required)return metal_queue_error(@"Render pipeline is missing a required buffer binding");
        bindings=operation[stage==1?@"vertexTextures":@"fragmentTextures"];for(NSNumber *key in bindings){auto texture=(SweetMTLTexture *)bindings[key];
            if(t>=32 || ![texture isKindOfClass:[SweetMTLTexture class]] || texture.device!=device || texture.storageMode==MTLStorageModeMemoryless)return metal_queue_error(@"Render texture owner invalid");
            for(id object in targets)if(object!=[NSNull null]){auto other=(SweetMTLTexture *)object;
                if([texture sweetBacking].handle==[other sweetBacking].handle || (texture->_surface && texture->_surface==other->_surface))return metal_queue_error(@"Render texture aliases a color target");}
            if(depth && [texture sweetBacking].handle==[depth sweetBacking].handle)return metal_queue_error(@"Render sampled texture aliases depth target");
            if(stencil && [texture sweetBacking].handle==[stencil sweetBacking].handle)return metal_queue_error(@"Render sampled texture aliases stencil target");
            textures[t++]=[texture bindingForIndex:key.unsignedIntValue stage:stage];}
        bindings=operation[stage==1?@"vertexSamplers":@"fragmentSamplers"];for(NSNumber *key in bindings){auto sampler=(SweetMTLSampler *)bindings[key];
            if(s>=16 || ![sampler isKindOfClass:[SweetMTLSampler class]] || sampler.device!=device)return metal_queue_error(@"Render sampler owner invalid");
            samplers[s]=sampler->_binding;samplers[s].index=key.unsignedIntValue;samplers[s].stage=stage;++s;}}
    SweetRenderIndexedDraw indexed={};bool hasIndexed=false,hasBaseInstance=false;
    NSData *idxData=operation[@"indexed"];SweetMTLBuffer *idxBuf=(SweetMTLBuffer *)operation[@"indexBuffer"];
    if(idxData || idxBuf){
        if(![idxBuf isKindOfClass:[SweetMTLBuffer class]] || idxBuf.device!=device || idxData.length!=sizeof(indexed))return metal_queue_error(@"Render index buffer snapshot invalid");
        memcpy(&indexed,idxData.bytes,sizeof(indexed));
        if(indexed.index_buffer_handle!=idxBuf->_backing.handle)return metal_queue_error(@"Render index buffer handle differs from retained backing");
        hasIndexed=true;
    }else if(operation[@"baseInstance"]){
        uint32_t bi=[operation[@"baseInstance"] unsignedIntValue];
        if(bi!=0u){indexed.base_instance=bi;hasBaseInstance=true;}
    }
    const SweetRenderIndexedDraw *idxArg=(hasIndexed || hasBaseInstance)?&indexed:nullptr;
    int result=-1;
    if(pipeline->_galliumProgram){
        SweetMetalMsaaResolve msaaReq={};
        msaaReq.sample_count=samples;
        msaaReq.sample_mask=samples>1u?[operation[@"sampleMask"] unsignedIntValue]:0u;
        SweetMetalFallbackReason dyn_r=(!sweet_metal_rt_sample_count_supported(samples))?SWEET_MG_FB_MSAA:(n>16u?SWEET_MG_FB_OTHER:
            sweet_metal_rt_render_draw_msaa_check_reason(&pass,depth?&depthPass:nullptr,stencil?&stencilPass:nullptr,samples>1u?&msaaReq:nullptr,&draw,idxArg,nullptr,0u,textures,t,samplers,s));
        if(dyn_r==SWEET_MG_FB_NONE){
            SweetShaderBufferBinding norm_bufs[16]={};
            sweet_metal_rt_normalize_gallium_buffers(buffers,n,norm_bufs);
            result=samples>1u?
                sweetgl_metal_gallium_draw_render_msaa(pipeline->_galliumProgram,&pass,depth?&depthPass:nullptr,stencil?&stencilPass:nullptr,&msaaReq,&draw,idxArg,norm_bufs,n,nullptr,0u,textures,t,samplers,s,sequence):
                sweetgl_metal_gallium_draw_render_ds(pipeline->_galliumProgram,&pass,depth?&depthPass:nullptr,stencil?&stencilPass:nullptr,&draw,idxArg,norm_bufs,n,nullptr,0u,textures,t,samplers,s,sequence);
            if(result==0){SWEET_RT_ATOMIC_INC(g_sweet_metal_rt_counters.render_gallium_hits);
                sweet_metal_sys_record_hit(&g_sweet_metal_sys_counters,false);sweet_metal_sys_maybe_log();}
            else{SWEET_RT_ATOMIC_INC(g_sweet_metal_rt_counters.render_fallbacks);
                sweet_metal_sys_record_fallback(&g_sweet_metal_sys_counters,false,SWEET_MG_FB_OTHER);sweet_metal_sys_maybe_log();}
        }else{SWEET_RT_ATOMIC_INC(g_sweet_metal_rt_counters.render_dynamic_fallbacks);
            sweet_metal_sys_record_fallback(&g_sweet_metal_sys_counters,false,dyn_r);sweet_metal_sys_maybe_log();}
    }
    if(result!=0){
        if(hasIndexed)return metal_queue_error(@"Indexed draw requires eligible Gallium render path");
        if(!pipeline->_program)return metal_queue_error(@"Gallium render fallback requires GLES program");
        SWEET_RT_ATOMIC_INC(g_sweet_metal_rt_counters.render_gles_hits);
        result=samples>1?sweetgl_metal_render_draw_multisample(pipeline->_program,&pass,depth?&depthPass:nullptr,stencil?&stencilPass:nullptr,&draw,buffers,n,textures,t,samplers,s,samples,[operation[@"sampleMask"] unsignedIntValue],sequence):stencil?sweetgl_metal_render_draw_stencil(pipeline->_program,&pass,depth?&depthPass:nullptr,&stencilPass,&draw,buffers,n,textures,t,samplers,s,sequence):
            depth?sweetgl_metal_render_draw_depth(pipeline->_program,&pass,&depthPass,&draw,buffers,n,textures,t,samplers,s,sequence):
            sweetgl_metal_render_draw(pipeline->_program,&pass,&draw,buffers,n,textures,t,samplers,s,sequence);
    }
    return result?metal_queue_error([NSString stringWithFormat:@"AIR render failed result=%d",result]):publish_metal_render_surfaces(operation,device,*sequence);
}
static BOOL record_metal_mipmaps(SweetMTLCommandBuffer *commands,id<MTLTexture> input)
{
    auto texture=(SweetMTLTexture *)input;bool valid=[texture isKindOfClass:[SweetMTLTexture class]] && texture.device==commands.device;
    fprintf(stderr,"SWEET METAL MIPMAP request class=%s width=%lu height=%lu levels=%lu format=%lu storage=%lu valid=%u\n",input?object_getClassName(input):"nil",
        (unsigned long)(valid?texture.width:0),(unsigned long)(valid?texture.height:0),(unsigned long)(valid?texture.mipmapLevelCount:0),
        (unsigned long)(valid?texture.pixelFormat:0),(unsigned long)(valid?texture.storageMode:0),valid);
    if(!valid || texture.storageMode==MTLStorageModeMemoryless || texture.framebufferOnly || sweet_is_ds_format(texture.pixelFormat))return NO;SweetShaderTextureBinding binding=[texture bindingForIndex:0 stage:0];
    @autoreleasepool{return [commands appendOperation:@{@"mipmapTexture":texture,@"binding":[NSData dataWithBytes:&binding length:sizeof(binding)]}];}
}
static NSError *execute_metal_mipmaps(NSDictionary *operation,id<MTLDevice> device,uint32_t *sequence,uint32_t *operations)
{
    *sequence=*operations=0;auto texture=(SweetMTLTexture *)operation[@"mipmapTexture"];NSData *snapshot=operation[@"binding"];
    if(![texture isKindOfClass:[SweetMTLTexture class]] || texture.device!=device || snapshot.length!=sizeof(SweetShaderTextureBinding))return metal_queue_error(@"Mipmap texture owner or ABI invalid");
    SweetShaderTextureBinding saved;memcpy(&saved,snapshot.bytes,sizeof(saved));auto actual=[texture bindingForIndex:0 stage:0];
    if(memcmp(&saved,&actual,sizeof(actual)))return metal_queue_error(@"Mipmap backing differs from retained snapshot");
    if(sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM && sweetgl_metal_gallium_ensure_ready()==SWEET_MG_OK){
        auto rtops=sweet_metal_rt_default_ops();
        int grc=sweet_metal_rt_blit_generate_mipmaps(&rtops,&actual,sequence);
        if(grc==SWEET_MG_OK){*operations=actual.mip_count>1u?actual.mip_count-1u:1u;return nil;}
    }
    int result=sweetgl_metal_texture_mipmaps(&actual,sequence);if(result)return metal_queue_error([NSString stringWithFormat:@"GPU mipmaps failed result=%d",result]);
    *operations=actual.mip_count-1;return nil;
}
static BOOL record_metal_blit_copy_texture(SweetMTLCommandBuffer *commands,id<MTLTexture> sourceTexture,NSUInteger sourceSlice,NSUInteger sourceLevel,MTLOrigin sourceOrigin,MTLSize sourceSize,id<MTLTexture> destinationTexture,NSUInteger destinationSlice,NSUInteger destinationLevel,MTLOrigin destinationOrigin)
{
    auto src=(SweetMTLTexture *)sourceTexture;auto dst=(SweetMTLTexture *)destinationTexture;
    bool valid=[src isKindOfClass:[SweetMTLTexture class]] && [dst isKindOfClass:[SweetMTLTexture class]] &&
        src.device==commands.device && dst.device==commands.device &&
        src.storageMode!=MTLStorageModeMemoryless && dst.storageMode!=MTLStorageModeMemoryless &&
        sourceSize.width>0 && sourceSize.height>0 && sourceSize.depth>0 &&
        sourceOrigin.x<=src.width && sourceSize.width<=src.width-sourceOrigin.x &&
        sourceOrigin.y<=src.height && sourceSize.height<=src.height-sourceOrigin.y &&
        destinationOrigin.x<=dst.width && sourceSize.width<=dst.width-destinationOrigin.x &&
        destinationOrigin.y<=dst.height && sourceSize.height<=dst.height-destinationOrigin.y;
    if(!valid)return NO;
    SweetMetalBlitCopyTexture cpy={};
    cpy.source=[src bindingForIndex:0 stage:0];cpy.destination=[dst bindingForIndex:0 stage:0];
    cpy.source_slice=(uint32_t)sourceSlice;cpy.source_level=(uint32_t)sourceLevel;
    cpy.source_x=(uint32_t)sourceOrigin.x;cpy.source_y=(uint32_t)sourceOrigin.y;cpy.source_z=(uint32_t)sourceOrigin.z;
    cpy.width=(uint32_t)sourceSize.width;cpy.height=(uint32_t)sourceSize.height;cpy.depth=(uint32_t)sourceSize.depth;
    cpy.destination_slice=(uint32_t)destinationSlice;cpy.destination_level=(uint32_t)destinationLevel;
    cpy.destination_x=(uint32_t)destinationOrigin.x;cpy.destination_y=(uint32_t)destinationOrigin.y;cpy.destination_z=(uint32_t)destinationOrigin.z;
    @autoreleasepool {
        return [commands appendOperation:@{@"blitCopyTexture":@YES,@"sourceTexture":src,@"destinationTexture":dst,@"copyDesc":[NSData dataWithBytes:&cpy length:sizeof(cpy)]}];
    }
}
static BOOL record_metal_blit_copy_buffer_to_texture(SweetMTLCommandBuffer *commands,id<MTLBuffer> sourceBuffer,NSUInteger sourceOffset,NSUInteger sourceBytesPerRow,NSUInteger sourceBytesPerImage,MTLSize sourceSize,id<MTLTexture> destinationTexture,NSUInteger destinationSlice,NSUInteger destinationLevel,MTLOrigin destinationOrigin)
{
    auto buf=(SweetMTLBuffer *)sourceBuffer;auto tex=(SweetMTLTexture *)destinationTexture;
    bool valid=[buf isKindOfClass:[SweetMTLBuffer class]] && [tex isKindOfClass:[SweetMTLTexture class]] &&
        buf.device==commands.device && tex.device==commands.device &&
        tex.storageMode!=MTLStorageModeMemoryless &&
        sourceSize.width>0 && sourceSize.height>0 && sourceSize.depth>0 &&
        destinationLevel<tex.mipmapLevelCount && destinationSlice==0 && destinationOrigin.z==0 && sourceSize.depth==1;
    if(!valid)return NO;
    uint32_t tw=(uint32_t)tex.width>>(destinationLevel<31?destinationLevel:31);if(!tw)tw=1;
    uint32_t th=(uint32_t)tex.height>>(destinationLevel<31?destinationLevel:31);if(!th)th=1;
    if(destinationOrigin.x>tw || sourceSize.width>tw-destinationOrigin.x ||
       destinationOrigin.y>th || sourceSize.height>th-destinationOrigin.y || sourceOffset>buf.length)return NO;
    SweetMetalBlitBufferTexture cpy={};
    cpy.buffer={buf->_backing.handle,0u,0u,(uint64_t)buf.length};
    cpy.texture=[tex bindingForIndex:0 stage:0];
    cpy.buffer_offset=(uint64_t)sourceOffset;
    cpy.bytes_per_row=(uint32_t)sourceBytesPerRow;
    cpy.bytes_per_image=(uint32_t)sourceBytesPerImage;
    cpy.texture_slice=(uint32_t)destinationSlice;cpy.texture_level=(uint32_t)destinationLevel;
    cpy.texture_x=(uint32_t)destinationOrigin.x;cpy.texture_y=(uint32_t)destinationOrigin.y;cpy.texture_z=(uint32_t)destinationOrigin.z;
    cpy.width=(uint32_t)sourceSize.width;cpy.height=(uint32_t)sourceSize.height;cpy.depth=(uint32_t)sourceSize.depth;
    if(!sweet_metal_rt_blit_buffer_texture_eligible(&cpy))return NO;
    @autoreleasepool {
        return [commands appendOperation:@{@"blitCopyBufferToTexture":@YES,@"blitBuffer":buf,@"blitTexture":tex,@"copyDesc":[NSData dataWithBytes:&cpy length:sizeof(cpy)]}];
    }
}
static BOOL record_metal_blit_copy_texture_to_buffer(SweetMTLCommandBuffer *commands,id<MTLTexture> sourceTexture,NSUInteger sourceSlice,NSUInteger sourceLevel,MTLOrigin sourceOrigin,MTLSize sourceSize,id<MTLBuffer> destinationBuffer,NSUInteger destinationOffset,NSUInteger destinationBytesPerRow,NSUInteger destinationBytesPerImage)
{
    auto tex=(SweetMTLTexture *)sourceTexture;auto buf=(SweetMTLBuffer *)destinationBuffer;
    bool valid=[tex isKindOfClass:[SweetMTLTexture class]] && [buf isKindOfClass:[SweetMTLBuffer class]] &&
        tex.device==commands.device && buf.device==commands.device &&
        tex.storageMode!=MTLStorageModeMemoryless &&
        sourceSize.width>0 && sourceSize.height>0 && sourceSize.depth>0 &&
        sourceLevel<tex.mipmapLevelCount && sourceSlice==0 && sourceOrigin.z==0 && sourceSize.depth==1;
    if(!valid)return NO;
    uint32_t tw=(uint32_t)tex.width>>(sourceLevel<31?sourceLevel:31);if(!tw)tw=1;
    uint32_t th=(uint32_t)tex.height>>(sourceLevel<31?sourceLevel:31);if(!th)th=1;
    if(sourceOrigin.x>tw || sourceSize.width>tw-sourceOrigin.x ||
       sourceOrigin.y>th || sourceSize.height>th-sourceOrigin.y || destinationOffset>buf.length)return NO;
    SweetMetalBlitBufferTexture cpy={};
    cpy.buffer={buf->_backing.handle,0u,0u,(uint64_t)buf.length};
    cpy.texture=[tex bindingForIndex:0 stage:0];
    cpy.buffer_offset=(uint64_t)destinationOffset;
    cpy.bytes_per_row=(uint32_t)destinationBytesPerRow;
    cpy.bytes_per_image=(uint32_t)destinationBytesPerImage;
    cpy.texture_slice=(uint32_t)sourceSlice;cpy.texture_level=(uint32_t)sourceLevel;
    cpy.texture_x=(uint32_t)sourceOrigin.x;cpy.texture_y=(uint32_t)sourceOrigin.y;cpy.texture_z=(uint32_t)sourceOrigin.z;
    cpy.width=(uint32_t)sourceSize.width;cpy.height=(uint32_t)sourceSize.height;cpy.depth=(uint32_t)sourceSize.depth;
    if(!sweet_metal_rt_blit_buffer_texture_eligible(&cpy))return NO;
    @autoreleasepool {
        return [commands appendOperation:@{@"blitCopyTextureToBuffer":@YES,@"blitBuffer":buf,@"blitTexture":tex,@"copyDesc":[NSData dataWithBytes:&cpy length:sizeof(cpy)]}];
    }
}
static NSError *execute_metal_gallium_blit_copy_texture(NSDictionary *operation,id<MTLDevice> device,uint32_t *sequence)
{
    *sequence=0;
    auto srcTex=(SweetMTLTexture *)operation[@"sourceTexture"];auto dstTex=(SweetMTLTexture *)operation[@"destinationTexture"];
    NSData *descData=operation[@"copyDesc"];
    if(![srcTex isKindOfClass:[SweetMTLTexture class]] || ![dstTex isKindOfClass:[SweetMTLTexture class]] ||
        srcTex.device!=device || dstTex.device!=device || descData.length!=sizeof(SweetMetalBlitCopyTexture))
        return metal_queue_error(@"Blit texture copy snapshot or owner invalid");
    SweetMetalBlitCopyTexture cpy={};memcpy(&cpy,descData.bytes,sizeof(cpy));
    int grc=SWEET_MG_FALLBACK_GLES;
    if(sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM && sweetgl_metal_gallium_ensure_ready()==SWEET_MG_OK){
        auto rtops=sweet_metal_rt_default_ops();
        grc=sweet_metal_rt_blit_copy_texture(&rtops,&cpy,sequence);
    }
    if(grc!=SWEET_MG_OK)return metal_queue_error(@"Texture blit copy requires eligible Gallium 2D RGBA8/BGRA8 path");
    if(!*sequence)return metal_queue_error(@"Gallium texture blit completed without a hardware fence");
    return nil;
}
static NSError *execute_metal_gallium_blit_buffer_texture(NSDictionary *operation,id<MTLDevice> device,uint32_t *sequence)
{
    *sequence=0;
    bool bufToTex=[operation[@"blitCopyBufferToTexture"] boolValue];
    auto buf=(SweetMTLBuffer *)operation[@"blitBuffer"];auto tex=(SweetMTLTexture *)operation[@"blitTexture"];
    NSData *descData=operation[@"copyDesc"];
    if(![buf isKindOfClass:[SweetMTLBuffer class]] || ![tex isKindOfClass:[SweetMTLTexture class]] ||
        buf.device!=device || tex.device!=device || descData.length!=sizeof(SweetMetalBlitBufferTexture))
        return metal_queue_error(@"Blit buffer/texture copy snapshot or owner invalid");
    SweetMetalBlitBufferTexture cpy={};memcpy(&cpy,descData.bytes,sizeof(cpy));
    int grc=SWEET_MG_FALLBACK_GLES;
    if(sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM && sweetgl_metal_gallium_ensure_ready()==SWEET_MG_OK){
        auto rtops=sweet_metal_rt_default_ops();
        grc=bufToTex?sweet_metal_rt_blit_copy_buffer_to_texture(&rtops,&cpy,sequence):
                     sweet_metal_rt_blit_copy_texture_to_buffer(&rtops,&cpy,sequence);
    }
    if(grc!=SWEET_MG_OK)return metal_queue_error(@"Buffer<->Texture blit requires eligible Gallium 2D path");
    if(!*sequence)return metal_queue_error(@"Gallium buffer<->texture blit completed without a hardware fence");
    return nil;
}
static int execute_metal_gallium_blit_fill_buffer(uint32_t handle,uint64_t length,uint64_t offset,uint64_t bytes,uint8_t fill,uint32_t *sequence)
{
    if(sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM && sweetgl_metal_gallium_ensure_ready()==SWEET_MG_OK){
        SweetShaderBufferBinding dstBind={handle,0u,0u,length};
        auto rtops=sweet_metal_rt_default_ops();
        if(sweet_metal_rt_blit_fill_buffer(&rtops,&dstBind,offset,bytes,fill,sequence)==SWEET_MG_OK && *sequence)return 0;
    }
    return -1;
}
static BOOL record_metal_blit_synchronize(SweetMTLCommandBuffer *commands,id<MTLResource> resource,BOOL isTexture,NSUInteger slice,NSUInteger level)
{
    if(!resource)return YES;
    uint32_t levelCount=1,sliceCount=1;
    if(isTexture){
        if(![resource isKindOfClass:[SweetMTLTexture class]])return NO;
        auto tex=(SweetMTLTexture *)resource;
        levelCount=(uint32_t)tex.mipmapLevelCount;
        sliceCount=sweet_metal_rt_texture_total_slices((uint32_t)tex.textureType,(uint32_t)tex.arrayLength);
    }
    int v=sweet_metal_rt_blit_sync_validate(false,true,resource.device==commands.device,isTexture?true:false,(uint32_t)level,levelCount,(uint32_t)slice,sliceCount);
    if(v<0)return NO;
    if(v==0)return YES;
    @autoreleasepool {
        return [commands appendOperation:@{@"blitSynchronize":@YES,@"syncResource":resource,@"syncIsTexture":@(isTexture?YES:NO)}];
    }
}
static NSError *execute_metal_gallium_blit_synchronize(NSDictionary *operation,id<MTLDevice> device,uint32_t *sequence)
{
    *sequence=0;
    id<MTLResource> resource=operation[@"syncResource"];
    if(resource && resource.device!=device)return metal_queue_error(@"Blit synchronize resource owner invalid");
    if(sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM && sweetgl_metal_gallium_ensure_ready()==SWEET_MG_OK){
        auto rtops=sweet_metal_rt_default_ops();
        (void)sweet_metal_rt_blit_synchronize(&rtops,[operation[@"syncIsTexture"] boolValue]?true:false,sequence);
    }
    return nil;
}
static NSError *execute_metal_gallium_sync_barrier(id<MTLDevice> device,uint32_t *sequence)
{
    (void)device;
    *sequence=0;
    if(sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM && sweetgl_metal_gallium_ensure_ready()==SWEET_MG_OK){
        auto rtops=sweet_metal_rt_default_ops();
        (void)sweet_metal_rt_fence_wait_barrier(&rtops,sequence);
    }
    return nil;
}
int SweetMTLRenderPipelineCacheState(id<MTLRenderPipelineState> pipeline)
{
    if(![pipeline isKindOfClass:[SweetMTLRenderPipeline class]])return -EINVAL;
    auto *rp=(SweetMTLRenderPipeline *)pipeline;
    return rp->_program?sweetgl_metal_program_cache_state(rp->_program):0;
}
