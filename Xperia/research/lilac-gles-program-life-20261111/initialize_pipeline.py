from pathlib import Path
here=Path(__file__).resolve().parent;prior=here.parent/'lilac-gles-ca-state-20261111'
text=(prior/'build_pipeline.py').read_text(encoding='utf-8')
text=text.replace("prior=here.parent/'lilac-gles-copy-reuse-20261111'","prior=here.parent/'lilac-gles-ca-state-20261111'")
text=text.replace("state-provenance.json","lifecycle-provenance.json")
text=text.replace("assert proof['actual_ca_context_state_and_gl_bind_bodies_sanitized'] and proof['actual_shared_resource_cache_locked_bodies_sanitized']", "assert proof['actual_shader_program_lifecycle_bodies_sanitized'] and proof['actual_prior_same_object_capacity_failure_reproduced']")
text=text.replace('actual_production_gli_pixels_pending=True,','actual_production_gli_pixels_pending=True,actual_shader_program_lifecycle_bodies_sanitized=True,')
text=text.replace('CA_STATE_RAM_BUILD_STARTED','PROGRAM_LIFECYCLE_RAM_BUILD_STARTED').replace("b'bridge state selftest'","b'program life selftest'")
assert not (here/'build_pipeline.py').exists();(here/'build_pipeline.py').write_text(text,encoding='utf-8')
runtime=here.parent/'lilac-gles-program-life-runtime-20261111';runtime.mkdir(exist_ok=True)
old=here.parent/'lilac-gles-ca-state-runtime-20261111'
for name in ('package.py','run_live.py','surface_evidence.py','withdraw_evidence.py','caller_evidence.py','refresh_evidence.py','reuse_evidence.py','boundary_evidence.py','state_evidence.py','archive_run.py'):
    out=runtime/name;assert not out.exists();out.write_bytes((old/name).read_bytes())
p=runtime/'package.py';s=p.read_text(encoding='utf-8').replace('lilac-gles-ca-state-20261111','lilac-gles-program-life-20261111')
s=s.replace('    assert s["actual_ca_context_state_and_gl_bind_bodies_sanitized"]', '    assert s["actual_shader_program_lifecycle_bodies_sanitized"]\n    assert b"sweetgl: program life selftest ->" in (library_dir/"ramfs/sweetgl.dylib").read_bytes()\n    assert s["actual_ca_context_state_and_gl_bind_bodies_sanitized"]')
s=s.replace('    plan={"target_serial":"BH905ND69G"','    if args.mode=="gpu":goals += [r"sweetgl: program life selftest -> PASS cycles=160 draws=320 pixels=20480 max_shaders=1 max_programs=1 extra_draws=4"]\n    plan={"target_serial":"BH905ND69G"')
p.write_text(s,encoding='utf-8')
p=runtime/'run_live.py';s=p.read_text(encoding='utf-8')
s=s.replace('        if self.live and "sweetgl: bridge state selftest -> WRONG" in line:self.surface_failure=True', '        if self.live and "sweetgl: bridge state selftest -> WRONG" in line:self.surface_failure=True\n        if self.live and ("sweetgl: program life selftest -> WRONG" in line or "sweetgl: shader lifecycle capacity exhausted" in line):self.surface_failure=True\n        if self.live and re.search(r"sweetgl: program life pixels .*mismatches=[1-9]",line):self.surface_failure=True')
p.write_text(s,encoding='utf-8')
p=runtime/'archive_run.py';s=p.read_text(encoding='utf-8').replace('evidence-20261111-v724-ca-state-','evidence-20261111-v724-program-life-');p.write_text(s,encoding='utf-8')
print('New pipeline and one-shot runtime initialized; new CPU gate and lifecycle GPU goal required')
