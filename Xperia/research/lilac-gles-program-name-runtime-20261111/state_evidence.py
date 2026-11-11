"""Bind the six production GLI readbacks to independent spatial hashes and complete release/return."""
import argparse,importlib.util,json,re
from pathlib import Path
here=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('bound_state_evidence',here/'boundary_evidence.py')
base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
def expected_hash(selected,changed):
    width,height=(9,3) if selected else (7,5);value=14695981039346656037
    for y in range(8):
        for x in range(8):
            tx=((2*x+1)*width)//16;ty=((2*y+1)*height)//16
            pixel=[(tx*17+ty*23+selected*79+31)&255,(tx*7+ty*13+changed*113+47)&255,(tx*11+ty*5+selected*67+101)&255,255]
            if not selected:pixel=[pixel[3],pixel[2],pixel[1],pixel[0]]
            for byte in pixel:value=((value^byte)*1099511628211)&0xffffffffffffffff
    return f'{value:016x}'
def verify(directory):
    root=Path(directory);report=base.verify(root)
    row=json.loads((root/'results.json').read_text(encoding='utf-8'))[-1];a=row['artifact']
    text=(root/'cycle-01/serial.raw.log').read_bytes().decode('ascii','replace')
    live=text.index('SWEET LOOP LIVE proto=1 token='+a['token']);ack=text.index('SWEET LOOP ACK FASTBOOT token='+a['token'])
    scope=text[live:ack];steps=[];owners={};texture=program=None;position=-1
    for step in range(6):
        i=step&1;changed=int(step>=4);w,h=(9,3) if i else (7,5)
        pattern=r'sweetgl: bridge state step='+str(step)+r' context=(\d+) texture=(\d+) program=(\d+) width='+str(w)+r' height='+str(h)+r' images=1 updates='+str(changed)+r' checked=64 mismatches=0 err=0 hash='+expected_hash(i,changed)
        matches=list(re.finditer(pattern,scope));assert len(matches)==1,pattern;m=matches[0]
        assert m.start()>position;position=m.end();owner=int(m[1]);name=int(m[2]);prog=int(m[3]);assert owner and name and prog
        if step<2:owners[i]=owner
        assert owners[i]==owner
        texture=texture or name;program=program or prog;assert name==texture and prog==program
        steps.append({'step':step,'context':owner,'texture':name,'program':prog,'width':w,'height':h,'definitions':1,'updates':changed,'pixels':64,'mismatches':0,'hash':expected_hash(i,changed)})
    assert owners[0]!=owners[1] and 'sweetgl: bridge state selftest -> PASS' in scope
    assert 'sweetgl: bridge state selftest -> WRONG' not in text
    report.update(actual_production_gli_context_state_pixels_verified=True,bridge_state_steps=steps,
        actual_rectangle_program_and_argb_swizzle_isolated=True,actual_distinct_surface_copy_registry_isolated=True,
        bridge_pixels_checked=384,live_simultaneous_thread_rendering_not_verified=True,
        shared_eagl_contexts_and_shader_name_reuse_not_verified=True)
    return report
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory');p.add_argument('--output');args=p.parse_args();r=verify(args.directory)
    if args.output:Path(args.output).write_text(json.dumps(r,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:r[k] for k in ('token','kernel_sha256','library_sha256','actual_production_gli_context_state_pixels_verified','bridge_state_steps','final_close','final_caller_close','return_seconds_with_health')},indent=2))
