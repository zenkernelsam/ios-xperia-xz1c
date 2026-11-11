"""Preserve the first REVISE and independently verify its completed pixel component."""
import argparse,hashlib,importlib.util,json,re
from pathlib import Path
here=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('life_component',here/'lifecycle_evidence.py')
life=importlib.util.module_from_spec(spec);spec.loader.exec_module(life)
spec=importlib.util.spec_from_file_location('original_life_package',here/'package.py')
package=importlib.util.module_from_spec(spec);spec.loader.exec_module(package)
def verify(directory):
    root=Path(directory);row=json.loads((root/'results.json').read_text(encoding='utf-8'))[-1];a=row['artifact']
    assert row['result']=='REVISE' and row['simulated'] is False
    assert row['boot_dispatches']==row['reset_requests']==1 and row['boot_wire']['retries']==0
    image=package.verify(a)
    raw=(root/'cycle-01/serial.raw.log').read_bytes()
    assert hashlib.sha256(raw).hexdigest()==row['log_sha256'] and row['return_log_complete']
    returned=package.native.inspect_return(raw,a['token'],row['checkpoint_log_bytes'],require_drain=True)
    assert returned['complete']
    text=raw.decode('ascii','replace')
    begin=text.index('SWEET LOOP LIVE proto=1 token='+a['token'])
    ack=text.index('SWEET LOOP ACK FASTBOOT token='+a['token']);scope=text[begin:ack]
    def one(pattern):
        found=list(re.finditer(pattern,scope));assert len(found)==1,pattern;return found[0]
    aggregate=14695981039346656037;owner=shader=program=None;last=-1
    for step in range(160):
        selected=(step//2)&1;rect=int(step%2==0)
        aggregate=life.hash_bytes(life.frame(selected),aggregate);aggregate=life.hash_bytes(life.frame(selected^1),aggregate)
        if step%16 and step!=159:continue
        m=one(r'program life cycle step='+str(step)+r' context=(\d+) shader=(\d+) program=(\d+) rectangle='+str(rect)+r' shaders='+str(rect)+r' programs='+str(rect)+r' mask='+format(0x8000|(1<<(selected^1)),'x')+r' draws='+str((step+1)*2)+r' pixels='+str((step+1)*128)+r' mismatches=0 hash='+f'{aggregate:016x}')
        owner=owner or int(m[1]);shader=shader or int(m[2]);program=program or int(m[3])
        assert (int(m[1]),int(m[2]),int(m[3]))==(owner,shader,program) and m.start()>last;last=m.end()
    h1=f'{life.hash_bytes(life.frame(1)):016x}'
    for label in ('staged compiled=1','deferred_shader alive=1','deferred_program alive=1'):
        m=one(r'program life '+label+r' checked=64 mismatches=0 hash='+h1);assert m.start()>last;last=m.end()
    assert 'program life recycled' not in scope and 'program life selftest -> WRONG' in scope
    boundary=one(r'SWEET LOOP MAP_BOUNDARY token='+a['token']+r' serialized=1 claimed=1')
    assert boundary.start()>last
    report={'original_controller_result':'REVISE','original_result_preserved':True,'component_only':True,
        'source':str(root),'kernel_sha256':a['kernel_sha256'],'library_sha256':a['ram_library_sha256'],
        'image_sha256':a['sha256'],'log_sha256':row['log_sha256'],'token':a['token'],'full_payload':image,
        'actual_160_relinks_and_320_draws_pixels_verified':True,'pixels':20480,'hash':f'{aggregate:016x}',
        'staged_and_deferred_extra_pixels_verified':192,'native_same_name_reuse_not_verified':True,
        'failed_link_rendering_not_verified':True,'return_complete':returned,
        'return_seconds_with_health':row['reset_to_fastboot_seconds'],'full_ui_fps_peripheral_goal_not_complete':True}
    return report
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory');p.add_argument('--output');args=p.parse_args();r=verify(args.directory)
    if args.output:Path(args.output).write_text(json.dumps(r,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:r[k] for k in ('original_controller_result','component_only','token','pixels','hash','return_seconds_with_health')},indent=2))
