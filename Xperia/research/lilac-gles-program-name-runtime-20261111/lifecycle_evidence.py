"""Verify real repeated GLI relinks, sampler refreshes, source staging and deferred deletion."""
import argparse,importlib.util,json,re
from pathlib import Path
here=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('previous_ca_pixels',here/'state_evidence.py')
previous=importlib.util.module_from_spec(spec);spec.loader.exec_module(previous)
def frame(selected):
    w,h=(9,3) if selected else (7,5);pixels=[]
    for y in range(8):
        for x in range(8):
            sx=(2*x+1)*w//16;sy=(2*y+1)*h//16
            pixels.extend(((17*sx+23*sy+79*selected+31)&255,(7*sx+13*sy+47)&255,(11*sx+5*sy+67*selected+101)&255,255))
    return bytes(pixels)
def hash_bytes(data,value=14695981039346656037):
    for byte in data:value=((value^byte)*1099511628211)&0xffffffffffffffff
    return value
def verify(directory):
    root=Path(directory);report=previous.verify(root)
    row=json.loads((root/'results.json').read_text(encoding='utf-8'))[-1];a=row['artifact']
    text=(root/'cycle-01/serial.raw.log').read_bytes().decode('ascii','replace')
    live=text.index('SWEET LOOP LIVE proto=1 token='+a['token']);ack=text.index('SWEET LOOP ACK FASTBOOT token='+a['token']);scope=text[live:ack]
    value=14695981039346656037;marks=[];owner=shader=program=None;last=-1
    for step in range(160):
        selected=(step//2)&1;rectangle=int(step%2==0)
        value=hash_bytes(frame(selected),value);value=hash_bytes(frame(selected^1),value)
        if step%16 and step!=159:continue
        pattern=r'program life cycle step='+str(step)+r' context=(\d+) shader=(\d+) program=(\d+) rectangle='+str(rectangle)+r' shaders='+str(rectangle)+r' programs='+str(rectangle)+r' mask='+format(0x8000|(1<<(selected^1)),'x')+r' draws='+str((step+1)*2)+r' pixels='+str((step+1)*128)+r' mismatches=0 hash='+f'{value:016x}'
        matches=list(re.finditer(pattern,scope));assert len(matches)==1,pattern;m=matches[0]
        owner=owner or int(m[1]);shader=shader or int(m[2]);program=program or int(m[3]);assert owner and shader and program
        assert (int(m[1]),int(m[2]),int(m[3]))==(owner,shader,program) and m.start()>last;last=m.end()
        marks.append({'cycle':step,'context':owner,'shader':shader,'program':program,'draws':(step+1)*2,'pixels':(step+1)*128,'hash':f'{value:016x}'})
    def one(pattern):
        matches=list(re.finditer(pattern,scope));assert len(matches)==1,pattern;return matches[0]
    h0=f'{hash_bytes(frame(0)):016x}';h1=f'{hash_bytes(frame(1)):016x}'
    staged=one(r'program life staged compiled=1 checked=64 mismatches=0 hash='+h1)
    failure=one(r'program life failed_link cache_retained=1 mask=8002 gpu_draw_test=0')
    ds=one(r'program life deferred_shader alive=1 checked=64 mismatches=0 hash='+h1)
    dp=one(r'program life deferred_program alive=1 checked=64 mismatches=0 hash='+h1)
    recycled=one(r'program life recycled shader='+str(shader)+r' program='+str(program)+r' same_names=1 shaders=0 programs=0 fetches=0 checked=64 mismatches=0 hash='+h0)
    final=one(r'program life selftest -> PASS cycles=160 draws=320 pixels=20480 max_shaders=1 max_programs=1 extra_draws=4 hash='+f'{value:016x}')
    assert last<staged.start()<failure.start()<ds.start()<dp.start()<recycled.start()<final.start()
    enabled=one(r'sweetgl: shader names context='+str(owner)+r' fresh=1 reuse=1')
    retired=one(r'program life retired shader='+str(shader)+r' program='+str(program)+r' shader_alive=0 program_alive=0')
    new_names=one(r'program life new_names old_shader='+str(shader)+r' old_program='+str(program)+r' shader='+str(shader)+r' program='+str(program)+r' same_names=1')
    assert enabled.start()<scope.index('program life cycle step=0')
    assert dp.end()<retired.start()<new_names.start()<recycled.start()
    assert not re.search(r'shader names context=\d+ fresh=1 reuse=0',scope)
    assert 'program life selftest -> WRONG' not in text and 'shader lifecycle capacity exhausted' not in text
    report.update(actual_program_lifecycle_and_relinks_verified=True,actual_same_shader_and_program_160_relinks=True,
        actual_sampler_scalar_and_vector_mask_refresh_verified=True,actual_staged_source_keeps_compiled_shader_verified=True,
        actual_deferred_shader_and_program_delete_draws_verified=True,actual_recycled_shader_and_program_names_verified=True,
        actual_failed_link_bridge_cache_retention_verified=True,failed_link_gpu_rendering_not_verified=True,
        actual_fresh_private_mesa_name_reuse_enabled=True,actual_native_retirement_before_reuse_verified=True,
        lifecycle_draws=320,lifecycle_pixels=20480,lifecycle_extra_draw_pixels=256,
        lifecycle_hash=f'{value:016x}',lifecycle_checkpoints=marks,shader_and_program_table_peaks=1,
        all_object_limits_and_sampler_arrays_not_verified=True,hardware_frame_rate_not_inferred=True)
    return report
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory');p.add_argument('--output');args=p.parse_args();r=verify(args.directory)
    if args.output:Path(args.output).write_text(json.dumps(r,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:r[k] for k in ('token','kernel_sha256','library_sha256','actual_program_lifecycle_and_relinks_verified','lifecycle_draws','lifecycle_pixels','lifecycle_hash','lifecycle_checkpoints','final_close','final_caller_close','return_seconds_with_health')},indent=2))
