// SPDX-License-Identifier: BSD-2-Clause
// Included in MetalResources.mm to share the real resource owner checks.
#include "MetalQueueState.h"
#include <dispatch/dispatch.h>
@class SweetMTLCommandBuffer;
@class SweetMTLComputeEncoder;
#if !defined(SWEET_METAL_NO_COMPUTE)
static NSError *execute_metal_compute(NSDictionary *,id<MTLDevice>,uint32_t *);
static id<MTLComputeCommandEncoder> create_compute_encoder(SweetMTLCommandBuffer *);
static NSError *execute_metal_render(NSDictionary *,id<MTLDevice>,uint32_t *);
static id<MTLRenderCommandEncoder> create_render_encoder(SweetMTLCommandBuffer *,MTLRenderPassDescriptor *);
static BOOL record_metal_mipmaps(SweetMTLCommandBuffer *,id<MTLTexture>);
static NSError *execute_metal_mipmaps(NSDictionary *,id<MTLDevice>,uint32_t *,uint32_t *);
static NSDictionary *new_metal_presentation(id,id<MTLDevice>,NSUInteger,double,NSDictionary *,NSError **);
static NSError *execute_metal_presentation(NSDictionary *,id<MTLDevice>,uint32_t);
#endif
@interface SweetMTLCommandQueue : NSObject <MTLCommandQueue> {
@public SweetMTLDevice *_device;dispatch_queue_t _execution;NSString *_label;
    NSCondition *_capacity;NSLock *_reservation;NSUInteger _maximumBuffers,_activeBuffers;
}
- (instancetype)initWithDevice:(SweetMTLDevice *)device;
- (instancetype)initWithDevice:(SweetMTLDevice *)device maximumBuffers:(NSUInteger)maximum;
- (void)reserveBuffer;
- (void)retireBuffer;
@end
@interface SweetMTLCommandBuffer : NSObject <MTLCommandBuffer> {
@public NSCondition *_condition;SweetMTLCommandQueue *_queue;SweetMetal::QueueState _state;
    NSMutableArray *_operations,*_scheduledHandlers,*_completedHandlers,*_presentations;NSError *_error;NSString *_label;
    uint32_t _sequence;NSUInteger _GPUOperations;BOOL _reserved,_capacityReleased;
}
- (instancetype)initWithQueue:(SweetMTLCommandQueue *)queue;
- (BOOL)appendOperation:(NSDictionary *)operation;
- (void)finishEncoder;
- (void)executeOperations;
- (void)recordPresentation:(id<MTLDrawable>)drawable mode:(NSUInteger)mode time:(double)time options:(NSDictionary *)options;
@end
@interface SweetMTLBlitEncoder : NSObject <MTLBlitCommandEncoder> {
    SweetMTLCommandBuffer *_commands;BOOL _ended;NSString *_label;
}
- (instancetype)initWithCommands:(SweetMTLCommandBuffer *)commands;
@end
static NSError *metal_queue_error(NSString *message,NSInteger code=MTLCommandBufferErrorInvalidResource)
{return [NSError errorWithDomain:MTLCommandBufferErrorDomain code:code userInfo:@{NSLocalizedDescriptionKey:message}];}

@implementation SweetMTLCommandQueue
- (instancetype)initWithDevice:(SweetMTLDevice *)device
{return [self initWithDevice:device maximumBuffers:64];}
- (instancetype)initWithDevice:(SweetMTLDevice *)device maximumBuffers:(NSUInteger)maximum
{
    if(!(self=[super init]))return nil;if(!maximum || maximum>4096){[self release];return nil;}
    _maximumBuffers=maximum;_device=[device retain];_capacity=[NSCondition new];_reservation=[NSLock new];
    _execution=dispatch_queue_create("lilac.metal.commands",DISPATCH_QUEUE_SERIAL);if(!_execution){[self release];return nil;}return self;
}
- (void)dealloc{if(_execution)dispatch_release(_execution);[_label release];[_capacity release];[_reservation release];[_device release];[super dealloc];}
- (void)reserveBuffer{[_capacity lock];while(_activeBuffers>=_maximumBuffers)[_capacity wait];++_activeBuffers;[_capacity unlock];}
- (void)retireBuffer{[_capacity lock];if(_activeBuffers)--_activeBuffers;[_capacity signal];[_capacity unlock];}
- (id<MTLDevice>)device{return _device;}
- (NSString *)label{return _label;}
- (void)setLabel:(NSString *)label{NSString *value=[label copy];[_label release];_label=value;}
- (id<MTLCommandBuffer>)commandBuffer{return [[[SweetMTLCommandBuffer alloc] initWithQueue:self] autorelease];}
- (id<MTLCommandBuffer>)commandBufferWithUnretainedReferences
{
    // Strong backing references are permitted even when callers offer the
    // unretained optimization. Report the actual lifetime policy.
    return [self commandBuffer];
}
@end

@implementation SweetMTLCommandBuffer
- (instancetype)initWithQueue:(SweetMTLCommandQueue *)queue
{
    if(!(self=[super init]))return nil;_queue=[queue retain];[_queue reserveBuffer];_condition=[NSCondition new];
    _operations=[NSMutableArray new];_scheduledHandlers=[NSMutableArray new];_completedHandlers=[NSMutableArray new];_presentations=[NSMutableArray new];return self;
}
- (void)dealloc{if(!_capacityReleased)[_queue retireBuffer];[_condition release];[_queue release];[_operations release];[_scheduledHandlers release];[_completedHandlers release];[_presentations release];[_error release];[_label release];[super dealloc];}
- (id<MTLDevice>)device{return _queue.device;}
- (id<MTLCommandQueue>)commandQueue{return _queue;}
- (BOOL)retainedReferences{return YES;}
- (MTLCommandBufferStatus)status{[_condition lock];auto status=(MTLCommandBufferStatus)_state.status;[_condition unlock];return status;}
- (NSError *)error{[_condition lock];NSError *value=[[_error retain] autorelease];[_condition unlock];return value;}
- (NSString *)label{return _label;}
- (void)setLabel:(NSString *)label{NSString *next=[label copy];[_label release];_label=next;}
- (id<MTLBlitCommandEncoder>)blitCommandEncoder
{
    [_condition lock];bool allowed=_state.beginEncoder();[_condition unlock];
    return allowed?[[[SweetMTLBlitEncoder alloc] initWithCommands:self] autorelease]:nil;
}
#if !defined(SWEET_METAL_NO_COMPUTE)
- (id<MTLComputeCommandEncoder>)computeCommandEncoder
{
    [_condition lock];bool allowed=_state.beginEncoder();[_condition unlock];
    if(!allowed)return nil;auto encoder=create_compute_encoder(self);
    if(!encoder)[self finishEncoder];return encoder;
}
- (id<MTLRenderCommandEncoder>)renderCommandEncoderWithDescriptor:(MTLRenderPassDescriptor *)descriptor
{
    [_condition lock];bool allowed=_state.beginEncoder();[_condition unlock];
    if(!allowed)return nil;auto encoder=create_render_encoder(self,descriptor);
    if(!encoder)[self finishEncoder];return encoder;
}
#endif
- (void)recordPresentation:(id<MTLDrawable>)drawable mode:(NSUInteger)mode time:(double)time options:(NSDictionary *)options
{
#if !defined(SWEET_METAL_NO_COMPUTE)
    // Getters on the original drawable can execute code. Validate and retain
    // outside our condition lock, then recheck command state before recording.
    [_condition lock];bool writable=(_state.status==SweetMetal::QueueStatus::Created || _state.status==SweetMetal::QueueStatus::Enqueued) && !_state.invalid && _presentations.count<16;
    if(writable)for(NSDictionary *prior in _presentations)if(prior[@"drawable"]==drawable){writable=false;break;}[_condition unlock];
    if(!writable)[NSException raise:NSInvalidArgumentException format:@"Metal presentation command buffer is late, full or already contains this drawable"];
    NSError *failure=nil;NSDictionary *record=new_metal_presentation(drawable,self.device,mode,time,options,&failure);
    [_condition lock];bool valid=record && (_state.status==SweetMetal::QueueStatus::Created || _state.status==SweetMetal::QueueStatus::Enqueued) && !_state.invalid && _presentations.count<16;
    if(valid)for(NSDictionary *prior in _presentations)if(prior[@"drawable"]==drawable){valid=false;break;}
    if(valid)[_presentations addObject:record];[_condition unlock];[record release];
    if(!valid)[NSException raise:NSInvalidArgumentException format:@"Invalid, duplicate or late Metal drawable presentation: %@",failure.localizedDescription?:@"command state"];
#else
    (void)drawable;(void)mode;(void)time;(void)options;[NSException raise:NSInvalidArgumentException format:@"Drawable presentation requires the render backend"];
#endif
}
- (void)presentDrawable:(id<MTLDrawable>)drawable{[self recordPresentation:drawable mode:0 time:0 options:nil];}
- (void)presentDrawable:(id<MTLDrawable>)drawable atTime:(CFTimeInterval)time{[self recordPresentation:drawable mode:1 time:time options:nil];}
- (void)presentDrawable:(id<MTLDrawable>)drawable afterMinimumDuration:(CFTimeInterval)duration{[self recordPresentation:drawable mode:2 time:duration options:nil];}
- (void)presentDrawable:(id<MTLDrawable>)drawable options:(NSDictionary *)options{[self recordPresentation:drawable mode:3 time:0 options:options];}
- (BOOL)appendOperation:(NSDictionary *)operation
{
    [_condition lock];bool allowed=_state.status==SweetMetal::QueueStatus::Created && _state.encoderOpen && !_state.invalid;
    if(allowed && _operations.count<4096)[_operations addObject:operation];
    else{_state.invalid=true;allowed=false;}
    [_condition unlock];return allowed;
}
- (void)finishEncoder{[_condition lock];if(!_state.endEncoder())_state.invalid=true;[_condition unlock];}
- (void)enqueue
{
    [_queue->_reservation lock];[_condition lock];bool accepted=_state.enqueue();
    if(accepted)_reserved=YES;[_condition unlock];
    if(accepted)dispatch_async(_queue->_execution,^{@autoreleasepool{[self executeOperations];}});
    [_queue->_reservation unlock];
    if(!accepted)[NSException raise:NSInternalInconsistencyException format:@"Metal command buffer cannot enqueue in its current state"];
}
- (void)commit
{
    [_queue->_reservation lock];[_condition lock];bool accepted=_state.commit(),dispatch=accepted && !_reserved;
    if(accepted){_reserved=YES;[_condition broadcast];}[_condition unlock];
    if(dispatch)dispatch_async(_queue->_execution,^{@autoreleasepool{[self executeOperations];}});
    [_queue->_reservation unlock];
    if(!accepted)[NSException raise:NSInternalInconsistencyException format:@"Metal command buffer cannot commit an open/invalid encoder or repeat commit"];
}
- (void)executeOperations
{
    [_condition lock];while(_state.status==SweetMetal::QueueStatus::Enqueued)[_condition wait];bool executable=_state.status==SweetMetal::QueueStatus::Committed;[_condition unlock];
    if(!executable)return;
    NSError *failure=nil;
    for(NSDictionary *operation in _operations) {
#if !defined(SWEET_METAL_NO_COMPUTE)
        if(operation[@"computePipeline"]){uint32_t sequence=0;failure=execute_metal_compute(operation,self.device,&sequence);
            if(failure)break;if(!sequence){failure=metal_queue_error(@"Compute completed without its owned GPU fence");break;}
            [_condition lock];_sequence=sequence;++_GPUOperations;[_condition unlock];continue;}
        if(operation[@"renderPipeline"] || operation[@"renderClear"] || operation[@"multisampleResolve"]){uint32_t sequence=0;failure=execute_metal_render(operation,self.device,&sequence);
            if(failure)break;if(!sequence){failure=metal_queue_error(@"Render completed without its owned GPU fence");break;}
            [_condition lock];_sequence=sequence;++_GPUOperations;[_condition unlock];continue;}
        if(operation[@"mipmapTexture"]){uint32_t sequence=0,operations=0;failure=execute_metal_mipmaps(operation,self.device,&sequence,&operations);
            if(failure)break;if(operations && !sequence){failure=metal_queue_error(@"Mipmap completed without its owned GPU fence");break;}
            [_condition lock];if(sequence)_sequence=sequence;_GPUOperations+=operations;[_condition unlock];continue;}
        if(operation[@"blitCopyTexture"]){
            auto srcTex=(SweetMTLTexture *)operation[@"sourceTexture"];auto dstTex=(SweetMTLTexture *)operation[@"destinationTexture"];
            NSData *descData=operation[@"copyDesc"];
            if(![srcTex isKindOfClass:[SweetMTLTexture class]] || ![dstTex isKindOfClass:[SweetMTLTexture class]] ||
                srcTex.device!=self.device || dstTex.device!=self.device || descData.length!=sizeof(SweetMetalBlitCopyTexture)){
                failure=metal_queue_error(@"Blit texture copy snapshot or owner invalid");break;}
            SweetMetalBlitCopyTexture cpy={};memcpy(&cpy,descData.bytes,sizeof(cpy));
            uint32_t sequence=0;int grc=SWEET_MG_FALLBACK_GLES;
            if(sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM && sweetgl_metal_gallium_ensure_ready()==SWEET_MG_OK){
                auto rtops=sweet_metal_rt_default_ops();
                grc=sweet_metal_rt_blit_copy_texture(&rtops,&cpy,&sequence);
            }
            if(grc!=SWEET_MG_OK){failure=metal_queue_error(@"Texture blit copy requires eligible Gallium 2D RGBA8/BGRA8 path");break;}
            if(!sequence){failure=metal_queue_error(@"Gallium texture blit completed without a hardware fence");break;}
            [_condition lock];_sequence=sequence;++_GPUOperations;[_condition unlock];continue;}
        if(operation[@"blitCopyBufferToTexture"] || operation[@"blitCopyTextureToBuffer"]){
            bool bufToTex=[operation[@"blitCopyBufferToTexture"] boolValue];
            auto buf=(SweetMTLBuffer *)operation[@"blitBuffer"];auto tex=(SweetMTLTexture *)operation[@"blitTexture"];
            NSData *descData=operation[@"copyDesc"];
            if(![buf isKindOfClass:[SweetMTLBuffer class]] || ![tex isKindOfClass:[SweetMTLTexture class]] ||
                buf.device!=self.device || tex.device!=self.device || descData.length!=sizeof(SweetMetalBlitBufferTexture)){
                failure=metal_queue_error(@"Blit buffer/texture copy snapshot or owner invalid");break;}
            SweetMetalBlitBufferTexture cpy={};memcpy(&cpy,descData.bytes,sizeof(cpy));
            uint32_t sequence=0;int grc=SWEET_MG_FALLBACK_GLES;
            if(sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM && sweetgl_metal_gallium_ensure_ready()==SWEET_MG_OK){
                auto rtops=sweet_metal_rt_default_ops();
                grc=bufToTex?sweet_metal_rt_blit_copy_buffer_to_texture(&rtops,&cpy,&sequence):
                             sweet_metal_rt_blit_copy_texture_to_buffer(&rtops,&cpy,&sequence);
            }
            if(grc!=SWEET_MG_OK){failure=metal_queue_error(@"Buffer<->Texture blit requires eligible Gallium 2D path");break;}
            if(!sequence){failure=metal_queue_error(@"Gallium buffer<->texture blit completed without a hardware fence");break;}
            [_condition lock];_sequence=sequence;++_GPUOperations;[_condition unlock];continue;}
#endif
        SweetMTLBuffer *dst=operation[@"destination"],*src=operation[@"source"];
        NSUInteger bytes=[operation[@"bytes"] unsignedLongLongValue],destination=[operation[@"destinationOffset"] unsignedLongLongValue];
        NSUInteger source=[operation[@"sourceOffset"] unsignedLongLongValue],fill=[operation[@"fill"] unsignedIntValue];
        if(![dst isKindOfClass:[SweetMTLBuffer class]] || dst.device!=self.device ||
            (src && (![src isKindOfClass:[SweetMTLBuffer class]] || src.device!=self.device))){failure=metal_queue_error(@"Blit resources have another owner");break;}
        uint32_t sequence=0;int result=-1;
#if !defined(SWEET_METAL_NO_COMPUTE)
        if(!src && sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM && sweetgl_metal_gallium_ensure_ready()==SWEET_MG_OK){
            SweetShaderBufferBinding dstBind={dst->_backing.handle,0u,0u,(uint64_t)dst.length};
            auto rtops=sweet_metal_rt_default_ops();
            if(sweet_metal_rt_blit_fill_buffer(&rtops,&dstBind,(uint64_t)destination,(uint64_t)bytes,(uint8_t)fill,&sequence)==SWEET_MG_OK && sequence)result=0;
        }
#endif
        if(result!=0)result=sweetgl_metal_buffer_blit(src?src->_backing.handle:0,dst->_backing.handle,source,destination,bytes,(uint32_t)fill,&sequence);
        if(result){failure=metal_queue_error([NSString stringWithFormat:@"A540 blit failed result=%d sequence=%u",result,sequence],result==-ETIMEDOUT?MTLCommandBufferErrorTimeout:MTLCommandBufferErrorInvalidResource);break;}
        if(!sequence){failure=metal_queue_error(@"A540 blit completed without a hardware fence");break;}
        [_condition lock];_sequence=sequence;++_GPUOperations;[_condition unlock];
    }
    // The synchronous backend has now admitted and retired every operation.
    // Publish Scheduled only here so original scheduled cleanup cannot recycle
    // its input resources while they are still queued for execution.
    [_condition lock];bool scheduled=_state.schedule();if(failure)_error=[failure retain];
    NSArray *handlers=[_scheduledHandlers copy];[_scheduledHandlers removeAllObjects];[_condition broadcast];[_condition unlock];
    if(scheduled)for(id handler in handlers)((MTLCommandBufferHandler)handler)(self);[handlers release];
#if !defined(SWEET_METAL_NO_COMPUTE)
    // Every backend operation has already waited for its real owned fence
    // and synchronized the original pages. Only then hand the unchanged
    // drawable to QuartzCore. Display completion remains the system's job.
    if(!failure)for(NSDictionary *presentation in _presentations){failure=execute_metal_presentation(presentation,self.device,_sequence);if(failure)break;}
#endif
    // Retire retained backing after every issued fence and before publishing
    // terminal status to a concurrent waitUntilCompleted caller.
    [_operations removeAllObjects];
    [_presentations removeAllObjects];
    [_queue retireBuffer];_capacityReleased=YES;
    [_condition lock];[_error release];_error=[failure retain];bool finished=_state.finish(failure==nil);
    handlers=[_completedHandlers copy];[_completedHandlers removeAllObjects];[_condition broadcast];[_condition unlock];
    if(finished)for(id handler in handlers)((MTLCommandBufferHandler)handler)(self);[handlers release];
}
- (void)waitUntilScheduled
{
    [_condition lock];bool committed=(uint32_t)_state.status>=(uint32_t)SweetMetal::QueueStatus::Committed;
    if(committed)while((uint32_t)_state.status<(uint32_t)SweetMetal::QueueStatus::Scheduled)[_condition wait];[_condition unlock];
    if(!committed)[NSException raise:NSInternalInconsistencyException format:@"Metal wait requires a committed command buffer"];
}
- (void)waitUntilCompleted
{
    [_condition lock];bool committed=(uint32_t)_state.status>=(uint32_t)SweetMetal::QueueStatus::Committed;
    if(committed)while(_state.status!=SweetMetal::QueueStatus::Completed && _state.status!=SweetMetal::QueueStatus::Error)[_condition wait];[_condition unlock];
    if(!committed)[NSException raise:NSInternalInconsistencyException format:@"Metal wait requires a committed command buffer"];
}
- (void)addScheduledHandler:(MTLCommandBufferHandler)handler
{
    if(!handler)return;[_condition lock];bool ready=(uint32_t)_state.status>=(uint32_t)SweetMetal::QueueStatus::Scheduled;
    if(!ready)[_scheduledHandlers addObject:[[handler copy] autorelease]];[_condition unlock];if(ready)handler(self);
}
- (void)addCompletedHandler:(MTLCommandBufferHandler)handler
{
    if(!handler)return;[_condition lock];bool ready=_state.status==SweetMetal::QueueStatus::Completed || _state.status==SweetMetal::QueueStatus::Error;
    if(!ready)[_completedHandlers addObject:[[handler copy] autorelease]];[_condition unlock];if(ready)handler(self);
}
- (uint32_t)sweetCompletedSequence{[_condition lock];uint32_t value=_sequence;[_condition unlock];return value;}
- (NSUInteger)sweetGPUOperations{[_condition lock];NSUInteger value=_GPUOperations;[_condition unlock];return value;}
@end

@implementation SweetMTLBlitEncoder
- (instancetype)initWithCommands:(SweetMTLCommandBuffer *)commands{if(!(self=[super init]))return nil;_commands=[commands retain];return self;}
- (void)dealloc{[_commands release];[_label release];[super dealloc];}
- (id<MTLDevice>)device{return _commands.device;}
- (NSString *)label{return _label;}
- (void)setLabel:(NSString *)label{NSString *next=[label copy];[_label release];_label=next;}
- (void)endEncoding
{if(_ended)[NSException raise:NSInternalInconsistencyException format:@"Metal encoder already ended"];_ended=YES;[_commands finishEncoder];}
- (void)copyFromBuffer:(id<MTLBuffer>)source sourceOffset:(NSUInteger)sourceOffset toBuffer:(id<MTLBuffer>)destination destinationOffset:(NSUInteger)destinationOffset size:(NSUInteger)size
{
    bool valid=!_ended && [source isKindOfClass:[SweetMTLBuffer class]] && [destination isKindOfClass:[SweetMTLBuffer class]] &&
        source.device==self.device && destination.device==self.device && smb_range(source.length,sourceOffset,size) && smb_range(destination.length,destinationOffset,size);
    if(source==destination && valid){NSUInteger delta=sourceOffset>destinationOffset?sourceOffset-destinationOffset:destinationOffset-sourceOffset;if(delta<size)valid=false;}
    @autoreleasepool {
        if(!valid || ![_commands appendOperation:@{@"source":source,@"destination":destination,@"sourceOffset":@(sourceOffset),@"destinationOffset":@(destinationOffset),@"bytes":@(size),@"fill":@0}])
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal buffer copy range/owner/alignment"];
    }
}
- (void)fillBuffer:(id<MTLBuffer>)buffer range:(NSRange)range value:(uint8_t)value
{
    @autoreleasepool {
        if(_ended || ![buffer isKindOfClass:[SweetMTLBuffer class]] || buffer.device!=self.device || !smb_range(buffer.length,range.location,range.length) ||
            ![_commands appendOperation:@{@"destination":buffer,@"destinationOffset":@(range.location),@"sourceOffset":@0,@"bytes":@(range.length),@"fill":@(value)}])
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal fill range/owner/alignment"];
    }
}
#if !defined(SWEET_METAL_NO_COMPUTE)
- (void)copyFromTexture:(id<MTLTexture>)sourceTexture sourceSlice:(NSUInteger)sourceSlice sourceLevel:(NSUInteger)sourceLevel sourceOrigin:(MTLOrigin)sourceOrigin sourceSize:(MTLSize)sourceSize toTexture:(id<MTLTexture>)destinationTexture destinationSlice:(NSUInteger)destinationSlice destinationLevel:(NSUInteger)destinationLevel destinationOrigin:(MTLOrigin)destinationOrigin
{
    auto src=(SweetMTLTexture *)sourceTexture;auto dst=(SweetMTLTexture *)destinationTexture;
    bool valid=!_ended && [src isKindOfClass:[SweetMTLTexture class]] && [dst isKindOfClass:[SweetMTLTexture class]] &&
        src.device==self.device && dst.device==self.device &&
        src.storageMode!=MTLStorageModeMemoryless && dst.storageMode!=MTLStorageModeMemoryless &&
        sourceSize.width>0 && sourceSize.height>0 && sourceSize.depth>0 &&
        sourceOrigin.x<=src.width && sourceSize.width<=src.width-sourceOrigin.x &&
        sourceOrigin.y<=src.height && sourceSize.height<=src.height-sourceOrigin.y &&
        destinationOrigin.x<=dst.width && sourceSize.width<=dst.width-destinationOrigin.x &&
        destinationOrigin.y<=dst.height && sourceSize.height<=dst.height-destinationOrigin.y;
    SweetMetalBlitCopyTexture cpy={};
    if(valid){
        cpy.source=[src bindingForIndex:0 stage:0];cpy.destination=[dst bindingForIndex:0 stage:0];
        cpy.source_slice=(uint32_t)sourceSlice;cpy.source_level=(uint32_t)sourceLevel;
        cpy.source_x=(uint32_t)sourceOrigin.x;cpy.source_y=(uint32_t)sourceOrigin.y;cpy.source_z=(uint32_t)sourceOrigin.z;
        cpy.width=(uint32_t)sourceSize.width;cpy.height=(uint32_t)sourceSize.height;cpy.depth=(uint32_t)sourceSize.depth;
        cpy.destination_slice=(uint32_t)destinationSlice;cpy.destination_level=(uint32_t)destinationLevel;
        cpy.destination_x=(uint32_t)destinationOrigin.x;cpy.destination_y=(uint32_t)destinationOrigin.y;cpy.destination_z=(uint32_t)destinationOrigin.z;
    }
    @autoreleasepool {
        if(!valid || ![_commands appendOperation:@{@"blitCopyTexture":@YES,@"sourceTexture":src,@"destinationTexture":dst,@"copyDesc":[NSData dataWithBytes:&cpy length:sizeof(cpy)]}])
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal texture blit copy range/owner/state"];
    }
}
- (void)copyFromBuffer:(id<MTLBuffer>)sourceBuffer sourceOffset:(NSUInteger)sourceOffset sourceBytesPerRow:(NSUInteger)sourceBytesPerRow sourceBytesPerImage:(NSUInteger)sourceBytesPerImage sourceSize:(MTLSize)sourceSize toTexture:(id<MTLTexture>)destinationTexture destinationSlice:(NSUInteger)destinationSlice destinationLevel:(NSUInteger)destinationLevel destinationOrigin:(MTLOrigin)destinationOrigin
{
    auto buf=(SweetMTLBuffer *)sourceBuffer;auto tex=(SweetMTLTexture *)destinationTexture;
    bool valid=!_ended && [buf isKindOfClass:[SweetMTLBuffer class]] && [tex isKindOfClass:[SweetMTLTexture class]] &&
        buf.device==self.device && tex.device==self.device &&
        tex.storageMode!=MTLStorageModeMemoryless &&
        sourceSize.width>0 && sourceSize.height>0 && sourceSize.depth>0 &&
        destinationLevel<tex.mipmapLevelCount && destinationSlice==0 && destinationOrigin.z==0 && sourceSize.depth==1;
    SweetMetalBlitBufferTexture cpy={};
    if(valid){
        uint32_t tw=(uint32_t)tex.width>>(destinationLevel<31?destinationLevel:31);if(!tw)tw=1;
        uint32_t th=(uint32_t)tex.height>>(destinationLevel<31?destinationLevel:31);if(!th)th=1;
        valid=destinationOrigin.x<=tw && sourceSize.width<=tw-destinationOrigin.x &&
              destinationOrigin.y<=th && sourceSize.height<=th-destinationOrigin.y &&
              sourceOffset<=buf.length;
        cpy.buffer={buf->_backing.handle,0u,0u,(uint64_t)buf.length};
        cpy.texture=[tex bindingForIndex:0 stage:0];
        cpy.buffer_offset=(uint64_t)sourceOffset;
        cpy.bytes_per_row=(uint32_t)sourceBytesPerRow;
        cpy.bytes_per_image=(uint32_t)sourceBytesPerImage;
        cpy.texture_slice=(uint32_t)destinationSlice;cpy.texture_level=(uint32_t)destinationLevel;
        cpy.texture_x=(uint32_t)destinationOrigin.x;cpy.texture_y=(uint32_t)destinationOrigin.y;cpy.texture_z=(uint32_t)destinationOrigin.z;
        cpy.width=(uint32_t)sourceSize.width;cpy.height=(uint32_t)sourceSize.height;cpy.depth=(uint32_t)sourceSize.depth;
        if(valid)valid=sweet_metal_rt_blit_buffer_texture_eligible(&cpy);
    }
    @autoreleasepool {
        if(!valid || ![_commands appendOperation:@{@"blitCopyBufferToTexture":@YES,@"blitBuffer":buf,@"blitTexture":tex,@"copyDesc":[NSData dataWithBytes:&cpy length:sizeof(cpy)]}])
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal buffer-to-texture blit range/owner/state"];
    }
}
- (void)copyFromTexture:(id<MTLTexture>)sourceTexture sourceSlice:(NSUInteger)sourceSlice sourceLevel:(NSUInteger)sourceLevel sourceOrigin:(MTLOrigin)sourceOrigin sourceSize:(MTLSize)sourceSize toBuffer:(id<MTLBuffer>)destinationBuffer destinationOffset:(NSUInteger)destinationOffset destinationBytesPerRow:(NSUInteger)destinationBytesPerRow destinationBytesPerImage:(NSUInteger)destinationBytesPerImage
{
    auto tex=(SweetMTLTexture *)sourceTexture;auto buf=(SweetMTLBuffer *)destinationBuffer;
    bool valid=!_ended && [tex isKindOfClass:[SweetMTLTexture class]] && [buf isKindOfClass:[SweetMTLBuffer class]] &&
        tex.device==self.device && buf.device==self.device &&
        tex.storageMode!=MTLStorageModeMemoryless &&
        sourceSize.width>0 && sourceSize.height>0 && sourceSize.depth>0 &&
        sourceLevel<tex.mipmapLevelCount && sourceSlice==0 && sourceOrigin.z==0 && sourceSize.depth==1;
    SweetMetalBlitBufferTexture cpy={};
    if(valid){
        uint32_t tw=(uint32_t)tex.width>>(sourceLevel<31?sourceLevel:31);if(!tw)tw=1;
        uint32_t th=(uint32_t)tex.height>>(sourceLevel<31?sourceLevel:31);if(!th)th=1;
        valid=sourceOrigin.x<=tw && sourceSize.width<=tw-sourceOrigin.x &&
              sourceOrigin.y<=th && sourceSize.height<=th-sourceOrigin.y &&
              destinationOffset<=buf.length;
        cpy.buffer={buf->_backing.handle,0u,0u,(uint64_t)buf.length};
        cpy.texture=[tex bindingForIndex:0 stage:0];
        cpy.buffer_offset=(uint64_t)destinationOffset;
        cpy.bytes_per_row=(uint32_t)destinationBytesPerRow;
        cpy.bytes_per_image=(uint32_t)destinationBytesPerImage;
        cpy.texture_slice=(uint32_t)sourceSlice;cpy.texture_level=(uint32_t)sourceLevel;
        cpy.texture_x=(uint32_t)sourceOrigin.x;cpy.texture_y=(uint32_t)sourceOrigin.y;cpy.texture_z=(uint32_t)sourceOrigin.z;
        cpy.width=(uint32_t)sourceSize.width;cpy.height=(uint32_t)sourceSize.height;cpy.depth=(uint32_t)sourceSize.depth;
        if(valid)valid=sweet_metal_rt_blit_buffer_texture_eligible(&cpy);
    }
    @autoreleasepool {
        if(!valid || ![_commands appendOperation:@{@"blitCopyTextureToBuffer":@YES,@"blitBuffer":buf,@"blitTexture":tex,@"copyDesc":[NSData dataWithBytes:&cpy length:sizeof(cpy)]}])
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal texture-to-buffer blit range/owner/state"];
    }
}
- (void)generateMipmapsForTexture:(id<MTLTexture>)texture
{if(_ended || !record_metal_mipmaps(_commands,texture))[NSException raise:NSInvalidArgumentException format:@"Invalid Metal mipmap texture/state/owner"];
}
#endif
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=blit selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
@end
