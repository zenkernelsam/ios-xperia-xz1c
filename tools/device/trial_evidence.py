"""Verify actual diagnostic trial bytes, current-token metadata, stage and complete return."""
import argparse,hashlib,json,re
from pathlib import Path
from controller import Artifact
from package_trial import ROOT,baseline,sha,prove_payload
from return_evidence import inspect_return
from owner_metadata import verify as verify_owner
from gpu_pixels import verify as verify_gpu_pixels
from diagnostic_candidate import verify_record
from ram_library import record_library
from readonly_pixels import verify as verify_readonly
from exception_evidence import verify as verify_exception
from metal_abi_evidence import verify as verify_metal_abi
from metal_resource_evidence import verify as verify_metal_resources
from metal_queue_evidence import verify as verify_metal_queue
from air_compute_evidence import verify as verify_air_compute
from air_render_evidence import verify as verify_air_render
from air_constants_evidence import verify as verify_air_constants
from metal_discovery_evidence import verify as verify_metal_discovery
from air_xr_evidence import verify as verify_air_xr
from metal_surface_evidence import verify as verify_metal_surface
from metal_mip_evidence import verify as verify_metal_mips
from backboard_probe_evidence import verify as verify_backboard_probe
from registry_proof_evidence import verify as verify_registry_proof
from pipeline_observer_evidence import verify as verify_pipeline_observer
from air_narrow_evidence import verify as verify_air_narrow
from air_half_evidence import verify as verify_air_half
from metal_mrt_evidence import verify as verify_metal_mrt
from ramcpu_prefix_evidence import verify as verify_ramcpu_prefix
from air_sampler_evidence import verify as verify_air_sampler
from program_cache_evidence import verify as verify_program_cache
from static_half_evidence import verify as verify_static_half
from program_request_evidence import verify as verify_program_request
from program_cache_scope_evidence import verify as verify_cache_scope
from postdraw_observer_evidence import inspect as inspect_postdraw
from cif10_reference_evidence import inspect as inspect_cif10_reference
from clear_cache_evidence import verify as verify_clear_cache
from ir3_cache_evidence import verify as verify_ir3_cache
from ca_matrix_evidence import verify as verify_ca_matrix
from metal_request_evidence import inspect as inspect_metal_requests
from depth32_evidence import verify as verify_depth32
from stencil8_evidence import verify as verify_stencil8
from memoryless_evidence import verify as verify_memoryless
from multisample_evidence import verify as verify_multisample
from presentation_evidence import verify as verify_presentation
from serial_capture_evidence import verify as verify_serial_capture
from ram_library import load as load_ram
from native_grid_control import verify_default_runtime

def _auto_screen_disabled_info(root,token):
    stage_inputs_path=root/'stage-inputs.json'
    stage_inputs=json.loads(stage_inputs_path.read_text(encoding='utf-8')) if stage_inputs_path.is_file() else {}
    disabled_event=None
    events_path=root/'events.jsonl'
    if events_path.is_file():
        for line in events_path.read_text(encoding='utf-8').splitlines():
            if not line.strip():continue
            ev=json.loads(line)
            if ev.get('state')=='AUTO_SCREEN_DISABLED':
                disabled_event=ev
    if stage_inputs.get('disable_auto_screen') is not True and disabled_event is None:
        return None
    selftest_done=None
    for cand in (root/'selftest-done.json',root/'cycle-01/selftest-done.json'):
        if cand.is_file():
            data=json.loads(cand.read_text(encoding='utf-8'))
            if isinstance(data,dict) and data.get('token')==token:
                selftest_done=data
                break
    return {
        'reason':(disabled_event or {}).get('reason','ui_selftest_owns_scanout'),
        'original_capture_after':(disabled_event or {}).get('original_capture_after'),
        'selftest_done':selftest_done,
    }

def verify(directory,mode,kernel_sha=None,version=None):
    root=Path(directory)
    row=json.loads((root/'results.json').read_text(encoding='utf-8'))[-1]
    a=row['artifact']
    assert row['simulated'] is False and row['result']=='PASS' and row['live']
    assert a['trial_mode']==mode
    if version is not None:assert a['version']==version, 'Prerequisite version differs'
    verify_record(a)
    if kernel_sha:assert a['kernel_sha256']==kernel_sha
    Artifact(a).validate()
    payload_proof=prove_payload(a)
    wire=row['boot_wire']
    assert wire['serial']=='BH905ND69G' and wire['retries']==0
    assert wire['download_command_attempts']==wire['boot_command_attempts']==1
    assert wire['image_sha256']==a['sha256']
    assert row['boot_dispatches']==row['reset_requests']==1
    assert row['reset_ack'] and row['fastboot_returned'] and row['reset_to_fastboot_seconds']>=30
    raw=(root/'cycle-01/serial.raw.log').read_bytes()
    assert sha(raw)==row['log_sha256']
    assert sha(raw[:row['checkpoint_log_bytes']])==row['checkpoint_log_sha256']
    returned=inspect_return(raw,a['token'],row['checkpoint_log_bytes'],require_drain=True)
    assert returned['complete']
    serial_capture = None
    if 'serial_capture_binding' in a:
        serial_capture = verify_serial_capture(root/'cycle-01/serial-events.jsonl', raw,
                                              a['token'], a['serial_capture_binding'])
    text=raw.decode('ascii','replace')
    assert text.count('SWEET LOOP LIVE proto=1 token='+a['token'])==1
    start=text.index('SWEET LOOP LIVE proto=1 token='+a['token'])
    ack=text.index('SWEET LOOP ACK FASTBOOT token='+a['token'])
    scope=text[start:ack]
    if a.get('native_grid_control',{}).get('revision')==2 and a.get('process_log_binding',{}).get('geometry_producer_required',True):
        verify_default_runtime(scope)
    # Some console records wrap mid-word; normalize them only for metadata checks.
    normalized=re.sub(r'\r?\n(?!SWEET|CRASH|Process|\||exec|IOK|MESA)', '', scope)
    assert 'SWEET RMI4: F12 page=' in scope
    if mode in ('private','ramcpu'):
        vm=re.findall(r'SWEET VM RO END snap=([12]) valid=1 hash=([0-9a-f]+) writes=0 complete=1',scope)
        assert len(vm)==2 and [x[0] for x in vm]==['1','2'] and vm[0][1]==vm[1][1]
        for snap in (1,2):
            assert re.search(r'SWEET SMEM STATE END snap='+str(snap)+r' mode=2 attempted=9 .*writes=0 unowned_reads=0 complete=1',normalized)
        assert 'SWEET SCATTER READY BEGIN' not in text
        if mode=='ramcpu':
            library=record_library(a)
            library_line='SWEET GLRAM: library read=0 bytes='+str(library['library_bytes'])+' fnv='+library['library_fnv64']+' ro=1'
            ramcpu_prefix=verify_ramcpu_prefix(raw,a['token'],library_line)
    elif mode=='owner':
        snapshots=verify_owner(normalized)
        assert 'SWEET GPU: rpm gpu clocks -> 0' in scope
        assert re.search(r'SWEET GPU: CP consumed=1 trustoff=1 .*fence=0x1 CP LIVE',scope)
        assert 'SWEET GPU: service on ' in scope
    else:
        assert 'SWEET SCATTER READY END result=0 context=1 identity=1 idle=1 input_bits=36 output_bits=36 native_probe=0' in scope
        assert 'SWEET SCATTER SERVICE registered selectors=10-16 allocator=scatter' in scope
        assert 'SWEET GPU: rpm gpu clocks -> 0' in scope
        if mode=='gpu':
            for item in ('full selftest','full surface selftest','caller selftest','copy refresh selftest','copy context selftest','bridge state selftest','program life selftest'):
                assert 'sweetgl: '+item+' -> PASS' in scope,item
            assert 'SWEET SURF CALLER DIAG phase=' in scope
            pixels=verify_gpu_pixels(re.sub(r'\r?\n(?!SWEET|CRASH|Process|\||exec|IOK|MESA)', '', text),a['token'])
            _,_,ram=load_ram(a['ram_package'],a['ram_library_binding'])
            if ram['frontend_build_binding'].get('CA_matrix_revision'):
                assert ram['frontend_build_binding']['CA_matrix_revision']==1 and ram['frontend_build_binding']['GLES_suite_tests']==9
                pixels['CA_matrix']=verify_ca_matrix(text,a['token'],ram['frontend_build_binding'].get('CA_matrix_observation_revision',1))
            if a['version']>=727:
                readonly=verify_readonly(re.sub(r'\r?\n(?!SWEET|CRASH|Process|\||exec|IOK|MESA)', '', text),a['token'])
            if 'exception_observer' in a:
                if a['exception_observer']['target_process']=='backboardd':exceptions={'background_probe':verify_backboard_probe(text,a['token'],gles_tests=ram['frontend_build_binding'].get('GLES_suite_tests',8),require_log_status=a['exception_observer'].get('observer_log_write_failures_checked',False))}
                elif a['exception_observer'].get('registration_only') and 'SWEET EXCEPTION begin call=' not in scope:
                    tproc=a['exception_observer']['target_process']
                    assert f'SWEET EXCEPTION observer installed process={tproc} limit=16 original_chain=1' in scope
                    # An original application succeeding need not throw. Native
                    # discovery, exact prior GPU proof and actual factory return
                    # remain independently required below for this scoped mode.
                    exceptions={'original_exception_events':0,'original_chain_installed':True}
                else:exceptions=verify_exception(text,a['token'],require_renderer='renderer_observations_max' in a['exception_observer'] and not a['exception_observer'].get('original_Metal_registry_probe'))
                if 'runtime_Metal_ABI_methods' in a['exception_observer']:exceptions['runtime_Metal_ABI']=verify_metal_abi(text,a['token'])
                if a['exception_observer'].get('metal_resource_probe'):exceptions['Metal_resources']=verify_metal_resources(text,a['token'])
                if a['exception_observer'].get('metal_queue_probe'):exceptions['Metal_queue']=verify_metal_queue(text,a['token'],a.get('metal_resources',{}).get('blit_transport_evidence_revision'))
                if a['exception_observer'].get('AIR_compute_probe'):exceptions['AIR_compute']=verify_air_compute(text,a['token'],a['exception_observer']['AIR_fixture'])
                if a['exception_observer'].get('AIR_render_probe'):exceptions['AIR_render']=verify_air_render(text,a['token'],a['exception_observer']['AIR_render_fixture'],a['exception_observer'].get('render_unused_buffer_binding_probe_revision'))
                if a['exception_observer'].get('AIR_constants_probe'):exceptions['AIR_constants']=verify_air_constants(text,a['token'],a['exception_observer']['AIR_constants_fixture'])
                tproc=a['exception_observer']['target_process']
                if a['exception_observer'].get('original_Metal_registry_probe'):exceptions['Metal_discovery']=verify_metal_discovery(text,a['token'],target_process=tproc)
                if a['exception_observer'].get('registration_only'):exceptions['native_prior_binding']=verify_registry_proof(text,a['token'],a['exception_observer']['prior_native_hardware_proof'],target_process=tproc)
                if a['exception_observer'].get('collections_poster_observer'):
                    from collections_poster_evidence import verify as verify_cp
                    exceptions['CollectionsPoster_observation']=verify_cp(text,a['token'])
                if a['exception_observer'].get('original_pipeline_observer'):exceptions['pipeline_factory']=verify_pipeline_observer(text,a['token'])
                if a['exception_observer'].get('aegir_snapshot_cache_scope'):
                    from aegir_snapshot_scope_evidence import inspect as inspect_snapshot_scope
                    exceptions['Aegir_snapshot_namespace']=inspect_snapshot_scope(text,a['token'],a['exception_observer']['aegir_snapshot_cache_scope'])
                if a['exception_observer'].get('original_request_observer'):
                    exceptions['Metal_requests']=inspect_metal_requests(text,a['token'])
                    assert all(c['installed']==a['exception_observer']['request_methods'] for c in exceptions['Metal_requests']['process_configurations'])
                if a['exception_observer'].get('quad_route_observer'):
                    from quad_route_evidence import inspect as inspect_quad_route
                    exceptions['Quad_route']=inspect_quad_route(text,a['token'])
                    assert exceptions['Quad_route']['revision']==a['exception_observer']['quad_route_revision']
                    assert all(c['installed']==a['exception_observer']['quad_route_methods'] for c in exceptions['Quad_route']['process_configurations'])
                if a['exception_observer'].get('original_postdraw_observer'):exceptions['postdraw_snapshot']=inspect_postdraw(text,a['token'],method_observer=a['exception_observer'].get('snapshot_method_observer',False),png_input_observer=a['exception_observer'].get('postdraw_png_input_metadata',False),png_encoder=a['exception_observer'].get('png_encoder_prior_proof'))
                if a['exception_observer'].get('original_snapshot_PNG_export'):
                    from original_snapshot_png_evidence import inspect as inspect_original_png
                    _,exceptions['Original_snapshot_PNG']=inspect_original_png(text,a['token'])
                if a['exception_observer'].get('loaded_snapshot_PNG_export'):
                    from original_snapshot_png_evidence import inspect as inspect_loaded_png
                    _,exceptions['Loaded_snapshot_PNG']=inspect_loaded_png(text,a['token'],source='loaded')
                if a['exception_observer'].get('snapshot_render_queue_observer'):
                    from snapshot_render_queue_evidence import inspect as inspect_render_queue
                    exceptions['Original_render_queue']=inspect_render_queue(text,a['token'],require_retirement=bool(a['exception_observer'].get('original_queue_retirement_observer')))
                    assert exceptions['Original_render_queue']['failed_commands']==0, 'Original Metal command returned an error'
                if a['exception_observer'].get('snapshot_readback_observer'):
                    from snapshot_readback_evidence import inspect as inspect_readback
                    exceptions['Original_snapshot_readback']=inspect_readback(text,a['token'])
                if a['exception_observer'].get('original_CG_input_observer'):
                    from snapshot_readback_evidence import inspect as inspect_cg_input
                    exceptions['Original_CG_input']=inspect_cg_input(text,a['token'],source='cgimage')
                if a['exception_observer'].get('AIR_XR_probe'):exceptions['AIR_XR']=verify_air_xr(text,a['token'])
                if a['exception_observer'].get('Metal_IOSurface_probe'):exceptions['Metal_IOSurface']=verify_metal_surface(text,a['token'])
                if a['exception_observer'].get('Metal_mipmap_probe'):exceptions['Metal_mipmaps']=verify_metal_mips(text,a['token'])
                if a['exception_observer'].get('AIR_narrow_probe'):exceptions['AIR_narrow']=verify_air_narrow(text,a['token'],a['exception_observer']['AIR_narrow_fixture'])
                if a['exception_observer'].get('AIR_half_probe'):exceptions['AIR_half']=verify_air_half(text,a['token'],a['exception_observer']['AIR_half_fixture'])
                if a['exception_observer'].get('AIR_MRT_probe'):exceptions['Metal_MRT']=verify_metal_mrt(text,a['token'],a['exception_observer']['AIR_MRT_fixture'],require_xr_clear_elision=a.get('metal_resources',{}).get('native_XR_clear_decode_elision',False),require_image_barrier=a.get('metal_resources',{}).get('ordered_XR_image_barrier_revision',0))
                if a['exception_observer'].get('AIR_sampler_probe'):exceptions['AIR_sampler']=verify_air_sampler(text,a['token'],a['exception_observer']['AIR_sampler_fixture'])
                if a['exception_observer'].get('program_cache_probe'):exceptions['Program_cache']=verify_program_cache(text,a['token'],a['exception_observer']['AIR_sampler_fixture'])
                if a['exception_observer'].get('AIR_static_half_probe'):exceptions['AIR_static_half']=verify_static_half(text,a['token'],a['exception_observer']['AIR_static_half_fixture'])
                if a['exception_observer'].get('Clear_cache_probe'):exceptions['Clear_cache']=verify_clear_cache(text,a['token'],a['exception_observer']['AIR_MRT_fixture'])
                if a['exception_observer'].get('IR3_cache_probe'):exceptions['IR3_cache']=verify_ir3_cache(text,a['token'],a['exception_observer']['AIR_constants_fixture'])
                tiled_revision=ram['frontend_build_binding'].get('depth_tiled_backend_revision',0)
                if a['exception_observer'].get('depth32_probe'):exceptions['Metal_depth32']=verify_depth32(text,a['token'],a['exception_observer']['AIR_render_fixture'],tiled_revision)
                if a['exception_observer'].get('stencil8_probe'):exceptions['Metal_stencil8']=verify_stencil8(text,a['token'],a['exception_observer']['AIR_render_fixture'],tiled_revision)
                if a['exception_observer'].get('memoryless_probe'):exceptions['Metal_memoryless']=verify_memoryless(text,a['token'],a['exception_observer']['AIR_render_fixture'],tiled_revision)
                if a['exception_observer'].get('multisample_probe'):exceptions['Metal_multisample']=verify_multisample(text,a['token'],a['exception_observer']['AIR_multisample_fixture'],tiled_revision)
                if a['exception_observer'].get('presentation_probe'):exceptions['Metal_presentation']=verify_presentation(text,a['token'],a['exception_observer']['AIR_render_fixture'],a['exception_observer'].get('presentation_probe_lifecycle_revision',1))
                if a['exception_observer'].get('program_request_export'):exceptions['Program_request_export']=verify_program_request(text,a['token'],a['exception_observer']['program_request_export'])
                if a['exception_observer'].get('program_cache_scope'):
                    observer=a['exception_observer']
                    exceptions['Program_cache_scope']=verify_cache_scope(
                        text,a['token'],observer['program_cache_scope'],observer['target_process'])
                if a['exception_observer'].get('cif10_PNG_reference'):exceptions['CIF10_PNG_reference']=inspect_cif10_reference(text,a['token'],a['exception_observer']['cif10_reference_revision'],a['exception_observer'].get('png_imageio_encoder_source_sha256'))
                if a['exception_observer'].get('program_cache_inventory'):
                    from program_cache_inventory_evidence import inspect as inspect_inventory
                    exceptions['Program_cache_inventory']=inspect_inventory(text,a['token'],a['exception_observer']['program_cache_inventory'])
                if a['exception_observer'].get('poster_config_snapshot_revision'):
                    from poster_config_evidence import inspect as inspect_config
                    exceptions['Poster_configuration_metadata']=inspect_config(text,a['token'])
                if a['exception_observer'].get('poster_container_snapshot_revision'):
                    from poster_container_evidence import inspect as inspect_containers
                    exceptions['Poster_container_metadata']=inspect_containers(text,a['token'])
                    assert exceptions['Poster_container_metadata']['catalog_enumeration_complete'], 'Container metadata enumeration incomplete'
    boundary='serialized=1' if mode in ('ready','gpu') else 'serialized=0'
    assert re.search(r'SWEET LOOP MAP_BOUNDARY token='+a['token']+' '+boundary+r' claimed=1',scope)
    report={'version':a['version'],'mode':mode,'source':str(root.resolve()),'token':a['token'],'kernel_sha256':a['kernel_sha256'],
            'image_sha256':a['sha256'],'log_sha256':sha(raw),'return_complete':returned,
            'return_seconds_with_health':row['reset_to_fastboot_seconds'],
            'single_download_boot_verified':True,'actual_stage_verified':True,
            'complete_panel_and_peripheral_goal_not_achieved':True}
    report['payload_audit']=payload_proof
    if a.get('console_status_observation'):
        from controller import console_status_binding
        assert a['console_status_observation']==console_status_binding()
        commands=[json.loads(s)['command'] for s in (root/'cycle-01/serial-commands.jsonl').read_text().splitlines()]
        assert commands.count('status')==1,'One source-bound post-LIVE status query required'
        events=[json.loads(s) for s in (root/'events.jsonl').read_text().splitlines()]
        requests=[e for e in events if e['state']=='CONSOLE_STATUS_REQUESTED'];assert len(requests)==1
        request=requests[0];assert request['token']==a['token'] and request['current_LIVE'] and request['command_dispatches']==1
        offset=request['raw_offset'];assert start<offset<ack
        statuses=re.findall(r'VERMEER DEBUG: K70DBG004 events=(\d+) tx=(\d+) rx=(\d+) log=(\d+) dropped=(\d+)',text[offset:ack]);assert len(statuses)==1
        report['console_status']={k:int(v) for k,v in zip(('events','tx','rx','log','dropped'),statuses[0])}
        report['console_status']['one_current_LIVE_query']=True
    if 'screen_snapshot_binding' in a:
        commands=[json.loads(line)['command'] for line in (root/'cycle-01/serial-commands.jsonl').read_text(encoding='utf-8').splitlines()]
        disabled_info=_auto_screen_disabled_info(root,a['token'])
        if disabled_info is not None and 'screen' not in row:
            report['screen']={
                'auto_screen_disabled':True,
                'reason':disabled_info['reason'],
                'original_capture_after_seconds':disabled_info['original_capture_after'] if disabled_info['original_capture_after'] is not None else a.get('screen_capture_after_seconds'),
                'frame_commands_logged':commands.count('frame'),
                'external_screen_frames_in_log':len(re.findall(r'SWEET SCREEN END token='+re.escape(a['token'])+r' id=\d+ ',text)),
                'external_selftest_done':disabled_info['selftest_done'],
                'current_boot_source_and_payload_checked':False,
            }
        else:
            from scanout_snapshot import verify_saved
            assert commands.count('frame')==1, 'Exactly one screenshot command is required'
            assert 'screen' in row, 'Screen evidence missing from results.json'
            report['screen']=verify_saved(root/'cycle-01/screens',a,row['screen'],raw)
    if mode=='owner':report['snapshots']=snapshots
    if mode=='gpu':report['pixels_and_retirement']=pixels
    if mode=='gpu' and a['version']>=727:report['readonly_pixels']=readonly
    if mode=='gpu' and 'exception_observer' in a:report['exceptions']=exceptions
    if mode in ('gpu','ramcpu'):report['ram_library_binding']=record_library(a)
    if mode=='ramcpu':
        report['library_loaded_before_current_live']=text.index(library_line)<start
        report['ram_library_prefix']=ramcpu_prefix
    if serial_capture is not None:report['serial_capture']=serial_capture
    return report

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory');p.add_argument('--mode',required=True);p.add_argument('--output')
    a=p.parse_args();r=verify(a.directory,a.mode)
    if a.output:Path(a.output).write_text(json.dumps(r,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(r,indent=2))
