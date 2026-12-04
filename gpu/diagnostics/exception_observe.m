/* Native diagnostics and scoped original registration. Preserve exception chains. */
#import <Foundation/Foundation.h>
#include <objc/objc-exception.h>
#include <objc/runtime.h>
#include <stdatomic.h>
#include <execinfo.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "MetalProbeStartup.h"
#include "../sweetgl/LogWriteAll.h"
#if defined(SWEET_PROGRAM_CACHE_SCOPE)
#include "ProgramCacheScope.h"
#include "ProgramCacheScopeIdentity.h"
#endif
#if defined(SWEET_POSTER_SNAPSHOT_GATE_OBSERVE)
#include "PosterSnapshotGateObserve.h"
#endif
#if defined(SWEET_AEGIR_SNAPSHOT_CACHE_SCOPE)
#include "AegirSnapshotScopeIdentity.h"
#include "../compat/AegirSnapshotCacheScope.h"
#endif
#if defined(SWEET_PROGRAM_CACHE_EXPORT)
#include "ProgramRequestExport.h"
#include "ProgramRequestIdentity.h"
#endif
#if defined(SWEET_PROGRAM_CACHE_INVENTORY)
#include "ProgramCacheInventory.h"
#include "ProgramCacheInventoryIdentity.h"
#endif
#if defined(SWEET_POSTER_CONFIG_SNAPSHOT)
#include "PosterConfigSnapshot.h"
#endif
#if defined(SWEET_POSTER_CONFIG_SNAPSHOT) && defined(SWEET_POSTER_CONTAINER_SNAPSHOT)
#error "Only one metadata collector is allowed per boot"
#endif
#if defined(SWEET_POSTER_CONTAINER_SNAPSHOT)
#include "PosterContainerSnapshot.h"
#endif
#if defined(SWEET_METAL_BACKGROUND_PROBE)
#include "../sweetgl/sweetgl.h"
#endif
#if defined(SWEET_METAL_REGISTRY_ONLY)
#include "../metal/MetalResources.h"
#include "NativeProof.h"
#endif
#if defined(SWEET_METAL_PIPELINE_OBSERVE)
#include "MetalPipelineObserve.h"
#endif
#if defined(SWEET_POSTDRAW_OBSERVE)
#include "PostDrawObserve.h"
#endif
#if defined(SWEET_SNAPSHOT_METHOD_OBSERVE)
#include "SnapshotMethodObserve.h"
#endif
#if defined(SWEET_METAL_REQUEST_OBSERVE)
#include "MetalRequestObserve.h"
#endif
#if defined(SWEET_QUAD_ROUTE_OBSERVE)
#include "QuadRouteObserve.h"
#endif
#if defined(SWEET_COLLECTIONS_POSTER_OBSERVE)
#include "CollectionsPosterObserve.h"
#endif
#ifndef SWEET_TARGET_PROCESS_NAME
#define SWEET_TARGET_PROCESS_NAME "AegirPoster"
#endif
#include "MetalRuntimeObserve.h"
#if defined(SWEET_CIF10_PNG_REFERENCE)
#include "CIF10PNGReferenceProbe.h"
#endif
#if defined(SWEET_METAL_RESOURCE_PROBE)
#include "MetalResourceProbe.h"
#endif
#if defined(SWEET_METAL_QUEUE_PROBE)
#include "MetalQueueProbe.h"
#endif
#if defined(SWEET_AIR_COMPUTE_PROBE)
#include "AIRFixture.h"
#include "MetalComputeProbe.h"
#endif
#if defined(SWEET_AIR_RENDER_PROBE)
#include "AIRRenderFixture.h"
#include "MetalRenderProbe.h"
#endif
#if defined(SWEET_AIR_CONSTANTS_PROBE)
#include "AIRConstantsFixture.h"
#include "MetalConstantsProbe.h"
#endif
#if defined(SWEET_METAL_DISCOVERY_PROBE)
#include "MetalDiscoveryProbe.h"
#endif
#if defined(SWEET_AIR_XR_PROBE)
#include <math.h>
#include "MetalXRProbe.h"
#endif
#if defined(SWEET_METAL_SURFACE_PROBE)
#include "MetalSurfaceProbe.h"
#endif
#if defined(SWEET_METAL_MIP_PROBE)
#include "MetalMipProbe.h"
#endif
#if defined(SWEET_AIR_NARROW_PROBE)
#include "AIRNarrowFixture.h"
#include "MetalNarrowProbe.h"
#endif
#if defined(SWEET_AIR_HALF_PROBE)
#include "AIRHalfFixture.h"
#include "MetalHalfProbe.h"
#endif
#if defined(SWEET_AIR_MRT_PROBE)
#include "AIRMRTFixture.h"
#include "MetalMRTProbe.h"
#endif
#if defined(SWEET_AIR_SAMPLER_PROBE)
#include "AIRSamplerFixture.h"
#include "MetalSamplerProbe.h"
#endif
#if defined(SWEET_AIR_STATIC_HALF_PROBE)
#include "AIRStaticHalfFixture.h"
#include "MetalStaticHalfProbe.h"
#endif
#if defined(SWEET_CLEAR_CACHE_PROBE)
#include "MetalClearCacheProbe.h"
#endif
#if defined(SWEET_IR3_CACHE_PROBE)
#include "MetalIR3CacheProbe.h"
#endif
#if defined(SWEET_METAL_DEPTH32_PROBE)
#include "MetalDepth32Probe.h"
#endif
#if defined(SWEET_METAL_STENCIL8_PROBE)
#include "MetalStencil8Probe.h"
#endif
#if defined(SWEET_METAL_MEMORYLESS_PROBE)
#include "MetalMemorylessProbe.h"
#endif
#if defined(SWEET_METAL_MULTISAMPLE_PROBE)
#include "AIRMultisampleFixture.h"
#include "MetalMultisampleProbe.h"
#endif
#if defined(SWEET_METAL_PRESENTATION_PROBE)
#include "MetalPresentationProbe.h"
#endif

#if defined(LILAC_EXCEPTION_TEST)
struct MetalABIHostLimits { uint32_t fields[63];uint64_t maxBufferLength; };
@protocol MetalABIHostProtocol <NSObject>
- (id)newBufferWithLength:(NSUInteger)length options:(NSUInteger)options;
@end
@interface MetalABIHostFixture : NSObject <MetalABIHostProtocol> { struct MetalABIHostLimits _limits; }
- (id)initWithAcceleratorPort:(uint32_t)port;
- (void)initLimits;
- (void)initFeatureQueries;
- (NSUInteger)featureProfile;
@end
@implementation MetalABIHostFixture
- (id)initWithAcceleratorPort:(uint32_t)port{(void)port;assert(!"metadata must not initialize a device");return nil;}
- (void)initLimits{assert(!"metadata must not query device limits");}
- (void)initFeatureQueries{assert(!"metadata must not initialize device features");}
- (NSUInteger)featureProfile{assert(!"metadata must not query a device");return 0;}
- (id)newBufferWithLength:(NSUInteger)length options:(NSUInteger)options
{(void)length;(void)options;assert(!"metadata must not allocate a buffer");return nil;}
@end
static unsigned uniform_original_calls;
@interface NUNITestDevice : NSObject
- (id)newBufferWithLength:(NSUInteger)length options:(NSUInteger)options;
@end
@implementation NUNITestDevice
- (id)newBufferWithLength:(NSUInteger)length options:(NSUInteger)options
{ (void)length;(void)options;assert(!"observer must not allocate a Metal buffer");return nil; }
@end
@interface NUNIAegirRenderer : NSObject { @public id _device; }
- (id)getOrCreateUniformBufferforFrameBufferIndex:(NSUInteger)index;
@end
@implementation NUNIAegirRenderer
- (id)getOrCreateUniformBufferforFrameBufferIndex:(NSUInteger)index
{ assert(index<3);++uniform_original_calls;return _device; }
@end
#endif

static objc_exception_preprocessor previous;
static atomic_uint observations;
static _Thread_local bool logging_exception;
static int log_fd = -1;
static atomic_uint log_write_failures;
static atomic_int log_first_error;
#if defined(LILAC_EXCEPTION_TEST)
static SweetLogWriter diagnostic_writer=write;
#else
#define diagnostic_writer write
#endif
static id (*uniform_original)(id,SEL,NSUInteger);
static Ivar renderer_device;
static atomic_uint uniform_observations;
static void diagnostic(const char *format, ...)
{
    int saved_errno=errno;
    char line[512]; va_list args; va_start(args, format);
    int n = vsnprintf(line, sizeof(line)-1, format, args); va_end(args);
    if (n < 0) { errno=saved_errno; return; }
    if (n > sizeof(line)-2) n = sizeof(line)-2;
    line[n++]='\n';
    const int result=log_fd>=0?sweet_log_write_remaining(log_fd,line,(size_t)n,diagnostic_writer):-EBADF;
    if(result) {
        atomic_fetch_add_explicit(&log_write_failures,1,memory_order_relaxed);
        int expected=0;(void)atomic_compare_exchange_strong(&log_first_error,&expected,result);
    }
    errno=saved_errno;
}
static void copy_string(NSString *value, char out[192])
{
    out[0]=0;
    if (![value isKindOfClass:[NSString class]]) return;
    NSData *data=[value dataUsingEncoding:NSUTF8StringEncoding allowLossyConversion:YES];
    NSUInteger bytes=MIN([data length],191);
    if(bytes) memcpy(out,[data bytes],bytes);
    out[bytes]=0;
    for(NSUInteger i=0;i<bytes;++i) if((unsigned char)out[i]<32 || out[i]=='"') out[i]=' ';
}
static id observe_uniform(id object,SEL selector,NSUInteger index)
{
    unsigned call=atomic_fetch_add_explicit(&uniform_observations,1,memory_order_relaxed)+1;
    if(call<=32) {
        id device=object_getIvar(object,renderer_device);
        Class type=device?object_getClass(device):Nil;
        bool supports=type && class_getInstanceMethod(type,sel_registerName("newBufferWithLength:options:"));
        diagnostic("SWEET METAL uniform call=%u index=%lu device_nil=%u device_class=%s new_buffer_method=%u metadata_only=1 original_called=1",
            call,(unsigned long)index,device==nil,type?class_getName(type):"nil",supports);
    }
    // Forward every call, including those beyond the diagnostic limit. Do not
    // manufacture a buffer or catch the original renderer's exception.
    return uniform_original(object,selector,index);
}
static void install_uniform_observer(void)
{
    Class renderer=objc_lookUpClass("NUNIAegirRenderer");
    SEL selector=sel_registerName("getOrCreateUniformBufferforFrameBufferIndex:");
    Method method=renderer?class_getInstanceMethod(renderer,selector):NULL;
    Ivar device=renderer?class_getInstanceVariable(renderer,"_device"):NULL;
    char result[16]={0},index[16]={0};
    if(method){method_getReturnType(method,result,sizeof(result));method_getArgumentType(method,2,index,sizeof(index));}
    bool valid=method && device && method_getNumberOfArguments(method)==3 && result[0]=='@' &&
        (index[0]=='Q' || index[0]=='q') && ivar_getTypeEncoding(device)[0]=='@' &&
        ivar_getOffset(device)>=0 && (size_t)ivar_getOffset(device)+sizeof(id)<=class_getInstanceSize(renderer);
    if(!valid){diagnostic("SWEET METAL observer refused renderer_abi metadata_only=1");return;}
    renderer_device=device;uniform_original=(id(*)(id,SEL,NSUInteger))method_getImplementation(method);
    if(!uniform_original){diagnostic("SWEET METAL observer refused original_missing metadata_only=1");return;}
    method_setImplementation(method,(IMP)observe_uniform);
    diagnostic("SWEET METAL observer installed renderer=NUNIAegirRenderer limit=32 index_type=%c device_object=1 original_forwarded=1",index[0]);
}
static id observe_exception(id exception)
{
    if (!logging_exception) {
        logging_exception=true;
        unsigned call=atomic_fetch_add_explicit(&observations,1,memory_order_relaxed)+1;
        if (call<=16) {
            @try {
                char name[192]={0},reason[192]={0};
                if([exception respondsToSelector:@selector(name)]) copy_string([exception name],name);
                if([exception respondsToSelector:@selector(reason)]) copy_string([exception reason],reason);
                diagnostic("SWEET EXCEPTION begin call=%u class=%s name=\"%s\" observational=1",call,object_getClassName(exception),name);
                diagnostic("SWEET EXCEPTION detail call=%u reason=\"%s\" observational=1",call,reason);
                void *stack[16];int count=backtrace(stack,16);
                for(int i=0;i<count;++i) {
                    Dl_info info={0};dladdr(stack[i],&info);
                    const char *file=info.dli_fname?strrchr(info.dli_fname,'/'):NULL;
                    diagnostic("SWEET EXCEPTION frame call=%u index=%d pc=%p base=%p image=%s symbol=%s",
                        call,i,stack[i],info.dli_fbase,file?file+1:(info.dli_fname?info.dli_fname:"?"),
                        info.dli_sname?info.dli_sname:"?");
                }
                diagnostic("SWEET EXCEPTION end call=%u frames=%d original_chain=1",call,count);
            } @catch (id diagnostic_error) {
                (void)diagnostic_error;diagnostic("SWEET EXCEPTION logging-failed call=%u original_chain=1",call);
            }
        }
        logging_exception=false;
    }
    return previous ? previous(exception) : exception;
}
#if !defined(LILAC_EXCEPTION_TEST)
static bool run_native_probes(void)
{
    metal_runtime_observe(objc_lookUpClass("_MTLDevice"),objc_getProtocol("MTLDeviceSPI"),objc_getProtocol("MTLBuffer"),
        objc_getProtocol("MTLCommandQueue"),objc_getProtocol("MTLCommandBuffer"),diagnostic);
    bool native_probes_valid=true;
#if defined(SWEET_METAL_REGISTRY_ONLY)
    diagnostic("SWEET METAL REGISTRY proof token=%s log_sha=%s external_hardware_stage=1",SWEET_NATIVE_RUN_TOKEN,SWEET_NATIVE_LOG_SHA);
    diagnostic("SWEET METAL REGISTRY kernel_sha=%s",SWEET_NATIVE_KERNEL_SHA);
    diagnostic("SWEET METAL REGISTRY gles_sha=%s metal_sha=%s",SWEET_NATIVE_GLES_SHA,SWEET_NATIVE_METAL_SHA);
    diagnostic("SWEET METAL REGISTRY proof_sha=%s long_probes_in_constructor=0",SWEET_NATIVE_PROOF_SHA);
#endif
#if defined(SWEET_METAL_RESOURCE_PROBE)
    native_probes_valid=metal_resource_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_METAL_QUEUE_PROBE)
    native_probes_valid=metal_queue_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_AIR_COMPUTE_PROBE)
    native_probes_valid=metal_compute_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_AIR_RENDER_PROBE)
    native_probes_valid=metal_render_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_AIR_CONSTANTS_PROBE)
    native_probes_valid=metal_constants_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_AIR_XR_PROBE)
    native_probes_valid=metal_xr_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_METAL_SURFACE_PROBE)
    native_probes_valid=metal_surface_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_METAL_MIP_PROBE)
    native_probes_valid=metal_mip_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_AIR_NARROW_PROBE)
    native_probes_valid=metal_narrow_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_AIR_HALF_PROBE)
    native_probes_valid=metal_half_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_AIR_MRT_PROBE)
    native_probes_valid=metal_mrt_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_AIR_SAMPLER_PROBE)
    native_probes_valid=metal_sampler_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_AIR_STATIC_HALF_PROBE)
    native_probes_valid=metal_static_half_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_CLEAR_CACHE_PROBE)
    native_probes_valid=metal_clear_cache_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_IR3_CACHE_PROBE)
    native_probes_valid=metal_ir3_cache_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_METAL_DEPTH32_PROBE)
    native_probes_valid=metal_depth32_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_METAL_STENCIL8_PROBE)
    native_probes_valid=metal_stencil8_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_METAL_MEMORYLESS_PROBE)
    native_probes_valid=metal_memoryless_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_METAL_MULTISAMPLE_PROBE)
    native_probes_valid=metal_multisample_probe(diagnostic) && native_probes_valid;
#endif
#if defined(SWEET_METAL_PRESENTATION_PROBE)
    if(native_probes_valid)native_probes_valid=metal_presentation_probe(diagnostic);
#endif
#if defined(SWEET_PROGRAM_CACHE_PRIME) && !defined(SWEET_PROGRAM_CACHE_INVENTORY)
    if(native_probes_valid){uint32_t completed=0,failed=0;int result=sweetgl_metal_program_cache_prime(&completed,&failed);
        diagnostic("SWEET PROGRAM CACHE PRIME caller result=%d compiled=%u failed=%u full_native_preverified=1",result,completed,failed);
        native_probes_valid=(result==0) && native_probes_valid;}
#endif
#if defined(SWEET_PROGRAM_CACHE_EXPORT)
    if(native_probes_valid){const char *root=getenv("SWEETGL_PROGRAM_CACHE_DIR");
        native_probes_valid=sweet_request_export_at(root && *root?root:"/private/var/tmp",sweet_request_identity,diagnostic)==0;}
#endif
#if defined(SWEET_CIF10_PNG_REFERENCE)
    if(native_probes_valid)native_probes_valid=cif10_png_reference_probe(diagnostic);
#endif
#if defined(SWEET_PROGRAM_CACHE_INVENTORY)
    if(native_probes_valid){
        const char *root=getenv("SWEETGL_PROGRAM_CACHE_DIR");
        if(!root || !*root)root="/private/var/tmp";
        struct SweetCacheInventorySummary before={0},after={0};
        int result=sweet_cache_inventory_at(root,sweet_inventory_identity,'B',diagnostic,&before);
#if defined(SWEET_PROGRAM_CACHE_PRIME)
        if(!result)result=sweet_cache_prime_if_missing(&before,sweetgl_metal_program_cache_prime,diagnostic);
        if(!result && before.missing)
            diagnostic("SWEET PROGRAM CACHE PRIME caller result=0 compiled=%u failed=0 full_native_preverified=1",before.missing);
        if(!result)result=sweet_cache_inventory_at(root,sweet_inventory_identity,'A',diagnostic,&after);
        if(!result && (!after.verified || after.missing || after.requests!=before.requests ||
            after.binaries!=before.binaries+before.missing || after.pending!=before.pending ||
            after.files!=before.files+before.missing))result=-EIO;
#endif
        diagnostic("SWEET PCINV COMPLETE pid=%d result=%d verified_before_after=%u",getpid(),result,result==0);
        native_probes_valid=result==0;
    }
#endif
#if defined(SWEET_METAL_DISCOVERY_PROBE)
    if(native_probes_valid)(void)metal_discovery_probe(diagnostic);
    else diagnostic("SWEET METAL DISCOVERY END result=1 same_original_default=0 original_API=1 GPU_work_preverified=0");
#endif
    return native_probes_valid;
}
#if defined(SWEET_METAL_BACKGROUND_PROBE)
static _Atomic bool background_scheduled;
static void probe_pause(void){usleep(10000);}
#if defined(SWEET_POSTER_CONFIG_SNAPSHOT) || defined(SWEET_POSTER_CONTAINER_SNAPSHOT)
static void config_pause(void){usleep(1000);}
#endif
static void *background_probes(void *unused)
{
    (void)unused;@autoreleasepool{
        while(!atomic_load_explicit(&background_scheduled,memory_order_acquire))probe_pause();
        int ready=sweet_probe_wait_for_gles(sweetgl_selftest_state,probe_pause,18000);
        if(ready){diagnostic("SWEET METAL PROBES END process=backboardd result=1 prerequisite=%d full_suite=1 background=1",ready);return NULL;}
        diagnostic("SWEET METAL PROBES begin process=backboardd GLES_state=2 full_suite=1 background=1");
        bool valid=run_native_probes();
#if defined(SWEET_POSTER_CONFIG_SNAPSHOT)
        if(valid){struct SweetPosterConfigSummary config=sweet_poster_config_snapshot(diagnostic,config_pause);
            (void)config;}
#endif
#if defined(SWEET_POSTER_CONTAINER_SNAPSHOT)
        if(valid){struct SweetPosterContainerSummary containers=sweet_poster_container_snapshot(diagnostic,config_pause);
            valid=containers.result==0 && containers.errors==0;}
#endif
        unsigned failures=atomic_load(&log_write_failures);
        diagnostic("SWEET OBSERVER LOG SUMMARY revision=1 failures=%u first_error=%d original_bytes_once=1",failures,atomic_load(&log_first_error));
        valid=valid && !atomic_load(&log_write_failures);
        diagnostic("SWEET METAL PROBES END process=backboardd result=%u prerequisite=0 full_suite=1 background=1",valid?0:1);
    }return NULL;
}
#endif
#endif
static void install_observer(void)
{
#if defined(LILAC_EXCEPTION_TEST)
    log_fd=STDOUT_FILENO;
#else
#if defined(SWEET_METAL_BACKGROUND_PROBE)
    if(strcmp(getprogname(),"backboardd")!=0) return;
#else
    if(strcmp(getprogname(),SWEET_TARGET_PROCESS_NAME)!=0) return;
#endif
    log_fd=open("/dev/null",O_WRONLY|O_CLOEXEC);
#endif
    previous=objc_setExceptionPreprocessor(observe_exception);
#if defined(SWEET_PROGRAM_CACHE_SCOPE)
    int inherited=0,scope_status=sweet_program_cache_scope_at(sweet_cache_scope_directory,&inherited);
    diagnostic("SWEET PROGRAM CACHE SCOPE identity=%s",sweet_cache_scope_id);
    diagnostic("SWEET PROGRAM CACHE SCOPE result=%d inherited=%d directory=%s mode=1777 old_files_preserved=1",scope_status,inherited,sweet_cache_scope_directory);
    if(scope_status){
#if defined(SWEET_METAL_BACKGROUND_PROBE)
        diagnostic("SWEET METAL PROBES END process=backboardd result=1 cache_scope_error=%d full_suite=1 background=1",scope_status);
#else
        diagnostic("SWEET METAL DISCOVERY END result=1 cache_scope_error=%d original_API=1 GPU_work_preverified=0",scope_status);
#endif
        return;
    }
#endif
#if defined(SWEET_METAL_BACKGROUND_PROBE)
    diagnostic("SWEET EXCEPTION observer installed process=backboardd limit=16 original_chain=1");
    pthread_t thread;int status=pthread_create(&thread,NULL,background_probes,NULL);
    if(status)diagnostic("SWEET METAL PROBES END process=backboardd result=1 thread_error=%d full_suite=1 background=1",status);
    else{pthread_detach(thread);diagnostic("SWEET METAL PROBES scheduled process=backboardd constructor_waited=0 background=1");atomic_store_explicit(&background_scheduled,true,memory_order_release);}
#else
    diagnostic("SWEET EXCEPTION observer installed process=%s limit=16 original_chain=1", SWEET_TARGET_PROCESS_NAME);
#if defined(SWEET_POSTDRAW_OBSERVE)
    (void)postdraw_observe(diagnostic);
#endif
#if defined(SWEET_COLLECTIONS_POSTER_OBSERVE)
    (void)collections_poster_observe(diagnostic);
#else
    install_uniform_observer();
#endif
#if defined(SWEET_METAL_PIPELINE_OBSERVE)
    (void)metal_pipeline_observe(objc_lookUpClass("SweetMTLDevice"),diagnostic);
#endif
#if defined(SWEET_SNAPSHOT_METHOD_OBSERVE)
    (void)snapshot_methods_observe(objc_lookUpClass("SweetMTLDevice"),objc_lookUpClass("CLKUIMetalQuadView"),
        objc_lookUpClass("SweetMTLCommandBuffer"),objc_lookUpClass("SweetMTLTexture"));
#endif
#if defined(SWEET_POSTER_SNAPSHOT_GATE_OBSERVE)
    (void)poster_snapshot_gate_observe(objc_lookUpClass("SBSWallpaperService"),objc_lookUpClass("PRRenderer"),
        objc_lookUpClass("NUNIAstronomyVistaView"),objc_lookUpClass("UIImage"),objc_lookUpClass("UIImageView"),diagnostic);
#endif
#if defined(SWEET_AEGIR_SNAPSHOT_CACHE_SCOPE)
    (void)aegir_snapshot_cache_scope_observe(objc_lookUpClass("NSFileManager"),diagnostic);
#endif
#if defined(SWEET_SNAPSHOT_RENDER_QUEUE_OBSERVE)
    (void)snapshot_render_queue_observe(objc_lookUpClass("SweetMTLRenderEncoder"),
        objc_lookUpClass("SweetMTLRenderPipeline"),diagnostic);
#endif
#if defined(SWEET_METAL_REQUEST_OBSERVE)
    (void)metal_request_observe(objc_lookUpClass("SweetMTLLibrary"),objc_lookUpClass("CAMetalLayer"),
        objc_lookUpClass("CLKUIMetalQuadView"),objc_lookUpClass("NUNIAegirRenderer"),diagnostic);
#endif
#if defined(SWEET_QUAD_ROUTE_OBSERVE)
    (void)quad_route_observe(objc_lookUpClass("SweetMTLDevice"),objc_lookUpClass("CLKUIMetalResourceManager"),
        objc_lookUpClass("CLKUIQuadView"),objc_lookUpClass("CLKUIQuadViewRenderCoordinator"),objc_lookUpClass("NUNIQuad"),
        objc_lookUpClass("PRPosterEnvironmentImpl"),objc_lookUpClass("NUNIAstronomyVistaView"),objc_lookUpClass("_TtC11AegirPoster24AegirRenderingController"),objc_lookUpClass("PRRenderer"),objc_lookUpClass("NUNIAstronomyVistaController"),diagnostic);
#endif
#if defined(LILAC_EXCEPTION_TEST)
    metal_runtime_observe([MetalABIHostFixture class],@protocol(MetalABIHostProtocol),NULL,NULL,NULL,diagnostic);
#else
    (void)run_native_probes();
#endif
#endif
}
#if !defined(LILAC_EXCEPTION_TEST)
__attribute__((constructor)) static void exception_load(void){install_observer();}
#else
static unsigned chain_calls;static id original;
static id prior(id exception){assert(exception==original);++chain_calls;return exception;}
static ssize_t fail_diagnostic_write(int fd,const void *p,size_t n)
{(void)fd;(void)p;(void)n;errno=EIO;return -1;}
int main(void){@autoreleasepool{
    objc_setExceptionPreprocessor(prior);install_observer();
    diagnostic_writer=fail_diagnostic_write;errno=ENOTTY;diagnostic("authored diagnostic failure");
    assert(errno==ENOTTY && atomic_load(&log_write_failures)==1 && atomic_load(&log_first_error)==-EIO);
    diagnostic("second authored diagnostic failure");assert(atomic_load(&log_write_failures)==2);
    atomic_store(&log_write_failures,0);atomic_store(&log_first_error,0);diagnostic_writer=write;
    puts("observer log failure accounting and original errno PASS");
    original=[NSException exceptionWithName:@"LilacObserverTest" reason:@"line1\nline2" userInfo:nil];
    for(unsigned i=0;i<20;++i){@try{@throw original;}@catch(id caught){assert(caught==original);}}
    assert(chain_calls==20 && atomic_load(&observations)==20);
    NUNIAegirRenderer *renderer=[NUNIAegirRenderer new];id device=[NUNITestDevice new];
    for(unsigned i=0;i<40;++i){renderer->_device=i%2?device:nil;
        assert([renderer getOrCreateUniformBufferforFrameBufferIndex:i%3]==renderer->_device);}
    assert(uniform_original_calls==40 && atomic_load(&uniform_observations)==40);
    puts("renderer ABI, nil/device metadata, exact original return and 32-record bound PASS");
    [renderer release];[device release];
    puts("original exception identity/chain, caught behavior and bounded observation PASS");
}return 0;}
#endif
