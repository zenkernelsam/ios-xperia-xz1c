import shutil
from pathlib import Path
here=Path(__file__).resolve().parent
old=here.parent/'lilac-gles-boundary-runtime-v724'
for name in ('package.py','run_live.py','surface_evidence.py','withdraw_evidence.py','caller_evidence.py','refresh_evidence.py','reuse_evidence.py','boundary_evidence.py','archive_run.py'):
    assert not (here/name).exists();shutil.copy2(old/name,here/name)
p=here/'package.py';source=p.read_text(encoding='utf-8')
assert source.count('lilac-gles-copy-reuse-20261111')==1
source=source.replace('lilac-gles-copy-reuse-20261111','lilac-gles-ca-state-20261111')
marker='    plan={"target_serial":"BH905ND69G"'
assert source.count(marker)==1
source=source.replace(marker,'    if args.mode=="gpu":goals += [r"sweetgl: bridge state selftest -> PASS"]\n'+marker)
# Native private/ready use the unchanged v724 package. New library CPU requires this library SHA.
source=source.replace('    assert b"sweetgl: full selftest ->"','    assert s["actual_ca_context_state_and_gl_bind_bodies_sanitized"] and s["actual_shared_resource_cache_locked_bodies_sanitized"]\n    assert b"sweetgl: bridge state selftest ->" in (library_dir/"ramfs/sweetgl.dylib").read_bytes()\n    assert b"sweetgl: full selftest ->"')
p.write_text(source,encoding='utf-8')
p=here/'run_live.py';s=p.read_text(encoding='utf-8')
s=s.replace('        if self.live and "sweetgl: copy context selftest -> WRONG" in line:self.surface_failure=True',
            '        if self.live and "sweetgl: copy context selftest -> WRONG" in line:self.surface_failure=True\n        if self.live and "sweetgl: bridge state selftest -> WRONG" in line:self.surface_failure=True\n        if self.live and re.search(r"sweetgl: bridge state step=.* mismatches=[1-9]",line):self.surface_failure=True')
p.write_text(s,encoding='utf-8')
p=here/'archive_run.py';s=p.read_text(encoding='utf-8').replace('evidence-20261111-v724-boundary-','evidence-20261111-v724-ca-state-');p.write_text(s,encoding='utf-8')
print('New runtime binds complete prior evidence plus real GLI bridge PASS; no device operation')
