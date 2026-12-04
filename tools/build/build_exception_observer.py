"""Build a separate observer and exercise the original exception chain natively."""
import argparse,hashlib,json,subprocess,sys
from pathlib import Path
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'tools'));from native_proof import validate as validate_native,header as native_header
from program_request import specification as request_specification,header as request_header
from program_cache_scope import specification as cache_scope_specification,header as cache_scope_header
from png_encoder_proof import validate as validate_png,header as png_header
from program_cache_inventory import specification as inventory_specification,header as inventory_header
from aegir_snapshot_scope import specification as aegir_scope_specification,header as aegir_scope_header
from poster_container_contract import FIELDS as container_fields,SOURCES as container_sources,validate as validate_container
p=argparse.ArgumentParser();p.add_argument('--output',required=True);p.add_argument('--metal-resources');p.add_argument('--air-fixture');p.add_argument('--render-fixture');p.add_argument('--constants-fixture');p.add_argument('--register-device',action='store_true');p.add_argument('--xr-probe',action='store_true');p.add_argument('--surface-probe',action='store_true');p.add_argument('--mip-probe',action='store_true');p.add_argument('--target-process',choices=['AegirPoster','backboardd','CollectionsPoster'],default='AegirPoster');p.add_argument('--collections-poster-observe',action='store_true');p.add_argument('--wallpaper-screenclass-shim',action='store_true');p.add_argument('--gles-ram-package');p.add_argument('--registration-only',action='store_true');p.add_argument('--native-proof');p.add_argument('--pipeline-observe',action='store_true');p.add_argument('--narrow-fixture');p.add_argument('--half-fixture');p.add_argument('--mrt-fixture');p.add_argument('--sampler-fixture');p.add_argument('--program-cache-prime',action='store_true');p.add_argument('--static-half-fixture');p.add_argument('--program-cache-export',action='store_true')
p.add_argument('--program-cache-inventory',action='store_true')
p.add_argument('--poster-config-snapshot',action='store_true')
p.add_argument('--poster-container-snapshot',action='store_true')
p.add_argument('--poster-snapshot-gate',action='store_true')
p.add_argument('--aegir-snapshot-cache-scope',action='store_true')
p.add_argument('--original-snapshot-png-export',action='store_true')
p.add_argument('--loaded-snapshot-png-export',action='store_true')
p.add_argument('--snapshot-render-queue',action='store_true')
p.add_argument('--snapshot-readback',action='store_true')
p.add_argument('--original-cg-input',action='store_true')
p.add_argument('--original-queue-retirement',action='store_true')
p.add_argument('--postdraw-observe',action='store_true');p.add_argument('--snapshot-observe',action='store_true');p.add_argument('--cif10-png-reference',action='store_true');p.add_argument('--png-filter-encoder',action='store_true');p.add_argument('--png-proof');p.add_argument('--clear-cache-probe',action='store_true');p.add_argument('--ir3-cache-probe',action='store_true');p.add_argument('--request-observe',action='store_true');p.add_argument('--quad-route-observe',action='store_true');p.add_argument('--depth32-probe',action='store_true');p.add_argument('--stencil8-probe',action='store_true');p.add_argument('--memoryless-probe',action='store_true');p.add_argument('--multisample-fixture');p.add_argument('--presentation-probe',action='store_true');a=p.parse_args()
assert not (a.poster_config_snapshot and a.poster_container_snapshot),'One metadata collector per boot'
assert not (a.poster_container_snapshot and a.program_cache_prime),'Container observation must not prime programs'
if a.memoryless_probe:assert a.stencil8_probe and a.target_process=='backboardd' and not a.registration_only
if a.presentation_probe:assert a.multisample_fixture and a.target_process=='backboardd' and not a.registration_only
if a.stencil8_probe:assert a.depth32_probe and a.target_process=='backboardd' and not a.registration_only
if a.depth32_probe:assert a.ir3_cache_probe and a.render_fixture and a.target_process=='backboardd' and not a.registration_only
if a.ir3_cache_probe:assert a.clear_cache_probe and a.constants_fixture and a.target_process=='backboardd' and not a.registration_only
if a.clear_cache_probe:assert a.target_process=='backboardd' and a.mrt_fixture and a.static_half_fixture and not a.registration_only
if a.pipeline_observe:assert a.registration_only and a.target_process=='AegirPoster'
if a.postdraw_observe:assert a.registration_only and a.pipeline_observe and a.target_process=='AegirPoster'
if a.snapshot_observe:assert a.postdraw_observe
if a.request_observe:assert a.registration_only and a.postdraw_observe and a.target_process=='AegirPoster'
if a.quad_route_observe:assert a.request_observe and a.snapshot_observe
if a.poster_snapshot_gate:assert a.registration_only and a.snapshot_observe and a.target_process=='AegirPoster'
if a.aegir_snapshot_cache_scope:assert a.registration_only and a.snapshot_observe and a.png_filter_encoder
if a.original_snapshot_png_export:assert a.registration_only and a.postdraw_observe and a.snapshot_observe
if a.loaded_snapshot_png_export:assert a.poster_snapshot_gate and not a.original_snapshot_png_export
if a.snapshot_render_queue:assert a.registration_only and a.snapshot_observe and a.aegir_snapshot_cache_scope
if a.snapshot_readback:assert a.snapshot_render_queue
if a.original_cg_input:assert a.snapshot_readback
if a.original_queue_retirement:assert a.snapshot_render_queue
if a.cif10_png_reference:assert a.target_process=='backboardd' and a.static_half_fixture and not a.registration_only and not a.program_cache_export and (not a.program_cache_prime or a.program_cache_inventory)
if a.png_filter_encoder:assert a.registration_only and a.postdraw_observe and a.png_proof and not a.cif10_png_reference
else:assert not a.png_proof
if a.program_cache_prime:assert a.target_process=='backboardd' and a.sampler_fixture and not a.registration_only and a.program_cache_inventory,'New primers require actual before/after cache inventory'
if a.program_cache_inventory:assert a.target_process=='backboardd' and a.presentation_probe and a.cif10_png_reference and not a.registration_only,'Inventory follows complete native21 and PNG6'
if a.poster_config_snapshot:assert a.target_process=='backboardd' and a.presentation_probe and a.cif10_png_reference and not a.registration_only,'Metadata snapshot follows complete native21 and PNG6'
if a.poster_container_snapshot:assert a.target_process=='backboardd' and a.presentation_probe and a.cif10_png_reference and not a.registration_only,'Container snapshot follows complete native21 and PNG6'
if a.program_cache_export:assert a.target_process=='backboardd' and a.static_half_fixture and not a.registration_only and not a.program_cache_prime
if a.collections_poster_observe:assert a.registration_only and a.target_process=='CollectionsPoster'
if a.wallpaper_screenclass_shim:assert a.collections_poster_observe and a.registration_only and a.target_process=='CollectionsPoster'
if a.registration_only:
    assert a.target_process in ('AegirPoster','CollectionsPoster') and a.metal_resources and a.native_proof
    assert a.register_device or (a.collections_poster_observe and a.target_process=='CollectionsPoster')
    assert not any((a.air_fixture,a.render_fixture,a.constants_fixture,a.xr_probe,a.surface_probe,a.mip_probe,a.narrow_fixture,a.half_fixture,a.mrt_fixture,a.sampler_fixture,a.static_half_fixture)),'Short registration must not rerun long probes'
else:assert not a.native_proof,'Native proof is only for short registration'
if a.target_process=='backboardd':
    assert a.metal_resources and a.air_fixture and a.render_fixture and a.constants_fixture and a.xr_probe and a.surface_probe and a.mip_probe and a.gles_ram_package and not a.register_device,'Background target requires the complete native suite and its exact GLES package, and cannot register Aegir'
out=Path(a.output).absolute();assert out.is_relative_to(root/'build') and not out.exists();out.mkdir(parents=True)
source=root/'gpu/diagnostics/exception_observe.m';before=source.read_bytes()
(out/'source.m').write_bytes(before)
headers=['gpu/diagnostics/MetalRuntimeObserve.h','gpu/diagnostics/MetalProbeStartup.h','gpu/sweetgl/LogWriteAll.h']
if a.target_process=='backboardd':headers+=['gpu/sweetgl/sweetgl.h']
if a.pipeline_observe:headers+=['gpu/diagnostics/MetalPipelineObserve.h']
if a.postdraw_observe:headers+=['gpu/diagnostics/PostDrawObserve.h']
if a.snapshot_observe:headers+=['gpu/diagnostics/SnapshotMethodObserve.h']
if a.request_observe:headers+=['gpu/diagnostics/MetalRequestObserve.h']
if a.quad_route_observe:headers+=['gpu/diagnostics/QuadRouteObserve.h','gpu/diagnostics/PosterStateObserve.h']
if a.poster_snapshot_gate:headers+=['gpu/diagnostics/PosterSnapshotGateObserve.h']
if a.aegir_snapshot_cache_scope:headers+=['gpu/compat/AegirSnapshotCacheScope.h','tools/aegir_snapshot_scope.py']
if a.original_snapshot_png_export:headers+=['gpu/diagnostics/OriginalSnapshotPNGExport.h']
if a.loaded_snapshot_png_export:headers+=['gpu/diagnostics/OriginalSnapshotPNGExport.h','gpu/diagnostics/LoadedSnapshotPNGExport.h']
if a.snapshot_render_queue:headers+=['gpu/diagnostics/SnapshotRenderQueueObserve.h']
if a.snapshot_readback:headers+=['gpu/diagnostics/SnapshotReadbackObserve.h']
if a.original_cg_input:headers+=['gpu/diagnostics/OriginalCGInputObserve.h']
if a.png_filter_encoder:headers+=['gpu/compat/PNGImageIOEncoder.h','gpu/compat/PNGImageDispatch.h','tools/png_encoder_proof.py']
if a.cif10_png_reference:
    headers+=['gpu/diagnostics/CIF10PNGReferenceProbe.h','gpu/diagnostics/CIF10ExportWait.h','gpu/diagnostics/CIF10VImageCompare.h','gpu/diagnostics/CIF10PNGFilterCompare.h','gpu/compat/PNGImageIOEncoder.h']
    png_source_sha=hashlib.sha256((root/'gpu/compat/PNGImageIOEncoder.h').read_bytes()).hexdigest()
if a.program_cache_export:headers+=['gpu/diagnostics/ProgramRequestExport.h','gpu/sweetgl/ProgramCacheCodec.h','gpu/sweetgl/MetalShaderAPI.h','tools/program_request.py']
resource_manifest=None
multisample_fixture_manifest=None
cache_scope=None
fixture_manifest=None
render_fixture_manifest=None
constants_fixture_manifest=None
narrow_fixture_manifest=None
half_fixture_manifest=None
mrt_fixture_manifest=None
sampler_fixture_manifest=None
static_half_fixture_manifest=None
native_proof=None
aegir_scope=None
if a.metal_resources:
    resources=Path(a.metal_resources).resolve();assert resources.is_relative_to(root/'build')
    resource_manifest=json.loads((resources/'manifest.json').read_bytes())
    assert resource_manifest['only_explicit_resource_factory'] and resource_manifest['system_Metal_plugin_not_advertised']
    if resource_manifest.get('native_Clear_shader_cache'):
        assert a.registration_only or a.clear_cache_probe,'New Clear cache needs its own repeated original-page GPU probe'
    if a.clear_cache_probe:assert resource_manifest.get('native_Clear_shader_cache')
    if resource_manifest.get('native_IR3_variant_cache'):assert a.registration_only or a.ir3_cache_probe,'New IR3 cache needs its own original-byte hardware probe'
    if resource_manifest.get('native_depth32_attachment'):assert a.registration_only or a.depth32_probe,'New depth32 needs its own original-page GPU/guard/compare probe'
    if resource_manifest.get('native_stencil8_attachment'):assert a.registration_only or a.stencil8_probe,'New stencil8 needs its own original-page GPU/mask/guard probe'
    if resource_manifest.get('native_memoryless_attachments'):assert a.registration_only or a.memoryless_probe,'New Memoryless needs its own transient page GPU/isolation/guard probe'
    if resource_manifest.get('native_multisample_attachments'):assert a.registration_only or a.multisample_fixture,'New MSAA needs its own original sample/resolve/guard probe'
    if resource_manifest.get('native_drawable_presentation'):assert a.registration_only or a.presentation_probe,'New drawable presentation needs its own real CAMetalLayer/IOSurface/GPU proof'
    if a.ir3_cache_probe:assert resource_manifest.get('native_IR3_variant_cache')
    assert hashlib.sha256((resources/'MetalResources.dylib').read_bytes()).hexdigest()==resource_manifest['library_sha256']
    if resource_manifest.get('requires_source_scoped_cache'):
        cache_scope=cache_scope_specification(resource_manifest)
        scope_header=cache_scope_header(cache_scope)
        (out/'ProgramCacheScopeIdentity.h').write_bytes(scope_header)
        cache_scope['identity_header_sha256']=hashlib.sha256(scope_header).hexdigest()
        headers+=['gpu/diagnostics/ProgramCacheScope.h','tools/program_cache_scope.py']
    headers+=['gpu/metal/MetalResources.h']
    if not a.registration_only:
        headers+=['gpu/diagnostics/MetalResourceProbe.h']
        if resource_manifest.get('native_blit_command_queue'):headers+=['gpu/diagnostics/MetalQueueProbe.h']
if a.registration_only:
    proof_file=Path(a.native_proof).resolve();assert proof_file.is_relative_to(root/'build')
    native_proof=validate_native(json.loads(proof_file.read_bytes()),resource_manifest)
    (out/'NativeProof.h').write_bytes(native_header(native_proof))
    if a.png_filter_encoder:
        png_file=Path(a.png_proof).resolve();assert png_file.is_relative_to(root/'build')
        png_source_sha=hashlib.sha256((root/'gpu/compat/PNGImageIOEncoder.h').read_bytes()).hexdigest()
        png_proof=validate_png(json.loads(png_file.read_bytes()),png_source_sha,resource_manifest['gles_library_sha256'],resource_manifest['library_sha256'],native_proof['kernel_sha256'])
        (out/'PNGEncoderProof.h').write_bytes(png_header(png_proof))
    if a.aegir_snapshot_cache_scope:
        aegir_scope=aegir_scope_specification(resource_manifest,png_source_sha,
            hashlib.sha256((root/'gpu/compat/AegirSnapshotCacheScope.h').read_bytes()).hexdigest(),
            hashlib.sha256((root/'gpu/diagnostics/SnapshotRenderQueueObserve.h').read_bytes()).hexdigest()
            if a.snapshot_render_queue else None,
            hashlib.sha256((root/'gpu/diagnostics/SnapshotReadbackObserve.h').read_bytes()).hexdigest()
            if a.snapshot_readback else None,
            hashlib.sha256((root/'gpu/diagnostics/OriginalCGInputObserve.h').read_bytes()).hexdigest()
            if a.original_cg_input else None)
        identity=aegir_scope_header(aegir_scope)
        (out/'AegirSnapshotScopeIdentity.h').write_bytes(identity)
        aegir_scope['identity_header_sha256']=hashlib.sha256(identity).hexdigest()
if a.air_fixture:
    assert resource_manifest and resource_manifest.get('AIR_compute_pipeline')
    fixture=Path(a.air_fixture).resolve();assert fixture.is_relative_to(root/'build')
    fixture_manifest=json.loads((fixture/'manifest.json').read_bytes())
    assert fixture_manifest['authored_semantic_fixture']
    assert hashlib.sha256((fixture/'AIRFixture.h').read_bytes()).hexdigest()==fixture_manifest['header_sha256']
    assert hashlib.sha256((fixture/'basic.metallib').read_bytes()).hexdigest()==fixture_manifest['library_sha256']
    (out/'AIRFixture.h').write_bytes((fixture/'AIRFixture.h').read_bytes())
    headers+=['gpu/diagnostics/MetalComputeProbe.h']
if a.render_fixture:
    assert resource_manifest and resource_manifest.get('native_texture_render_pipeline')
    fixture=Path(a.render_fixture).resolve();assert fixture.is_relative_to(root/'build')
    render_fixture_manifest=json.loads((fixture/'manifest.json').read_bytes())
    assert render_fixture_manifest['authored_semantic_fixture'] and render_fixture_manifest['fixture']=='render'
    assert hashlib.sha256((fixture/'AIRRenderFixture.h').read_bytes()).hexdigest()==render_fixture_manifest['header_sha256']
    assert hashlib.sha256((fixture/'render.metallib').read_bytes()).hexdigest()==render_fixture_manifest['library_sha256']
    (out/'AIRRenderFixture.h').write_bytes((fixture/'AIRRenderFixture.h').read_bytes())
    headers+=['gpu/diagnostics/MetalRenderProbe.h']
if a.constants_fixture:
    assert resource_manifest and resource_manifest.get('native_function_constants')
    fixture=Path(a.constants_fixture).resolve();assert fixture.is_relative_to(root/'build')
    constants_fixture_manifest=json.loads((fixture/'manifest.json').read_bytes())
    assert constants_fixture_manifest['authored_semantic_fixture'] and constants_fixture_manifest['fixture']=='constants'
    assert hashlib.sha256((fixture/'AIRConstantsFixture.h').read_bytes()).hexdigest()==constants_fixture_manifest['header_sha256']
    assert hashlib.sha256((fixture/'constants.metallib').read_bytes()).hexdigest()==constants_fixture_manifest['library_sha256']
    (out/'AIRConstantsFixture.h').write_bytes((fixture/'AIRConstantsFixture.h').read_bytes())
    headers+=['gpu/diagnostics/MetalConstantsProbe.h']
if a.register_device:
    assert resource_manifest and (native_proof or (render_fixture_manifest and constants_fixture_manifest))
    headers+=['gpu/diagnostics/MetalDiscoveryProbe.h']
if a.xr_probe:
    assert resource_manifest and render_fixture_manifest
    headers+=['gpu/diagnostics/MetalXRProbe.h','gpu/sweetgl/XRColourTables.h']
if a.surface_probe:
    assert resource_manifest and render_fixture_manifest
    headers+=['gpu/diagnostics/MetalSurfaceProbe.h','gpu/sweetgl/MetalBackingAPI.h']
if a.mip_probe:
    assert resource_manifest and render_fixture_manifest and resource_manifest.get('native_mipmaps')
    headers+=['gpu/diagnostics/MetalMipProbe.h','gpu/sweetgl/MetalShaderAPI.h','gpu/sweetgl/XRColourTables.h']
if a.depth32_probe:
    assert resource_manifest.get('native_depth32_attachment') and render_fixture_manifest
    headers+=['gpu/diagnostics/MetalDepth32Probe.h','gpu/diagnostics/AttachmentPageSnapshot.h']
if a.stencil8_probe:
    assert resource_manifest.get('native_stencil8_attachment') and render_fixture_manifest
    headers+=['gpu/diagnostics/MetalStencil8Probe.h']
if a.memoryless_probe:
    assert resource_manifest.get('native_memoryless_attachments') and render_fixture_manifest
    headers+=['gpu/diagnostics/MetalMemorylessProbe.h']
if a.multisample_fixture:
    assert resource_manifest.get('native_multisample_attachments') and a.memoryless_probe and a.target_process=='backboardd' and not a.registration_only
    fixture=Path(a.multisample_fixture).resolve();assert fixture.is_relative_to(root/'build')
    multisample_fixture_manifest=json.loads((fixture/'manifest.json').read_bytes())
    assert multisample_fixture_manifest['authored_semantic_fixture'] and multisample_fixture_manifest['fixture']=='multisample'
    for name,key in (('AIRMultisampleFixture.h','header_sha256'),('multisample.metallib','library_sha256')):
        assert hashlib.sha256((fixture/name).read_bytes()).hexdigest()==multisample_fixture_manifest[key]
    (out/'AIRMultisampleFixture.h').write_bytes((fixture/'AIRMultisampleFixture.h').read_bytes())
    headers+=['gpu/diagnostics/MetalMultisampleProbe.h','gpu/diagnostics/MultisampleProbeValues.h']
if a.presentation_probe:
    assert resource_manifest.get('native_drawable_presentation') and render_fixture_manifest
    headers+=['gpu/diagnostics/MetalPresentationProbe.h','gpu/metal/NativePresentation16.h']
if a.narrow_fixture:
    assert resource_manifest and resource_manifest['AIR_frontend'].get('local_narrow_conversion_adaptation')
    fixture=Path(a.narrow_fixture).resolve();assert fixture.is_relative_to(root/'build')
    narrow_fixture_manifest=json.loads((fixture/'manifest.json').read_bytes())
    assert narrow_fixture_manifest['authored_semantic_fixture'] and narrow_fixture_manifest['fixture']=='narrow'
    assert hashlib.sha256((fixture/'AIRNarrowFixture.h').read_bytes()).hexdigest()==narrow_fixture_manifest['header_sha256']
    assert hashlib.sha256((fixture/'narrow.metallib').read_bytes()).hexdigest()==narrow_fixture_manifest['library_sha256']
    (out/'AIRNarrowFixture.h').write_bytes((fixture/'AIRNarrowFixture.h').read_bytes())
    headers+=['gpu/diagnostics/MetalNarrowProbe.h','gpu/diagnostics/NarrowProbeValues.h']
if a.half_fixture:
    assert resource_manifest and resource_manifest['AIR_frontend'].get('local_half_storage_and_rounding_adaptation') and a.narrow_fixture
    fixture=Path(a.half_fixture).resolve();assert fixture.is_relative_to(root/'build')
    half_fixture_manifest=json.loads((fixture/'manifest.json').read_bytes())
    assert half_fixture_manifest['authored_semantic_fixture'] and half_fixture_manifest['fixture']=='half'
    assert hashlib.sha256((fixture/'AIRHalfFixture.h').read_bytes()).hexdigest()==half_fixture_manifest['header_sha256']
    assert hashlib.sha256((fixture/'half.metallib').read_bytes()).hexdigest()==half_fixture_manifest['library_sha256']
    (out/'AIRHalfFixture.h').write_bytes((fixture/'AIRHalfFixture.h').read_bytes())
    headers+=['gpu/diagnostics/MetalHalfProbe.h','gpu/diagnostics/HalfProbeValues.h']
if a.mrt_fixture:
    assert resource_manifest and resource_manifest.get('native_MRT_and_XR_blend') and a.half_fixture
    fixture=Path(a.mrt_fixture).resolve();assert fixture.is_relative_to(root/'build')
    mrt_fixture_manifest=json.loads((fixture/'manifest.json').read_bytes())
    assert mrt_fixture_manifest['authored_semantic_fixture'] and mrt_fixture_manifest['fixture']=='mrt'
    assert hashlib.sha256((root/mrt_fixture_manifest['source']).read_bytes()).hexdigest()==mrt_fixture_manifest['source_sha256'],'Current MRT fixture source differs from its assembled AIR'
    assert [row['name'] for row in mrt_fixture_manifest['functions']]==['mrt_position','mrt_colour','mrt_changed','mrt_eight','mrt_sample','mrt_order_position','mrt_order_colour']
    assert hashlib.sha256((fixture/'AIRMRTFixture.h').read_bytes()).hexdigest()==mrt_fixture_manifest['header_sha256']
    assert hashlib.sha256((fixture/'mrt.metallib').read_bytes()).hexdigest()==mrt_fixture_manifest['library_sha256']
    (out/'AIRMRTFixture.h').write_bytes((fixture/'AIRMRTFixture.h').read_bytes())
    headers+=['gpu/diagnostics/MetalMRTProbe.h','gpu/diagnostics/MRTProbeValues.h','gpu/sweetgl/XRColourTables.h']
if a.sampler_fixture:
    assert a.target_process=='backboardd' and a.mrt_fixture and resource_manifest.get('native_AIR_constant_samplers')
    fixture=Path(a.sampler_fixture).resolve();assert fixture.is_relative_to(root/'build')
    sampler_fixture_manifest=json.loads((fixture/'manifest.json').read_bytes())
    assert sampler_fixture_manifest['authored_semantic_fixture'] and sampler_fixture_manifest['fixture']=='sampler'
    assert hashlib.sha256((root/sampler_fixture_manifest['source']).read_bytes()).hexdigest()==sampler_fixture_manifest['source_sha256']
    assert [row['name'] for row in sampler_fixture_manifest['functions']]==['sampler_position','sampler_original','sampler_pair','sampler_lod']
    assert hashlib.sha256((fixture/'AIRSamplerFixture.h').read_bytes()).hexdigest()==sampler_fixture_manifest['header_sha256']
    assert hashlib.sha256((fixture/'sampler.metallib').read_bytes()).hexdigest()==sampler_fixture_manifest['library_sha256']
    (out/'AIRSamplerFixture.h').write_bytes((fixture/'AIRSamplerFixture.h').read_bytes())
    headers+=['gpu/diagnostics/MetalSamplerProbe.h']
if a.static_half_fixture:
    assert a.target_process=='backboardd' and a.sampler_fixture and resource_manifest.get('native_static_half_bits')
    fixture=Path(a.static_half_fixture).resolve();assert fixture.is_relative_to(root/'build')
    static_half_fixture_manifest=json.loads((fixture/'manifest.json').read_bytes())
    assert static_half_fixture_manifest['authored_semantic_fixture'] and static_half_fixture_manifest['fixture']=='static-half'
    assert hashlib.sha256((root/static_half_fixture_manifest['source']).read_bytes()).hexdigest()==static_half_fixture_manifest['source_sha256']
    assert [row['name'] for row in static_half_fixture_manifest['functions']]==['static_half']
    assert hashlib.sha256((fixture/'AIRStaticHalfFixture.h').read_bytes()).hexdigest()==static_half_fixture_manifest['header_sha256']
    assert hashlib.sha256((fixture/'static-half.metallib').read_bytes()).hexdigest()==static_half_fixture_manifest['library_sha256']
    (out/'AIRStaticHalfFixture.h').write_bytes((fixture/'AIRStaticHalfFixture.h').read_bytes())
    headers+=['gpu/diagnostics/MetalStaticHalfProbe.h']
if resource_manifest and resource_manifest.get('native_static_half_bits') and not a.registration_only:
    assert static_half_fixture_manifest,'New static-half library needs its own complete hardware probe'
if a.clear_cache_probe:headers+=['gpu/diagnostics/MetalClearCacheProbe.h','gpu/diagnostics/ClearCacheProbeValues.h']
if a.ir3_cache_probe:headers+=['gpu/diagnostics/MetalIR3CacheProbe.h']
if a.program_cache_inventory:
    headers+=['gpu/diagnostics/ProgramCacheInventory.h','gpu/sweetgl/ProgramCacheCodec.h','gpu/sweetgl/MetalShaderAPI.h','tools/program_cache_inventory.py','tools/program_request.py',
        'tools/build/test_program_cache_inventory.c','tools/build/check_program_cache_inventory.py','tools/device/program_cache_inventory_evidence.py']
if a.poster_config_snapshot:
    headers+=['gpu/diagnostics/PosterConfigSnapshot.h','gpu/sweetgl/ProgramCacheCodec.h','gpu/sweetgl/MetalShaderAPI.h',
        'tools/device/poster_config_evidence.py','tools/build/test_poster_config_snapshot.c',
        'tools/build/check_poster_config_snapshot.py','tools/build/check_poster_config_evidence.py']
if a.poster_container_snapshot:headers+=sorted(container_sources)
if a.collections_poster_observe:headers+=['gpu/diagnostics/CollectionsPosterObserve.h','tools/build/test_collections_poster_observe.m','tools/device/collections_poster_evidence.py']
headers=list(dict.fromkeys(headers))
request_export=None
if a.program_cache_export:
    export_ram=json.loads((Path(a.gles_ram_package)/'manifest.json').read_bytes())
    request_export=request_specification(export_ram,framing_revision=2)
    request_identity=request_header(request_export)
    (out/'ProgramRequestIdentity.h').write_bytes(request_identity)
    request_export['identity_header_sha256']=hashlib.sha256(request_identity).hexdigest()
cache_inventory=None
if a.program_cache_inventory:
    inventory_ram=json.loads((Path(a.gles_ram_package)/'manifest.json').read_bytes())
    cache_inventory=inventory_specification(inventory_ram,resource_manifest,prime=a.program_cache_prime)
    identity=inventory_header(cache_inventory)
    (out/'ProgramCacheInventoryIdentity.h').write_bytes(identity)
    cache_inventory['identity_header_sha256']=hashlib.sha256(identity).hexdigest()
source_files={str(source.relative_to(root)):hashlib.sha256(before).hexdigest()}
for name in headers:
    data=(root/name).read_bytes();(out/Path(name).name).write_bytes(data)
    source_files[name]=hashlib.sha256(data).hexdigest()
def run(argv,name):
    result=subprocess.run(list(map(str,argv)),capture_output=True,text=True)
    (out/(name+'.log')).write_text(result.stdout+result.stderr)
    assert result.returncode==0,result.stdout+result.stderr
    return result.stdout
run(['clang','-DLILAC_EXCEPTION_TEST=1','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined',
     source,'-framework','Foundation','-o',out/'test_observer'],'host-compile')
test=run([out/'test_observer'],'host-test')
assert test.count('SWEET EXCEPTION begin call=')==16 and 'PASS' in test
assert 'reason="line1 line2"' in test
assert test.count('SWEET METAL uniform call=')==32 and 'renderer ABI, nil/device metadata' in test
assert 'device_nil=1 device_class=nil new_buffer_method=0' in test
assert 'device_nil=0 device_class=NUNITestDevice new_buffer_method=1' in test
assert 'class=MetalABIHostFixture present=1 limits_bytes=264 limits_alignment=8 limits_bounded=1' in test
assert 'owner=device_base selector=initWithAcceleratorPort: present=1 types_hex=' in test
assert 'SWEET METAL ABI end methods=22 metadata_only=1 instances_created=0 gpu_operations=0' in test
run(['clang','-O1','-g','-fsanitize=address,undefined',root/'tools/build/test_metal_startup.c','-lpthread','-o',out/'test_startup'],'startup-host-compile')
assert 'PASS' in run([out/'test_startup'],'startup-host-test')
if cache_scope:
    run(['clang','-O1','-g','-fsanitize=address,undefined',root/'tools/build/test_program_cache_scope.c','-o',out/'test_cache_scope'],'cache-scope-host-compile')
    assert 'PASS' in run([out/'test_cache_scope'],'cache-scope-host-test')
if a.depth32_probe:
    run(['clang','-O1','-g','-fsanitize=address,undefined',root/'tools/build/test_attachment_page_snapshot.c',
        '-o',out/'test_attachment_snapshot'],'attachment-snapshot-host-compile')
    snapshot=run([out/'test_attachment_snapshot'],'attachment-snapshot-host-test')
    assert 'Attachment page snapshot host PASS:' in snapshot
    sys.path.insert(0,str(root/'tools/device'))
    from attachment_snapshot_evidence import decode as decode_attachment_snapshot
    pages=decode_attachment_snapshot(snapshot);page=pages[('msaa',17,11)]
    assert len(pages)==1 and page['bytes']==bytes((i*17+3)&255 for i in range(4096))
if a.program_cache_export:
    run(['clang','-O1','-g','-fsanitize=address,undefined',root/'tools/build/test_program_request_export.c','-o',out/'test_request_export'],'request-export-host-compile')
    assert 'PASS' in run([out/'test_request_export'],'request-export-host-test')
if a.program_cache_inventory:
    run(['clang','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',root/'tools/build/test_program_cache_inventory.c',
        '-o',out/'test_cache_inventory'],'cache-inventory-host-compile')
    inventory_test=run([out/'test_cache_inventory',out/'cache-inventory-host-fixtures'],'cache-inventory-host-test')
    assert 'Cache inventory host PASS:' in inventory_test
    run([sys.executable,'-B',root/'tools/build/check_program_cache_inventory.py','--transcript',out/'cache-inventory-host-test.log',
        '--output',out/'cache-inventory-host-evidence.json'],'cache-inventory-decoder-host-test')
if a.pipeline_observe:
    run(['clang','-O1','-g','-fsanitize=address,undefined',root/'tools/build/test_metal_pipeline_observe.m','-framework','Foundation','-framework','Metal','-o',out/'test_pipeline_observer'],'pipeline-host-compile')
    assert 'PASS' in run([out/'test_pipeline_observer'],'pipeline-host-test')
if a.cif10_png_reference:
    run(['clang','-std=c11','-O1','-g','-Wall','-Wextra','-Werror','-fsanitize=address,undefined',
        root/'tools/build/test_cif10_export_wait.c','-o',out/'test_cif10_wait'],'cif10-wait-host-compile')
    assert 'CIF10 export pacing PASS:' in run([out/'test_cif10_wait'],'cif10-wait-host-test')
    run(['clang','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined',root/'tools/build/test_cif10_png_reference.m',
        '-framework','Foundation','-framework','CoreGraphics','-framework','ImageIO','-framework','Accelerate','-o',out/'test_cif10_png_reference'],'cif10-reference-host-compile')
    assert 'CIF10 PNG reference PASS:' in run([out/'test_cif10_png_reference'],'cif10-reference-host-test')
if a.png_filter_encoder:
    run(['clang','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined',root/'tools/build/test_png_image_dispatch.m',
        '-framework','Foundation','-framework','CoreGraphics','-framework','ImageIO','-o',out/'test_png_image_dispatch'],'png-dispatch-host-compile')
    assert 'PNG image dispatch PASS:' in run([out/'test_png_image_dispatch'],'png-dispatch-host-test')
    run(['clang','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined','-I',out,root/'tools/build/test_png_postdraw_encoder.m',
        '-framework','Foundation','-framework','CoreGraphics','-framework','ImageIO','-framework','ColorSync','-o',out/'test_png_postdraw_encoder'],'png-composition-host-compile')
    assert 'PNG postdraw encoder composition PASS:' in run([out/'test_png_postdraw_encoder'],'png-composition-host-test')
if a.postdraw_observe:
    run(['clang','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined',root/'tools/build/test_postdraw_observe.m',
        '-framework','Foundation','-framework','CoreGraphics','-framework','ImageIO','-framework','ColorSync',
        '-o',out/'test_postdraw_observer'],'postdraw-host-compile')
    postdraw_test=run([out/'test_postdraw_observer'],'postdraw-host-test')
    assert 'postdraw observer PASS:' in postdraw_test
    assert postdraw_test.count('SWEET POSTDRAW BEGIN ')==64 and postdraw_test.count('SWEET POSTDRAW END ')==64
    run(['clang','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined',root/'tools/build/test_png_input_observe.m',
        '-framework','Foundation','-framework','CoreGraphics','-framework','ImageIO','-framework','ColorSync',
        '-o',out/'test_png_input_observer'],'png-input-host-compile')
    assert 'PNG input observer PASS:' in run([out/'test_png_input_observer'],'png-input-host-test')
if a.snapshot_observe:
    run(['clang','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined',root/'tools/build/test_snapshot_method_observe.m',
        '-framework','Foundation','-framework','Metal','-framework','CoreGraphics','-framework','ImageIO','-framework','ColorSync',
        '-o',out/'test_snapshot_method_observer'],'snapshot-method-host-compile')
    snapshot_test=run([out/'test_snapshot_method_observer'],'snapshot-method-host-test')
    assert 'snapshot method observer PASS:' in snapshot_test
    assert snapshot_test.count('SWEET POSTDRAW BEGIN ')==64 and snapshot_test.count('SWEET POSTDRAW END ')==64
if a.request_observe:
    run(['clang','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined',root/'tools/build/test_metal_request_observe.m',
        '-framework','Foundation','-framework','QuartzCore','-o',out/'test_request_observer'],'request-host-compile')
    assert 'Metal request observer PASS:' in run([out/'test_request_observer'],'request-host-test')
if a.quad_route_observe:
    run(['clang','-fblocks','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',root/'tools/build/test_quad_route_observe.m',
        '-framework','Foundation','-framework','CoreGraphics','-o',out/'test_quad_route_observer'],'quad-route-host-compile')
    assert 'Quad route observer PASS:' in run([out/'test_quad_route_observer'],'quad-route-host-test')
    run(['clang','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',root/'tools/build/test_poster_state_observe.m',
        '-framework','Foundation','-o',out/'test_poster_state_observer'],'poster-state-host-compile')
    assert 'Poster state observer PASS:' in run([out/'test_poster_state_observer'],'poster-state-host-test')
if a.poster_snapshot_gate:
    run(['clang','-fblocks','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',
        root/'tools/build/test_poster_snapshot_gate.m','-framework','Foundation','-framework','CoreGraphics',
        '-o',out/'test_poster_snapshot_gate'],'poster-snapshot-gate-host-compile')
    gate_test=run([out/'test_poster_snapshot_gate'],'poster-snapshot-gate-host-test')
    assert 'poster snapshot gate PASS:' in gate_test
    gate_rows=gate_test.splitlines();refusals=[i for i,line in enumerate(gate_rows) if line.startswith('SWEET PSG METHOD ') and 'installed=0' in line]
    assert len(refusals)==3 and refusals==list(range(refusals[0],refusals[0]+3))
    sys.path.insert(0,str(root/'tools/device'))
    from poster_snapshot_gate_evidence import inspect as inspect_gate
    checked_gate=inspect_gate('\n'.join(gate_rows[:refusals[0]]),'',require_current=False)
    assert checked_gate['complete_calls']==21 and checked_gate['complete_replies']==5
run(['clang','-O1','-g','-fsanitize=address,undefined',root/'tools/build/test_log_write_remaining.c',
    '-o',out/'test_log_remaining'],'log-remaining-host-compile')
assert 'Process log writer PASS cases=10' in run([out/'test_log_remaining'],'log-remaining-host-test')
if a.aegir_snapshot_cache_scope:
    run(['clang','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',
        root/'tools/build/test_aegir_snapshot_cache_scope.m','-framework','Foundation',
        '-o',out/'test_aegir_snapshot_scope'],'aegir-snapshot-scope-host-compile')
    assert 'Aegir snapshot namespace PASS:' in run([out/'test_aegir_snapshot_scope',out/'aegir-scope-host-fixture'],'aegir-snapshot-scope-host-test')
if a.original_snapshot_png_export:
    run(['clang','-fblocks','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',
        root/'tools/build/test_original_snapshot_png_export.m','-framework','Foundation',
        '-lz','-o',out/'test_original_png_export'],'original-png-export-host-compile')
    assert 'original PNG export PASS:' in run([out/'test_original_png_export'],'original-png-export-host-test')
if a.loaded_snapshot_png_export:
    run(['clang','-fblocks','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',
        root/'tools/build/test_loaded_snapshot_png_export.m','-framework','Foundation',
        '-lz','-o',out/'test_loaded_png_export'],'loaded-png-export-host-compile')
    assert 'loaded snapshot PNG PASS:' in run([out/'test_loaded_png_export',out/'loaded-png-fixture'],'loaded-png-export-host-test')
if a.snapshot_render_queue:
    run(['clang',*(['-DSWEET_ORIGINAL_QUEUE_RETIREMENT_OBSERVE=1'] if a.original_queue_retirement else []),
        '-fblocks','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',
        root/'tools/build/test_snapshot_render_queue.m','-framework','Foundation','-framework','Metal',
        '-o',out/'test_snapshot_render_queue'],'snapshot-render-queue-host-compile')
    queue_text=run([out/'test_snapshot_render_queue'],'snapshot-render-queue-host-test')
    assert 'Snapshot render queue PASS:' in queue_text
    sys.path.insert(0,str(root/'tools/device'))
    from snapshot_render_queue_evidence import inspect as inspect_render_queue
    queue_report=inspect_render_queue(queue_text,'123456789abcdef0',require_retirement=a.original_queue_retirement)
    assert len(queue_report['draws'])==8 and len(queue_report['results'])==8 and queue_report['failed_commands']==(0 if a.original_queue_retirement else 8)
    if a.original_queue_retirement:assert all(r['operations']==5 and r['fence']==123 for r in queue_report['results'])
if a.snapshot_readback:
    run(['clang','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',
        root/'tools/build/test_snapshot_readback.m','-framework','Foundation','-framework','Metal',
        '-o',out/'test_snapshot_readback'],'snapshot-readback-host-compile')
    read_text=run([out/'test_snapshot_readback'],'snapshot-readback-host-test')
    assert 'Snapshot original readback PASS:' in read_text
    sys.path.insert(0,str(root/'tools/device'))
    from snapshot_readback_evidence import inspect as inspect_readback
    read_report=inspect_readback(read_text,'123456789abcdef0')
    assert len(read_report['records'])==1 and read_report['records'][0]['count']==dict(pixels=6,black=4,nonblack=2,zero_words=1)
if a.original_cg_input:
    run(['clang','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',
        root/'tools/build/test_original_cg_input.m','-framework','Foundation','-framework','CoreGraphics','-framework','Metal',
        '-o',out/'test_original_cg_input'],'original-cg-input-host-compile')
    text=run([out/'test_original_cg_input'],'original-cg-input-host-test')
    assert 'Original CGImage input PASS:' in text
    from snapshot_readback_evidence import inspect as inspect_cg_input
    report=inspect_cg_input(text,'123456789abcdef0',source='cgimage')
    assert report['records'][0]['count']==dict(pixels=6,black=4,nonblack=2,zero_words=1)
library=out/'exception_observe.dylib'
extra=[resources/'MetalResources.dylib'] if resource_manifest else []
if resource_manifest and not a.registration_only:extra+=['-DSWEET_METAL_RESOURCE_PROBE=1']
if resource_manifest and resource_manifest.get('native_blit_command_queue') and not a.registration_only:extra+=['-DSWEET_METAL_QUEUE_PROBE=1']
if a.registration_only:extra+=['-DSWEET_METAL_REGISTRY_ONLY=1','-I',out,'-framework','Metal']
if fixture_manifest:extra+=['-DSWEET_AIR_COMPUTE_PROBE=1','-I',out]
if render_fixture_manifest:extra+=['-DSWEET_AIR_RENDER_PROBE=1','-I',out,'-framework','Metal']
if constants_fixture_manifest:extra+=['-DSWEET_AIR_CONSTANTS_PROBE=1','-I',out,'-framework','Metal']
if a.register_device:extra+=['-DSWEET_METAL_DISCOVERY_PROBE=1']
if a.pipeline_observe:extra+=['-DSWEET_METAL_PIPELINE_OBSERVE=1','-framework','Metal']
if a.postdraw_observe:extra+=['-DSWEET_POSTDRAW_OBSERVE=1','-framework','UIKit','-framework','CoreGraphics','-framework','ImageIO','-framework','ColorSync']
if a.snapshot_observe:extra+=['-DSWEET_SNAPSHOT_METHOD_OBSERVE=1']
if a.request_observe:extra+=['-DSWEET_METAL_REQUEST_OBSERVE=1','-framework','QuartzCore']
if a.quad_route_observe:extra+=['-DSWEET_QUAD_ROUTE_OBSERVE=1']
if a.poster_snapshot_gate:extra+=['-DSWEET_POSTER_SNAPSHOT_GATE_OBSERVE=1','-fblocks','-framework','CoreGraphics']
if a.aegir_snapshot_cache_scope:extra+=['-DSWEET_AEGIR_SNAPSHOT_CACHE_SCOPE=1','-I',out]
if a.original_snapshot_png_export:extra+=['-DSWEET_ORIGINAL_SNAPSHOT_PNG_EXPORT=1','-fblocks','-lz']
if a.loaded_snapshot_png_export:extra+=['-DSWEET_LOADED_SNAPSHOT_PNG_EXPORT=1','-fblocks','-lz']
if a.snapshot_render_queue:extra+=['-DSWEET_SNAPSHOT_RENDER_QUEUE_OBSERVE=1','-framework','Metal']
if a.snapshot_readback:extra+=['-DSWEET_SNAPSHOT_READBACK_OBSERVE=1']
if a.original_cg_input:extra+=['-DSWEET_ORIGINAL_CG_INPUT_OBSERVE=1']
if a.original_queue_retirement:extra+=['-DSWEET_ORIGINAL_QUEUE_RETIREMENT_OBSERVE=1']
if a.png_filter_encoder:extra+=['-DSWEET_PNG_FILTER_ENCODER=1','-I',out]
if a.cif10_png_reference:extra+=['-DSWEET_CIF10_PNG_REFERENCE=1','-DSWEET_PNG_IMAGEIO_SOURCE_SHA="'+png_source_sha+'"','-framework','UIKit','-framework','CoreGraphics','-framework','ImageIO','-framework','Accelerate']
if a.xr_probe:extra+=['-DSWEET_AIR_XR_PROBE=1']
if a.surface_probe:extra+=['-DSWEET_METAL_SURFACE_PROBE=1','-framework','IOSurface']
if a.mip_probe:extra+=['-DSWEET_METAL_MIP_PROBE=1']
if narrow_fixture_manifest:extra+=['-DSWEET_AIR_NARROW_PROBE=1','-I',out]
if half_fixture_manifest:extra+=['-DSWEET_AIR_HALF_PROBE=1','-I',out]
if mrt_fixture_manifest:extra+=['-DSWEET_AIR_MRT_PROBE=1','-I',out]
if sampler_fixture_manifest:extra+=['-DSWEET_AIR_SAMPLER_PROBE=1','-I',out]
if sampler_fixture_manifest and resource_manifest.get('native_program_binary_cache'):extra+=['-DSWEET_PROGRAM_CACHE_PROBE=1']
if static_half_fixture_manifest:extra+=['-DSWEET_AIR_STATIC_HALF_PROBE=1','-I',out]
if a.clear_cache_probe:extra+=['-DSWEET_CLEAR_CACHE_PROBE=1']
if a.ir3_cache_probe:extra+=['-DSWEET_IR3_CACHE_PROBE=1']
if a.depth32_probe:extra+=['-DSWEET_METAL_DEPTH32_PROBE=1']
if a.stencil8_probe:extra+=['-DSWEET_METAL_STENCIL8_PROBE=1']
if a.memoryless_probe:extra+=['-DSWEET_METAL_MEMORYLESS_PROBE=1']
if multisample_fixture_manifest:extra+=['-DSWEET_METAL_MULTISAMPLE_PROBE=1','-I',out]
if a.presentation_probe:extra+=['-DSWEET_METAL_PRESENTATION_PROBE=1','-framework','QuartzCore']
if a.program_cache_prime:extra+=['-DSWEET_PROGRAM_CACHE_PRIME=1']
if a.program_cache_export:extra+=['-DSWEET_PROGRAM_CACHE_EXPORT=1','-I',out]
if a.poster_config_snapshot:
    run([sys.executable,'-B',root/'tools/build/check_poster_config_snapshot.py','--output',out/'poster-config-host'],'poster-config-host-check')
    run([sys.executable,'-B',root/'tools/build/check_poster_config_evidence.py','--transcript',out/'poster-config-host/run.log',
         '--output',out/'poster-config-host/decoder-proof.json'],'poster-config-decoder-check')
if a.collections_poster_observe:
    run(['clang','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',
        root/'tools/build/test_collections_poster_observe.m','-framework','Foundation','-framework','CoreGraphics','-framework','ImageIO','-framework','Metal',
        '-o',out/'test_collections_poster_observe'],'collections-poster-host-compile')
    cp_text=run([out/'test_collections_poster_observe'],'collections-poster-host-test')
    assert 'CollectionsPoster observer host PASS:' in cp_text
    sys.path.insert(0,str(root/'tools/device'))
    from collections_poster_evidence import inspect_scope as inspect_cp_scope
    cp_rep=inspect_cp_scope(cp_text,require_config=True)
    assert cp_rep['configs'][0]['revision']==2 and cp_rep['configs'][0]['installed']==18 and cp_rep['configs'][0]['interpose']==2
    assert cp_rep['counts_by_kind'].get('MTL_DEV')==1 and cp_rep['counts_by_kind'].get('CGIMGSRC')==1 and cp_rep['max_cp_line_bytes']<=200
    if a.wallpaper_screenclass_shim:
        run(['clang','-fobjc-exceptions','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',
            '-DSWEET_WALLPAPER_SCREENCLASS_SHIM=1',
            root/'tools/build/test_collections_poster_observe.m','-framework','Foundation','-framework','CoreGraphics','-framework','ImageIO','-framework','Metal',
            '-o',out/'test_collections_poster_shim'],'collections-poster-shim-host-compile')
        shim_text=run([out/'test_collections_poster_shim'],'collections-poster-shim-host-test')
        assert 'CollectionsPoster observer host PASS:' in shim_text
        shim_rep=inspect_cp_scope(shim_text,require_config=True)
        assert shim_rep['configs'][0]['revision']==3 and shim_rep['configs'][0]['installed']==19 and shim_rep['configs'][0]['interpose']==2 and shim_rep['configs'][0]['shim'] is True and shim_rep['configs'][0]['read_only'] is False
        assert shim_rep['counts_by_kind'].get('WK_LOAD')==7 and shim_rep['max_cp_line_bytes']<=200
if a.poster_container_snapshot:
    import tempfile,uuid
    fixtures=Path(tempfile.gettempdir())/('lilac-pcon-fixtures-'+uuid.uuid4().hex)
    run([sys.executable,'-B',root/'tools/build/check_poster_container_snapshot.py',
         '--output',out/'poster-container-host','--fixtures',fixtures],'poster-container-host-check')
if a.program_cache_inventory:extra+=['-DSWEET_PROGRAM_CACHE_INVENTORY=1','-I',out]
if a.poster_config_snapshot:extra+=['-DSWEET_POSTER_CONFIG_SNAPSHOT=1','-I',out]
if a.poster_container_snapshot:extra+=['-DSWEET_POSTER_CONTAINER_SNAPSHOT=1','-I',out]
if a.collections_poster_observe:extra+=['-DSWEET_COLLECTIONS_POSTER_OBSERVE=1','-DSWEET_TARGET_PROCESS_NAME="CollectionsPoster"','-framework','CoreGraphics','-framework','ImageIO','-framework','Metal']
if a.wallpaper_screenclass_shim:extra+=['-DSWEET_WALLPAPER_SCREENCLASS_SHIM=1']
if cache_scope:extra+=['-DSWEET_PROGRAM_CACHE_SCOPE=1','-I',out]
if a.target_process=='backboardd':
    gles=Path(a.gles_ram_package).resolve();assert gles.is_relative_to(root/'build')
    gm=json.loads((gles/'manifest.json').read_bytes())
    assert gm['library_sha256']==resource_manifest['gles_library_sha256']==hashlib.sha256((gles/'sweetgl.dylib').read_bytes()).hexdigest()
    extra+=['-DSWEET_METAL_BACKGROUND_PROBE=1',gles/'sweetgl.dylib']
run(['xcrun','--sdk','iphoneos','clang','-arch','arm64','-miphoneos-version-min=16.0',
    '-fobjc-exceptions','-O2','-dynamiclib',source,'-framework','Foundation',
    '-Wl,-not_for_dyld_shared_cache','-install_name','/dev/sglram/e','-o',library,*extra],'ios-compile')
run(['codesign','-f','-s','-',library],'codesign');run(['codesign','--verify',library],'verify-signature')
assert source.read_bytes()==before
manifest=dict(source='gpu/diagnostics/exception_observe.m',source_sha256=hashlib.sha256(before).hexdigest(),
    library_sha256=hashlib.sha256(library.read_bytes()).hexdigest(),library_bytes=library.stat().st_size,
    native_original_chain_and_bound_test_passed=True,host_asan_ubsan_passed=True,
    original_exception_behavior_preserved=True,target_process=a.target_process,observations_max=16,device_operations=0)
if a.target_process=='AegirPoster':manifest.update(renderer_abi_and_device_observer_test_passed=True,renderer_observations_max=32,
    metadata_only_no_buffer_allocation=True,original_renderer_return_and_exception_preserved=True)
manifest.update(source_files=source_files,runtime_Metal_ABI_methods=22,metadata_observer_no_device_calls_test_passed=True)
if a.poster_config_snapshot:manifest.update(poster_config_snapshot_revision=1,poster_config_snapshot_roots=5,
    poster_config_snapshot_max_bytes=131072,poster_config_snapshot_readonly=True,
    poster_config_snapshot_after_native21_PNG6=True,poster_config_snapshot_changes_UI_policy=False,
    poster_config_snapshot_host_FS_and_decoder_checked=True)
if a.poster_container_snapshot:manifest.update(container_fields)
if cache_inventory:manifest.update(program_cache_inventory=cache_inventory,
    cache_inventory_host_asan_ubsan_and_actual_C_decoder_passed=True,
    cache_inventory_host_test_source_sha256=hashlib.sha256((root/'tools/build/test_program_cache_inventory.c').read_bytes()).hexdigest(),
    cache_inventory_decoder_source_sha256=hashlib.sha256((root/'tools/device/program_cache_inventory_evidence.py').read_bytes()).hexdigest(),
    cache_inventory_after_complete_native21_PNG6=True,empty_primer_not_dispatched=True)
if a.depth32_probe:manifest.update(attachment_failure_snapshot_revision=1,attachment_failure_snapshot_chunk_bytes=24,
    attachment_failure_snapshot_max_page_bytes=4096,attachment_failure_snapshot_author_pages_only=True,
    attachment_failure_snapshot_retired_pages_readonly=True,attachment_failure_snapshot_does_not_change_verdict=True)
manifest.update(probe_startup_revision=1,actual_startup_readiness_host_asan_ubsan_passed=True,startup_host_source_sha256=hashlib.sha256((root/'tools/build/test_metal_startup.c').read_bytes()).hexdigest())
manifest.update(observer_log_write_revision=1,observer_log_partial_EINTR_errno_host_passed=True,
    observer_log_write_failures_checked=True,observer_log_summary_revision=1,
    observer_log_host_source_sha256=hashlib.sha256((root/'tools/build/test_log_write_remaining.c').read_bytes()).hexdigest())
if a.target_process=='backboardd':manifest.update(background_full_suite=True,waits_for_same_process_GLES_suite=True,original_Aegir_not_modified_or_registered=True)
if a.cif10_png_reference:manifest.update(cif10_PNG_reference=True,cif10_reference_revision=3,cif10_reference_cases=6,
    cif10_export_pacing_revision=3,cif10_export_pacing_microseconds=15000,cif10_export_ranges_emitted_once=True,
    cif10_export_remaining_time_EINTR_and_failure_host_passed=True,
    cif10_export_wait_host_source_sha256=hashlib.sha256((root/'tools/build/test_cif10_export_wait.c').read_bytes()).hexdigest(),
    cif10_reference_author_pixels_only=True,cif10_reference_original_UIImage_API=True,cif10_reference_converter_not_installed=True,
    cif10_reference_host_fixture_bounds_nil_throw_input_passed=True,cif10_reference_PNG_exports=True,
    cif10_reference_vImage_modes=2,cif10_reference_vImage_guard_buffer_host_passed=True,
    cif10_reference_filter_policies=3,cif10_reference_lossless_filter_compare=True,cif10_reference_candidate_differences_telemetry=True,
    png_imageio_encoder_source_sha256=png_source_sha,cif10_reference_shared_encoder=True,
    cif10_reference_host_test_source_sha256=hashlib.sha256((root/'tools/build/test_cif10_png_reference.m').read_bytes()).hexdigest())
if resource_manifest:manifest.update(metal_resources=resource_manifest)
if resource_manifest and not a.registration_only:manifest.update(metal_resource_probe=True,
    metadata_and_resource_probe_distinct=True,resource_probe_does_not_submit_GPU_commands=True)
if resource_manifest and resource_manifest.get('native_blit_command_queue') and not a.registration_only:
    manifest.update(metal_queue_probe=True,queue_probe_submits_actual_GPU_commands=True)
if fixture_manifest:manifest.update(AIR_compute_probe=True,AIR_fixture=fixture_manifest)
if render_fixture_manifest:
    manifest.update(AIR_render_probe=True,AIR_render_fixture=render_fixture_manifest)
    if resource_manifest.get('native_reflected_render_buffer_selection'):
        manifest.update(render_unused_buffer_binding_probe_revision=2,
            render_unused_buffer_binding_probe_vertex_slot=7,render_unused_buffer_binding_probe_fragment_slot=7,
            render_unused_buffer_binding_probe_actual_target_and_guard_bytes_required=True,
            render_pipeline_switch_retains_unused_fragment_slot0=True)
if constants_fixture_manifest:manifest.update(AIR_constants_probe=True,AIR_constants_fixture=constants_fixture_manifest)
if a.register_device:manifest.update(original_Metal_registry_probe=True,registry_probe_process=a.target_process,registry_functions_not_replaced=True)
if a.collections_poster_observe:
    manifest.update(collections_poster_observer=True,collections_poster_observer_revision=3 if a.wallpaper_screenclass_shim else 2,collections_poster_observer_readonly=not a.wallpaper_screenclass_shim,collections_poster_observer_max_line_bytes=200,collections_poster_observer_apis=19 if a.wallpaper_screenclass_shim else 18,collections_poster_observer_interpose_pairs=2,collections_poster_observer_host_asan_ubsan_passed=True,collections_poster_observer_decoder_passed=True,collections_poster_observer_host_source_sha256=hashlib.sha256((root/'tools/build/test_collections_poster_observe.m').read_bytes()).hexdigest(),collections_poster_observer_decoder_source_sha256=hashlib.sha256((root/'tools/device/collections_poster_evidence.py').read_bytes()).hexdigest())
    if a.wallpaper_screenclass_shim:
        manifest.update(wallpaper_screenclass_shim=True,wallpaper_screenclass_shim_revision=1,wallpaper_screenclass_shim_target='375w-812h@3x~iphone',
            wallpaper_screenclass_shim_selector='+[WKWallpaperBundle shouldLoadWallpaperBundleAtURL:]',wallpaper_screenclass_shim_preserves_display_geometry=True)
if a.xr_probe:manifest['AIR_XR_probe']=True
if a.surface_probe:manifest['Metal_IOSurface_probe']=True
if a.mip_probe:manifest['Metal_mipmap_probe']=True
if narrow_fixture_manifest:manifest.update(AIR_narrow_probe=True,AIR_narrow_fixture=narrow_fixture_manifest)
if half_fixture_manifest:manifest.update(AIR_half_probe=True,AIR_half_fixture=half_fixture_manifest)
if mrt_fixture_manifest:manifest.update(AIR_MRT_probe=True,AIR_MRT_fixture=mrt_fixture_manifest)
if sampler_fixture_manifest:manifest.update(AIR_sampler_probe=True,AIR_sampler_fixture=sampler_fixture_manifest)
if sampler_fixture_manifest and resource_manifest.get('native_program_binary_cache'):manifest['program_cache_probe']=True
if static_half_fixture_manifest:manifest.update(AIR_static_half_probe=True,AIR_static_half_fixture=static_half_fixture_manifest)
if a.clear_cache_probe:manifest.update(Clear_cache_probe=True,Clear_cache_phases=2,Clear_cache_targets=8,
    Clear_cache_original_bytes_guard_and_reuse_acceptance_required=True)
if a.ir3_cache_probe:manifest.update(IR3_cache_probe=True,IR3_cache_phases=3,IR3_cache_original_pages_and_restore_required=True)
if a.depth32_probe:manifest.update(depth32_probe=True,depth32_probe_phases=29,depth32_original_pages_guards_and_compare_required=True)
if a.stencil8_probe:manifest.update(stencil8_probe=True,stencil8_probe_phases=99,stencil8_original_planes_front_back_masks_and_guards_required=True)
if a.memoryless_probe:manifest.update(memoryless_probe=True,memoryless_probe_phases=8,memoryless_original_pass_pages_guards_and_two_queue_isolation_required=True)
if multisample_fixture_manifest:manifest.update(multisample_probe=True,multisample_probe_phases=18,multisample_original_samples_resolve_guards_and_queue_isolation_required=True,AIR_multisample_fixture=multisample_fixture_manifest)
if a.presentation_probe:manifest.update(presentation_probe=True,presentation_probe_phases=5,presentation_probe_lifecycle_revision=2,presentation_probe_owned_CA_transaction_and_pool_drain=True,original_CAMetalLayer_drawable_IOSurface_pixels_guard_and_GPU_retirement_required=True,
    presentation_original_20H392_QuartzCore_UUID='9e40b2eb260c3af1ae45a1a551a8c1b9',presentation_optical_and_system_UI_acceptance_pending=True)
if a.program_cache_prime:manifest['program_cache_prime']=True
if request_export:manifest['program_request_export']=request_export
if cache_scope:manifest['program_cache_scope']=cache_scope
if a.registration_only:manifest.update(registration_only=True,prior_native_hardware_proof=native_proof,long_native_probes_not_in_constructor=True,
    native_proof_header_sha256=hashlib.sha256((out/'NativeProof.h').read_bytes()).hexdigest())
if a.pipeline_observe:manifest.update(original_pipeline_observer=True,actual_factory_return_error_pointer_exception_forwarding_host_passed=True)
if a.postdraw_observe:manifest.update(original_postdraw_observer=True,postdraw_observer_revision=3 if a.png_filter_encoder else 2,postdraw_observations_max=64,
    postdraw_apis=['png','add_image','finalize','colorsync'],postdraw_return_nil_throw_errno_nesting_host_passed=True,
    postdraw_real_PNG_bytes_pixels_ICC_input_host_passed=True,postdraw_host_test_source_sha256=hashlib.sha256((root/'tools/build/test_postdraw_observe.m').read_bytes()).hexdigest(),
    postdraw_original_pixel_and_profile_options_preserved=True,postdraw_durations_inclusive_not_additive=True,
    postdraw_png_input_metadata=True,png_input_getters_exceptions_errno_host_passed=True,
    png_input_no_pixel_or_profile_reads_host_passed=True,
    png_input_host_test_source_sha256=hashlib.sha256((root/'tools/build/test_png_input_observe.m').read_bytes()).hexdigest())
if a.png_filter_encoder:manifest.update(png_filter_encoder=True,png_imageio_encoder_source_sha256=png_source_sha,
    png_encoder_prior_proof=png_proof,png_encoder_proof_header_sha256=hashlib.sha256(png_header(png_proof)).hexdigest(),
    png_encoder_fallback_nil_throw_errno_input_metadata_host_passed=True,png_encoder_preserves_pixels_profile_metadata=True,
    png_encoder_changes_only_encoding_path_and_compression=True,png_encoder_postdraw_composition_host_passed=True,
    png_encoder_host_test_source_sha256=hashlib.sha256((root/'tools/build/test_png_image_dispatch.m').read_bytes()).hexdigest())
if a.snapshot_observe:manifest.update(snapshot_method_observer=True,snapshot_method_observer_revision=1,snapshot_method_count_max=8,
    snapshot_method_apis=['pipeline','library_url','library_bundle','snapshot','wait','execute','read','read_full'],
    snapshot_method_exact_ABI_arguments_returns_errors_errno_throws_host_passed=True,
    snapshot_method_read_bytes_guards_and_ABI_owner_repeat_rejection_host_passed=True,
    snapshot_method_target_coverage_requires_actual_metadata=True,
    snapshot_method_host_test_source_sha256=hashlib.sha256((root/'tools/build/test_snapshot_method_observe.m').read_bytes()).hexdigest())
if a.request_observe:manifest.update(original_request_observer=True,request_observer_revision=2,request_methods=13,request_limit=64,
    request_original_arguments_returns_errors_throws_errno_host_passed=True,request_does_not_allocate_or_draw=True,
    request_owned_ABI_and_repeat_rejection_host_passed=True,
    request_record_max_bytes=190,request_short_framing=True,
    request_host_test_source_sha256=hashlib.sha256((root/'tools/build/test_metal_request_observe.m').read_bytes()).hexdigest())
if a.poster_snapshot_gate:manifest.update(poster_snapshot_gate_observer=True,poster_snapshot_gate_revision=2,
    poster_snapshot_gate_methods=7,poster_snapshot_gate_per_API_calls=8,poster_snapshot_gate_max_calls=56,poster_snapshot_gate_max_replies=64,
    poster_snapshot_gate_extra_getters_or_GPU_work=False,poster_snapshot_gate_original_callback_copied_and_forwarded=True,
    poster_snapshot_gate_host_ASan_UBSan_ABI_bits_nil_throw_errno_deferred_callbacks_passed=True,
    poster_snapshot_gate_actual_host_decoder_passed=True,
    poster_snapshot_gate_bounded_original_path_metadata=True,poster_snapshot_gate_path_bytes_max=256,
    poster_snapshot_gate_host_source_sha256=hashlib.sha256((root/'tools/build/test_poster_snapshot_gate.m').read_bytes()).hexdigest(),
    poster_snapshot_gate_decoder_source_sha256=hashlib.sha256((root/'tools/device/poster_snapshot_gate_evidence.py').read_bytes()).hexdigest())
if a.aegir_snapshot_cache_scope:manifest.update(aegir_snapshot_cache_scope=aegir_scope,
    aegir_snapshot_scope_exact_caller_UUID_and_preserved_old_files_host_passed=True,
    aegir_snapshot_scope_wrong_root_mode_symlink_and_other_URLs_host_passed=True,
    aegir_snapshot_scope_host_source_sha256=hashlib.sha256((root/'tools/build/test_aegir_snapshot_cache_scope.m').read_bytes()).hexdigest())
if a.original_snapshot_png_export:manifest.update(original_snapshot_PNG_export=True,original_snapshot_PNG_export_revision=2,
    original_snapshot_PNG_export_max_bytes=65536,original_snapshot_PNG_export_chunk_bytes=48,original_snapshot_PNG_export_once=True,
    original_snapshot_PNG_export_background_no_extra_draw=True,original_snapshot_PNG_export_actual_bytes_host_ASan_UBSan_passed=True,
    original_snapshot_PNG_export_codec='ZLIB1',
    original_snapshot_PNG_export_host_source_sha256=hashlib.sha256((root/'tools/build/test_original_snapshot_png_export.m').read_bytes()).hexdigest())
if a.loaded_snapshot_png_export:manifest.update(loaded_snapshot_PNG_export=True,loaded_snapshot_PNG_export_revision=2,
    loaded_snapshot_PNG_export_once=True,loaded_snapshot_PNG_export_max_bytes=65536,loaded_snapshot_PNG_export_read_only=True,
    loaded_snapshot_PNG_export_exact_path_size_signature_nofollow_host_passed=True,
    loaded_snapshot_PNG_export_codec='ZLIB1',
    loaded_snapshot_PNG_export_host_source_sha256=hashlib.sha256((root/'tools/build/test_loaded_snapshot_png_export.m').read_bytes()).hexdigest())
if a.snapshot_render_queue:manifest.update(snapshot_render_queue_observer=True,snapshot_render_queue_revision=1,
    snapshot_render_queue_draws_max=8,snapshot_render_queue_results_max=8,
    snapshot_render_queue_original_arguments_errno_throws_and_terminal_getters_host_passed=True,
    snapshot_render_queue_no_extra_GPU_work=True,
    snapshot_render_queue_actual_host_decoder_passed=True,
    snapshot_render_queue_host_source_sha256=hashlib.sha256((root/'tools/build/test_snapshot_render_queue.m').read_bytes()).hexdigest(),
    snapshot_render_queue_decoder_source_sha256=hashlib.sha256((root/'tools/device/snapshot_render_queue_evidence.py').read_bytes()).hexdigest())
if a.snapshot_readback:manifest.update(snapshot_readback_observer=True,snapshot_readback_revision=1,
    snapshot_readback_max_pixels=1048576,snapshot_readback_once_per_process=True,
    snapshot_readback_original_returned_bytes_not_changed=True,snapshot_readback_extra_GPU_work=False,
    snapshot_readback_host_ASan_UBSan_row_FNV_bounds_guards_passed=True,snapshot_readback_actual_host_decoder_passed=True,
    snapshot_readback_host_source_sha256=hashlib.sha256((root/'tools/build/test_snapshot_readback.m').read_bytes()).hexdigest(),
    snapshot_readback_decoder_source_sha256=hashlib.sha256((root/'tools/device/snapshot_readback_evidence.py').read_bytes()).hexdigest())
if a.original_cg_input:manifest.update(original_CG_input_observer=True,original_CG_input_revision=1,
    original_CG_input_provider_bytes_max=4194304,original_CG_input_once_per_process=True,
    original_CG_input_no_pixel_conversion_or_extra_GPU_work=True,original_CG_input_host_ASan_UBSan_actual_provider_passed=True,
    original_CG_input_host_source_sha256=hashlib.sha256((root/'tools/build/test_original_cg_input.m').read_bytes()).hexdigest())
if a.original_queue_retirement:manifest.update(original_queue_retirement_observer=True,original_queue_retirement_revision=1,
    original_queue_retirement_completed_fence_and_operation_count_required=True,
    original_queue_retirement_same_original_command_no_extra_GPU_work=True)
if a.quad_route_observe:manifest.update(quad_route_observer=True,quad_route_revision=5,quad_route_methods=33,
    quad_route_per_API_samples=8,quad_route_max_records=264,quad_route_record_max_bytes=190,
    quad_route_metaclass_owner_and_exact_ABI_host_passed=True,quad_route_original_nil_throws_errno_BOOL_double_block_host_passed=True,
    quad_route_reason_getter_exception_containment_host_passed=True,quad_route_no_additional_GPU_or_scene_calls=True,
    quad_route_original_scalar_and_size_bits_preserved_host_passed=True,quad_route_environment_identity_metadata=True,
    quad_route_original_renderer_environment_and_return_identity=True,
    quad_route_original_signed_mode_arguments_and_branch_calls=True,
    poster_state_observer_revision=1,poster_state_cache_slots=256,poster_state_records_max=512,
    poster_state_original_returns_no_getters_or_GPU_work=True,poster_state_coalescing_original_bits_errno_limits_host_passed=True,
    poster_state_host_test_source_sha256=hashlib.sha256((root/'tools/build/test_poster_state_observe.m').read_bytes()).hexdigest(),
    quad_route_host_test_source_sha256=hashlib.sha256((root/'tools/build/test_quad_route_observe.m').read_bytes()).hexdigest())
assert all(hashlib.sha256((root/name).read_bytes()).hexdigest()==digest for name,digest in source_files.items())
if a.poster_container_snapshot:validate_container(manifest)
(out/'manifest.json').write_bytes((json.dumps(manifest,indent=2)+'\n').encode())
print(json.dumps(manifest,indent=2))
