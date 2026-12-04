"""Build the real readonly MCM + targeted wallpaper/poster inner reader; keep fixtures for recycling."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import plistlib
import re
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools/device'))
from poster_container_evidence import inspect_scope
META='.com.apple.mobile_container_manager.metadata.plist'


def main():
    parser=argparse.ArgumentParser();parser.add_argument('--output',required=True);parser.add_argument('--fixtures',required=True)
    args=parser.parse_args();out=Path(args.output).resolve();fixtures=Path(args.fixtures).resolve()
    if os.name=='nt':
        def linux(p):return '/mnt/'+p.drive[0].lower()+p.as_posix()[2:]
        command=['wsl','-d','Ubuntu-22.04','--exec','python3','-B',linux(Path(__file__).resolve()),
                 '--output',linux(out),'--fixtures',linux(fixtures)]
        r=subprocess.run(command,capture_output=True);sys.stdout.buffer.write(r.stdout);sys.stderr.buffer.write(r.stderr)
        return r.returncode
    assert out.is_relative_to(ROOT/'build') and not out.exists() and not fixtures.exists()
    out.mkdir(parents=True);fixtures.mkdir(parents=True)
    sources=['gpu/diagnostics/PosterContainerSnapshot.h','gpu/diagnostics/PosterConfigSnapshot.h',
             'gpu/sweetgl/ProgramCacheCodec.h','gpu/sweetgl/MetalShaderAPI.h',
             'tools/build/test_poster_container_snapshot.c','tools/build/check_poster_container_snapshot.py',
             'tools/device/poster_container_evidence.py']
    def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
    before={p:sha(ROOT/p) for p in sources}
    def run(cmd,name):
        r=subprocess.run(list(map(str,cmd)),capture_output=True,timeout=30)
        (out/(name+'.log')).write_bytes(r.stdout+r.stderr)
        assert r.returncode==0,(r.stdout+r.stderr).decode('utf8','replace')[-4000:]
        return r.stdout.decode('utf8')
    compiler=['clang'] if sys.platform=='darwin' else ['gcc']
    link=[] if sys.platform=='darwin' else ['-lcrypto']
    run(compiler+['-O1','-g','-Wall','-Wextra','-Werror','-Wno-deprecated-declarations',
        '-fsanitize=address,undefined','-fno-sanitize-recover=all',ROOT/'tools/build/test_poster_container_snapshot.c',
        '-o',out/'test-reader']+link,'compile')
    def roots(name):
        base=fixtures/name;base.mkdir();r=[base/str(i) for i in range(5)]
        for p in r:p.mkdir()
        return r,base/'PRBPosterExtensionDataStore'
    def put(root,name,identifier='com.apple.PosterBoard',size=None,fmt=plistlib.FMT_BINARY):
        p=root/name;p.mkdir()
        data=plistlib.dumps({'MCMMetadataIdentifier':identifier,'MCMMetadataUUID':name},fmt=fmt)
        (p/META).write_bytes(data if size is None else data+bytes(size-len(data)))
        return p
    def capture(name,r,ds,fault=0):
        bases=list(r)+([ds] if ds and ds.exists() else [])
        snapshot={str(p):sha(p) for base in bases if base.exists() for p in base.rglob('*') if not p.is_symlink() and p.is_file()}
        text=run([out/'test-reader',fault,*r,str(ds) if ds else ''],name)
        assert snapshot=={p:sha(Path(p)) for p in snapshot}
        result=inspect_scope(text,list(map(str,r)),expected_datastore=str(ds) if ds else None)
        (out/(name+'.json')).write_bytes((json.dumps(result,indent=2)+'\n').encode())
        return text,result
    normal,normal_ds=roots('normal')
    normal_ds.mkdir()
    # Mirror real PRBPosterExtensionDataStore/59 layout: skipped descriptors/staticdescriptors/GalleryCache + active CollectionsPoster config + .atx
    (normal_ds/'59/GalleryCache').mkdir(parents=True)
    (normal_ds/'59/GalleryCache/1796307416.plist').write_bytes(plistlib.dumps({'gallery':'skip-dir'},fmt=plistlib.FMT_BINARY))
    ordering_plist=normal_ds/'59/SwitcherConfigurationOrdering.plist'
    ordering_plist.write_bytes(plistlib.dumps(['483A4842-7CB9-468F-8774-9D66C2D17868'],fmt=plistlib.FMT_BINARY))
    (normal_ds/'59/Extensions/com.apple.EmojiPoster.EmojiPosterExtension/descriptors/D1').mkdir(parents=True)
    (normal_ds/'59/Extensions/com.apple.EmojiPoster.EmojiPosterExtension/descriptors/D1/emoji.plist').write_bytes(plistlib.dumps({'skip':'descriptors'}))
    (normal_ds/'59/Extensions/com.apple.NanoUniverse.AegirProxyApp.AegirPoster/staticdescriptors/S1').mkdir(parents=True)
    (normal_ds/'59/Extensions/com.apple.NanoUniverse.AegirProxyApp.AegirPoster/staticdescriptors/S1/aegir.plist').write_bytes(plistlib.dumps({'skip':'staticdescriptors'}))
    cfg_root=normal_ds/'59/Extensions/com.apple.WallpaperKit.CollectionsPoster/configurations/483A4842-7CB9-468F-8774-9D66C2D17868'
    (cfg_root/'versions/0/contents').mkdir(parents=True)
    prov_plist=cfg_root/'providerInfo.plist'
    prov_plist.write_bytes(plistlib.dumps({'provider':'com.apple.WallpaperKit.CollectionsPoster'},fmt=plistlib.FMT_BINARY))
    meta_home=cfg_root/'versions/0/RuntimeSnapshotMetadata-home.plist'
    meta_home.write_bytes(plistlib.dumps({'levelSet':'home','scale':2},fmt=plistlib.FMT_BINARY))
    title_plist=cfg_root/'versions/0/com.apple.posterkit.provider.instance.titleStyleConfiguration.plist'
    title_plist.write_bytes(plistlib.dumps({'style':'default'},fmt=plistlib.FMT_BINARY))
    user_info=cfg_root/'versions/0/contents/com.apple.posterkit.provider.contents.userInfo'
    user_info.write_bytes(plistlib.dumps({'collection':'TestCollection'},fmt=plistlib.FMT_BINARY))
    atx_zero=cfg_root/'versions/0/RuntimeSnapshot-home.atx'
    atx_zero_head=b'ATXHEAD0'+(b'\x01\x02\x03\x04'*14)
    atx_zero_bytes=atx_zero_head+bytes(4096)
    atx_zero.write_bytes(atx_zero_bytes)
    atx_nonzero=cfg_root/'versions/0/RuntimeSnapshot-lock.atx'
    atx_nonzero_head=b'ATXHEAD1'+(b'\x00\x05\x00\x06'*14)
    atx_nonzero_payload=bytes([0,1,2,127,255,0,42,99])*512
    atx_nonzero_bytes=atx_nonzero_head+atx_nonzero_payload
    atx_nonzero.write_bytes(atx_nonzero_bytes)
    put(normal[0],'uuid-poster','com.apple.PosterBoard')
    paperboard=put(normal[0],'uuid-paperboard','com.apple.PaperBoard')
    springboard=put(normal[2],'uuid-springboard','com.apple.springboard',fmt=plistlib.FMT_XML)
    other=put(normal[0],'uuid-other','com.apple.Preferences')
    put(normal[3],'systemgroup.com.apple.posterboard','systemgroup.com.apple.posterboard')
    aegir_ext=put(normal[4],'uuid-aegir-ext','com.apple.AegirPoster.AegirPosterExtension')
    unrelated_ext=put(normal[4],'uuid-other-ext','com.apple.share.WidgetExtension')
    (other/'other.plist').write_bytes(plistlib.dumps({'must':'not-read'}))
    (unrelated_ext/'widget.plist').write_bytes(plistlib.dumps({'must':'not-read-plugin'}))
    (paperboard/'configuration.plist').write_bytes(plistlib.dumps({'activeProvider':'com.apple.AegirPoster'},fmt=plistlib.FMT_XML))
    (paperboard/'Library/Caches').mkdir(parents=True)
    (paperboard/'Library/Caches/cached.plist').write_bytes(plistlib.dumps({'cached':'skip-dir'}))
    (paperboard/'tmp').mkdir()
    (paperboard/'tmp/scratch.json').write_bytes(b'{"tmp":"skip-dir"}')
    (paperboard/'Library/Application Support').mkdir(parents=True)
    (paperboard/'Library/Application Support/state.sqlite').write_bytes(b'bplist00fake-sqlite-skip')
    (paperboard/'opaque.png').write_bytes(b'not-an-image-read')
    (paperboard/'link.plist').symlink_to(paperboard/'configuration.plist')
    (springboard/'Library/Preferences').mkdir(parents=True)
    sb_wp=springboard/'Library/Preferences/com.apple.springboard.plist'
    sb_wp.write_bytes(plistlib.dumps({'SBWallpaperMode':'poster'},fmt=plistlib.FMT_BINARY))
    sb_unrelated=springboard/'Library/Preferences/unrelated.plist'
    sb_unrelated.write_bytes(plistlib.dumps({'skip':'non-wallpaper'}))
    aegir_cfg=aegir_ext/'plugin-config.json'
    aegir_cfg.write_bytes(b'{"extension":"com.apple.AegirPoster.AegirPosterExtension","active":true}')
    (normal[1]/'missing-metadata').mkdir()
    (normal[1]/'outside-link').symlink_to(paperboard,target_is_directory=True)
    text,a=capture('normal',normal,normal_ds)
    assert a['summary']['revision']==5 and a['summary']['roots']==5
    assert a['summary']['result']==0 and a['summary']['files']==7 and not a['summary']['errors']
    assert a['exact_PosterBoard_identity_unique']
    assert len(a['exact_PaperBoard_containers'])==1 and a['exact_PaperBoard_containers'][0]['container_path']==str(paperboard)
    assert len(a['exact_SpringBoard_containers'])==1 and a['exact_SpringBoard_containers'][0]['container_path']==str(springboard)
    assert len(a['relevant_pluginkit_containers'])==1 and a['relevant_pluginkit_containers'][0]['container_path']==str(aegir_ext)
    assert all(p['metadata_path'].endswith('/'+META) for p in a['containers'])
    inner=a['targeted_inner']
    assert len(inner['roots'])==4
    assert [r['identifier'] for r in inner['roots']]==['PRBPosterExtensionDataStore','com.apple.PaperBoard','com.apple.springboard','com.apple.AegirPoster.AegirPosterExtension']
    assert a['summary']['inner_files']==8 and a['summary']['inner_errors']==0 and not inner['truncated']
    inner_paths={f['path'] for f in inner['files']}
    expected_inner={str(ordering_plist),str(prov_plist),str(meta_home),str(title_plist),str(user_info),
                    str(paperboard/'configuration.plist'),str(sb_wp),str(aegir_cfg)}
    assert expected_inner==inner_paths
    assert not any(s in p[len(str(fixtures)):] for p in inner_paths for s in ('Caches/','/tmp/','/descriptors/','/staticdescriptors/','/GalleryCache/'))
    assert not any(p.endswith(ext) for p in inner_paths for ext in ('.png','.sqlite','.atx','other.plist','unrelated.plist','widget.plist'))
    assert a['summary']['atx_files']==2 and a['summary']['atx_bytes']==len(atx_zero_bytes)+len(atx_nonzero_bytes)
    atx_by_path={x['path']:x for x in inner['atx_stats']}
    assert set(atx_by_path)=={str(atx_zero),str(atx_nonzero)}
    z_stat=atx_by_path[str(atx_zero)]
    assert z_stat['sha256']==hashlib.sha256(atx_zero_bytes).hexdigest()
    assert z_stat['head_bytes']==64 and z_stat['head_hex']==atx_zero_head.hex()
    assert z_stat['payload_bytes']==4096 and z_stat['payload_nonzero']==0 and z_stat['payload_all_zero'] is True
    assert z_stat['payload_min']==0 and z_stat['payload_max']==0
    nz_stat=atx_by_path[str(atx_nonzero)]
    assert nz_stat['sha256']==hashlib.sha256(atx_nonzero_bytes).hexdigest()
    assert nz_stat['head_bytes']==64 and nz_stat['head_hex']==atx_nonzero_head.hex()
    assert nz_stat['payload_bytes']==4096 and nz_stat['payload_nonzero']==6*512 and nz_stat['payload_all_zero'] is False
    assert nz_stat['payload_min']==0 and nz_stat['payload_max']==255
    assert nz_stat['nonzero_bytes']==sum(1 for b in atx_nonzero_bytes if b!=0)
    assert nz_stat['zero_bytes']==sum(1 for b in atx_nonzero_bytes if b==0)
    enoent_r,enoent_ds=roots('datastore-enoent')
    put(enoent_r[0],'uuid-pb','com.apple.PaperBoard')
    _,a=capture('datastore-enoent',enoent_r,enoent_ds)
    assert a['summary']['result']==0 and a['summary']['errors']==0 and a['summary']['inner_errors']==0
    assert a['targeted_inner']['roots'][0]['identifier']=='PRBPosterExtensionDataStore' and a['targeted_inner']['roots'][0]['result']==-2
    _,a=capture('EINTR',normal,normal_ds,1);assert a['summary']['files']==7 and a['summary']['errors']==0
    _,a=capture('read-EIO',normal,normal_ds,2);assert a['summary']['files']==0 and a['summary']['errors']==7
    _,a=capture('FIFO-open-race',normal,normal_ds,3);assert a['summary']['files']==0 and a['summary']['errors']==7
    _,a=capture('inner-FIFO-race',normal,normal_ds,4);assert a['summary']['files']==7 and a['summary']['errors']==0 and a['summary']['inner_errors']==1
    _,a=capture('atx-FIFO-race',normal,normal_ds,5);assert a['summary']['files']==7 and a['summary']['errors']==0 and a['summary']['inner_errors']==1 and a['summary']['atx_files']==1
    linked,linked_ds=roots('linked-metadata');linked_target=put(linked[0],'poster')
    (linked[1]/'linked').mkdir();(linked[1]/'linked'/META).symlink_to(linked_target/META)
    _,a=capture('linked-metadata',linked,linked_ds)
    assert a['summary']['files']==1 and a['summary']['errors']==1 and not a['exact_PosterBoard_identity_unique']
    signature,sig_ds=roots('bad-signature');(signature[0]/'unknown').mkdir()
    (signature[0]/'unknown'/META).write_bytes(b'unknown format')
    (signature[1]/'json').mkdir();(signature[1]/'json'/META).write_bytes(b'{"MCMMetadataIdentifier":"com.apple.PosterBoard"}')
    _,a=capture('bad-signature',signature,sig_ds)
    assert a['summary']['files']==0 and a['summary']['errors']==2 and not a['catalog_enumeration_complete']
    oversized,over_ds=roots('oversized');put(oversized[0],'too-big',size=65537)
    _,a=capture('oversized',oversized,over_ds);assert a['summary']['files']==0 and a['summary']['errors']==1
    count,count_ds=roots('file-limit')
    for i in range(1025):put(count[0],'uuid-%04d'%i,'com.apple.Other' if i else 'com.apple.PosterBoard')
    _,a=capture('file-limit',count,count_ds)
    assert a['summary']['result']<0 and a['summary']['files']==1024 and not a['exact_PosterBoard_identity_unique']
    assert not a['catalog_enumeration_complete']
    entries,ent_ds=roots('entry-limit')
    for i in range(1025):(entries[0]/('entry-%04d'%i)).mkdir()
    _,a=capture('entry-limit',entries,ent_ds);assert a['summary']['result']<0 and a['summary']['examined']==1024
    newline,nl_ds=roots('newline-path');put(newline[0],'uuid-\n-safe')
    _,a=capture('newline-path',newline,nl_ds);assert a['exact_PosterBoard_identity_unique']
    duplicate,dup_ds=roots('duplicate-identity');put(duplicate[0],'one');put(duplicate[2],'two')
    _,a=capture('duplicate-identity',duplicate,dup_ds);assert len(a['exact_PosterBoard_containers'])==2 and not a['exact_PosterBoard_identity_unique']
    missing,miss_ds=roots('missing-root');put(missing[0],'poster');missing[2]=missing[2].parent/'absent'
    _,a=capture('missing-root',missing,miss_ds);assert a['summary']['opened']==4 and a['summary']['errors']==0
    budget,bud_ds=roots('byte-limit')
    for i in range(18):
        p=budget[0]/('uuid-%02d'%i);p.mkdir()
        (p/META).write_bytes(plistlib.dumps({'MCMMetadataIdentifier':'com.apple.Other','padding':bytes(60000)},fmt=plistlib.FMT_BINARY))
    _,a=capture('byte-limit',budget,bud_ds)
    assert a['summary']['result']<0 and a['summary']['files']==17 and a['summary']['bytes']<=1048576
    inner_cap,cap_ds=roots('inner-file-limit');cap_target=put(inner_cap[0],'paperboard','com.apple.PaperBoard')
    for i in range(66):
        (cap_target/('cfg-%02d.plist'%i)).write_bytes(plistlib.dumps({'idx':i},fmt=plistlib.FMT_BINARY))
    _,a=capture('inner-file-limit',inner_cap,cap_ds)
    assert a['summary']['result']==0 and a['catalog_enumeration_complete']
    assert a['summary']['inner_files']==64 and a['summary']['inner_truncated'] and a['summary']['inner_errors']==0
    atx_cap,atx_cap_ds=roots('atx-file-limit');atx_cap_ds.mkdir()
    for i in range(10):
        (atx_cap_ds/('snap-%02d.atx'%i)).write_bytes(b'ATX'+bytes(125))
    _,a=capture('atx-file-limit',atx_cap,atx_cap_ds)
    assert a['summary']['result']==0 and a['summary']['atx_files']==8 and a['summary']['atx_bytes']==8*128 and a['summary']['inner_truncated']
    rejected={}
    data=re.search(r'SWEET PCON DATA[^\n]*',text)[0]
    inner_data=re.search(r'SWEET PCON INNERDATA[^\n]*',text)[0]
    inner_root=re.search(r'SWEET PCON INNERROOT [^\n]*',text)[0]
    atx_line=re.search(r'SWEET PCON ATXSTAT [^\n]*',text)[0]
    atx_zero_line=re.search(r'SWEET PCON ATXSTAT [^\n]*payload_nonzero=0 [^\n]*',text)[0]
    def flip_hex_byte(line):
        m=re.search(r'(head=)([0-9a-f]{2})',line)
        rep='00' if m[2]!='00' else 'ff'
        return line[:m.start(2)]+rep+line[m.end(2):]
    corruptions=dict(missing_data=text.replace(data+'\n','',1),duplicate_data=text.replace(data,data+'\n'+data,1),
        changed_data=text.replace(data,data[:-1]+('0' if data[-1]!='0' else '1'),1),
        missing_inner_data=text.replace(inner_data+'\n','',1),
        duplicate_inner_data=text.replace(inner_data,inner_data+'\n'+inner_data,1),
        changed_inner_data=text.replace(inner_data,inner_data[:-1]+('0' if inner_data[-1]!='0' else '1'),1),
        wrong_inner_root=text.replace(inner_root,re.sub(r'container_id=\d+','container_id=999',inner_root),1),
        missing_END=re.sub(r'SWEET PCON END[^\n]*','',text),
        wrong_count=re.sub(r'(END result=0 roots=5 opened=5 examined=)\d+',r'\g<1>999',text),
        wrong_inner_count=re.sub(r'(inner_files=)\d+',r'\g<1>99',text),
        wrong_atx_count=re.sub(r'(atx_files=)\d+',r'\g<1>9',text),
        wrong_atx_bytes=re.sub(r'(atx_bytes=)\d+',r'\g<1>1',text),
        changed_atx_head=text.replace(atx_line,flip_hex_byte(atx_line),1),
        bad_atx_zero_sum=text.replace(atx_line,re.sub(r'zero=\d+','zero=0',atx_line,1),1),
        bad_atx_payload_max=text.replace(atx_zero_line,re.sub(r'payload_max=0','payload_max=1',atx_zero_line,1),1),
        wrong_root=text.replace('ROOT index=0','ROOT index=2',1),
        unknown_record=text+'SWEET PCON UNKNOWN\n',
        late_record=text+data+'\n')
    for name,value in corruptions.items():
        try:inspect_scope(value,list(map(str,normal)),expected_datastore=str(normal_ds))
        except ValueError as error:rejected[name]=str(error)
        else:raise AssertionError('Accepted corruption '+name)
    assert before=={p:sha(ROOT/p) for p in sources}
    report=dict(source_files=before,host_ASan_UBSan_passed=True,actual_filesystem_cases=18,
        corruption_rejections=rejected,metadata_only_readonly_nofollow_FIFO_and_limits_checked=True,
        targeted_inner_config_bounded_readonly_checked=True,images_and_caches_not_captured=True,fixtures=str(fixtures),
        atx_bounded_readonly_stats_checked=True,
        device_operations=0,ARM64_compilation_not_done=True,observer_integration_not_done=True,
        current_phone_container_not_captured=True,selected_wallpaper_not_inferred=True,permanent_deletions=0)
    (out/'manifest.json').write_bytes((json.dumps(report,indent=2)+'\n').encode())
    print(json.dumps(report,indent=2));return 0


if __name__=='__main__':sys.exit(main())
