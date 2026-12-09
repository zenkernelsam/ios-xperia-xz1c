// SPDX-License-Identifier: BSD-2-Clause
// Original AIR parsing/lowering through the pinned OSS frontend and Mesa FD540.
#include "air/Compiler.h"
#include "air/ESSLTarget.h"
#include "../sweetgl/MetalShaderAPI.h"
#include "MetalBackendRouting.h"
#include "MetalGalliumRuntime.h"
static SweetMetalRuntimeCounters g_sweet_metal_rt_counters;
static SweetMetalSysTelemetryCounters g_sweet_metal_sys_counters;
static void sweet_metal_sys_maybe_log(void)
{
    if(sweetgl_metal_select_backend_policy(nullptr)!=SWEET_MG_BACKEND_GALLIUM)return;
    SweetMetalSysTelemetryStats s=sweet_metal_sys_counters_snapshot(&g_sweet_metal_sys_counters);
    uint64_t total=s.sc_g+s.sc_fb+s.sr_g+s.sr_fb;
    if(sweet_metal_sys_should_emit(&g_sweet_metal_sys_counters,total)){
        char line[180]={0};
        sweet_metal_sys_format_line_proc("gallium",getprogname(),&s,line,sizeof(line));
        sweetgl_metal_gallium_log_sys_line(line);
    }
}
static uint32_t g_sweet_metal_m7_fb_logged=0;
static void sweet_metal_m7_fb_maybe_log(char st,int gcr,uint32_t fmt,const char *vs,const char *fs,const char *err)
{
    if(sweetgl_metal_select_backend_policy(nullptr)!=SWEET_MG_BACKEND_GALLIUM)return;
    if(__atomic_fetch_add(&g_sweet_metal_m7_fb_logged,1u,__ATOMIC_RELAXED)>=4u)return;
    char ebuf[48]={0};
    if(err && err[0]){
        size_t i=0;
        for(;i+1<sizeof(ebuf) && err[i];++i)ebuf[i]=(err[i]=='\n'||err[i]=='\r')?' ':err[i];
        ebuf[i]='\0';
    }else{ebuf[0]='-';ebuf[1]='\0';}
    char line[180]={0};
    const char *p=getprogname();
    snprintf(line,sizeof(line),"SWEET METAL M7 FB p=%.24s st=%c gcr=%d fmt=%u vs=%.32s fs=%.32s err=%s",
             (p && p[0])?p:"?",st,gcr,fmt,(vs && vs[0])?vs:"-",(fs && fs[0])?fs:"-",ebuf);
    sweetgl_metal_gallium_log_sys_line(line);
}
#include "air/reference/LibraryArchive.h"
#include <CommonCrypto/CommonDigest.h>
#include <vector>
#include <map>
#include <memory>
#include <mutex>
#include "MetalFunctionConstants.inc"
@class SweetMTLFunction,SweetMTLComputePipeline,SweetMTLComputeEncoder;
@interface SweetMTLLibrary : NSObject <MTLLibrary> { @public SweetMTLDevice *_owner;NSData *_bytes;NSArray *_names;NSMutableDictionary *_entries;NSLock *_entriesLock;std::map<std::string,GPU::Compiler::LibraryArchive::Function> _records;NSString *_label; }
- (instancetype)initWithOwner:(SweetMTLDevice *)owner bytes:(NSData *)bytes error:(NSError **)error;
- (NSData *)verifiedAIRDataForName:(NSString *)name error:(NSError **)error;
@end
@interface SweetMTLFunction : NSObject <MTLFunction> {
@public SweetMTLLibrary *_library;NSString *_name;NSString *_specializedName;NSString *_label;NSData *_airData;NSUInteger _stage;NSDictionary *_constantInfo;
    std::vector<GPU::Compiler::FunctionConstantValue> _constants;
    std::mutex _graphicsMutex;
    std::unique_ptr<const GPU::Compiler::Entry> _graphicsEntry;
}
- (instancetype)initWithLibrary:(SweetMTLLibrary *)library name:(NSString *)name;
- (instancetype)initWithLibrary:(SweetMTLLibrary *)library name:(NSString *)name constantValues:(MTLFunctionConstantValues *)values error:(NSError **)error;
- (instancetype)initWithLibrary:(SweetMTLLibrary *)library name:(NSString *)name constantValues:(MTLFunctionConstantValues *)values specializedName:(NSString *)specializedName error:(NSError **)error;
@end
@interface SweetMTLComputePipeline : NSObject <MTLComputePipelineState> {
@public SweetMTLFunction *_function;NSString *_label;NSLock *_programLock;std::map<std::array<unsigned,3>,SweetMetalProgram *> _programs;
    std::map<std::array<unsigned,3>,SweetMetalGalliumComputePipeline *> _galliumPrograms;
}
- (instancetype)initWithFunction:(SweetMTLFunction *)function;
- (instancetype)initWithFunction:(SweetMTLFunction *)function label:(NSString *)label;
- (SweetMetalProgram *)programForLocal:(MTLSize)local error:(NSError **)error;
- (SweetMetalGalliumComputePipeline *)galliumProgramForLocal:(MTLSize)local fallback:(bool *)fallback;
@end
@protocol SweetMTLComputeTextureBinding <MTLTexture>
- (SweetShaderTextureBinding)bindingForIndex:(unsigned)index stage:(unsigned)stage;
@end
@interface SweetMTLComputeEncoder : NSObject <MTLComputeCommandEncoder> {
    SweetMTLCommandBuffer *_commands;SweetMTLComputePipeline *_pipeline;NSMutableDictionary *_bindings,*_textures,*_samplers;BOOL _ended;NSString *_label;
}
- (instancetype)initWithCommands:(SweetMTLCommandBuffer *)commands;
@end
static NSError *metal_compile_error(const std::string &error)
{return [NSError errorWithDomain:MTLLibraryErrorDomain code:MTLLibraryErrorCompileFailure
    userInfo:@{NSLocalizedDescriptionKey:[NSString stringWithUTF8String:error.c_str()]?:@"Unknown AIR compiler error"}];}

@implementation SweetMTLLibrary
- (instancetype)initWithOwner:(SweetMTLDevice *)owner bytes:(NSData *)bytes error:(NSError **)error
{
    if(!(self=[super init]))return nil;
    std::vector<std::string> names;std::string diagnostic;NSMutableDictionary *entries=[NSMutableDictionary new];
    bool valid=owner && bytes && bytes.length && bytes.length<=GPU::Compiler::LibraryArchive::MaxBytes;
    if(valid){_bytes=[bytes copy];bytes=_bytes;} // Library inputs stay immutable even for raw NSMutableData AIR.
    if(valid && GPU::Compiler::LibraryArchive::container(bytes.bytes,bytes.length)){
        std::vector<GPU::Compiler::LibraryArchive::Function> records;
        valid=GPU::Compiler::LibraryArchive::parse(bytes.bytes,bytes.length,records,diagnostic);
        for(const auto &record:records){if(!valid)break;
            _records[record.name]=record;
            names.push_back(record.name);
        }
    }else if(valid){
        valid=GPU::Compiler::inspectAIREntries(bytes.bytes,bytes.length,names,diagnostic);
        for(const auto &name:names){NSString *key=[NSString stringWithUTF8String:name.c_str()];if(!key){valid=false;break;}entries[key]=bytes;}
    }
    if(!valid){[entries release];
        if(error)*error=metal_compile_error(diagnostic);[self release];return nil;}
    _owner=[owner retain];NSMutableArray *array=[NSMutableArray new];
    for(const auto &name:names){NSString *string=[NSString stringWithUTF8String:name.c_str()];if(!string){[entries release];[array release];[self release];return nil;}[array addObject:string];}
    _names=[array copy];_entries=entries;_entriesLock=[NSLock new];[array release];return self;
}
- (void)dealloc{[_owner release];[_bytes release];[_names release];[_entries release];[_entriesLock release];[_label release];[super dealloc];}
- (NSData *)verifiedAIRDataForName:(NSString *)name error:(NSError **)error
{
    if(error)*error=nil;
    if(!name || !name.UTF8String){if(error)*error=metal_compile_error("Named AIR function absent");return nil;}
    [_entriesLock lock];
    NSData *cached=[_entries[name] retain];
    [_entriesLock unlock];
    if(cached)return [cached autorelease];
    auto it=_records.find(name.UTF8String);
    if(it==_records.end()){if(error)*error=metal_compile_error("Named AIR function absent");return nil;}
    const auto &record=it->second;
    std::string diagnostic;
    if(record.type>2){if(error)*error=metal_compile_error("MTLB invalid function stage");return nil;}
    const auto *source=(const unsigned char *)_bytes.bytes+record.offset;
    unsigned char hash[32];
    CC_SHA256(source,(CC_LONG)record.size,hash);
    if(memcmp(hash,record.hash.data(),32)){if(error)*error=metal_compile_error("MTLB AIR slice SHA differs");return nil;}
    std::vector<std::string> actual;
    if(!GPU::Compiler::inspectAIREntries(source,record.size,actual,diagnostic) ||
        std::find(actual.begin(),actual.end(),record.name)==actual.end()){
        if(error)*error=metal_compile_error(diagnostic.empty()?"MTLB named function is absent from its AIR slice":diagnostic);
        return nil;
    }
    std::vector<GPU::Compiler::FunctionConstant> constants;unsigned stage=UINT32_MAX;
    if(!GPU::Compiler::inspectAIRConstants(source,record.size,record.name,constants,stage,diagnostic) ||
        stage!=(record.type==2?0:record.type==0?1:2)){
        if(error)*error=metal_compile_error(diagnostic.empty()?"MTLB declared stage differs from actual AIR metadata":diagnostic);
        return nil;
    }
    NSData *slice=[NSData dataWithBytes:source length:record.size];
    if(!slice){if(error)*error=metal_compile_error("Out of memory copying MTLB AIR slice");return nil;}
    [_entriesLock lock];
    NSData *existing=_entries[name];
    if(!existing){_entries[name]=slice;existing=slice;}
    [existing retain];
    [_entriesLock unlock];
    return [existing autorelease];
}
- (id<MTLDevice>)device{return _owner;}
- (NSArray *)functionNames{return _names;}
- (NSString *)label{return _label;}
- (void)setLabel:(NSString *)label{NSString *next=[label copy];[_label release];_label=next;}
- (id<MTLFunction>)newFunctionWithName:(NSString *)name
{return name && [_names containsObject:name]?[[SweetMTLFunction alloc] initWithLibrary:self name:name]:nil;}
- (id<MTLFunction>)newFunctionWithName:(NSString *)name constantValues:(MTLFunctionConstantValues *)values error:(NSError **)error
{
    if(error)*error=nil;if(!name || ![_names containsObject:name]){if(error)*error=metal_compile_error("Named AIR function absent");return nil;}
    return [[SweetMTLFunction alloc] initWithLibrary:self name:name constantValues:values specializedName:nil error:error];
}
- (void)newFunctionWithName:(NSString *)name constantValues:(MTLFunctionConstantValues *)values completionHandler:(void (^)(id<MTLFunction>, NSError *))completionHandler
{
    NSError *error=nil;
    id<MTLFunction> fn=[self newFunctionWithName:name constantValues:values error:&error];
    if(completionHandler)completionHandler(fn,error);
    [fn release];
}
- (id<MTLFunction>)newFunctionWithDescriptor:(MTLFunctionDescriptor *)descriptor error:(NSError **)error
{
    if(error)*error=nil;
    NSString *name=descriptor?descriptor.name:nil;
    if(!name || !name.length || ![_names containsObject:name]){
        if(error)*error=metal_compile_error("Named AIR function absent");
        return nil;
    }
    return [[SweetMTLFunction alloc] initWithLibrary:self name:name constantValues:descriptor.constantValues specializedName:descriptor.specializedName error:error];
}
- (void)newFunctionWithDescriptor:(MTLFunctionDescriptor *)descriptor completionHandler:(void (^)(id<MTLFunction>, NSError *))completionHandler
{
    NSError *error=nil;
    id<MTLFunction> fn=[self newFunctionWithDescriptor:descriptor error:&error];
    if(completionHandler)completionHandler(fn,error);
    [fn release];
}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=library selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
@end
@implementation SweetMTLFunction
- (instancetype)initWithLibrary:(SweetMTLLibrary *)library name:(NSString *)name
{return [self initWithLibrary:library name:name constantValues:nil specializedName:nil error:nullptr];}
- (instancetype)initWithLibrary:(SweetMTLLibrary *)library name:(NSString *)name constantValues:(MTLFunctionConstantValues *)values error:(NSError **)reported
{return [self initWithLibrary:library name:name constantValues:values specializedName:nil error:reported];}
- (instancetype)initWithLibrary:(SweetMTLLibrary *)library name:(NSString *)name constantValues:(MTLFunctionConstantValues *)values specializedName:(NSString *)specializedName error:(NSError **)reported
{
    if(!(self=[super init]))return nil;
    NSError *libError=nil;
    NSData *source=[library verifiedAIRDataForName:name error:&libError];
    if(!source){if(reported)*reported=libError?:metal_compile_error("Named AIR function absent");[self release];return nil;}
    std::vector<GPU::Compiler::FunctionConstant> constants;unsigned stage=UINT32_MAX;std::string error;
    std::vector<GPU::Compiler::FunctionConstantValue> input;
    bool valid=GPU::Compiler::inspectAIRConstants(source.bytes,source.length,name.UTF8String,constants,stage,error) &&
        snapshot_constants(values,input,error) && GPU::Compiler::resolveFunctionConstants(constants,input,_constants,error);
    NSDictionary *reflection=valid?constant_reflection(constants,error):nil;
    if(!valid || !reflection){if(reported)*reported=metal_compile_error(error);[self release];return nil;}
    _library=[library retain];_name=[name copy];_specializedName=(specializedName && specializedName.length)?[specializedName copy]:nil;
    _airData=[source retain];_stage=stage;_constantInfo=[reflection copy];return self;
}
- (void)dealloc{[_library release];[_name release];[_specializedName release];[_label release];[_airData release];[_constantInfo release];[super dealloc];}
- (id<MTLDevice>)device{return _library.device;}
- (NSString *)name{return _specializedName?:_name;}
- (NSString *)label{return _label;}
- (void)setLabel:(NSString *)label{NSString *next=[label copy];[_label release];_label=next;}
- (NSData *)bitcodeData{return _airData;}
- (MTLFunctionType)functionType{return _stage==0?MTLFunctionTypeKernel:_stage==1?MTLFunctionTypeVertex:MTLFunctionTypeFragment;}
- (NSDictionary *)functionConstantsDictionary{return _constantInfo;}
- (NSArray *)vertexAttributes{return @[];}
- (NSArray *)stageInputAttributes{return @[];}
- (MTLPatchType)patchType{return MTLPatchTypeNone;}
- (NSInteger)patchControlPointCount{return 0;}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=function selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
@end
@implementation SweetMTLComputePipeline
- (instancetype)initWithFunction:(SweetMTLFunction *)function
{return [self initWithFunction:function label:nil];}
- (instancetype)initWithFunction:(SweetMTLFunction *)function label:(NSString *)label
{if(!(self=[super init]))return nil;if(![function isKindOfClass:[SweetMTLFunction class]] || function.functionType!=MTLFunctionTypeKernel){[self release];return nil;}
    _function=[function retain];_label=[label copy];_programLock=[NSLock new];return self;}
- (void)dealloc{for(auto &pair:_programs)sweetgl_metal_program_destroy(pair.second);
    for(auto &pair:_galliumPrograms)sweetgl_metal_air_compute_destroy(pair.second);
    [_programLock release];[_label release];[_function release];[super dealloc];}
- (id<MTLDevice>)device{return _function.device;}
- (NSString *)label{return _label;}
- (NSUInteger)maxTotalThreadsPerThreadgroup{return SWEET_MTL_FD540_MAX_TOTAL_THREADS;}
- (NSUInteger)threadExecutionWidth{return 64;}
- (NSUInteger)staticThreadgroupMemoryLength{return 0;}
- (BOOL)supportIndirectCommandBuffers{return NO;}
- (NSUInteger)imageblockMemoryLengthForDimensions:(MTLSize)imageblockDimensions{(void)imageblockDimensions;return 0;}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=compute_pipeline selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
- (SweetMetalProgram *)programForLocal:(MTLSize)local error:(NSError **)error
{
    std::array<unsigned,3> key={(unsigned)local.width,(unsigned)local.height,(unsigned)local.depth};
    if(local.width!=key[0] || local.height!=key[1] || local.depth!=key[2])return nullptr;
    [_programLock lock];auto found=_programs.find(key);if(found!=_programs.end()){auto result=found->second;[_programLock unlock];return result;}
    if(_programs.size()>=16){if(error)*error=metal_queue_error(@"Compute local-size variant limit reached");[_programLock unlock];return nullptr;}
    std::vector<GPU::Compiler::Entry> entries;std::string diagnostic,essl;
    NSData *source=_function->_airData;
    bool valid=source && GPU::Compiler::lowerAIR(source.bytes,source.length,entries,diagnostic,_function->_name.UTF8String,_function->_constants) && entries.size()==1;
    if(valid)valid=entries[0].reflection.stage==0 && SweetAIR::computeESSL(entries[0].glsl,key,essl,diagnostic);
    char message[2048]={0};SweetMetalProgram *program=valid?sweetgl_metal_compute_create(essl.c_str(),entries[0].reflection.bufferMask,entries[0].reflection.writeMask,message,sizeof(message)):nullptr;
    if(!program){if(diagnostic.empty())diagnostic=message;if(error)*error=metal_compile_error(diagnostic);}
    else _programs[key]=program;[_programLock unlock];return program;
}
- (SweetMetalGalliumComputePipeline *)galliumProgramForLocal:(MTLSize)local fallback:(bool *)fallback
{
    if(fallback)*fallback=false;
    if(sweetgl_metal_select_backend_policy(nullptr)!=SWEET_MG_BACKEND_GALLIUM)return nullptr;
    std::array<unsigned,3> key={(unsigned)local.width,(unsigned)local.height,(unsigned)local.depth};
    if(local.width!=key[0] || local.height!=key[1] || local.depth!=key[2]){if(fallback)*fallback=true;return nullptr;}
    [_programLock lock];auto found=_galliumPrograms.find(key);
    if(found!=_galliumPrograms.end()){auto res=found->second;[_programLock unlock];return res;}
    if(_galliumPrograms.size()>=16){if(fallback)*fallback=true;[_programLock unlock];return nullptr;}
    NSData *source=_function->_airData;
    std::vector<SweetMetalFuncConst> fcs;bool fc_ok=source!=nil;
    for(const auto &c:_function->_constants){if(!fc_ok)break;uint32_t nm_type=0,nbytes=0;
        if(!sweet_metal_mtl_datatype_to_nm_fc_type(c.type,&nm_type,&nbytes) || nbytes>sizeof(SweetMetalFuncConst::data)){fc_ok=false;break;}
        SweetMetalFuncConst fc={};fc.index=c.index;fc.type=nm_type;fc.size=nbytes;memcpy(fc.data,c.bytes.data(),nbytes);fcs.push_back(fc);}
    uint32_t lsz[3]={key[0],key[1],key[2]};SweetMetalGalliumComputePipeline *gp=nullptr;char msg[512]={0};
    auto ops=sweet_metal_default_routing_ops();
    auto dec=fc_ok?sweet_metal_route_compute(&ops,nullptr,(const uint8_t *)source.bytes,source.length,
        _function->_name.UTF8String,lsz,fcs.empty()?nullptr:fcs.data(),(uint32_t)fcs.size(),&gp,msg,sizeof(msg)):SWEET_METAL_ROUTE_FALLBACK_GLES;
    if(dec==SWEET_METAL_ROUTE_GALLIUM && gp){_galliumPrograms[key]=gp;[_programLock unlock];return gp;}
    sweet_metal_m7_fb_maybe_log('C',(int)dec,0u,_function->_name.UTF8String,"-",msg[0]?msg:(fc_ok?"route_fb":"fc_invalid"));
    if(fallback)*fallback=true;[_programLock unlock];return nullptr;
}
@end
@implementation SweetMTLComputeEncoder
- (instancetype)initWithCommands:(SweetMTLCommandBuffer *)commands
{if(!(self=[super init]))return nil;_commands=[commands retain];_bindings=[NSMutableDictionary new];_textures=[NSMutableDictionary new];_samplers=[NSMutableDictionary new];return self;}
- (void)dealloc{[_commands release];[_pipeline release];[_bindings release];[_textures release];[_samplers release];[_label release];[super dealloc];}
- (id<MTLDevice>)device{return _commands.device;}
- (NSString *)label{return _label;}
- (void)setLabel:(NSString *)label{NSString *next=[label copy];[_label release];_label=next;}
- (void)endEncoding
{
    if(_ended)[NSException raise:NSInternalInconsistencyException format:@"Metal compute encoder already ended"];
    _ended=YES;[_bindings removeAllObjects];[_textures removeAllObjects];[_samplers removeAllObjects];[_pipeline release];_pipeline=nil;[_commands finishEncoder];
}
- (void)setComputePipelineState:(id<MTLComputePipelineState>)pipeline
{if(_ended || ![pipeline isKindOfClass:[SweetMTLComputePipeline class]] || pipeline.device!=self.device)[NSException raise:NSInvalidArgumentException format:@"Invalid Metal compute pipeline owner"];
    [pipeline retain];[_pipeline release];_pipeline=(SweetMTLComputePipeline *)pipeline;}
- (void)setBuffer:(id<MTLBuffer>)buffer offset:(NSUInteger)offset atIndex:(NSUInteger)index
{
    if(_ended)[NSException raise:NSInvalidArgumentException format:@"Metal compute encoder ended"];
    if(!sweet_metal_compute_slot_valid(index,SWEET_MTL_COMPUTE_MAX_BUFFERS))return;
    if(buffer && (![buffer isKindOfClass:[SweetMTLBuffer class]] || buffer.device!=self.device || offset>=buffer.length || (offset&3)))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal compute buffer range/owner"];
    @autoreleasepool{if(buffer)_bindings[@(index)]=@{@"buffer":buffer,@"offset":@(offset)};else [_bindings removeObjectForKey:@(index)];}
}
- (void)setBytes:(const void *)bytes length:(NSUInteger)length atIndex:(NSUInteger)index
{
    if(_ended)[NSException raise:NSInvalidArgumentException format:@"Metal compute encoder ended"];
    uint32_t allocLen=0;
    int action=sweet_metal_compute_inline_bytes_align(bytes,length,index,&allocLen);
    if(action<0)return;
    if(action==0){@autoreleasepool{[_bindings removeObjectForKey:@(index)];}return;}
    uint8_t padded[SWEET_MG_INLINE_BYTES_MAX];
    memset(padded,0,allocLen);
    memcpy(padded,bytes,length);
    id<MTLBuffer> tmp=[self.device newBufferWithBytes:padded length:allocLen options:MTLResourceStorageModeShared];
    if(!tmp)[NSException raise:NSInternalInconsistencyException format:@"Metal compute inline bytes allocation failed"];
    [self setBuffer:tmp offset:0 atIndex:index];
    [tmp release];
}
- (void)setBuffers:(const id<MTLBuffer> *)buffers offsets:(const NSUInteger *)offsets withRange:(NSRange)range
{
    if(_ended)[NSException raise:NSInvalidArgumentException format:@"Metal compute encoder ended"];
    uint32_t start=0,count=0;
    if(!sweet_metal_compute_clamp_range(range.location,range.length,SWEET_MTL_COMPUTE_MAX_BUFFERS,&start,&count) || !buffers || !offsets)return;
    for(uint32_t i=0;i<count;++i)[self setBuffer:buffers[i] offset:offsets[i] atIndex:(NSUInteger)(start+i)];
}
- (void)setBufferOffset:(NSUInteger)offset atIndex:(NSUInteger)index
{
    if(_ended)[NSException raise:NSInvalidArgumentException format:@"Metal compute encoder ended"];
    if(!sweet_metal_compute_slot_valid(index,SWEET_MTL_COMPUTE_MAX_BUFFERS))return;
    NSDictionary *entry=_bindings[@(index)];
    if(entry)[self setBuffer:entry[@"buffer"] offset:offset atIndex:index];
}
- (void)setThreadgroupMemoryLength:(NSUInteger)length atIndex:(NSUInteger)index
{
    if(_ended || !sweet_metal_threadgroup_memory_valid((uint64_t)length,(uint64_t)index,SWEET_MTL_FD540_MAX_THREADGROUP_MEM_BYTES))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal compute threadgroup memory length/index"];
}
- (void)useResource:(id<MTLResource>)resource usage:(MTLResourceUsage)usage{(void)resource;(void)usage;}
- (void)useResources:(const id<MTLResource> *)resources count:(NSUInteger)count usage:(MTLResourceUsage)usage{(void)resources;(void)count;(void)usage;}
- (void)useHeap:(id<MTLHeap>)heap{(void)heap;}
- (void)useHeaps:(const id<MTLHeap> *)heaps count:(NSUInteger)count{(void)heaps;(void)count;}
- (void)memoryBarrierWithScope:(MTLBarrierScope)scope{(void)scope;}
- (void)memoryBarrierWithResources:(const id<MTLResource> *)resources count:(NSUInteger)count{(void)resources;(void)count;}
- (void)pushDebugGroup:(NSString *)string{(void)string;}
- (void)popDebugGroup{}
- (void)insertDebugSignpost:(NSString *)string{(void)string;}
- (void)setTexture:(id<MTLTexture>)texture atIndex:(NSUInteger)index
{
    if(_ended)[NSException raise:NSInvalidArgumentException format:@"Metal compute encoder ended"];
    if(!sweet_metal_compute_slot_valid(index,SWEET_MTL_COMPUTE_MAX_TEXTURES))return;
    if(texture){
        Class texCls=objc_lookUpClass("SweetMTLTexture");
        if(!texCls || ![texture isKindOfClass:texCls] || texture.device!=self.device ||
           texture.storageMode==MTLStorageModeMemoryless ||
           (texture.usage && !(texture.usage&(MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite))))
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal compute texture owner/usage"];
        @autoreleasepool{_textures[@(index)]=texture;}
    }else{
        @autoreleasepool{[_textures removeObjectForKey:@(index)];}
    }
}
- (void)setTextures:(const id<MTLTexture> *)textures withRange:(NSRange)range
{
    if(_ended)[NSException raise:NSInvalidArgumentException format:@"Metal compute encoder ended"];
    uint32_t start=0,count=0;
    if(!sweet_metal_compute_clamp_range(range.location,range.length,SWEET_MTL_COMPUTE_MAX_TEXTURES,&start,&count) || !textures)return;
    for(uint32_t i=0;i<count;++i)[self setTexture:textures[i] atIndex:(NSUInteger)(start+i)];
}
- (void)setSamplerState:(id<MTLSamplerState>)sampler atIndex:(NSUInteger)index
{
    if(_ended)[NSException raise:NSInvalidArgumentException format:@"Metal compute encoder ended"];
    if(!sweet_metal_compute_slot_valid(index,SWEET_MTL_COMPUTE_MAX_SAMPLERS))return;
    if(sampler){
        Class smpCls=objc_lookUpClass("SweetMTLSampler");
        if(!smpCls || ![sampler isKindOfClass:smpCls] || sampler.device!=self.device)
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal compute sampler owner"];
        @autoreleasepool{_samplers[@(index)]=sampler;}
    }else{
        @autoreleasepool{[_samplers removeObjectForKey:@(index)];}
    }
}
- (void)setSamplerStates:(const id<MTLSamplerState> *)samplers withRange:(NSRange)range
{
    if(_ended)[NSException raise:NSInvalidArgumentException format:@"Metal compute encoder ended"];
    uint32_t start=0,count=0;
    if(!sweet_metal_compute_clamp_range(range.location,range.length,SWEET_MTL_COMPUTE_MAX_SAMPLERS,&start,&count) || !samplers)return;
    for(uint32_t i=0;i<count;++i)[self setSamplerState:samplers[i] atIndex:(NSUInteger)(start+i)];
}
- (void)setSamplerState:(id<MTLSamplerState>)sampler lodMinClamp:(float)lodMinClamp lodMaxClamp:(float)lodMaxClamp atIndex:(NSUInteger)index
{
    if(_ended || !sweet_metal_sampler_lod_clamp_valid(lodMinClamp,lodMaxClamp))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal compute sampler LOD clamp"];
    [self setSamplerState:sampler atIndex:index];
}
- (void)setSamplerStates:(const id<MTLSamplerState> *)samplers lodMinClamps:(const float *)lodMinClamps lodMaxClamps:(const float *)lodMaxClamps withRange:(NSRange)range
{
    if(_ended)[NSException raise:NSInvalidArgumentException format:@"Metal compute encoder ended"];
    uint32_t start=0,count=0;
    if(!sweet_metal_compute_clamp_range(range.location,range.length,SWEET_MTL_COMPUTE_MAX_SAMPLERS,&start,&count) || !samplers || !lodMinClamps || !lodMaxClamps)return;
    for(uint32_t i=0;i<count;++i)[self setSamplerState:samplers[i] lodMinClamp:lodMinClamps[i] lodMaxClamp:lodMaxClamps[i] atIndex:(NSUInteger)(start+i)];
}
- (void)setStageInRegion:(MTLRegion)region
{
    (void)region;
    if(_ended)[NSException raise:NSInvalidArgumentException format:@"Metal compute encoder ended"];
}
- (void)dispatchThreadgroups:(MTLSize)groups threadsPerThreadgroup:(MTLSize)local
{
    if(_ended || !_pipeline || !groups.width || !groups.height || !groups.depth || !local.width || !local.height || !local.depth ||
        groups.width>65535 || groups.height>65535 || groups.depth>65535 ||
        local.width>SWEET_MTL_FD540_MAX_THREADS_X || local.height>SWEET_MTL_FD540_MAX_THREADS_Y || local.depth>SWEET_MTL_FD540_MAX_THREADS_Z ||
        local.width*local.height*local.depth>SWEET_MTL_FD540_MAX_TOTAL_THREADS ||
        groups.width*groups.height*groups.depth>16777216/(local.width*local.height*local.depth))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal bounded dispatch dimensions"];
    @autoreleasepool{NSArray *g=@[@(groups.width),@(groups.height),@(groups.depth)],*l=@[@(local.width),@(local.height),@(local.depth)];
        if(![_commands appendOperation:@{@"computePipeline":_pipeline,
            @"bindings":[NSDictionary dictionaryWithDictionary:_bindings],
            @"textures":[NSDictionary dictionaryWithDictionary:_textures],
            @"samplers":[NSDictionary dictionaryWithDictionary:_samplers],
            @"groups":g,@"local":l}])
            [NSException raise:NSInvalidArgumentException format:@"Compute command buffer not writable"];
    }
}
- (void)dispatchThreads:(MTLSize)threads threadsPerThreadgroup:(MTLSize)local
{
    if(_ended || threads.width>UINT32_MAX || threads.height>UINT32_MAX || threads.depth>UINT32_MAX ||
        local.width>UINT32_MAX || local.height>UINT32_MAX || local.depth>UINT32_MAX)
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal compute thread dimensions"];
    uint32_t th[3]={(uint32_t)threads.width,(uint32_t)threads.height,(uint32_t)threads.depth};
    uint32_t lo[3]={(uint32_t)local.width,(uint32_t)local.height,(uint32_t)local.depth},gr[3]={0,0,0};
    if(!sweet_metal_rt_threads_to_groups(th,lo,gr))
        [NSException raise:NSInvalidArgumentException format:@"Invalid Metal dispatchThreads grid"];
    [self dispatchThreadgroups:MTLSizeMake(gr[0],gr[1],gr[2]) threadsPerThreadgroup:local];
}
- (void)updateFence:(id<MTLFence>)fence
{
    @autoreleasepool{
        if(!sweet_metal_rt_fence_validate(_ended?true:false,[fence isKindOfClass:[SweetMTLFence class]]?true:false,fence.device==self.device) ||
            ![_commands appendOperation:@{@"fenceUpdate":@YES,@"fence":fence,@"stages":@0}])
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal compute updateFence state/owner"];
    }
}
- (void)waitForFence:(id<MTLFence>)fence
{
    @autoreleasepool{
        if(!sweet_metal_rt_fence_validate(_ended?true:false,[fence isKindOfClass:[SweetMTLFence class]]?true:false,fence.device==self.device) ||
            ![_commands appendOperation:@{@"fenceWait":@YES,@"fence":fence,@"stages":@0}])
            [NSException raise:NSInvalidArgumentException format:@"Invalid Metal compute waitForFence state/owner"];
    }
}
- (void)doesNotRecognizeSelector:(SEL)selector
{fprintf(stderr,"SWEET METAL missing class=compute_encoder selector=%s original_exception=1\n",sel_getName(selector));[super doesNotRecognizeSelector:selector];}
@end

static id<MTLComputeCommandEncoder> create_compute_encoder(SweetMTLCommandBuffer *commands)
{return [[[SweetMTLComputeEncoder alloc] initWithCommands:commands] autorelease];}

static NSError *execute_metal_compute(NSDictionary *operation,id<MTLDevice> device,uint32_t *sequence)
{
    auto pipeline=(SweetMTLComputePipeline *)operation[@"computePipeline"];if(![pipeline isKindOfClass:[SweetMTLComputePipeline class]] || pipeline.device!=device)return metal_queue_error(@"Compute pipeline has another owner");
    NSArray *groups=operation[@"groups"],*local=operation[@"local"];if(groups.count!=3 || local.count!=3)return metal_queue_error(@"Compute dimensions missing");
    uint32_t g[3],l[3],grid[3];for(unsigned i=0;i<3;++i){g[i]=[groups[i] unsignedIntValue];l[i]=[local[i] unsignedIntValue];grid[i]=g[i]*l[i];}
    NSDictionary *bindings=operation[@"bindings"];SweetShaderBufferBinding views[SWEET_MTL_COMPUTE_MAX_BUFFERS]={};unsigned count=0;
    for(NSNumber *key in bindings){if(count>=SWEET_MTL_COMPUTE_MAX_BUFFERS || key.unsignedLongLongValue>=SWEET_MTL_COMPUTE_MAX_BUFFERS)return metal_queue_error(@"Compute binding limit");NSDictionary *value=bindings[key];
        auto buffer=(SweetMTLBuffer *)value[@"buffer"];uint64_t offset=[value[@"offset"] unsignedLongLongValue];
        if(![buffer isKindOfClass:[SweetMTLBuffer class]] || buffer.device!=device || offset>=buffer.length)return metal_queue_error(@"Compute buffer owner/range invalid");
        views[count++]={buffer->_backing.handle,key.unsignedIntValue,offset,buffer.length-offset};}
    NSDictionary *texBindings=operation[@"textures"];SweetShaderTextureBinding textures[SWEET_MTL_COMPUTE_MAX_TEXTURES]={};unsigned texCount=0;
    if(texBindings.count){
        Class texCls=objc_lookUpClass("SweetMTLTexture");
        for(NSNumber *key in texBindings){if(texCount>=SWEET_MTL_COMPUTE_MAX_TEXTURES || key.unsignedLongLongValue>=SWEET_MTL_COMPUTE_MAX_TEXTURES)return metal_queue_error(@"Compute texture binding limit");
            id<MTLTexture> texture=texBindings[key];
            if(!texCls || ![texture isKindOfClass:texCls] || texture.device!=device || texture.storageMode==MTLStorageModeMemoryless)return metal_queue_error(@"Compute texture owner invalid");
            textures[texCount++]=[(id<SweetMTLComputeTextureBinding>)texture bindingForIndex:key.unsignedIntValue stage:0];}
    }
    NSDictionary *smpBindings=operation[@"samplers"];
    if(smpBindings.count){
        Class smpCls=objc_lookUpClass("SweetMTLSampler");
        for(NSNumber *key in smpBindings){if(key.unsignedLongLongValue>=SWEET_MTL_COMPUTE_MAX_SAMPLERS)return metal_queue_error(@"Compute sampler binding limit");
            id<MTLSamplerState> sampler=smpBindings[key];
            if(!smpCls || ![sampler isKindOfClass:smpCls] || sampler.device!=device)return metal_queue_error(@"Compute sampler owner invalid");}
    }
    if(sweetgl_metal_select_backend_policy(nullptr)==SWEET_MG_BACKEND_GALLIUM){
        bool fallback=false;auto *gp=[pipeline galliumProgramForLocal:MTLSizeMake(l[0],l[1],l[2]) fallback:&fallback];
        if(gp && !fallback){
            auto rtops=sweet_metal_rt_default_ops();
            int gres=texCount
                ? sweet_metal_rt_compute_dispatch_groups_ex(&rtops,&g_sweet_metal_rt_counters,gp,views,count,textures,texCount,g,sequence)
                : sweet_metal_rt_compute_dispatch_groups(&rtops,&g_sweet_metal_rt_counters,gp,nullptr,nullptr,views,count,g,l,sequence);
            if(gres==0){sweet_metal_sys_record_hit(&g_sweet_metal_sys_counters,true);sweet_metal_sys_maybe_log();return nil;}
            sweet_metal_m7_fb_maybe_log('C',gres,0u,pipeline->_function->_name.UTF8String,"-","dispatch_fail");
            sweet_metal_sys_record_fallback(&g_sweet_metal_sys_counters,true,SWEET_MG_FB_OTHER);sweet_metal_sys_maybe_log();
        }else if(fallback){SWEET_RT_ATOMIC_INC(g_sweet_metal_rt_counters.compute_fallbacks);
            sweet_metal_sys_record_fallback(&g_sweet_metal_sys_counters,true,SWEET_MG_FB_AIR);sweet_metal_sys_maybe_log();}
    }
    if(!sweet_metal_compute_gles_fallback_allowed(count,texCount))
        return metal_queue_error(@"GLES compute fallback does not support texture bindings or >8 buffers");
    NSError *error=nil;auto program=[pipeline programForLocal:MTLSizeMake(l[0],l[1],l[2]) error:&error];if(!program)return error?:metal_queue_error(@"AIR pipeline failed");
    SWEET_RT_ATOMIC_INC(g_sweet_metal_rt_counters.compute_gles_hits);
    int result=sweetgl_metal_compute_dispatch(program,views,count,g,l,grid,sequence);
    return result?metal_queue_error([NSString stringWithFormat:@"AIR compute dispatch failed result=%d",result]):nil;
}
