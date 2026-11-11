import hashlib,importlib.util,json
from pathlib import Path
here=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('program_life_ops',here/'run_live.py')
ops=importlib.util.module_from_spec(spec);spec.loader.exec_module(ops)
token='0123456789abcdef';goal='sweetgl: program life selftest -> PASS'
for sample in ('sweetgl: program life selftest -> WRONG','sweetgl: shader lifecycle capacity exhausted shader=2','sweetgl: program life pixels selected=0 mismatches=1 err=0','sweetgl: shader names context=10 fresh=1 reuse=0'):
    policy=ops.RamPolicy(token,[goal],30);policy.feed(sample,0);assert policy.decision(1).kind=='WAIT'
    policy.feed('SWEET LOOP LIVE proto=1 token='+token+' mode=graceful pon=0x06',2);policy.feed(sample,3);assert policy.decision(3).kind=='REVISE'
policy=ops.RamPolicy(token,[goal],30)
policy.feed('SWEET LOOP LIVE proto=1 token=1111111111111111',0);policy.feed(goal,1);assert policy.decision(40).kind=='WAIT'
policy.feed('SWEET LOOP LIVE proto=1 token='+token,41);assert policy.decision(70).kind=='WAIT' and policy.decision(71).kind=='PASS'
source=(here/'package.py').read_text(encoding='utf-8')
assert 'program life selftest -> PASS cycles=160 draws=320 pixels=20480' in source and '"max_cycles":1' in source
proof={'actual_lifecycle_errors_request_current_live_normal_return':True,'current_token_required':True,'one_shot_lifecycle_goal_required':True,'device_operations':0,
       'sources':{n:hashlib.sha256((here/n).read_bytes()).hexdigest() for n in ('package.py','run_live.py','lifecycle_evidence.py')}}
(here/'policy-provenance.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf-8')
print('Lifecycle actual policy replay PASS: current LIVE errors return, old token cannot pass, one shot + full lifecycle required')
