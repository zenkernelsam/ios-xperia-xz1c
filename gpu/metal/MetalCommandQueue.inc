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
static BOOL record_metal_blit_copy_texture(SweetMTLCommandBuffer *,id<MTLTexture>,NSUInteger,NSUInteger,MTLOrigin,MTLSize,id<MTLTexture>,NSUInteger,NSUInteger,MTLOrigin);
static BOOL record_metal_blit_copy_buffer_to_texture(SweetMTLCommandBuffer *,id<MTLBuffer>,NSUInteger,NSUInteger,NSUInteger,MTLSize,id<MTLTexture>,NSUInteger,NSUInteger,MTLOrigin);
static BOOL record_metal_blit_copy_texture_to_buffer(SweetMTLCommandBuffer *,id<MTLTexture>,NSUInteger,NSUInteger,MTLOrigin,MTLSize,id<MTLBuffer>,NSUInteger,NSUInteger,NSUInteger);
static NSError *execute_metal_gallium_blit_copy_texture(NSDictionary *,id<MTLDevice>,uint32_t *);
static NSError *execute_metal_gallium_blit_buffer_texture(NSDictionary *,id<MTLDevice>,uint32_t *);
static int execute_metal_gallium_blit_fill_buffer(uint32_t,uint64_t,uint64_t,uint64_t,uint8_t,uint32_t *);
static BOOL record_metal_blit_synchronize(SweetMTLCommandBuffer *,id<MTLResource>,BOOL,NSUInteger,NSUInteger);
static NSError *execute_metal_gallium_blit_synchronize(NSDictionary *,id<MTLDevice>,uint32_t *);
static NSError *execute_metal_gallium_sync_barrier(id<MTLDevice>,uint32_t *);
static NSDictionary *new_metal_presentation(id,id<MTLDevice>,NSUInteger,double,NSDictionary *,NSError **);
static NSError *execute_metal_presentation(NSDictionary *,id<MTLDevice>,uint32_t);
#endif
@interface SweetMTLFence : NSObject <MTLFence> {
@public SweetMTLDevice *_owner;NSString *_label;NSLock *_lock;uint64_t _generation;uint32_t _lastStages;
}
- (instancetype)initWithOwner:(SweetMTLDevice *)owner;
- (uint64_t)updateAfterStages:(MTLRenderStages)stages;
- (uint64_t)sweetGeneration;
@end
@interface SweetMTLEvent : NSObject <MTLEvent> {
@public SweetMTLDevice *_owner;NSString *_label;NSCondition *_condition;uint64_t _signaledValue;
}
- (instancetype)initWithOwner:(SweetMTLDevice *)owner;
- (void)signalFromGPU:(uint64_t)value;
- (BOOL)waitFromGPU:(uint64_t)value timeoutMS:(uint64_t)timeoutMS;
@end
@interface SweetMTLSharedEventWaiter : NSObject {
@public dispatch_queue_t _queue;uint64_t _value;MTLSharedEventNotificationBlock _block;
}
- (instancetype)initWithQueue:(dispatch_queue_t)queue value:(uint64_t)value block:(MTLSharedEventNotificationBlock)block;
@end
@interface SweetMTLSharedEvent : SweetMTLEvent <MTLSharedEvent> {
@public NSMutableArray *_waiters;
}
@end
@interface SweetMTLCommandQueue : NSObject <MTLCommandQueue> {
@public SweetMTLDevice *_device;dispatch_queue_t _execution;NSString *_label;
    NSCondition *_capacity;NSLock *_reservation;NSLock *_spiLock;
    NSUInteger _maximumBuffers,_activeBuffers;
    dispatch_queue_t _completionQueue;dispatch_queue_t _submissionQueue;
    SweetMetal::QueueSPIState _spi;
}
- (instancetype)initWithDevice:(SweetMTLDevice *)device;
- (instancetype)initWithDevice:(SweetMTLDevice *)device maximumBuffers:(NSUInteger)maximum;
- (void)reserveBuffer;
- (void)retireBuffer;
@end
@interface SweetMTLCommandBuffer : NSObject <MTLCommandBuffer> {
@public NSCondition *_condition;SweetMTLCommandQueue *_queue;SweetMetal::QueueState _state;
    SweetMetal::CommandBufferSPIState _spi;NSMutableDictionary *_userDictionary;
    NSMutableArray *_operations,*_scheduledHandlers,*_completedHandlers,*_presentations;NSError *_error;NSString *_label;
    uint32_t _sequence;NSUInteger _GPUOperations;BOOL _reserved,_capacityReleased;
}
- (instancetype)initWithQueue:(SweetMTLCommandQueue *)queue;
- (BOOL)appendOperation:(NSDictionary *)operation;
- (BOOL)appendCommandBufferOperation:(NSDictionary *)operation;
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

@implementation SweetMTLFence
- (instancetype)initWithOwner:(SweetMTLDevice *)owner
{if(!(self=[super init]))return nil;if(!owner){[self release];return nil;}_owner=[owner retain];_lock=[NSLock new];return self;}
- (void)dealloc{[_lock release];[_label release];[_owner release];[super dealloc];}
- (id<MTLDevice>)device{return _owner;}
- (NSString *)label{[_lock lock];NSString *v=[[_label retain] autorelease];[_lock unlock];return v;}
- (void)setLabel:(NSString *)label{NSString *next=[label copy];[_lock lock];[_label release];_label=next;[_lock unlock];}
- (uint64_t)updateAfterStages:(MTLRenderStages)stages
{[_lock lock];_lastStages=(uint32_t)stages;++_generation;uint64_t g=_generation;[_lock unlock];return g;}
- (uint64_t)sweetGeneration{[_lock lock];uint64_t g=_generation;[_lock unlock];return g;}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=fence selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
@end

@implementation SweetMTLEvent
- (instancetype)initWithOwner:(SweetMTLDevice *)owner
{if(!(self=[super init]))return nil;if(!owner){[self release];return nil;}_owner=[owner retain];_condition=[NSCondition new];return self;}
- (void)dealloc{[_condition release];[_label release];[_owner release];[super dealloc];}
- (id<MTLDevice>)device{return _owner;}
- (NSString *)label{[_condition lock];NSString *v=[[_label retain] autorelease];[_condition unlock];return v;}
- (void)setLabel:(NSString *)label{NSString *next=[label copy];[_condition lock];[_label release];_label=next;[_condition unlock];}
- (void)signalFromGPU:(uint64_t)value
{[_condition lock];if(value>_signaledValue)_signaledValue=value;[_condition broadcast];[_condition unlock];}
- (BOOL)waitFromGPU:(uint64_t)value timeoutMS:(uint64_t)timeoutMS
{
    [_condition lock];
    if(_signaledValue<value && timeoutMS){
        NSDate *deadline=[NSDate dateWithTimeIntervalSinceNow:(double)timeoutMS/1000.0];
        while(_signaledValue<value){if(![_condition waitUntilDate:deadline])break;}
    }
    BOOL ok=_signaledValue>=value;
    [_condition unlock];
    return ok;
}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=event selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
@end

@implementation SweetMTLSharedEventWaiter
- (instancetype)initWithQueue:(dispatch_queue_t)queue value:(uint64_t)value block:(MTLSharedEventNotificationBlock)block
{
    if(!(self=[super init]))return nil;
    if(queue)dispatch_retain(queue);
    _queue=queue;_value=value;_block=[block copy];
    return self;
}
- (void)dealloc{if(_queue)dispatch_release(_queue);[_block release];[super dealloc];}
@end

@implementation SweetMTLSharedEvent
- (instancetype)initWithOwner:(SweetMTLDevice *)owner
{if(!(self=[super initWithOwner:owner]))return nil;_waiters=[NSMutableArray new];return self;}
- (void)dealloc{[_waiters release];[super dealloc];}
- (id<MTLDevice>)device{return nil;}
- (void)dispatchReadyWaitersLocked:(NSMutableArray *)ready value:(uint64_t)current
{
    NSUInteger i=0;
    while(i<_waiters.count){
        SweetMTLSharedEventWaiter *w=_waiters[i];
        if(current>=w->_value){[ready addObject:w];[_waiters removeObjectAtIndex:i];}else{++i;}
    }
}
- (void)fireWaiters:(NSArray *)ready value:(uint64_t)current
{
    for(SweetMTLSharedEventWaiter *w in ready){
        dispatch_queue_t q=w->_queue?:dispatch_get_global_queue(QOS_CLASS_DEFAULT,0);
        MTLSharedEventNotificationBlock cb=w->_block;
        if(cb)dispatch_async(q,^{cb(self,current);});
    }
}
- (uint64_t)signaledValue{[_condition lock];uint64_t v=_signaledValue;[_condition unlock];return v;}
- (void)setSignaledValue:(uint64_t)value
{
    @autoreleasepool{
        NSMutableArray *ready=[NSMutableArray array];
        [_condition lock];_signaledValue=value;[self dispatchReadyWaitersLocked:ready value:value];[_condition broadcast];[_condition unlock];
        [self fireWaiters:ready value:value];
    }
}
- (void)signalFromGPU:(uint64_t)value
{
    @autoreleasepool{
        NSMutableArray *ready=[NSMutableArray array];
        [_condition lock];if(value>_signaledValue)_signaledValue=value;uint64_t cur=_signaledValue;
        [self dispatchReadyWaitersLocked:ready value:cur];[_condition broadcast];[_condition unlock];
        [self fireWaiters:ready value:cur];
    }
}
- (void)notifyListener:(MTLSharedEventListener *)listener atValue:(uint64_t)value block:(MTLSharedEventNotificationBlock)block
{
    if(!listener || !block)return;
    dispatch_queue_t q=listener.dispatchQueue?:dispatch_get_global_queue(QOS_CLASS_DEFAULT,0);
    BOOL immediate=NO;uint64_t cur=0;
    [_condition lock];
    if(_signaledValue>=value){immediate=YES;cur=_signaledValue;}
    else{
        SweetMTLSharedEventWaiter *w=[[SweetMTLSharedEventWaiter alloc] initWithQueue:q value:value block:block];
        [_waiters addObject:w];[w release];
    }
    [_condition unlock];
    if(immediate){MTLSharedEventNotificationBlock cb=[block copy];dispatch_async(q,^{cb(self,cur);[cb release];});}
}
- (BOOL)waitUntilSignaledValue:(uint64_t)value timeoutMS:(uint64_t)milliseconds
{return [self waitFromGPU:value timeoutMS:milliseconds];}
- (MTLSharedEventHandle *)newSharedEventHandle{return nil;}
@end

@implementation SweetMTLCommandQueue
- (instancetype)initWithDevice:(SweetMTLDevice *)device
{return [self initWithDevice:device maximumBuffers:64];}
- (instancetype)initWithDevice:(SweetMTLDevice *)device maximumBuffers:(NSUInteger)maximum
{
    if(!(self=[super init]))return nil;if(!maximum || maximum>4096){[self release];return nil;}
    _maximumBuffers=maximum;_device=[device retain];_capacity=[NSCondition new];_reservation=[NSLock new];_spiLock=[NSLock new];
    _completionQueue=NULL;_submissionQueue=NULL;
    _execution=dispatch_queue_create("lilac.metal.commands",DISPATCH_QUEUE_SERIAL);if(!_execution){[self release];return nil;}return self;
}
- (void)dealloc{if(_completionQueue)dispatch_release(_completionQueue);if(_submissionQueue)dispatch_release(_submissionQueue);if(_execution)dispatch_release(_execution);[_label release];[_spiLock release];[_capacity release];[_reservation release];[_device release];[super dealloc];}
- (void)reserveBuffer{[_capacity lock];while(_activeBuffers>=_maximumBuffers)[_capacity wait];++_activeBuffers;[_capacity unlock];}
- (void)retireBuffer{[_capacity lock];if(_activeBuffers)--_activeBuffers;[_capacity signal];[_capacity unlock];}
- (id<MTLDevice>)device{return _device;}
- (NSString *)label{[_spiLock lock];NSString *v=[[_label retain] autorelease];[_spiLock unlock];return v;}
- (void)setLabel:(NSString *)label{NSString *value=[label copy];[_spiLock lock];[_label release];_label=value;[_spiLock unlock];}
- (id<MTLCommandBuffer>)commandBuffer{return [[[SweetMTLCommandBuffer alloc] initWithQueue:self] autorelease];}
- (id<MTLCommandBuffer>)commandBufferWithUnretainedReferences
{
    // Strong backing references are permitted even when callers offer the
    // unretained optimization. Report the actual lifetime policy.
    return [self commandBuffer];
}
- (id<MTLCommandBuffer>)commandBufferWithDescriptor:(MTLCommandBufferDescriptor *)descriptor{(void)descriptor;return [self commandBuffer];}
- (void)insertDebugCaptureBoundary{}
- (void)finish{}
- (BOOL)setGPUPriority:(NSUInteger)priority{return [self setGPUPriority:priority offset:0];}
- (BOOL)setGPUPriority:(NSUInteger)priority offset:(unsigned short)offset
{[_spiLock lock];bool ok=_spi.setGPUPriority((uint64_t)priority,(uint16_t)offset);[_spiLock unlock];return ok?YES:NO;}
- (NSUInteger)getGPUPriority{[_spiLock lock];NSUInteger v=(NSUInteger)_spi.gpuPriority;[_spiLock unlock];return v;}
- (BOOL)setBackgroundGPUPriority:(NSUInteger)priority{return [self setBackgroundGPUPriority:priority offset:0];}
- (BOOL)setBackgroundGPUPriority:(NSUInteger)priority offset:(unsigned short)offset
{[_spiLock lock];bool ok=_spi.setBackgroundGPUPriority((uint64_t)priority,(uint16_t)offset);[_spiLock unlock];return ok?YES:NO;}
- (NSUInteger)getBackgroundGPUPriority{[_spiLock lock];NSUInteger v=(NSUInteger)_spi.backgroundGPUPriority;[_spiLock unlock];return v;}
- (void)setCompletionQueue:(dispatch_queue_t)queue
{
    if(queue)dispatch_retain(queue);
    [_spiLock lock];dispatch_queue_t prev=_completionQueue;_completionQueue=queue;[_spiLock unlock];
    if(prev)dispatch_release(prev);
}
- (dispatch_queue_t)completionQueue{[_spiLock lock];dispatch_queue_t q=_completionQueue;[_spiLock unlock];return q;}
- (void)setSubmissionQueue:(dispatch_queue_t)queue
{
    if(queue)dispatch_retain(queue);
    [_spiLock lock];dispatch_queue_t prev=_submissionQueue;_submissionQueue=queue;[_spiLock unlock];
    if(prev)dispatch_release(prev);
}
- (dispatch_queue_t)commitQueue{[_spiLock lock];dispatch_queue_t q=_submissionQueue?:_execution;[_spiLock unlock];return q;}
- (BOOL)commitSynchronously{[_spiLock lock];bool v=_spi.commitSynchronously;[_spiLock unlock];return v?YES:NO;}
- (BOOL)isProfilingEnabled{[_spiLock lock];bool v=_spi.profilingEnabled;[_spiLock unlock];return v?YES:NO;}
- (void)setProfilingEnabled:(BOOL)enabled{[_spiLock lock];_spi.profilingEnabled=enabled?true:false;[_spiLock unlock];}
- (BOOL)isStatEnabled{[_spiLock lock];bool v=_spi.statEnabled;[_spiLock unlock];return v?YES:NO;}
- (void)setStatEnabled:(BOOL)enabled{[_spiLock lock];_spi.statEnabled=enabled?true:false;[_spiLock unlock];}
- (NSUInteger)getStatOptions{[_spiLock lock];NSUInteger v=(NSUInteger)_spi.statOptions;[_spiLock unlock];return v;}
- (NSUInteger)statOptions{return [self getStatOptions];}
- (void)setStatOptions:(NSUInteger)options{[_spiLock lock];_spi.statOptions=(uint64_t)options;[_spiLock unlock];}
- (NSUInteger)getStatLocations{[_spiLock lock];NSUInteger v=(NSUInteger)_spi.statLocations;[_spiLock unlock];return v;}
- (NSUInteger)statLocations{return [self getStatLocations];}
- (void)setStatLocations:(NSUInteger)locations{[_spiLock lock];_spi.statLocations=(uint64_t)locations;[_spiLock unlock];}
- (BOOL)skipRender{[_spiLock lock];bool v=_spi.skipRender;[_spiLock unlock];return v?YES:NO;}
- (void)setSkipRender:(BOOL)skip{[_spiLock lock];_spi.skipRender=skip?true:false;[_spiLock unlock];}
- (BOOL)executionEnabled{[_spiLock lock];bool v=_spi.executionEnabled;[_spiLock unlock];return v?YES:NO;}
- (void)setExecutionEnabled:(BOOL)enabled{[_spiLock lock];_spi.executionEnabled=enabled?true:false;[_spiLock unlock];}
- (int)backgroundTrackingPID{[_spiLock lock];int v=(int)_spi.backgroundTrackingPID;[_spiLock unlock];return v;}
- (void)setBackgroundTrackingPID:(int)pid{[_spiLock lock];_spi.setBackgroundTrackingPID((int32_t)pid);[_spiLock unlock];}
- (NSUInteger)qosLevel{[_spiLock lock];NSUInteger v=(NSUInteger)_spi.qosLevel;[_spiLock unlock];return v;}
- (NSUInteger)maxCommandBufferCount{return _maximumBuffers;}
- (BOOL)isOpenGLQueue{return NO;}
- (BOOL)disableCrossQueueHazardTracking{return NO;}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=command_queue selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
@end

@implementation SweetMTLCommandBuffer
- (instancetype)initWithQueue:(SweetMTLCommandQueue *)queue
{
    if(!(self=[super init]))return nil;_queue=[queue retain];[_queue reserveBuffer];_condition=[NSCondition new];
    _spi.profilingEnabled=[queue isProfilingEnabled]?true:false;_spi.statEnabled=[queue isStatEnabled]?true:false;
    _operations=[NSMutableArray new];_scheduledHandlers=[NSMutableArray new];_completedHandlers=[NSMutableArray new];_presentations=[NSMutableArray new];return self;
}
- (void)dealloc{if(!_capacityReleased)[_queue retireBuffer];[_userDictionary release];[_condition release];[_queue release];[_operations release];[_scheduledHandlers release];[_completedHandlers release];[_presentations release];[_error release];[_label release];[super dealloc];}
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
- (id<MTLBlitCommandEncoder>)blitCommandEncoderWithDescriptor:(MTLBlitPassDescriptor *)descriptor{(void)descriptor;return [self blitCommandEncoder];}
#if !defined(SWEET_METAL_NO_COMPUTE)
- (id<MTLComputeCommandEncoder>)computeCommandEncoder
{
    [_condition lock];bool allowed=_state.beginEncoder();[_condition unlock];
    if(!allowed)return nil;auto encoder=create_compute_encoder(self);
    if(!encoder)[self finishEncoder];return encoder;
}
- (id<MTLComputeCommandEncoder>)computeCommandEncoderWithDispatchType:(MTLDispatchType)dispatchType{(void)dispatchType;return [self computeCommandEncoder];}
- (id<MTLComputeCommandEncoder>)computeCommandEncoderWithDescriptor:(MTLComputePassDescriptor *)descriptor{(void)descriptor;return [self computeCommandEncoder];}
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
- (BOOL)appendCommandBufferOperation:(NSDictionary *)operation
{
    [_condition lock];bool allowed=_state.status==SweetMetal::QueueStatus::Created && !_state.encoderOpen && !_state.invalid;
    if(allowed && _operations.count<4096)[_operations addObject:operation];
    else{_state.invalid=true;allowed=false;}
    [_condition unlock];return allowed;
}
- (void)encodeSignalEvent:(id<MTLEvent>)event value:(uint64_t)value
{
    bool isShared=[event isKindOfClass:[SweetMTLSharedEvent class]];
    bool valid=[event isKindOfClass:[SweetMTLEvent class]] && (isShared || event.device==self.device);
    @autoreleasepool{
        if(!valid || ![self appendCommandBufferOperation:@{@"eventSignal":@YES,@"event":event,@"value":@(value)}])
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal encodeSignalEvent state/owner"];
    }
}
- (void)encodeWaitForEvent:(id<MTLEvent>)event value:(uint64_t)value
{
    bool isShared=[event isKindOfClass:[SweetMTLSharedEvent class]];
    bool valid=[event isKindOfClass:[SweetMTLEvent class]] && (isShared || event.device==self.device);
    @autoreleasepool{
        if(!valid || ![self appendCommandBufferOperation:@{@"eventWait":@YES,@"event":event,@"value":@(value)}])
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal encodeWaitForEvent state/owner"];
    }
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
            uint32_t sequence=0;failure=execute_metal_gallium_blit_copy_texture(operation,self.device,&sequence);
            if(failure)break;
            [_condition lock];_sequence=sequence;++_GPUOperations;[_condition unlock];continue;}
        if(operation[@"blitCopyBufferToTexture"] || operation[@"blitCopyTextureToBuffer"]){
            uint32_t sequence=0;failure=execute_metal_gallium_blit_buffer_texture(operation,self.device,&sequence);
            if(failure)break;
            [_condition lock];_sequence=sequence;++_GPUOperations;[_condition unlock];continue;}
        if(operation[@"blitSynchronize"]){
            uint32_t sequence=0;failure=execute_metal_gallium_blit_synchronize(operation,self.device,&sequence);
            if(failure)break;
            [_condition lock];if(sequence){_sequence=sequence;++_GPUOperations;}[_condition unlock];continue;}
#endif
        if(operation[@"fenceUpdate"] || operation[@"fenceWait"]){
            SweetMTLFence *fence=operation[@"fence"];
            if(![fence isKindOfClass:[SweetMTLFence class]] || fence.device!=self.device){failure=metal_queue_error(@"Fence has another owner");break;}
            if(operation[@"fenceUpdate"])[fence updateAfterStages:(MTLRenderStages)[operation[@"stages"] unsignedIntValue]];
#if !defined(SWEET_METAL_NO_COMPUTE)
            uint32_t sequence=0;failure=execute_metal_gallium_sync_barrier(self.device,&sequence);
            if(failure)break;
            [_condition lock];if(sequence){_sequence=sequence;++_GPUOperations;}[_condition unlock];
#endif
            continue;}
        if(operation[@"eventSignal"] || operation[@"eventWait"]){
            SweetMTLEvent *ev=operation[@"event"];uint64_t val=[operation[@"value"] unsignedLongLongValue];
            bool isShared=[ev isKindOfClass:[SweetMTLSharedEvent class]];
            if(![ev isKindOfClass:[SweetMTLEvent class]] || (!isShared && ev.device!=self.device)){failure=metal_queue_error(@"Event has another owner");break;}
            if(operation[@"eventWait"])(void)[ev waitFromGPU:val timeoutMS:2000];
#if !defined(SWEET_METAL_NO_COMPUTE)
            uint32_t sequence=0;failure=execute_metal_gallium_sync_barrier(self.device,&sequence);
            if(failure)break;
            [_condition lock];if(sequence){_sequence=sequence;++_GPUOperations;}[_condition unlock];
#endif
            if(operation[@"eventSignal"])[ev signalFromGPU:val];
            continue;}
        SweetMTLBuffer *dst=operation[@"destination"],*src=operation[@"source"];
        NSUInteger bytes=[operation[@"bytes"] unsignedLongLongValue],destination=[operation[@"destinationOffset"] unsignedLongLongValue];
        NSUInteger source=[operation[@"sourceOffset"] unsignedLongLongValue],fill=[operation[@"fill"] unsignedIntValue];
        if(![dst isKindOfClass:[SweetMTLBuffer class]] || dst.device!=self.device ||
            (src && (![src isKindOfClass:[SweetMTLBuffer class]] || src.device!=self.device))){failure=metal_queue_error(@"Blit resources have another owner");break;}
        uint32_t sequence=0;int result=-1;
#if !defined(SWEET_METAL_NO_COMPUTE)
        if(!src)result=execute_metal_gallium_blit_fill_buffer(dst->_backing.handle,(uint64_t)dst.length,(uint64_t)destination,(uint64_t)bytes,(uint8_t)fill,&sequence);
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
- (void)setResourceGroups:(id)groups
{
    uint64_t count=[groups isKindOfClass:[NSArray class]]?(uint64_t)[(NSArray *)groups count]:(groups?1u:0u);
    [_condition lock];_spi.setResourceGroupCount(count);[_condition unlock];
}
- (void)setResourceGroups:(const id *)groups count:(NSUInteger)count
{(void)groups;[_condition lock];_spi.setResourceGroupCount((uint64_t)count);[_condition unlock];}
- (void)dropResourceGroups:(const id *)groups count:(NSUInteger)count
{(void)groups;[_condition lock];_spi.dropResourceGroups((uint64_t)count);[_condition unlock];}
- (NSUInteger)getListIndex{[_condition lock];NSUInteger v=(NSUInteger)_spi.listIndex;[_condition unlock];return v;}
- (void)setListIndex:(NSUInteger)index{[_condition lock];_spi.setListIndex((uint64_t)index);[_condition unlock];}
- (NSUInteger)protectionOptions{[_condition lock];NSUInteger v=(NSUInteger)_spi.protectionOptions;[_condition unlock];return v;}
- (void)setProtectionOptions:(NSUInteger)options{[_condition lock];_spi.setProtectionOptions((uint64_t)options);[_condition unlock];}
- (BOOL)isProfilingEnabled{[_condition lock];bool v=_spi.profilingEnabled;[_condition unlock];return v?YES:NO;}
- (void)setProfilingEnabled:(BOOL)enabled{[_condition lock];_spi.profilingEnabled=enabled?true:false;[_condition unlock];}
- (BOOL)isStatEnabled{[_condition lock];bool v=_spi.statEnabled;[_condition unlock];return v?YES:NO;}
- (void)setStatEnabled:(BOOL)enabled{[_condition lock];_spi.statEnabled=enabled?true:false;[_condition unlock];}
- (NSMutableDictionary *)userDictionary
{[_condition lock];if(!_userDictionary)_userDictionary=[NSMutableDictionary new];NSMutableDictionary *v=[[_userDictionary retain] autorelease];[_condition unlock];return v;}
- (CFTimeInterval)kernelStartTime{return 0.0;}
- (CFTimeInterval)kernelEndTime{return 0.0;}
- (CFTimeInterval)GPUStartTime{return 0.0;}
- (CFTimeInterval)GPUEndTime{return 0.0;}
- (void)pushDebugGroup:(NSString *)string{(void)string;}
- (void)popDebugGroup{}
- (void)insertDebugSignpost:(NSString *)string{(void)string;}
- (void)commitAndHold{[self commit];}
- (BOOL)commitAndWaitUntilSubmitted{[self commit];return YES;}
- (void)commitAndWaitUntilCompleted{[self commit];[self waitUntilCompleted];}
- (void)addPurgedResource:(id<MTLResource>)resource{(void)resource;}
- (void)addPurgedHeap:(id<MTLHeap>)heap{(void)heap;}
- (MTLCommandBufferErrorOption)errorOptions{return MTLCommandBufferErrorOptionNone;}
- (id<MTLLogContainer>)logs{return nil;}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=command_buffer selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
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
    if(_ended || !record_metal_blit_copy_texture(_commands,sourceTexture,sourceSlice,sourceLevel,sourceOrigin,sourceSize,destinationTexture,destinationSlice,destinationLevel,destinationOrigin))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal texture blit copy range/owner/state"];
}
- (void)copyFromBuffer:(id<MTLBuffer>)sourceBuffer sourceOffset:(NSUInteger)sourceOffset sourceBytesPerRow:(NSUInteger)sourceBytesPerRow sourceBytesPerImage:(NSUInteger)sourceBytesPerImage sourceSize:(MTLSize)sourceSize toTexture:(id<MTLTexture>)destinationTexture destinationSlice:(NSUInteger)destinationSlice destinationLevel:(NSUInteger)destinationLevel destinationOrigin:(MTLOrigin)destinationOrigin
{
    if(_ended || !record_metal_blit_copy_buffer_to_texture(_commands,sourceBuffer,sourceOffset,sourceBytesPerRow,sourceBytesPerImage,sourceSize,destinationTexture,destinationSlice,destinationLevel,destinationOrigin))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal buffer-to-texture blit range/owner/state"];
}
- (void)copyFromTexture:(id<MTLTexture>)sourceTexture sourceSlice:(NSUInteger)sourceSlice sourceLevel:(NSUInteger)sourceLevel sourceOrigin:(MTLOrigin)sourceOrigin sourceSize:(MTLSize)sourceSize toBuffer:(id<MTLBuffer>)destinationBuffer destinationOffset:(NSUInteger)destinationOffset destinationBytesPerRow:(NSUInteger)destinationBytesPerRow destinationBytesPerImage:(NSUInteger)destinationBytesPerImage
{
    if(_ended || !record_metal_blit_copy_texture_to_buffer(_commands,sourceTexture,sourceSlice,sourceLevel,sourceOrigin,sourceSize,destinationBuffer,destinationOffset,destinationBytesPerRow,destinationBytesPerImage))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal texture-to-buffer blit range/owner/state"];
}
- (void)copyFromBuffer:(id<MTLBuffer>)sourceBuffer sourceOffset:(NSUInteger)sourceOffset sourceBytesPerRow:(NSUInteger)sourceBytesPerRow sourceBytesPerImage:(NSUInteger)sourceBytesPerImage sourceSize:(MTLSize)sourceSize toTexture:(id<MTLTexture>)destinationTexture destinationSlice:(NSUInteger)destinationSlice destinationLevel:(NSUInteger)destinationLevel destinationOrigin:(MTLOrigin)destinationOrigin options:(MTLBlitOption)options
{
    if(!sweet_metal_blit_options_supported((uint64_t)options))
        [NSException raise:NSInvalidArgumentException format:@"Unsupported Metal buffer-to-texture blit options"];
    [self copyFromBuffer:sourceBuffer sourceOffset:sourceOffset sourceBytesPerRow:sourceBytesPerRow sourceBytesPerImage:sourceBytesPerImage sourceSize:sourceSize toTexture:destinationTexture destinationSlice:destinationSlice destinationLevel:destinationLevel destinationOrigin:destinationOrigin];
}
- (void)copyFromTexture:(id<MTLTexture>)sourceTexture sourceSlice:(NSUInteger)sourceSlice sourceLevel:(NSUInteger)sourceLevel sourceOrigin:(MTLOrigin)sourceOrigin sourceSize:(MTLSize)sourceSize toBuffer:(id<MTLBuffer>)destinationBuffer destinationOffset:(NSUInteger)destinationOffset destinationBytesPerRow:(NSUInteger)destinationBytesPerRow destinationBytesPerImage:(NSUInteger)destinationBytesPerImage options:(MTLBlitOption)options
{
    if(!sweet_metal_blit_options_supported((uint64_t)options))
        [NSException raise:NSInvalidArgumentException format:@"Unsupported Metal texture-to-buffer blit options"];
    [self copyFromTexture:sourceTexture sourceSlice:sourceSlice sourceLevel:sourceLevel sourceOrigin:sourceOrigin sourceSize:sourceSize toBuffer:destinationBuffer destinationOffset:destinationOffset destinationBytesPerRow:destinationBytesPerRow destinationBytesPerImage:destinationBytesPerImage];
}
- (void)copyFromTexture:(id<MTLTexture>)sourceTexture sourceSlice:(NSUInteger)sourceSlice sourceLevel:(NSUInteger)sourceLevel toTexture:(id<MTLTexture>)destinationTexture destinationSlice:(NSUInteger)destinationSlice destinationLevel:(NSUInteger)destinationLevel sliceCount:(NSUInteger)sliceCount levelCount:(NSUInteger)levelCount
{
    if(_ended || !sourceTexture || !destinationTexture || !sliceCount || !levelCount)
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal full texture blit slice/level count"];
    for(NSUInteger s=0;s<sliceCount;++s){
        for(NSUInteger l=0;l<levelCount;++l){
            uint32_t w=0,h=0,d=0;
            if(!sweet_metal_blit_full_texture_dims(sourceTexture.width,sourceTexture.height,sourceTexture.depth,destinationTexture.width,destinationTexture.height,destinationTexture.depth,(uint32_t)(sourceLevel+l),(uint32_t)(destinationLevel+l),&w,&h,&d))
                [NSException raise:NSInvalidArgumentException format:@"Invalid Metal full texture blit mip dimensions"];
            [self copyFromTexture:sourceTexture sourceSlice:sourceSlice+s sourceLevel:sourceLevel+l sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(w,h,d) toTexture:destinationTexture destinationSlice:destinationSlice+s destinationLevel:destinationLevel+l destinationOrigin:MTLOriginMake(0,0,0)];
        }
    }
}
- (void)copyFromTexture:(id<MTLTexture>)sourceTexture toTexture:(id<MTLTexture>)destinationTexture
{
    if(_ended || !sourceTexture || !destinationTexture)
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal copyFromTexture:toTexture: operands"];
    NSUInteger slices=sourceTexture.arrayLength<destinationTexture.arrayLength?sourceTexture.arrayLength:destinationTexture.arrayLength;
    if(!slices)slices=1;
    NSUInteger levels=sourceTexture.mipmapLevelCount<destinationTexture.mipmapLevelCount?sourceTexture.mipmapLevelCount:destinationTexture.mipmapLevelCount;
    if(!levels)levels=1;
    [self copyFromTexture:sourceTexture sourceSlice:0 sourceLevel:0 toTexture:destinationTexture destinationSlice:0 destinationLevel:0 sliceCount:slices levelCount:levels];
}
- (void)generateMipmapsForTexture:(id<MTLTexture>)texture
{if(_ended || !record_metal_mipmaps(_commands,texture))[NSException raise:NSInvalidArgumentException format:@"Invalid Metal mipmap texture/state/owner"];
}
#endif
- (void)optimizeContentsForGPUAccess:(id<MTLTexture>)texture{(void)texture;}
- (void)optimizeContentsForGPUAccess:(id<MTLTexture>)texture slice:(NSUInteger)slice level:(NSUInteger)level{(void)texture;(void)slice;(void)level;}
- (void)optimizeContentsForCPUAccess:(id<MTLTexture>)texture{(void)texture;}
- (void)optimizeContentsForCPUAccess:(id<MTLTexture>)texture slice:(NSUInteger)slice level:(NSUInteger)level{(void)texture;(void)slice;(void)level;}
- (void)pushDebugGroup:(NSString *)string{(void)string;}
- (void)popDebugGroup{}
- (void)insertDebugSignpost:(NSString *)string{(void)string;}
- (void)synchronizeResource:(id<MTLResource>)resource
{
    if(_ended)[NSException raise:NSInternalInconsistencyException format:@"Metal blit encoder already ended"];
    if(!resource)return;
#if !defined(SWEET_METAL_NO_COMPUTE)
    if(!record_metal_blit_synchronize(_commands,resource,NO,0,0))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal synchronizeResource owner/state"];
#else
    if(resource.device!=self.device)
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal synchronizeResource owner"];
#endif
}
- (void)synchronizeTexture:(id<MTLTexture>)texture slice:(NSUInteger)slice level:(NSUInteger)level
{
    if(_ended)[NSException raise:NSInternalInconsistencyException format:@"Metal blit encoder already ended"];
    if(!texture)return;
#if !defined(SWEET_METAL_NO_COMPUTE)
    if(!record_metal_blit_synchronize(_commands,texture,YES,slice,level))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal synchronizeTexture owner/slice/level"];
#else
    if(texture.device!=self.device)
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal synchronizeTexture owner"];
#endif
}
- (void)updateFence:(id<MTLFence>)fence
{
    @autoreleasepool{
        if(_ended || ![fence isKindOfClass:[SweetMTLFence class]] || fence.device!=self.device ||
            ![_commands appendOperation:@{@"fenceUpdate":@YES,@"fence":fence,@"stages":@0}])
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal blit updateFence state/owner"];
    }
}
- (void)waitForFence:(id<MTLFence>)fence
{
    @autoreleasepool{
        if(_ended || ![fence isKindOfClass:[SweetMTLFence class]] || fence.device!=self.device ||
            ![_commands appendOperation:@{@"fenceWait":@YES,@"fence":fence,@"stages":@0}])
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal blit waitForFence state/owner"];
    }
}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=blit selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
@end
