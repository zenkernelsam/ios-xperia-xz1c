import hashlib,json,re,subprocess
from pathlib import Path
here=Path(__file__).resolve().parent;host='ciscohe@192.168.68.54'
for label,folder in [('new',here.name),('before','lilac-gles-ca-state-20261111')]:
    subprocess.run(['scp','-q',host+':Desktop/ios-xperia-xz1c/research/'+folder+'/sources/out/dispatch.c',str(here/(label+'-dispatch.c'))],check=True,timeout=25)
def entries(path):
    text=path.read_text(encoding='utf-8');match=re.search(r'void \*const sgl_dispatch\[1036\] = \{([^}]+)\}',text);assert match
    rows=[r.strip().rstrip(',') for r in match[1].splitlines() if r.strip()];assert len(rows)==1036;return rows
old=entries(here/'before-dispatch.c');new=entries(here/'new-dispatch.c')
layout={name:int(slot) for slot,name in (line.split() for line in (here/'sources/ios-dispatch.txt').read_text().splitlines() if line.strip())}
names=['glCreateShaderObjectARB','glCreateProgramObjectARB','glUseProgramObjectARB','glUniform1i','glUniform1iv']
slots={layout[n]:'sgl_'+n[2:] for n in names}
for i,function in slots.items():assert new[i]=='(void *)'+function and old[i]=='(void *)w_'+str(i),(i,new[i])
for i in range(1036):
    if i not in slots:assert new[i]==old[i],i
proof={'actual_generated_gli_slots_verified':True,'unchanged_other_1031_slot_targets':True,'slots':slots,
       'new_dispatch_sha256':hashlib.sha256((here/'new-dispatch.c').read_bytes()).hexdigest(),'device_operations':0}
(here/'dispatch-actual-audit.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf-8')
print(json.dumps(proof))
