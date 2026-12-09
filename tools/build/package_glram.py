"""Make a new bounded read-only HFS RAM-library image from the canonical build outputs."""
import argparse,hashlib,json,os,shutil,struct,subprocess,time,zlib
from pathlib import Path
root=Path(__file__).resolve().parents[2]

GALLIUM_CFG_MAX_BYTES = 4096
GALLIUM_CFG_MAX_PROCS = 64
GALLIUM_CFG_MAX_NAME_LEN = 63
GALLIUM_CFG_MAX_LINE_LEN = 255
_GALLIUM_NAME_CHARS = set('ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-')

def validate_gallium_cfg(cfg_path):
    """Validate read-only /dev/sglram/gallium.cfg with identical bounds to MetalGalliumConfig.h."""
    cfg_path = Path(cfg_path)
    if not cfg_path.is_file():
        raise ValueError(f'gallium.cfg not found: {cfg_path}')
    raw = cfg_path.read_bytes()
    if len(raw) > GALLIUM_CFG_MAX_BYTES:
        raise ValueError(f'gallium.cfg exceeds {GALLIUM_CFG_MAX_BYTES} bytes: {len(raw)}')
    if b'\x00' in raw:
        raise ValueError('gallium.cfg contains embedded NUL byte')
    try:
        text = raw.decode('utf-8')
    except UnicodeDecodeError as exc:
        raise ValueError(f'gallium.cfg is not valid UTF-8: {exc}') from exc
    procs = []
    version = 1
    default_backend = None
    def add_proc(name):
        if not (1 <= len(name) <= GALLIUM_CFG_MAX_NAME_LEN) or not all(ch in _GALLIUM_NAME_CHARS for ch in name):
            raise ValueError(f'Invalid process name in gallium.cfg: {name!r}')
        if name not in procs:
            if len(procs) >= GALLIUM_CFG_MAX_PROCS:
                raise ValueError(f'gallium.cfg exceeds {GALLIUM_CFG_MAX_PROCS} process entries')
            procs.append(name)
    for raw_line in text.splitlines():
        if raw_line.endswith('\r'):
            raw_line = raw_line[:-1]
        if len(raw_line) > GALLIUM_CFG_MAX_LINE_LEN:
            raise ValueError(f'gallium.cfg line exceeds {GALLIUM_CFG_MAX_LINE_LEN} bytes')
        line = raw_line.split('#', 1)[0].strip()
        if not line:
            continue
        if '=' not in line:
            add_proc(line)
            continue
        k, v = line.split('=', 1)
        k, v = k.strip(), v.strip()
        if not k or not v:
            raise ValueError(f'Malformed key=value line in gallium.cfg: {raw_line!r}')
        if k == 'version':
            if v != '1':
                raise ValueError(f'Unsupported gallium.cfg version: {v!r}')
            version = 1
        elif k in ('proc', 'register'):
            parts = [part.strip() for part in v.split(',')]
            if not parts or any(not part for part in parts):
                raise ValueError(f'Malformed process list in gallium.cfg: {raw_line!r}')
            for part in parts:
                add_proc(part)
        elif k == 'default_backend':
            if v not in ('gles', 'gallium'):
                raise ValueError(f'Invalid default_backend in gallium.cfg: {v!r}')
            default_backend = v
        else:
            if not (1 <= len(k) <= GALLIUM_CFG_MAX_NAME_LEN) or not all(ch in _GALLIUM_NAME_CHARS for ch in k):
                raise ValueError(f'Invalid key in gallium.cfg: {k!r}')
    return {
        'bytes': len(raw),
        'sha256': hashlib.sha256(raw).hexdigest(),
        'version': version,
        'default_backend': default_backend,
        'allowed_processes': procs,
        'cmdline_bytes_added': 0,
    }


QUIET_CFG_MAX_BYTES = 4096
QUIET_CFG_MAX_PROCS = 32
QUIET_CFG_MAX_NAME_LEN = 63
QUIET_CFG_MAX_LINE_LEN = 255

def validate_quiet_cfg(cfg_path):
    """Validate read-only /dev/sglram/quiet.cfg with identical fail-closed bounds to quiet_stub.c."""
    cfg_path = Path(cfg_path)
    if not cfg_path.is_file() or cfg_path.is_symlink():
        raise ValueError(f'quiet.cfg not found or symlink: {cfg_path}')
    raw = cfg_path.read_bytes()
    if len(raw) > QUIET_CFG_MAX_BYTES:
        raise ValueError(f'quiet.cfg exceeds {QUIET_CFG_MAX_BYTES} bytes: {len(raw)}')
    if b'\x00' in raw:
        raise ValueError('quiet.cfg contains embedded NUL byte')
    try:
        text = raw.decode('utf-8')
    except UnicodeDecodeError as exc:
        raise ValueError(f'quiet.cfg is not valid UTF-8: {exc}') from exc
    procs = []
    version = 1
    def add_proc(name):
        if not (1 <= len(name) <= QUIET_CFG_MAX_NAME_LEN) or not all(ch in _GALLIUM_NAME_CHARS for ch in name):
            raise ValueError(f'Invalid process name in quiet.cfg: {name!r}')
        if name not in procs:
            if len(procs) >= QUIET_CFG_MAX_PROCS:
                raise ValueError(f'quiet.cfg exceeds {QUIET_CFG_MAX_PROCS} process entries')
            procs.append(name)
    for raw_line in text.splitlines():
        if raw_line.endswith('\r'):
            raw_line = raw_line[:-1]
        if len(raw_line) > QUIET_CFG_MAX_LINE_LEN:
            raise ValueError(f'quiet.cfg line exceeds {QUIET_CFG_MAX_LINE_LEN} bytes')
        line = raw_line.split('#', 1)[0].strip()
        if not line:
            continue
        if '=' not in line:
            add_proc(line)
            continue
        k, v = line.split('=', 1)
        k, v = k.strip(), v.strip()
        if not k or not v:
            raise ValueError(f'Malformed key=value line in quiet.cfg: {raw_line!r}')
        if k == 'version':
            if v != '1':
                raise ValueError(f'Unsupported quiet.cfg version: {v!r}')
            version = 1
        elif k in ('proc', 'quiet'):
            parts = [part.strip() for part in v.split(',')]
            if not parts or any(not part for part in parts):
                raise ValueError(f'Malformed process list in quiet.cfg: {raw_line!r}')
            for part in parts:
                add_proc(part)
        else:
            raise ValueError(f'Unsupported key in quiet.cfg: {k!r}')
    return {
        'bytes': len(raw),
        'sha256': hashlib.sha256(raw).hexdigest(),
        'version': version,
        'silenced_processes': procs,
        'cmdline_bytes_added': 0,
    }

p=argparse.ArgumentParser();p.add_argument('--output');p.add_argument('--frontend')
p.add_argument('--presigned',action='store_true');p.add_argument('--observer');p.add_argument('--metal-resources');p.add_argument('--metal-resources-gallium');p.add_argument('--geocompat-package');p.add_argument('--wallpaper-shim');p.add_argument('--gallium-cfg');p.add_argument('--quiet-stub');p.add_argument('--quiet-cfg');a=p.parse_args()
out=Path(a.output).absolute() if a.output else root/'build'/('glram-'+time.strftime('%Y%m%d-%H%M%S'))
assert out.is_relative_to(root/'build') and not out.exists();out.mkdir(parents=True)
frontend=Path(a.frontend).absolute() if a.frontend else root/'build/sweetgl'
assert frontend.is_relative_to(root/'build')
inputs={'sweetgl.dylib':frontend/'sweetgl.dylib','libglapi.0.dylib':frontend/'libglapi.0.dylib',
        'georead.dylib':frontend/'georead.dylib' if a.presigned else root/'build/geocompat/georead.dylib'}
observer_manifest=None
resource_manifest=None
gallium_resource_manifest=None
geocompat_manifest=None
wallpaper_shim_manifest=None
gallium_cfg_manifest=None
quiet_stub_manifest=None
quiet_cfg_manifest=None
data_files={}
if a.geocompat_package:
    assert a.presigned,'New geocompat keeps exact tested GPU/frontend signed bytes'
    geocompat=Path(a.geocompat_package).resolve();assert geocompat.is_relative_to(root/'build')
    geocompat_manifest=json.loads((geocompat/'manifest.json').read_bytes())
    assert geocompat_manifest['revision'] in (1,2,3,4) and geocompat_manifest['host_ASan_UBSan_real_four_argument_provider_dispatch_passed']
    if geocompat_manifest['revision']>=2:
        assert geocompat_manifest['host_ASan_UBSan_shared_log_writer_EINTR_partial_errno_passed'] and geocompat_manifest['original_icon_model_identity_ABI_host_passed']
        assert geocompat_manifest['read_only_layout_observer_revision']==geocompat_manifest['revision'] and geocompat_manifest['layout_snapshot_once_after_constructor_seconds']==120
        if geocompat_manifest['revision'] in (3,4):assert geocompat_manifest['native_root_grid_mode_control_revision']==1 and geocompat_manifest['original_full_folder_dock_model_ABI_host_passed']
        if geocompat_manifest['revision']==4:assert geocompat_manifest['label_ownership_capture_revision']==1 and geocompat_manifest['original_view_tree_ancestry_host_passed'] and geocompat_manifest['host_original_ancestry_wire_decoder_passed']
    assert geocompat_manifest['exact_native360x640_720x1280_scale2_flat_provider']
    assert hashlib.sha256((geocompat/'georead.dylib').read_bytes()).hexdigest()==geocompat_manifest['library_sha256']
    assert all(hashlib.sha256((root/p).read_bytes()).hexdigest()==sha for p,sha in geocompat_manifest['source_files'].items())
    inputs['georead.dylib']=geocompat/'georead.dylib'
if a.observer:
    assert a.presigned, 'Observer trial preserves the tested frontend bytes'
    observer=Path(a.observer).resolve();assert observer.is_relative_to(root/'build')
    observer_manifest=json.loads((observer/'manifest.json').read_bytes())
    assert observer_manifest['target_process'] in ('AegirPoster','backboardd','CollectionsPoster') and observer_manifest['host_asan_ubsan_passed']
    assert observer_manifest['native_original_chain_and_bound_test_passed']
    file=observer/'exception_observe.dylib'
    assert hashlib.sha256(file.read_bytes()).hexdigest()==observer_manifest['library_sha256']
    inputs['exception_observe.dylib']=file
if a.metal_resources:
    assert a.presigned and observer_manifest and (observer_manifest.get('metal_resource_probe') or observer_manifest.get('registration_only'))
    resources=Path(a.metal_resources).resolve();assert resources.is_relative_to(root/'build')
    resource_manifest=json.loads((resources/'manifest.json').read_bytes())
    assert resource_manifest==observer_manifest['metal_resources']
    assert resource_manifest['gles_library_sha256']==hashlib.sha256(inputs['sweetgl.dylib'].read_bytes()).hexdigest()
    inputs['MetalResources.dylib']=resources/'MetalResources.dylib'
    assert hashlib.sha256(inputs['MetalResources.dylib'].read_bytes()).hexdigest()==resource_manifest['library_sha256']
if a.metal_resources_gallium:
    assert a.presigned and not observer_manifest and not resource_manifest, 'Gallium standalone MetalResources coexists without exception_observer'
    resources=Path(a.metal_resources_gallium).resolve();assert resources.is_relative_to(root/'build')
    gallium_resource_manifest=json.loads((resources/'manifest.json').read_bytes())
    assert gallium_resource_manifest['only_explicit_resource_factory'] and gallium_resource_manifest['system_Metal_plugin_not_advertised']
    assert gallium_resource_manifest['gles_library_sha256']==hashlib.sha256(inputs['sweetgl.dylib'].read_bytes()).hexdigest()
    inputs['MetalResources.dylib']=resources/'MetalResources.dylib'
    assert hashlib.sha256(inputs['MetalResources.dylib'].read_bytes()).hexdigest()==gallium_resource_manifest['library_sha256']
if a.wallpaper_shim:
    assert a.presigned,'Wallpaper shim preserves the tested frontend bytes'
    wshim=Path(a.wallpaper_shim).resolve();assert wshim.is_relative_to(root/'build')
    wallpaper_shim_manifest=json.loads((wshim/'manifest.json').read_bytes())
    assert wallpaper_shim_manifest['revision']==1 and wallpaper_shim_manifest['target_process']=='CollectionsPoster'
    assert wallpaper_shim_manifest['selector']=='+[WKWallpaperBundle shouldLoadWallpaperBundleAtURL:]'
    assert wallpaper_shim_manifest['target_logical_screen_class']=='375w-812h@3x~iphone'
    assert wallpaper_shim_manifest['preserves_display_geometry'] is True and wallpaper_shim_manifest['zero_log'] is True
    assert wallpaper_shim_manifest['host_asan_ubsan_passed'] is True
    assert hashlib.sha256((wshim/'wallpaper_shim.dylib').read_bytes()).hexdigest()==wallpaper_shim_manifest['library_sha256']
    assert all(hashlib.sha256((root/p).read_bytes()).hexdigest()==h for p,h in wallpaper_shim_manifest['source_files'].items())
    inputs['wallpaper_shim.dylib']=wshim/'wallpaper_shim.dylib'
if a.gallium_cfg:
    gcfg=Path(a.gallium_cfg).resolve();assert gcfg.is_relative_to(root)
    gallium_cfg_manifest=validate_gallium_cfg(gcfg)
    data_files['gallium.cfg']=gcfg
if a.quiet_stub:
    assert a.presigned,'Quiet stub preserves the tested frontend bytes'
    qstub=Path(a.quiet_stub).resolve();assert qstub.is_relative_to(root/'build')
    quiet_stub_manifest=json.loads((qstub/'manifest.json').read_bytes())
    assert quiet_stub_manifest['revision']==1 and quiet_stub_manifest['host_asan_ubsan_passed'] is True
    assert quiet_stub_manifest['fail_closed'] is True and quiet_stub_manifest['zero_userdata_write'] is True
    assert quiet_stub_manifest['max_log_bytes']==120
    assert hashlib.sha256((qstub/'quiet_stub.dylib').read_bytes()).hexdigest()==quiet_stub_manifest['library_sha256']
    assert all(hashlib.sha256((root/p).read_bytes()).hexdigest()==h for p,h in quiet_stub_manifest['source_files'].items())
    inputs['quiet_stub.dylib']=qstub/'quiet_stub.dylib'
if a.quiet_cfg:
    qcfg=Path(a.quiet_cfg).resolve();assert qcfg.is_relative_to(root)
    quiet_cfg_manifest=validate_quiet_cfg(qcfg)
    data_files['quiet.cfg']=qcfg
def run(args):subprocess.run(list(map(str,args)),check=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
for name,path in inputs.items():
    assert path.is_file();shutil.copy2(path,out/name)
for name,path in data_files.items():
    assert path.is_file();shutil.copy2(path,out/name)
if not a.presigned:
    run(['install_name_tool','-id','/dev/sglram/sweetgl.dylib','-change','/usr/lib/libglapi.0.dylib','/dev/sglram/libglapi.0.dylib',out/'sweetgl.dylib'])
    run(['install_name_tool','-id','/dev/sglram/libglapi.0.dylib',out/'libglapi.0.dylib'])
for name in inputs:
    if not a.presigned:run(['codesign','-f','-s','-',out/name])
    run(['codesign','--verify',out/name])
image=out/'glram.dmg';mount=out/'mount';mount.mkdir()
run(['hdiutil','create','-size','32m','-fs','HFS+','-volname','SGLRAM','-layout','NONE',image])
run(['hdiutil','attach','-nobrowse','-owners','on','-mountpoint',mount,image])
try:
    for name in inputs:shutil.copy2(out/name,mount/name)
    for name in data_files:shutil.copy2(out/name,mount/name)
    os.link(mount/'sweetgl.dylib',mount/'m');os.link(mount/'georead.dylib',mount/'g')
    if observer_manifest:os.link(mount/'exception_observe.dylib',mount/'e')
    if wallpaper_shim_manifest:os.link(mount/'wallpaper_shim.dylib',mount/'w')
    if quiet_stub_manifest:os.link(mount/'quiet_stub.dylib',mount/'q')
    run(['sync'])
finally:run(['hdiutil','detach',mount])
raw=image.read_bytes()[:32<<20];assert len(raw)==32<<20 and raw[1024:1026]==b'H+'
(out/'glram.raw').write_bytes(raw)
run(['hdiutil','attach','-imagekey','diskimage-class=CRawDiskImage','-readonly','-nobrowse','-owners','on','-mountpoint',mount,out/'glram.raw'])
try:
    assert os.statvfs(mount).f_flag&os.ST_RDONLY
    for name in inputs:assert sha(mount/name)==sha(out/name)
    for name in data_files:assert sha(mount/name)==sha(out/name)
    assert (mount/'m').stat().st_ino==(mount/'sweetgl.dylib').stat().st_ino
    assert (mount/'g').stat().st_ino==(mount/'georead.dylib').stat().st_ino
    if observer_manifest:assert (mount/'e').stat().st_ino==(mount/'exception_observe.dylib').stat().st_ino
    if wallpaper_shim_manifest:assert (mount/'w').stat().st_ino==(mount/'wallpaper_shim.dylib').stat().st_ino
    if quiet_stub_manifest:assert (mount/'q').stat().st_ino==(mount/'quiet_stub.dylib').stat().st_ino
finally:run(['hdiutil','detach',mount])
def fnv(data):
    n=14695981039346656037
    for byte in data:n=((n^byte)*1099511628211)&0xffffffffffffffff
    return n
packed=zlib.compress(raw,6);blob=struct.pack('<8sIIQQQ',b'SGLZ0001',1,40,len(raw),len(packed),fnv(raw))+packed
assert len(blob)<=8<<20;(out/'glram.zblob').write_bytes(blob)
manifest={'raw_bytes':len(raw),'raw_sha256':sha(out/'glram.raw'),'blob_bytes':len(blob),'blob_sha256':sha(out/'glram.zblob'),
          'raw_fnv64':f'{fnv(raw):016x}','library_sha256':sha(out/'sweetgl.dylib'),'library_bytes':(out/'sweetgl.dylib').stat().st_size,
          'library_fnv64':f'{fnv((out/"sweetgl.dylib").read_bytes()):016x}','helper_sha256':sha(out/'georead.dylib'),
          'read_only_verified':True,'aliases_m_g_verified':True,'new_package_device_tested':False,'no_device_operations':True}
manifest['api_sha256']=sha(out/'libglapi.0.dylib')
manifest['files']={name:{'bytes':(out/name).stat().st_size,'sha256':sha(out/name),'raw_offset':raw.find((out/name).read_bytes())} for name in (*inputs,*data_files)}
assert all(row['raw_offset']>=0 for row in manifest['files'].values()), 'New HFS image must expose exact contiguous file bytes for independent audit'
binding=frontend/'build-binding.json'
if binding.is_file():
    manifest['frontend_build_binding']=json.loads(binding.read_bytes())
elif a.presigned:
    fm=json.loads((frontend/'manifest.json').read_bytes())
    manifest['frontend_build_binding']=fm['frontend_build_binding']
    if not geocompat_manifest and 'geocompat_build_binding' in fm:
        assert sha(out/'georead.dylib')==fm['geocompat_build_binding']['library_sha256']
        geocompat_manifest=fm['geocompat_build_binding']
if observer_manifest:
    manifest['exception_observer']=observer_manifest
    manifest['observer_alias_e_verified']=True
if geocompat_manifest:manifest['geocompat_build_binding']=geocompat_manifest
if resource_manifest:manifest['metal_resources']=resource_manifest
if gallium_resource_manifest:manifest['gallium_metal_resources']=gallium_resource_manifest
if wallpaper_shim_manifest:
    manifest['wallpaper_shim_binding']=wallpaper_shim_manifest
    manifest['wallpaper_shim_alias_w_verified']=True
if gallium_cfg_manifest:
    manifest['gallium_cfg']=gallium_cfg_manifest
if quiet_stub_manifest:
    manifest['quiet_stub_binding']=quiet_stub_manifest
    manifest['quiet_stub_alias_q_verified']=True
if quiet_cfg_manifest:
    manifest['quiet_cfg']=quiet_cfg_manifest
(out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
print(json.dumps({'output':str(out),**manifest},indent=2))
