import datetime,hashlib,importlib.util,json,re,subprocess
from pathlib import Path
here=Path(__file__).resolve().parent;host='ciscohe@192.168.68.54';remote='Desktop/ios-xperia-xz1c/research/'+here.name
subprocess.run(['scp','-q',host+':Desktop/ios-xperia-xz1c/research/mesa/src/mesa/main/hash.c',str(here/'mesa-hash.c')],check=True,timeout=25)
spec=importlib.util.spec_from_file_location('reader',here.parent/'lilac-gpu-withdraw-v722/source_contract.py');reader=importlib.util.module_from_spec(spec);spec.loader.exec_module(reader)
def body(source,name):
    match=re.search(r'\b'+re.escape(name)+r'\([^;{}]*\)\s*\{',source);assert match
    return reader.body(source[match.start():],name)
source=(here/'sources/sweetgl.c').read_text(encoding='utf-8')
(here/'name-init-body.inc').write_text('static bool '+body(source,'sweetgl_prepare_shader_names')+'\n',encoding='utf-8')
(here/'mesa-enable-body.inc').write_text('void '+body((here/'mesa-hash.c').read_text(encoding='utf-8'),'_mesa_HashEnableNameReuse')+'\n',encoding='utf-8')
assert source.index('sweetgl_prepare_shader_names(st,share==NULL)')<source.index('st->frontend_context = c;')
ssh=['ssh','-o','BatchMode=yes',host]
subprocess.run(ssh+['mkdir -p '+remote],check=True,timeout=20)
files=[here/'test_names.c',here/'name-init-body.inc',here/'mesa-enable-body.inc']
subprocess.run(['scp','-q',*map(str,files),host+':'+remote+'/'],check=True,timeout=25)
r=subprocess.run(ssh+['cd '+remote+' && clang -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined test_names.c -o test-names && ./test-names'],capture_output=True,text=True,encoding='utf-8',timeout=40)
attempt=here/'name-checks'/datetime.datetime.now().strftime('%Y%m%d-%H%M%S');attempt.mkdir(parents=True)
(attempt/'names.log').write_text(r.stdout+r.stderr,encoding='utf-8');(attempt/'names.rc').write_text(str(r.returncode)+'\n');print(r.stdout+r.stderr,flush=True);assert r.returncode==0
proof={'actual_fresh_empty_private_namespace_init_sanitized':True,'before_context_publication':True,'existing_and_shared_namespace_unchanged':True,
       'actual_id_reuse_requires_gpu_evidence':True,'device_operations':0,'attempt':str(attempt),
       'sources':{p.relative_to(here).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in files+[here/'sources/sweetgl.c',here/'mesa-hash.c']}}
(here/'name-reuse-provenance.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf-8')
