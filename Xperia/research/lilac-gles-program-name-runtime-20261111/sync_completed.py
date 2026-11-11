"""Preserve all five results, separate visual incompleteness, and sync the Mac handoff."""
import hashlib,json,re,subprocess
from pathlib import Path
here=Path(__file__).resolve().parent;patch=here.parent.parent
stages=[]
labels=['program-life-cpu','program-life-gpu','program-name-cpu','program-name-gpu','program-name-panel']
for label in labels:
    folder=here.parent/('evidence-20261111-v724-'+label)
    row=json.loads((folder/'results.json').read_text(encoding='utf-8'))[-1];a=row['artifact']
    archive=json.loads((folder/'archive-manifest.json').read_text(encoding='utf-8'))
    assert not row['simulated'] and row['boot_wire']['retries']==0
    assert row['boot_dispatches']==row['reset_requests']==1 and row['return_log_complete']
    stages.append({'label':label,'archive':folder.name,'original_result':row['result'],'token':a['token'],
        'library_sha256':a['ram_library_sha256'],'image_sha256':a['sha256'],'log_sha256':row['log_sha256'],
        'return_seconds':row['reset_to_fastboot_seconds'],'files':len(archive['files']),
        'bytes':sum(f['bytes'] for f in archive['files'])})
actual=json.loads((here/'lifecycle-actual-evidence.json').read_text(encoding='utf-8'))
record={'kernel_sha256':actual['kernel_sha256'],'successful_library_sha256':actual['library_sha256'],'stages':stages,
    'lifecycle_pixels':actual['lifecycle_pixels'],'lifecycle_hash':actual['lifecycle_hash'],
    'final_close':actual['final_close'],'final_caller_close':actual['final_caller_close'],
    'native_same_name_reuse_verified':True,'prior_revise_preserved':True,'full_ui_fps_and_peripheral_goal_not_complete':True}
(here/'completed-stages.json').write_text(json.dumps(record,indent=2)+'\n',encoding='utf-8')
folder=here.parent/'evidence-20261111-v724-program-name-panel';row=json.loads((folder/'results.json').read_text(encoding='utf-8'))[-1]
text=(folder/'cycle-01/serial.raw.log').read_bytes().decode('ascii','replace')
boundary=text.index('SWEET LOOP MAP_BOUNDARY token='+row['artifact']['token'])
ack=text.index('SWEET LOOP ACK FASTBOOT token='+row['artifact']['token'])
crashes=[m.start() for m in re.finditer(r'CRASH backboardd\[\d+\] sig',text)]
assert crashes and all(p>boundary for p in crashes)
glyph=re.search(r'trace TexImage2D .*?448x239 fmt 0x1906',text);assert glyph and glyph.start()>boundary
cameras={}
for label in ('camera-probe','camera'):
    data=json.loads((folder/'cycle-01'/label/'capture.json').read_text(encoding='utf-8'))
    assert data['protocol']=='override-af-mjpeg' and data['rotation']==90 and not data['fallback_once']
    cameras[label]={'mjpeg_frames':data['stream_frames'],'sampled_frames':len(data['frames']),'rotation':90,'fallback_once':False}
visual={'source':str(folder),'token':row['artifact']['token'],'original_controller_result':'PASS',
    'lifecycle_data_verified':True,'visual_verdict':'INCOMPLETE_TIME_DATE_WALLPAPER',
    'observed_green_charge_icon_camera_button_white_navigation_bar':True,'time_date_wallpaper_not_visible':True,
    'camera':cameras,'photo':'cycle-01/camera/frame-0120.jpg','boundary_byte':boundary,'ack_byte':ack,
    'clock_alpha_texture_byte':glyph.start(),'post_boundary_backboardd_crash_bytes':crashes,
    'actual_running_before_close_gpu_timeout_not_inferred':True,
    'recommendation':'Same kernel/library, minimum real panel observation about 180 seconds, unchanged 300 second watchdog and prompt error return',
    'full_ui_colour_frame_rate_not_verified':True}
(here/'panel-observation.json').write_text(json.dumps(visual,indent=2)+'\n',encoding='utf-8')
host='ciscohe@192.168.68.54';remote='Desktop/ios-xperia-xz1c/research/'+here.name
files=[patch/'GPU-PROGRAM-LIFECYCLE-2026-11-11.md',patch/'CONTINUE-GPU-PROGRAM-LIFE-2026-11-11.md',
       here/'completed-stages.json',here/'lifecycle-actual-evidence.json',here/'panel-lifecycle-evidence.json',here/'panel-observation.json',here/'cpu-actual-evidence.json']
subprocess.run(['ssh','-o','BatchMode=yes',host,'mkdir -p '+remote],check=True,timeout=20)
subprocess.run(['scp','-q',*map(str,files),host+':'+remote+'/'],check=True,timeout=40)
code="""from pathlib import Path
import hashlib
root=Path('Desktop/ios-xperia-xz1c');folder=root/'research/lilac-gles-program-name-runtime-20261111'
for name,digest in EXPECTED.items():assert hashlib.sha256((folder/name).read_bytes()).hexdigest()==digest,name
title='## 2026-11-11 v724 shader/program生命周期与真正名字复用实机PASS，面板UI未完成'
note=root/'NOTES.md';old=note.read_text(encoding='utf-8')
if title not in old:note.write_text(title+chr(10)*2+(folder/'GPU-PROGRAM-LIFECYCLE-2026-11-11.md').read_text(encoding='utf-8')+chr(10)+old,encoding='utf-8')
print('PROGRAM_LIFECYCLE_FIVE_STAGES_AND_VISUAL_INCOMPLETE_SYNCED')
""".replace('EXPECTED',repr({p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in files}))
local=here/'sync_mac_completed.py';local.write_text(code,encoding='utf-8')
subprocess.run(['scp','-q',str(local),host+':'+remote+'/'],check=True,timeout=20)
subprocess.run(['ssh','-o','BatchMode=yes',host,'python3 '+remote+'/sync_mac_completed.py'],check=True,timeout=25)
print(json.dumps({'stages':stages,'camera':cameras,'full_goal_active':True}))
