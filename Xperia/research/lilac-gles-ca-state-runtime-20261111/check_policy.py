import hashlib,importlib.util,json
from pathlib import Path
here=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('ca_state_live',here/'run_live.py')
live=importlib.util.module_from_spec(spec);spec.loader.exec_module(live)
token='0123456789abcdef'
for sample in ('sweetgl: bridge state selftest -> WRONG','sweetgl: bridge state step=2 context=8 texture=1 program=3 width=7 height=5 images=1 updates=0 checked=64 mismatches=1 err=0'):
    p=live.RamPolicy(token,['sweetgl: bridge state selftest -> PASS'],30)
    p.feed(sample,1);assert p.decision(1).kind=='WAIT'
    p.feed('SWEET LOOP LIVE proto=1 token='+token+' mode=graceful pon=0x06',2)
    p.feed(sample,3);assert p.decision(3).kind=='REVISE'
p=live.RamPolicy(token,['sweetgl: bridge state selftest -> PASS'],30)
p.feed('SWEET LOOP LIVE proto=1 token=1111111111111111 mode=graceful pon=0x06',1)
p.feed('sweetgl: bridge state selftest -> PASS',2);assert p.decision(40).kind=='WAIT'
p.feed('SWEET LOOP LIVE proto=1 token='+token+' mode=graceful pon=0x06',41)
assert p.decision(60).kind=='WAIT' and p.decision(71).kind=='PASS'
source=(here/'package.py').read_text(encoding='utf-8')
assert 'if args.mode=="gpu":goals += [r"sweetgl: bridge state selftest -> PASS"]' in source
assert '"max_cycles":1' in source and '"on_failure":"stop"' in source
proof={'actual_policy_current_live_failure_requests_normal_return':True,'current_token_gate_preserved':True,
       'bridge_pass_required':True,'single_cycle_and_no_failure_replay':True,'device_operations':0,
       'sources':{n:hashlib.sha256((here/n).read_bytes()).hexdigest() for n in ('package.py','run_live.py','state_evidence.py')}}
(here/'policy-provenance.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf-8')
print('Actual RAM policy replay PASS: current LIVE failures revise/return, old token cannot pass, bridge goal required, one shot only')
