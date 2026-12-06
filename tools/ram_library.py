"""Byte-bound read-only RAM frontend packages, independent of the boot transport."""
import hashlib,json,struct,zlib,re
from pathlib import Path
from native_proof import validate as validate_native,header as native_header
from program_request import specification as request_specification,header as request_header
from program_cache_scope import specification as cache_scope_specification,header as cache_scope_header
from program_cache_inventory import specification as inventory_specification,header as inventory_header
from png_encoder_proof import validate as validate_png,header as png_header
from aegir_snapshot_scope import specification as aegir_scope_specification,header as aegir_scope_header
ROOT=Path(__file__).resolve().parents[1]
API='a8f1e5a6693c82fbf34c438868723bcd61cc30f1829e57f17519277dba252bb3'
HELPER='e65bdc7b70d098725918c637cc8cb1c25a8a544186d0f4468b399fda52024898'
BASELINE={'library_sha256':'9a59820c7e54b1626cacd49acb70a7d460be3c01c415a17429a2464bb5b11571',
          'library_bytes':14675424,'library_fnv64':'bb763317000ee0d7'}
def sha(data):return hashlib.sha256(data).hexdigest()
def fnv(data):
    value=14695981039346656037
    for byte in data:value=((value^byte)*1099511628211)&0xffffffffffffffff
    return f'{value:016x}'
def load(folder,expected=None):
    folder=Path(folder).resolve();assert folder.is_relative_to(ROOT/'build')
    manifest_bytes=(folder/'manifest.json').read_bytes();m=json.loads(manifest_bytes)
    assert m['read_only_verified'] and m['aliases_m_g_verified']
    helper=HELPER
    if m.get('geocompat_build_binding'):
        geo=m['geocompat_build_binding'];assert geo['revision'] in (1,2,3,4) and geo['host_ASan_UBSan_real_four_argument_provider_dispatch_passed']
        assert geo['exact_native360x640_720x1280_scale2_flat_provider'] and geo['read_only_window_safe_area_ABI_checked']
        sources={'gpu/geocompat/geocompat.mm','gpu/geocompat/test_adapter.mm','tools/build/build_geocompat_trial.py'}
        if geo['revision']>=2:
            sources|={'gpu/geocompat/log_write.c','gpu/sweetgl/LogWriteAll.h'}
            assert geo['read_only_layout_observer_revision']==geo['revision'] and geo['layout_snapshot_once_after_constructor_seconds']==120
            assert geo['host_ASan_UBSan_shared_log_writer_EINTR_partial_errno_passed'] and geo['original_icon_model_identity_ABI_host_passed']
            if geo['revision'] in (3,4):assert geo['native_root_grid_mode_control_revision']==1 and geo['original_full_folder_dock_model_ABI_host_passed']
            if geo['revision']==4:assert geo['label_ownership_capture_revision']==1 and geo['original_view_tree_ancestry_host_passed'] and geo['host_original_ancestry_wire_decoder_passed']
        assert set(geo['source_files'])==sources
        assert re.fullmatch('[0-9a-f]{64}',geo['library_sha256']) and all(re.fullmatch('[0-9a-f]{64}',x) for x in geo['source_files'].values())
        helper=geo['library_sha256']
    assert m['api_sha256']==API and m['helper_sha256']==helper
    blob=(folder/'glram.zblob').read_bytes()
    assert len(blob)==m['blob_bytes'] and sha(blob)==m['blob_sha256'] and len(blob)<=8<<20
    magic,version,header,raw_bytes,packed_bytes,raw_fnv=struct.unpack_from('<8sIIQQQ',blob)
    assert (magic,version,header)==(b'SGLZ0001',1,40)
    assert raw_bytes==m['raw_bytes']==32<<20 and packed_bytes==len(blob)-40
    decoder=zlib.decompressobj();raw=decoder.decompress(blob[40:],raw_bytes+1)
    assert len(raw)==raw_bytes and decoder.eof and not decoder.unused_data and not decoder.unconsumed_tail
    assert raw[1024:1026]==b'H+' and sha(raw)==m['raw_sha256']
    assert f'{raw_fnv:016x}'==m['raw_fnv64'] and fnv(raw)==m['raw_fnv64']
    names={'sweetgl.dylib','libglapi.0.dylib','georead.dylib'}
    if 'exception_observer' in m:
        observer=m['exception_observer'];names.add('exception_observe.dylib')
        assert observer['target_process'] in ('AegirPoster','backboardd','CollectionsPoster') and observer['observations_max']==16
        assert observer['native_original_chain_and_bound_test_passed'] and observer['host_asan_ubsan_passed']
        assert m['observer_alias_e_verified']
        assert observer['source']=='gpu/diagnostics/exception_observe.m'
        if 'renderer_observations_max' in observer:
            assert observer['renderer_observations_max']==32 and observer['renderer_abi_and_device_observer_test_passed']
            assert observer['metadata_only_no_buffer_allocation'] and observer['original_renderer_return_and_exception_preserved']
        if 'runtime_Metal_ABI_methods' in observer:
            assert observer['runtime_Metal_ABI_methods']==22 and observer['metadata_observer_no_device_calls_test_passed']
            sources={'gpu/diagnostics/exception_observe.m','gpu/diagnostics/MetalRuntimeObserve.h'}
            if observer.get('probe_startup_revision'):
                assert observer['probe_startup_revision']==1 and observer['actual_startup_readiness_host_asan_ubsan_passed']
                sources.add('gpu/diagnostics/MetalProbeStartup.h')
            if observer.get('observer_log_write_revision'):
                sources.add('gpu/sweetgl/LogWriteAll.h')
                assert observer['observer_log_write_revision']==1 and observer['observer_log_partial_EINTR_errno_host_passed']
                assert re.fullmatch('[0-9a-f]{64}',observer['observer_log_host_source_sha256'])
            if observer.get('observer_log_write_failures_checked'):
                assert observer['observer_log_write_failures_checked'] is True and observer['observer_log_summary_revision']==1
            if observer.get('original_pipeline_observer'):
                sources.add('gpu/diagnostics/MetalPipelineObserve.h')
                assert observer.get('registration_only') and observer['actual_factory_return_error_pointer_exception_forwarding_host_passed']
            if observer.get('poster_snapshot_gate_observer'):
                sources.add('gpu/diagnostics/PosterSnapshotGateObserve.h')
                assert observer.get('registration_only') and observer.get('snapshot_method_observer')
                revision=observer['poster_snapshot_gate_revision']
                assert revision in (1,2) and observer['poster_snapshot_gate_methods']==(5 if revision==1 else 7)
                assert observer['poster_snapshot_gate_per_API_calls']==8 and observer['poster_snapshot_gate_max_calls']==(40 if revision==1 else 56) and observer['poster_snapshot_gate_max_replies']==64
                assert observer['poster_snapshot_gate_extra_getters_or_GPU_work'] is False and observer['poster_snapshot_gate_original_callback_copied_and_forwarded']
                assert observer['poster_snapshot_gate_host_ASan_UBSan_ABI_bits_nil_throw_errno_deferred_callbacks_passed'] and observer['poster_snapshot_gate_actual_host_decoder_passed']
                if revision==2:
                    assert observer['poster_snapshot_gate_bounded_original_path_metadata'] and observer['poster_snapshot_gate_path_bytes_max']==256
                assert re.fullmatch('[0-9a-f]{64}',observer['poster_snapshot_gate_host_source_sha256'])
                assert re.fullmatch('[0-9a-f]{64}',observer['poster_snapshot_gate_decoder_source_sha256'])
            if observer.get('loaded_snapshot_PNG_export'):
                sources|={'gpu/diagnostics/LoadedSnapshotPNGExport.h','gpu/diagnostics/OriginalSnapshotPNGExport.h'}
                assert observer.get('poster_snapshot_gate_revision')==2 and not observer.get('original_snapshot_PNG_export')
                assert observer['loaded_snapshot_PNG_export_revision'] in (1,2) and observer['loaded_snapshot_PNG_export_once']
                if observer['loaded_snapshot_PNG_export_revision']==2:assert observer['loaded_snapshot_PNG_export_codec']=='ZLIB1'
                assert observer['loaded_snapshot_PNG_export_max_bytes']==65536 and observer['loaded_snapshot_PNG_export_read_only']
                assert observer['loaded_snapshot_PNG_export_exact_path_size_signature_nofollow_host_passed']
                assert re.fullmatch('[0-9a-f]{64}',observer['loaded_snapshot_PNG_export_host_source_sha256'])
            if observer.get('aegir_snapshot_cache_scope'):
                sources|={'gpu/compat/AegirSnapshotCacheScope.h','tools/aegir_snapshot_scope.py'}
                assert observer.get('registration_only') and observer.get('snapshot_method_observer') and observer.get('png_filter_encoder')
                spec=aegir_scope_specification(observer['metal_resources'],observer['png_imageio_encoder_source_sha256'],
                    observer['source_files']['gpu/compat/AegirSnapshotCacheScope.h'],
                    observer['source_files']['gpu/diagnostics/SnapshotRenderQueueObserve.h']
                    if observer.get('snapshot_render_queue_observer') else None,
                    observer['source_files']['gpu/diagnostics/SnapshotReadbackObserve.h']
                    if observer.get('snapshot_readback_observer') else None,
                    observer['source_files']['gpu/diagnostics/OriginalCGInputObserve.h']
                    if observer.get('original_CG_input_observer') else None)
                spec['identity_header_sha256']=sha(aegir_scope_header(spec))
                assert spec==observer['aegir_snapshot_cache_scope']
                assert observer['aegir_snapshot_scope_exact_caller_UUID_and_preserved_old_files_host_passed']
                assert observer['aegir_snapshot_scope_wrong_root_mode_symlink_and_other_URLs_host_passed']
                assert re.fullmatch('[0-9a-f]{64}',observer['aegir_snapshot_scope_host_source_sha256'])
            if observer.get('snapshot_render_queue_observer'):
                sources.add('gpu/diagnostics/SnapshotRenderQueueObserve.h')
                assert observer.get('registration_only') and observer.get('snapshot_method_observer')
                assert observer.get('aegir_snapshot_cache_scope') and observer['snapshot_render_queue_revision']==1
                assert observer['snapshot_render_queue_draws_max']==8 and observer['snapshot_render_queue_results_max']==8
                assert observer['snapshot_render_queue_original_arguments_errno_throws_and_terminal_getters_host_passed']
                assert observer['snapshot_render_queue_no_extra_GPU_work'] and observer['snapshot_render_queue_actual_host_decoder_passed']
                assert re.fullmatch('[0-9a-f]{64}',observer['snapshot_render_queue_host_source_sha256'])
                assert re.fullmatch('[0-9a-f]{64}',observer['snapshot_render_queue_decoder_source_sha256'])
            if observer.get('snapshot_readback_observer'):
                sources.add('gpu/diagnostics/SnapshotReadbackObserve.h')
                assert observer['snapshot_render_queue_observer'] and observer['snapshot_readback_revision']==1
                assert observer['snapshot_readback_max_pixels']==1048576 and observer['snapshot_readback_once_per_process']
                assert observer['snapshot_readback_original_returned_bytes_not_changed'] and observer['snapshot_readback_extra_GPU_work'] is False
                assert observer['snapshot_readback_host_ASan_UBSan_row_FNV_bounds_guards_passed'] and observer['snapshot_readback_actual_host_decoder_passed']
                assert re.fullmatch('[0-9a-f]{64}',observer['snapshot_readback_host_source_sha256'])
                assert re.fullmatch('[0-9a-f]{64}',observer['snapshot_readback_decoder_source_sha256'])
            if observer.get('original_queue_retirement_observer'):
                assert observer['snapshot_render_queue_observer'] and observer['original_queue_retirement_revision']==1
                assert observer['original_queue_retirement_completed_fence_and_operation_count_required']
                assert observer['original_queue_retirement_same_original_command_no_extra_GPU_work']
            if observer.get('original_CG_input_observer'):
                sources.add('gpu/diagnostics/OriginalCGInputObserve.h')
                assert observer['snapshot_readback_observer'] and observer['original_CG_input_revision']==1
                assert observer['original_CG_input_provider_bytes_max']==4194304 and observer['original_CG_input_once_per_process']
                assert observer['original_CG_input_no_pixel_conversion_or_extra_GPU_work'] and observer['original_CG_input_host_ASan_UBSan_actual_provider_passed']
                assert re.fullmatch('[0-9a-f]{64}',observer['original_CG_input_host_source_sha256'])
            if observer.get('original_request_observer'):
                sources.add('gpu/diagnostics/MetalRequestObserve.h')
                assert observer.get('registration_only') and observer.get('original_postdraw_observer')
                assert observer['request_observer_revision'] in (1,2) and observer['request_methods']==(6 if observer['request_observer_revision']==1 else 13) and observer['request_limit']==64
                if observer['request_observer_revision']==2:assert observer['request_short_framing'] and observer['request_record_max_bytes']==190
                assert observer['request_original_arguments_returns_errors_throws_errno_host_passed'] and observer['request_does_not_allocate_or_draw']
                assert observer['request_owned_ABI_and_repeat_rejection_host_passed']
                assert re.fullmatch('[0-9a-f]{64}',observer['request_host_test_source_sha256'])
            if observer.get('quad_route_observer'):
                sources.add('gpu/diagnostics/QuadRouteObserve.h')
                assert observer.get('original_request_observer') and observer.get('snapshot_method_observer')
                assert observer['target_process']=='AegirPoster' and observer.get('registration_only')
                assert observer['quad_route_revision'] in (1,2,3,4,5) and observer['quad_route_methods']==(12,26,27,33,33)[observer['quad_route_revision']-1]
                assert observer['quad_route_per_API_samples']==8 and observer['quad_route_max_records']==observer['quad_route_methods']*8 and observer['quad_route_record_max_bytes']==190
                assert observer['quad_route_metaclass_owner_and_exact_ABI_host_passed'] and observer['quad_route_original_nil_throws_errno_BOOL_double_block_host_passed']
                assert observer['quad_route_reason_getter_exception_containment_host_passed'] and observer['quad_route_no_additional_GPU_or_scene_calls']
                if observer['quad_route_revision']>=2:
                    assert observer['quad_route_original_scalar_and_size_bits_preserved_host_passed'] and observer['quad_route_environment_identity_metadata']
                if observer['quad_route_revision']>=3: assert observer['quad_route_original_renderer_environment_and_return_identity']
                if observer['quad_route_revision']>=4: assert observer['quad_route_original_signed_mode_arguments_and_branch_calls']
                if observer['quad_route_revision']==5:
                    sources.add('gpu/diagnostics/PosterStateObserve.h')
                    assert observer['poster_state_observer_revision']==1 and observer['poster_state_cache_slots']==256 and observer['poster_state_records_max']==512
                    assert observer['poster_state_original_returns_no_getters_or_GPU_work'] and observer['poster_state_coalescing_original_bits_errno_limits_host_passed']
                    assert re.fullmatch('[0-9a-f]{64}',observer['poster_state_host_test_source_sha256'])
                assert re.fullmatch('[0-9a-f]{64}',observer['quad_route_host_test_source_sha256'])
            if observer.get('original_postdraw_observer'):
                sources.add('gpu/diagnostics/PostDrawObserve.h')
                assert observer.get('registration_only') and observer.get('original_pipeline_observer') and observer['target_process']=='AegirPoster'
                assert observer['postdraw_observer_revision'] in (1,2,3) and observer['postdraw_observations_max']==64
                assert observer['postdraw_apis']==['png','add_image','finalize','colorsync']
                assert observer['postdraw_return_nil_throw_errno_nesting_host_passed'] and observer['postdraw_real_PNG_bytes_pixels_ICC_input_host_passed']
                assert observer['postdraw_original_pixel_and_profile_options_preserved'] and observer['postdraw_durations_inclusive_not_additive']
                assert re.fullmatch('[0-9a-f]{64}',observer['postdraw_host_test_source_sha256'])
                if observer['postdraw_observer_revision']>=2:
                    assert observer['postdraw_png_input_metadata'] and observer['png_input_getters_exceptions_errno_host_passed']
                    assert observer['png_input_no_pixel_or_profile_reads_host_passed']
                    assert re.fullmatch('[0-9a-f]{64}',observer['png_input_host_test_source_sha256'])
                else:assert not observer.get('postdraw_png_input_metadata')
                if observer['postdraw_observer_revision']==3:
                    sources|={'gpu/compat/PNGImageIOEncoder.h','gpu/compat/PNGImageDispatch.h','tools/png_encoder_proof.py'}
                    assert observer['png_filter_encoder'] and observer['png_encoder_fallback_nil_throw_errno_input_metadata_host_passed']
                    assert observer['png_encoder_preserves_pixels_profile_metadata'] and observer['png_encoder_changes_only_encoding_path_and_compression']
                    assert observer['png_encoder_postdraw_composition_host_passed']
                    assert observer['png_imageio_encoder_source_sha256']==observer['source_files']['gpu/compat/PNGImageIOEncoder.h']
                    p=validate_png(observer['png_encoder_prior_proof'],observer['png_imageio_encoder_source_sha256'],observer['metal_resources']['gles_library_sha256'],observer['metal_resources']['library_sha256'])
                    assert observer['png_encoder_proof_header_sha256']==sha(png_header(p)) and re.fullmatch('[0-9a-f]{64}',observer['png_encoder_host_test_source_sha256'])
            if observer.get('original_snapshot_PNG_export'):
                sources.add('gpu/diagnostics/OriginalSnapshotPNGExport.h')
                assert observer.get('original_postdraw_observer') and observer.get('snapshot_method_observer')
                assert observer['original_snapshot_PNG_export_revision'] in (1,2) and observer['original_snapshot_PNG_export_max_bytes']==65536
                if observer['original_snapshot_PNG_export_revision']==2:assert observer['original_snapshot_PNG_export_codec']=='ZLIB1'
                assert observer['original_snapshot_PNG_export_chunk_bytes']==48 and observer['original_snapshot_PNG_export_once']
                assert observer['original_snapshot_PNG_export_background_no_extra_draw'] and observer['original_snapshot_PNG_export_actual_bytes_host_ASan_UBSan_passed']
                assert re.fullmatch('[0-9a-f]{64}',observer['original_snapshot_PNG_export_host_source_sha256'])
            if observer.get('snapshot_method_observer'):
                sources.add('gpu/diagnostics/SnapshotMethodObserve.h')
                assert observer.get('original_postdraw_observer') and observer['snapshot_method_observer_revision']==1
                assert observer['snapshot_method_count_max']==8 and observer['snapshot_method_apis']==['pipeline','library_url','library_bundle','snapshot','wait','execute','read','read_full']
                assert observer['snapshot_method_exact_ABI_arguments_returns_errors_errno_throws_host_passed']
                assert observer['snapshot_method_read_bytes_guards_and_ABI_owner_repeat_rejection_host_passed']
                assert observer['snapshot_method_target_coverage_requires_actual_metadata']
                assert re.fullmatch('[0-9a-f]{64}',observer['snapshot_method_host_test_source_sha256'])
            if observer.get('cif10_PNG_reference'):
                sources.add('gpu/diagnostics/CIF10PNGReferenceProbe.h')
                assert observer['target_process']=='backboardd' and observer['cif10_reference_revision'] in (1,2,3)
                assert observer['cif10_reference_cases']==(6 if observer['cif10_reference_revision']==3 else 5)
                assert observer['cif10_reference_author_pixels_only'] and observer['cif10_reference_original_UIImage_API']
                assert observer['cif10_reference_converter_not_installed'] and observer['cif10_reference_host_fixture_bounds_nil_throw_input_passed']
                if observer.get('cif10_export_pacing_revision'):
                    pacing=observer['cif10_export_pacing_revision']
                    assert pacing in (1,2,3) and observer['cif10_export_pacing_microseconds']=={1:1000,2:3000,3:15000}[pacing] and observer['cif10_export_ranges_emitted_once']
                    if pacing==3:
                        sources.add('gpu/diagnostics/CIF10ExportWait.h')
                        assert observer['cif10_export_remaining_time_EINTR_and_failure_host_passed']
                        assert observer.get('observer_log_write_failures_checked') is True
                        assert re.fullmatch('[0-9a-f]{64}',observer['cif10_export_wait_host_source_sha256'])
                assert re.fullmatch('[0-9a-f]{64}',observer['cif10_reference_host_test_source_sha256'])
                if observer['cif10_reference_revision']>=2:
                    sources.add('gpu/diagnostics/CIF10VImageCompare.h')
                    assert observer['cif10_reference_PNG_exports'] and observer['cif10_reference_vImage_modes']==2 and observer['cif10_reference_vImage_guard_buffer_host_passed']
                if observer['cif10_reference_revision']==3:
                    sources.add('gpu/diagnostics/CIF10PNGFilterCompare.h')
                    assert observer['cif10_reference_filter_policies']==3 and observer['cif10_reference_lossless_filter_compare'] and observer['cif10_reference_candidate_differences_telemetry']
                    if observer.get('cif10_reference_shared_encoder'):
                        sources.add('gpu/compat/PNGImageIOEncoder.h')
                        assert observer['png_imageio_encoder_source_sha256']==observer['source_files']['gpu/compat/PNGImageIOEncoder.h']
            if observer['target_process']=='backboardd':
                sources.add('gpu/sweetgl/sweetgl.h')
                assert observer.get('background_full_suite') and observer['waits_for_same_process_GLES_suite'] and observer['original_Aegir_not_modified_or_registered']
                assert observer.get('probe_startup_revision')==1 and not observer.get('original_Metal_registry_probe') and 'renderer_observations_max' not in observer
                assert all(observer.get(key) for key in ('metal_resource_probe','metal_queue_probe','AIR_compute_probe','AIR_render_probe','AIR_constants_probe','AIR_XR_probe','Metal_IOSurface_probe','Metal_mipmap_probe'))
            if observer.get('metal_resource_probe'):sources|={'gpu/diagnostics/MetalResourceProbe.h','gpu/metal/MetalResources.h'}
            if observer.get('metal_queue_probe'):
                sources.add('gpu/diagnostics/MetalQueueProbe.h')
                assert observer['queue_probe_submits_actual_GPU_commands'] and observer['metal_resources']['native_blit_command_queue']
            if observer.get('AIR_compute_probe'):
                sources.add('gpu/diagnostics/MetalComputeProbe.h')
                assert observer['metal_resources']['AIR_compute_pipeline'] and observer['AIR_fixture']['authored_semantic_fixture']
                assert re.fullmatch('[0-9a-f]{64}',observer['AIR_fixture']['library_sha256'])
            if observer.get('AIR_render_probe'):
                sources.add('gpu/diagnostics/MetalRenderProbe.h')
                assert observer['metal_resources']['native_texture_render_pipeline'] and observer['AIR_render_fixture']['authored_semantic_fixture']
                assert observer['AIR_render_fixture']['fixture']=='render' and re.fullmatch('[0-9a-f]{64}',observer['AIR_render_fixture']['library_sha256'])
            if observer.get('AIR_constants_probe'):
                sources.add('gpu/diagnostics/MetalConstantsProbe.h')
                assert observer['metal_resources']['native_function_constants'] and observer['AIR_constants_fixture']['authored_semantic_fixture']
                assert observer['AIR_constants_fixture']['fixture']=='constants' and re.fullmatch('[0-9a-f]{64}',observer['AIR_constants_fixture']['library_sha256'])
            if observer.get('original_Metal_registry_probe'):
                sources.add('gpu/diagnostics/MetalDiscoveryProbe.h')
                assert observer['registry_probe_process']==observer['target_process'] and observer['registry_probe_process'] in ('AegirPoster','CollectionsPoster') and observer['registry_functions_not_replaced']
                if observer.get('registration_only'):
                    validate_native(observer['prior_native_hardware_proof'],observer['metal_resources'])
                    assert observer['target_process'] in ('AegirPoster','CollectionsPoster') and observer['long_native_probes_not_in_constructor']
                    assert not any(observer.get(k) for k in ('background_full_suite','metal_resource_probe','metal_queue_probe','AIR_compute_probe','AIR_render_probe','AIR_constants_probe','AIR_XR_probe','Metal_IOSurface_probe','Metal_mipmap_probe'))
                    assert observer['native_proof_header_sha256']==sha(native_header(observer['prior_native_hardware_proof']))
                    sources.add('gpu/metal/MetalResources.h')
                else:assert observer.get('AIR_constants_probe') and observer.get('AIR_render_probe')
            elif observer.get('registration_only'):
                assert observer.get('collections_poster_observer') and observer.get('collections_poster_observer_revision') in (2,3)
                validate_native(observer['prior_native_hardware_proof'],observer['metal_resources'])
                assert observer['target_process']=='CollectionsPoster' and observer['long_native_probes_not_in_constructor']
                assert not any(observer.get(k) for k in ('background_full_suite','metal_resource_probe','metal_queue_probe','AIR_compute_probe','AIR_render_probe','AIR_constants_probe','AIR_XR_probe','Metal_IOSurface_probe','Metal_mipmap_probe'))
                assert observer['native_proof_header_sha256']==sha(native_header(observer['prior_native_hardware_proof']))
                sources.add('gpu/metal/MetalResources.h')
            if observer.get('AIR_XR_probe'):
                sources|={'gpu/diagnostics/MetalXRProbe.h','gpu/sweetgl/XRColourTables.h'}
                assert observer.get('AIR_render_probe')
            if observer.get('Metal_IOSurface_probe'):
                sources|={'gpu/diagnostics/MetalSurfaceProbe.h','gpu/sweetgl/MetalBackingAPI.h'}
                assert observer.get('AIR_render_probe') and observer['metal_resources']['native_IOSurface_texture_import']
            if observer.get('Metal_mipmap_probe'):
                sources|={'gpu/diagnostics/MetalMipProbe.h','gpu/sweetgl/MetalShaderAPI.h','gpu/sweetgl/XRColourTables.h'}
                assert observer.get('AIR_render_probe') and observer['metal_resources']['native_mipmaps']
            if observer.get('AIR_narrow_probe'):
                sources|={'gpu/diagnostics/MetalNarrowProbe.h','gpu/diagnostics/NarrowProbeValues.h'}
                assert observer['AIR_narrow_fixture']['fixture']=='narrow' and observer['AIR_narrow_fixture']['authored_semantic_fixture']
                assert observer['metal_resources']['AIR_frontend'].get('local_narrow_conversion_adaptation')
            if observer.get('AIR_half_probe'):
                sources|={'gpu/diagnostics/MetalHalfProbe.h','gpu/diagnostics/HalfProbeValues.h'}
                assert observer.get('AIR_narrow_probe') and observer['AIR_half_fixture']['fixture']=='half' and observer['AIR_half_fixture']['authored_semantic_fixture']
                assert observer['metal_resources']['AIR_frontend'].get('local_half_storage_and_rounding_adaptation')
            if observer.get('AIR_MRT_probe'):
                sources|={'gpu/diagnostics/MetalMRTProbe.h','gpu/diagnostics/MRTProbeValues.h','gpu/sweetgl/XRColourTables.h'}
                assert observer.get('AIR_half_probe') and observer['AIR_MRT_fixture']['fixture']=='mrt' and observer['AIR_MRT_fixture']['authored_semantic_fixture']
                assert observer['metal_resources'].get('native_MRT_and_XR_blend')
            if observer.get('AIR_sampler_probe'):
                sources.add('gpu/diagnostics/MetalSamplerProbe.h')
                assert observer.get('AIR_MRT_probe') and observer['AIR_sampler_fixture']['fixture']=='sampler'
                assert observer['AIR_sampler_fixture']['authored_semantic_fixture'] and observer['metal_resources'].get('native_AIR_constant_samplers')
            if observer.get('program_cache_probe'):
                assert observer.get('AIR_sampler_probe') and observer['metal_resources'].get('native_program_binary_cache')
            if observer.get('program_cache_prime'):
                assert observer.get('program_cache_probe') and observer.get('target_process')=='backboardd'
            if observer.get('program_cache_inventory'):
                sources|={'gpu/diagnostics/ProgramCacheInventory.h','gpu/sweetgl/ProgramCacheCodec.h','gpu/sweetgl/MetalShaderAPI.h','tools/program_cache_inventory.py','tools/program_request.py',
                    'tools/build/test_program_cache_inventory.c','tools/build/check_program_cache_inventory.py','tools/device/program_cache_inventory_evidence.py'}
                assert observer.get('presentation_probe') and observer.get('cif10_PNG_reference') and observer['cif10_reference_cases']==6
                assert observer.get('target_process')=='backboardd' and observer.get('cache_inventory_after_complete_native21_PNG6') and observer.get('empty_primer_not_dispatched')
                assert observer.get('cache_inventory_host_asan_ubsan_and_actual_C_decoder_passed')
                spec=inventory_specification(m,observer['metal_resources'],prime=bool(observer.get('program_cache_prime')))
                spec['identity_header_sha256']=sha(inventory_header(spec))
                assert observer['program_cache_inventory']==spec
            if observer.get('poster_config_snapshot_revision'):
                assert observer['poster_config_snapshot_revision']==1 and observer['target_process']=='backboardd'
                assert observer['poster_config_snapshot_roots']==5 and observer['poster_config_snapshot_max_bytes']==131072
                assert observer['poster_config_snapshot_readonly'] and observer['poster_config_snapshot_after_native21_PNG6']
                assert observer['poster_config_snapshot_host_FS_and_decoder_checked']
                assert observer['poster_config_snapshot_changes_UI_policy'] is False
                sources|={'gpu/diagnostics/PosterConfigSnapshot.h','gpu/sweetgl/ProgramCacheCodec.h','gpu/sweetgl/MetalShaderAPI.h',
                    'tools/device/poster_config_evidence.py','tools/build/test_poster_config_snapshot.c',
                    'tools/build/check_poster_config_snapshot.py','tools/build/check_poster_config_evidence.py'}
            if observer.get('poster_container_snapshot_revision'):
                from poster_container_contract import validate as validate_container
                sources|=validate_container(observer)
            if observer.get('program_cache_scope'):
                sources|={'gpu/diagnostics/ProgramCacheScope.h','tools/program_cache_scope.py'}
                assert observer['metal_resources'].get('requires_source_scoped_cache') and observer['metal_resources'].get('native_program_binary_cache')
                spec=cache_scope_specification(observer['metal_resources'])
                spec['identity_header_sha256']=sha(cache_scope_header(spec))
                assert observer['program_cache_scope']==spec
            if observer.get('program_request_export'):
                sources|={'gpu/diagnostics/ProgramRequestExport.h','gpu/sweetgl/ProgramCacheCodec.h','gpu/sweetgl/MetalShaderAPI.h','tools/program_request.py'}
                assert observer.get('program_cache_probe') and observer.get('AIR_static_half_probe') and not observer.get('program_cache_prime')
                assert observer['target_process']=='backboardd'
                spec=request_specification(m,observer['program_request_export'].get('framing_revision',1))
                spec['identity_header_sha256']=sha(request_header(spec))
                assert observer['program_request_export']==spec
            if observer.get('AIR_static_half_probe'):
                sources.add('gpu/diagnostics/MetalStaticHalfProbe.h')
                assert observer.get('AIR_sampler_probe') and observer['AIR_static_half_fixture']['fixture']=='static-half'
                assert observer['AIR_static_half_fixture']['authored_semantic_fixture'] and observer['metal_resources'].get('native_static_half_bits')
            if observer.get('Clear_cache_probe'):
                sources|={'gpu/diagnostics/MetalClearCacheProbe.h','gpu/diagnostics/ClearCacheProbeValues.h'}
                assert observer.get('AIR_static_half_probe') and observer['target_process']=='backboardd'
                assert observer['Clear_cache_phases']==2 and observer['Clear_cache_targets']==8
                assert observer['metal_resources'].get('native_Clear_shader_cache')
            if observer.get('IR3_cache_probe'):
                sources.add('gpu/diagnostics/MetalIR3CacheProbe.h')
                assert observer.get('Clear_cache_probe') and observer.get('AIR_constants_probe') and observer['IR3_cache_phases']==3
                assert observer['metal_resources'].get('native_IR3_variant_cache')
            if observer.get('depth32_probe'):
                sources.add('gpu/diagnostics/MetalDepth32Probe.h')
                if observer.get('attachment_failure_snapshot_revision'):
                    sources.add('gpu/diagnostics/AttachmentPageSnapshot.h')
                    assert observer['attachment_failure_snapshot_revision']==1 and observer['attachment_failure_snapshot_chunk_bytes']==24
                    assert observer['attachment_failure_snapshot_max_page_bytes']==4096 and observer['attachment_failure_snapshot_author_pages_only']
                    assert observer['attachment_failure_snapshot_retired_pages_readonly'] and observer['attachment_failure_snapshot_does_not_change_verdict']
                assert observer.get('IR3_cache_probe') and observer.get('AIR_render_probe') and observer['target_process']=='backboardd'
                assert observer['depth32_probe_phases']==29 and observer['depth32_original_pages_guards_and_compare_required']
                assert observer['metal_resources'].get('native_depth32_attachment')
            if observer.get('stencil8_probe'):
                sources.add('gpu/diagnostics/MetalStencil8Probe.h')
                assert observer.get('depth32_probe') and observer['target_process']=='backboardd'
                assert observer['stencil8_probe_phases']==99 and observer['stencil8_original_planes_front_back_masks_and_guards_required']
                assert observer['metal_resources'].get('native_stencil8_attachment')
            if observer.get('memoryless_probe'):
                sources.add('gpu/diagnostics/MetalMemorylessProbe.h')
                assert observer.get('stencil8_probe') and observer['target_process']=='backboardd'
                assert observer['memoryless_probe_phases']==8 and observer['memoryless_original_pass_pages_guards_and_two_queue_isolation_required']
                assert observer['metal_resources'].get('native_memoryless_attachments')
            if observer.get('multisample_probe'):
                sources|={'gpu/diagnostics/MetalMultisampleProbe.h','gpu/diagnostics/MultisampleProbeValues.h'}
                assert observer.get('memoryless_probe') and observer['target_process']=='backboardd'
                assert observer['multisample_probe_phases']==18 and observer['multisample_original_samples_resolve_guards_and_queue_isolation_required']
                assert observer['metal_resources'].get('native_multisample_attachments')
                fixture=observer['AIR_multisample_fixture'];assert fixture['fixture']=='multisample' and fixture['authored_semantic_fixture']
                assert fixture['source']=='gpu/metal/air/fixtures/multisample.air.ll' and all(re.fullmatch('[0-9a-f]{64}',fixture[key]) for key in ('source_sha256','bitcode_sha256','header_sha256','library_sha256'))
            if observer.get('presentation_probe'):
                if observer.get('presentation_probe_lifecycle_revision'):
                    assert observer['presentation_probe_lifecycle_revision']==2 and observer['presentation_probe_owned_CA_transaction_and_pool_drain']
                sources|={'gpu/diagnostics/MetalPresentationProbe.h','gpu/metal/NativePresentation16.h'}
                assert observer.get('multisample_probe') and observer['target_process']=='backboardd' and observer['presentation_probe_phases']==5
                assert observer['original_CAMetalLayer_drawable_IOSurface_pixels_guard_and_GPU_retirement_required'] and observer['metal_resources'].get('native_drawable_presentation')
                assert observer['presentation_original_20H392_QuartzCore_UUID']=='9e40b2eb260c3af1ae45a1a551a8c1b9'
            if observer.get('collections_poster_observer'):
                sources|={'gpu/diagnostics/CollectionsPosterObserve.h','tools/build/test_collections_poster_observe.m','tools/device/collections_poster_evidence.py'}
                assert observer['target_process']=='CollectionsPoster' and observer.get('registration_only')
                rev=observer['collections_poster_observer_revision']
                assert rev in (1,2,3)
                assert observer['collections_poster_observer_max_line_bytes']==200
                if rev==1:
                    assert observer['collections_poster_observer_readonly'] is True and observer['collections_poster_observer_apis']==17
                elif rev==2:
                    assert observer['collections_poster_observer_readonly'] is True
                    assert observer['collections_poster_observer_apis']==18 and observer['collections_poster_observer_interpose_pairs']==2
                    assert not observer.get('original_Metal_registry_probe')
                else:
                    assert observer['collections_poster_observer_readonly'] is False
                    assert observer['collections_poster_observer_apis']==19 and observer['collections_poster_observer_interpose_pairs']==2
                    assert not observer.get('original_Metal_registry_probe')
                    assert observer.get('wallpaper_screenclass_shim') is True and observer.get('wallpaper_screenclass_shim_revision')==1 and observer.get('wallpaper_screenclass_shim_target')=='375w-812h@3x~iphone' and observer.get('wallpaper_screenclass_shim_preserves_display_geometry') is True
                assert observer['collections_poster_observer_host_asan_ubsan_passed'] is True and observer['collections_poster_observer_decoder_passed'] is True
            assert set(observer['source_files'])==sources
            assert observer['source_files'][observer['source']]==observer['source_sha256']
    if 'metal_resources' in m:
        names.add('MetalResources.dylib');resources=m['metal_resources']
        assert (m['exception_observer'].get('metal_resource_probe') or m['exception_observer'].get('registration_only')) and m['exception_observer']['metal_resources']==resources
        if resources.get('native_reflected_render_buffer_selection'):
            assert resources['render_buffer_selection_revision']==1
            assert resources['unused_encoder_bindings_retained_and_not_consumed'] and resources['missing_required_render_buffers_rejected']
            if not observer.get('registration_only'):
                assert observer['render_unused_buffer_binding_probe_revision'] in (1,2)
                assert observer['render_unused_buffer_binding_probe_vertex_slot']==7 and observer['render_unused_buffer_binding_probe_fragment_slot']==7
                assert observer['render_unused_buffer_binding_probe_actual_target_and_guard_bytes_required']
                if observer['render_unused_buffer_binding_probe_revision']==2:
                    assert observer['render_pipeline_switch_retains_unused_fragment_slot0']
        if resources.get('native_static_half_bits'):assert observer.get('registration_only') or observer.get('AIR_static_half_probe'),'New static-half RAM package lacks its own probe'
        if resources.get('native_Clear_shader_cache'):assert observer.get('registration_only') or observer.get('Clear_cache_probe'),'New Clear cache RAM package lacks its own repeated-clear GPU probe'
        if resources.get('native_IR3_variant_cache'):assert observer.get('registration_only') or observer.get('IR3_cache_probe'),'New IR3 cache RAM package lacks its own hardware-restore GPU probe'
        assert resources['only_explicit_resource_factory'] and resources['system_Metal_plugin_not_advertised']
        if m['frontend_build_binding'].get('XR_clear_decode_elision'):
            assert resources.get('native_XR_clear_decode_elision') and resources['original_XR_raw_snapshot_and_Clear_writeback_preserved']
        assert m['files']['MetalResources.dylib']['sha256']==resources['library_sha256']
        assert m['library_sha256']==resources['gles_library_sha256']
        if resources.get('AIR_compute_pipeline'):
            air=resources['AIR_frontend'];assert air['actual_AIR_stage_translation_verified'] and air['forced_legacy_interface_host_test_passed']
            assert not air['llvm_import_audit']['missing_target_imports']
        if resources.get('native_depth32_attachment'):
            assert observer.get('depth32_probe') or observer.get('registration_only')
        if resources.get('native_stencil8_attachment'):
            assert observer.get('stencil8_probe') or observer.get('registration_only')
        if resources.get('native_memoryless_attachments'):
            assert observer.get('memoryless_probe') or observer.get('registration_only')
        if resources.get('native_multisample_attachments'):
            assert observer.get('multisample_probe') or observer.get('registration_only')
            assert resources['multisample_required_native_tests']==20 and resources['native_samples']==[2,4]
        if resources.get('native_drawable_presentation'):
            assert observer.get('presentation_probe') or observer.get('registration_only')
            assert resources['native_presentation_required_tests']==21
        assert m['files']['exception_observe.dylib']['sha256']==observer['library_sha256']
        if resources.get('requires_source_scoped_cache'):assert observer.get('program_cache_scope'),'Source-scoped resource package lacks its matching root'
    if 'gallium_metal_resources' in m:
        assert 'metal_resources' not in m and 'exception_observer' not in m
        names.add('MetalResources.dylib');resources=m['gallium_metal_resources']
        assert resources['only_explicit_resource_factory'] and resources['system_Metal_plugin_not_advertised']
        assert m['files']['MetalResources.dylib']['sha256']==resources['library_sha256']
        assert m['library_sha256']==resources['gles_library_sha256']
        if resources.get('AIR_compute_pipeline'):
            air=resources['AIR_frontend'];assert air['actual_AIR_stage_translation_verified'] and air['forced_legacy_interface_host_test_passed']
            assert not air['llvm_import_audit']['missing_target_imports']
    if 'wallpaper_shim_binding' in m:
        wshim=m['wallpaper_shim_binding'];names.add('wallpaper_shim.dylib')
        assert m.get('wallpaper_shim_alias_w_verified') is True
        assert wshim['revision']==1 and wshim['target_process']=='CollectionsPoster'
        assert wshim['selector']=='+[WKWallpaperBundle shouldLoadWallpaperBundleAtURL:]'
        assert wshim['target_logical_screen_class']=='375w-812h@3x~iphone'
        assert wshim['preserves_display_geometry'] is True and wshim['zero_log'] is True
        assert wshim['host_asan_ubsan_passed'] is True
        assert set(wshim['source_files'])=={'gpu/compat/WallpaperScreenClassShim.m','tools/build/test_wallpaper_screenclass_shim.m','tools/build/build_wallpaper_shim.py'}
        assert re.fullmatch('[0-9a-f]{64}',wshim['library_sha256']) and all(re.fullmatch('[0-9a-f]{64}',x) for x in wshim['source_files'].values())
        assert m['files']['wallpaper_shim.dylib']['sha256']==wshim['library_sha256']
    if 'gallium_cfg' in m:
        gcfg=m['gallium_cfg'];names.add('gallium.cfg')
        assert gcfg['version']==1 and gcfg['cmdline_bytes_added']==0
        assert 1<=gcfg['bytes']<=4096 and re.fullmatch('[0-9a-f]{64}',gcfg['sha256'])
        assert m['files']['gallium.cfg']['sha256']==gcfg['sha256']
    if 'quiet_stub_binding' in m:
        qstub=m['quiet_stub_binding'];names.add('quiet_stub.dylib')
        assert m.get('quiet_stub_alias_q_verified') is True
        assert qstub['revision']==1 and qstub['host_asan_ubsan_passed'] is True
        assert qstub['fail_closed'] is True and qstub['zero_userdata_write'] is True
        assert qstub['max_log_bytes']==120
        assert set(qstub['source_files'])=={'gpu/compat/quiet_stub.c','tools/build/test_quiet_stub.c','tools/build/build_quiet_stub.py'}
        assert re.fullmatch('[0-9a-f]{64}',qstub['library_sha256']) and all(re.fullmatch('[0-9a-f]{64}',x) for x in qstub['source_files'].values())
        assert m['files']['quiet_stub.dylib']['sha256']==qstub['library_sha256']
    if 'quiet_cfg' in m:
        qcfg=m['quiet_cfg'];names.add('quiet.cfg')
        assert qcfg['version']==1 and qcfg['cmdline_bytes_added']==0
        assert 1<=qcfg['bytes']<=4096 and re.fullmatch('[0-9a-f]{64}',qcfg['sha256'])
        assert m['files']['quiet.cfg']['sha256']==qcfg['sha256']
    assert set(m['files'])==names
    for name,info in m['files'].items():
        offset=info['raw_offset'];size=info['bytes']
        assert type(offset) is int and type(size) is int and offset>=0 and size>0 and offset+size<=len(raw)
        data=(folder/name).read_bytes()
        assert len(data)==size and sha(data)==info['sha256'] and raw[offset:offset+size]==data
    library=(folder/'sweetgl.dylib').read_bytes()
    assert sha(library)==m['library_sha256'] and len(library)==m['library_bytes'] and fnv(library)==m['library_fnv64']
    assert m['files']['libglapi.0.dylib']['sha256']==API and m['files']['georead.dylib']['sha256']==helper
    source=m['frontend_build_binding']['source_files']
    if m['frontend_build_binding'].get('depth_tiled_backend_revision'):
        assert m['frontend_build_binding']['depth_tiled_backend_revision'] in (2,3,4,5,6,7,8,9,10)
        assert m['frontend_build_binding']['depth_tiled_independent_FDL5_work_pages']
        assert m['frontend_build_binding']['depth_tiled_GPU_copy_fences_and_retirement_required']
        assert all(path in source for path in ('DepthTiledPlane.h','StencilResourcePair.h','metal_render.c'))
        if m['frontend_build_binding']['depth_tiled_backend_revision']>=3:
            assert 'DepthTiledCopyBox.h' in source
            assert m['frontend_build_binding']['depth_tiled_designated_pipe_box_and_raw_copy_metadata_required']
        if m['frontend_build_binding']['depth_tiled_backend_revision']>=4:
            assert m['frontend_build_binding']['depth_tiled_sysmem_mode_from_pinned_fd5_tile_mode']==3
        if m['frontend_build_binding']['depth_tiled_backend_revision']>=5:
            assert 'DepthMultisampleCopyGLES.h' in source
            assert m['frontend_build_binding']['depth_multisample_Load_Store_actual_sample_shader_bitcast']
            assert m['frontend_build_binding']['stencil_clear_combined_depth_attachment_preserves_depth']
        if m['frontend_build_binding']['depth_tiled_backend_revision']>=6:
            assert m['frontend_build_binding']['depth_tiled_internal_2D_native_3D_state_replay_required']
        if m['frontend_build_binding']['depth_tiled_backend_revision']>=7:
            assert 'StencilSampleCopyGLES.h' in source
            assert m['frontend_build_binding']['stencil_Load_Store_actual_texture_GPU_bitplanes']
            if m['frontend_build_binding']['depth_tiled_backend_revision']==7:
                assert m['frontend_build_binding']['stencil_Clear_native_API_on_private_padded_work_page']
            else:
                assert m['frontend_build_binding']['stencil_Clear_GPU_zero_and_eight_bitplane_draws']
                assert m['frontend_build_binding']['stencil_Load_GPU_zero_draw_required']
            if m['frontend_build_binding']['depth_tiled_backend_revision']>=9:
                assert m['frontend_build_binding']['stencil_only_unused_depth_primary_native_TILE5_3']
            if m['frontend_build_binding']['depth_tiled_backend_revision']>=10:
                assert m['frontend_build_binding']['stencil_only_unused_depth_private_FDL5_work_and_retirement']
    if m['frontend_build_binding'].get('CA_matrix_revision'):
        assert m['frontend_build_binding']['CA_matrix_revision']==1 and m['frontend_build_binding']['GLES_suite_tests']==9
        assert all(path in source for path in ('ca_matrix_probe.c','CAMatrixProbeValues.h','CAMatrixShaders.h','QuartzCoreMatrixLayout.h'))
        observation=m['frontend_build_binding'].get('CA_matrix_observation_revision',1)
        assert type(observation) is int and observation in (1,2)
        if observation==2:assert m['frontend_build_binding']['CA_matrix_current_slots_read_only_revalidation'] is True
    if m['frontend_build_binding'].get('depth32_attachment_revision'):
        assert m['frontend_build_binding']['depth32_attachment_revision']==1 and m['frontend_build_binding']['depth_stencil_state_mapping']
        assert all(path in source for path in ('MetalDepthAttachment.h','MetalDepthStencilRules.h','DepthStencilGLES.h','Depth32ClearGLES.h'))
    if m['frontend_build_binding'].get('stencil8_attachment_revision'):
        assert m['frontend_build_binding']['stencil8_attachment_revision']==1 and m['frontend_build_binding']['stencil8_original_separate_plane_import']
        assert all(path in source for path in ('MetalStencilAttachment.h','Stencil8ClearGLES.h'))
    if m['frontend_build_binding'].get('multisample_backend_revision'):
        assert m['frontend_build_binding']['multisample_backend_revision']==1 and m['frontend_build_binding']['multisample_real_sample_count_and_original_page_import']
        assert all(path in source for path in ('MetalMultisampleAPI.h','MultisampleLayout.h','MultisampleResolveGLES.h'))
    if m['frontend_build_binding'].get('ordered_XR_image_barrier_revision'):
        assert m['frontend_build_binding']['ordered_XR_image_barrier_revision'] in (1,2,3,4)
        assert 'OrderedImageBarrier.h' in source
        assert m['frontend_build_binding']['ordered_XR_barrier_exact_A5xx_sysmem_image_contract']
        assert m['frontend_build_binding']['ordered_XR_barrier_waits_shader_and_CP_writes_and_invalidates_UCHE']
        assert m['frontend_build_binding']['ordered_XR_per_primitive_rounding_and_final_fences_preserved']
        if m['frontend_build_binding']['ordered_XR_image_barrier_revision']>=2:
            assert m['frontend_build_binding']['ordered_XR_monotonic_timestamp_wait_and_separate_scratch_cell']
            if 'ordered_XR_requires_synchronous_GL_frontend' in m['frontend_build_binding']:
                assert m['frontend_build_binding']['ordered_XR_requires_synchronous_GL_frontend'] is True
        if m['frontend_build_binding']['ordered_XR_image_barrier_revision']>=3:
            assert m['frontend_build_binding']['ordered_XR_first_timestamp_scratch_initialized_by_GPU']
            assert m['frontend_build_binding']['ordered_XR_requires_synchronous_GL_frontend']
        if m['frontend_build_binding']['ordered_XR_image_barrier_revision']==4:
            assert m['frontend_build_binding']['ordered_XR_dense_driver_images_resolved_from_linked_GL_program']
            assert m['frontend_build_binding']['ordered_XR_unknown_images_SSBO_writes_or_atomics_use_original_barrier']
    for path,digest in source.items():
        path=Path(path);assert not path.is_absolute() and '..' not in path.parts
        assert re.fullmatch('[0-9a-f]{64}',digest)
    binding={key:m[key] for key in ('library_sha256','library_bytes','library_fnv64','blob_sha256','raw_sha256')}
    binding['manifest_sha256']=sha(manifest_bytes)
    if expected is not None:assert binding==expected,'RAM library binding differs'
    return blob,binding,m
def record_library(record):return record.get('ram_library_binding',BASELINE)
def require_same_library(record,proof):
    assert record_library(record)==proof.get('ram_library_binding',BASELINE),'RAM CPU prerequisite library differs'
