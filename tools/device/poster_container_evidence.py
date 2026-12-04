"""Strictly decode MCM identities and bounded targeted wallpaper/poster container config/index metadata."""
import hashlib
import json
import plistlib
import re
from pathlib import PurePosixPath
from xml.parsers.expat import ExpatError

ROOTS=('/private/var/mobile/Containers/Data/Application',
       '/private/var/mobile/Containers/Shared/AppGroup',
       '/private/var/containers/Data/System',
       '/private/var/containers/Shared/SystemGroup')
ROOTS_R4=('/private/var/mobile/Containers/Data/Application',
          '/private/var/mobile/Containers/Shared/AppGroup',
          '/private/var/containers/Data/System',
          '/private/var/containers/Shared/SystemGroup',
          '/private/var/mobile/Containers/Data/PluginKitPlugin')
DATASTORE_PATH_R4='/private/var/mobile/Library/Application Support/PRBPosterExtensionDataStore'
PATTERNS=(
 re.compile(r'SWEET PCON BEGIN revision=(2) roots=4 max_entries=256 max_files=128 max_bytes=262144 read_only=1'),
 re.compile(r'SWEET PCON BEGIN revision=(3) roots=4 max_entries=1024 max_files=1024 max_bytes=1048576 inner_max_entries=512 inner_max_files=64 inner_max_bytes=262144 inner_max_depth=10 read_only=1'),
 re.compile(r'SWEET PCON BEGIN revision=(4) roots=5 max_entries=1024 max_files=1024 max_bytes=1048576 inner_max_roots=16 inner_max_entries=1024 inner_max_files=64 inner_max_bytes=262144 inner_max_depth=10 read_only=1'),
 re.compile(r'SWEET PCON BEGIN revision=(5) roots=5 max_entries=1024 max_files=1024 max_bytes=1048576 inner_max_roots=16 inner_max_entries=1024 inner_max_files=64 inner_max_bytes=262144 inner_max_depth=10 atx_max_files=8 atx_max_bytes=4194304 atx_head_bytes=64 read_only=1'),
 re.compile(r'SWEET PCON ROOT index=(\d+) path_bytes=(\d+) result=(-?\d+)'),
 re.compile(r'SWEET PCON (ROOTPATH|PATH|DATA|INNERROOTPATH|INNERPATH|INNERDATA) id=(\d+) offset=(\d+) bytes=(\d+) hex=([0-9a-f]+)'),
 re.compile(r'SWEET PCON ENTRY id=(\d+) root=(\d+) kind=([DFLOE]) path_bytes=(\d+) result=(-?\d+)'),
 re.compile(r'SWEET PCON FILE id=(\d+) bytes=(\d+) sha256=([0-9a-f]{64}) stable=1'),
 re.compile(r'SWEET PCON ITEMEND id=(\d+) result=(-?\d+) captured=([01]) bytes=(\d+)'),
 re.compile(r'SWEET PCON WALK root=(\d+) result=(-\d+)'),
 re.compile(r'SWEET PCON INNERROOT index=(\d+) container_id=(\d+) path_bytes=(\d+) result=(-?\d+)'),
 re.compile(r'SWEET PCON INNERENTRY id=(\d+) root=(\d+) depth=(\d+) kind=([DFLOE]) path_bytes=(\d+) size=(-?\d+) result=(-?\d+)'),
 re.compile(r'SWEET PCON INNERFILE id=(\d+) bytes=(\d+) sha256=([0-9a-f]{64}) stable=1'),
 re.compile(r'SWEET PCON ATXSTAT id=(\d+) bytes=(\d+) sha256=([0-9a-f]{64}) zero=(\d+) nonzero=(\d+) payload_bytes=(\d+) payload_nonzero=(\d+) payload_min=(\d+) payload_max=(\d+) head_bytes=(\d+) head=([0-9a-f]+) stable=1'),
 re.compile(r'SWEET PCON INNEREND id=(\d+) result=(-?\d+) captured=([01]) bytes=(\d+)'),
 re.compile(r'SWEET PCON INNERWALK root=(\d+) result=(-\d+)'),
 re.compile(r'SWEET PCON END result=(-?\d+) roots=(\d+) opened=(\d+) examined=(\d+) files=(\d+) bytes=(\d+) skipped=(\d+) errors=(\d+) read_only=1'),
 re.compile(r'SWEET PCON END result=(-?\d+) roots=(\d+) opened=(\d+) examined=(\d+) files=(\d+) bytes=(\d+) skipped=(\d+) errors=(\d+) inner_roots=(\d+) inner_entries=(\d+) inner_files=(\d+) inner_bytes=(\d+) inner_skipped=(\d+) inner_errors=(\d+) inner_truncated=([01]) read_only=1'),
 re.compile(r'SWEET PCON END result=(-?\d+) roots=(\d+) opened=(\d+) examined=(\d+) files=(\d+) bytes=(\d+) skipped=(\d+) errors=(\d+) inner_roots=(\d+) inner_entries=(\d+) inner_files=(\d+) inner_bytes=(\d+) inner_skipped=(\d+) inner_errors=(\d+) inner_truncated=([01]) atx_files=(\d+) atx_bytes=(\d+) read_only=1'))

LIMITS={
    2:dict(roots=4,max_entries=256,max_files=128,max_bytes=262144),
    3:dict(roots=4,max_entries=1024,max_files=1024,max_bytes=1048576,inner_max_roots=4,inner_max_entries=512,inner_max_files=64,inner_max_bytes=262144,inner_max_depth=10),
    4:dict(roots=5,max_entries=1024,max_files=1024,max_bytes=1048576,inner_max_roots=16,inner_max_entries=1024,inner_max_files=64,inner_max_bytes=262144,inner_max_depth=10),
    5:dict(roots=5,max_entries=1024,max_files=1024,max_bytes=1048576,inner_max_roots=16,inner_max_entries=1024,inner_max_files=64,inner_max_bytes=262144,inner_max_depth=10,atx_max_files=8,atx_max_bytes=4194304,atx_head_bytes=64),
}


def _is_r4_plugin_target(identifier):
    low=identifier.lower()
    return any(w in low for w in ('poster','wallpaper','aegir','paperboard','lockscreen'))


def path(raw):
    value=raw.decode('utf8','strict');normalized=PurePosixPath(value)
    if not value.startswith('/') or '\0' in value or '..' in normalized.parts or normalized.as_posix()!=value or not 0<len(raw)<512:
        raise ValueError('Invalid container path')
    return value


def _inner_metadata(data):
    fmt='raw';obj=None
    try:
        obj=plistlib.loads(data);fmt='bplist' if data.startswith(b'bplist00') else 'xml_plist'
    except (ValueError,plistlib.InvalidFileException,ExpatError):
        try:obj=json.loads(data);fmt='json'
        except (ValueError,UnicodeError):return dict(parsed=False,format=fmt,references=[])
    stack=[([],obj,0)];seen=0;refs=[]
    while stack:
        kp,value,depth=stack.pop();seen+=1
        if seen>8192 or depth>64:raise ValueError('Inner metadata graph exceeds bounds')
        if isinstance(value,dict):
            for key,child in value.items():stack.append((kp+[str(key)],child,depth+1))
        elif isinstance(value,list):
            for index,child in enumerate(value):stack.append((kp+[str(index)],child,depth+1))
        elif isinstance(value,str):
            key='.'.join(kp).lower();low=value.lower()
            if (value.startswith('com.apple.') and any(w in low for w in ('poster','wallpaper','aegir','paperboard','collections','photos','emoji','astronomy','weather','color','unity','kaleidoscope'))) or (
                any(w in key for w in ('provider','extension','configuration','collection','wallpaper','selected','current','active','role','identifier','descriptor','uuid'))
                and 0<len(value)<=192):
                refs.append(dict(key_path=kp,value=value))
        elif isinstance(value,(int,bool)) and kp and any(w in kp[-1].lower() for w in ('selected','active','current','version','wallpaperidentifier')):
            refs.append(dict(key_path=kp,value=value))
    return dict(parsed=True,format=fmt,references=refs,provider_references_are_evidence_not_assumed=True)


def inspect_scope(text,expected_roots=None,keep_data=False,expected_datastore=DATASTORE_PATH_R4):
    matches=sorted((m.start(),kind,m) for kind,p in enumerate(PATTERNS) for m in p.finditer(text))
    if len(matches)!=text.count('SWEET PCON '):raise ValueError('Unknown or truncated PCON record')
    revision=None;ended=False;roots={};items={};active=None;current_root=None;files=[];walk=[]
    inner_roots={};inner_items={};inner_active=None;current_inner_root=None;inner_files=[];inner_walk=[];in_inner=False
    atx_stats=[]
    container_by_id={}
    for _,kind,m in matches:
        if ended:raise ValueError('Record after END')
        if kind in (0,1,2,3):
            if revision is not None:raise ValueError('Repeated BEGIN')
            revision=int(m[1]);continue
        if revision is None:raise ValueError('Record before BEGIN')
        lim=LIMITS[revision]
        if kind==4:
            if in_inner:raise ValueError('ROOT after INNER phase')
            index,length,result=map(int,m.groups())
            if active is not None or index!=len(roots) or index>=lim['roots'] or not 0<length<512:raise ValueError('Invalid root order/bounds')
            if current_root is not None and len(roots[current_root]['path'])!=roots[current_root]['length']:raise ValueError('Incomplete root path')
            roots[index]=dict(length=length,result=result,path=bytearray());current_root=index
        elif kind==5:
            label=m[1];ident,offset,n=map(int,(m[2],m[3],m[4]));raw=bytes.fromhex(m[5])
            if not 0<n<=64 or n!=len(raw):raise ValueError('Invalid range length')
            if label=='ROOTPATH':
                if in_inner or ident!=current_root or active is not None:raise ValueError('Foreign root range')
                row=roots[ident];buffer=row['path'];limit=row['length']
            elif label in ('PATH','DATA'):
                if in_inner or ident!=active:raise ValueError('Foreign item range')
                row=items[ident];buffer=row['path' if label=='PATH' else 'data'];limit=row['length' if label=='PATH' else 'file_bytes']
                if label=='DATA' and row['sha256'] is None:raise ValueError('DATA before FILE')
            elif label=='INNERROOTPATH':
                if revision<3 or not in_inner or ident!=current_inner_root or inner_active is not None:raise ValueError('Foreign inner root range')
                row=inner_roots[ident];buffer=row['path'];limit=row['length']
            else:
                if revision<3 or not in_inner or ident!=inner_active:raise ValueError('Foreign inner item range')
                row=inner_items[ident];buffer=row['path' if label=='INNERPATH' else 'data'];limit=row['length' if label=='INNERPATH' else 'file_bytes']
                if label=='INNERDATA' and row['sha256'] is None:raise ValueError('INNERDATA before INNERFILE')
            if offset!=len(buffer) or offset+n>limit:raise ValueError('Missing/repeated/out-of-order range')
            buffer.extend(raw)
        elif kind==6:
            if in_inner:raise ValueError('ENTRY after INNER phase')
            ident,root,length,result=int(m[1]),int(m[2]),int(m[4]),int(m[5])
            if active is not None or ident!=len(items)+1 or ident>lim['max_entries'] or root!=current_root or not 0<length<512:
                raise ValueError('Invalid item order/bounds')
            if roots[root]['result'] or len(roots[root]['path'])!=roots[root]['length']:raise ValueError('Item in unopened root')
            items[ident]=dict(root=root,kind=m[3],length=length,result=result,path=bytearray(),data=bytearray(),file_bytes=0,sha256=None)
            active=ident
        elif kind==7:
            if in_inner:raise ValueError('FILE after INNER phase')
            ident,length=int(m[1]),int(m[2])
            if ident!=active:raise ValueError('Foreign FILE')
            row=items[ident]
            if row['kind']!='D' or row['result'] or row['sha256'] is not None or not 0<length<=65536 or len(row['path'])!=row['length']:
                raise ValueError('FILE identity/bounds changed')
            row.update(file_bytes=length,sha256=m[3])
        elif kind==8:
            if in_inner:raise ValueError('ITEMEND after INNER phase')
            ident,result,captured,length=map(int,m.groups())
            if ident!=active:raise ValueError('Foreign ITEMEND')
            row=items[ident]
            if len(row['path'])!=row['length']:raise ValueError('Missing container path')
            name=path(bytes(row['path']));root_p=path(bytes(roots[row['root']]['path']))
            if str(PurePosixPath(name).parent)!=root_p:raise ValueError('Container is not immediate root child')
            row['end_result']=result
            if row['result'] and result!=row['result']:raise ValueError('Catalog error changed')
            if captured:
                raw=bytes(row['data'])
                if result or len(raw)!=length or length!=row['file_bytes'] or hashlib.sha256(raw).hexdigest()!=row['sha256']:
                    raise ValueError('Metadata SHA/length/result mismatch')
                obj=plistlib.loads(raw)
                if not isinstance(obj,dict) or not isinstance(obj.get('MCMMetadataIdentifier'),str):raise ValueError('MCM identity absent')
                identifier=obj['MCMMetadataIdentifier']
                if not identifier or len(identifier)>256:raise ValueError('MCM identity bounds')
                entry=dict(id=ident,root=row['root'],container_path=name,metadata_path=name+'/.com.apple.mobile_container_manager.metadata.plist',
                           bytes=length,sha256=row['sha256'],identifier=identifier,identity_key='MCMMetadataIdentifier')
                files.append(entry);container_by_id[ident]=entry
            elif length or row['data'] or row['sha256'] is not None:raise ValueError('Uncaptured item has bytes')
            active=None
        elif kind==9:
            if in_inner or int(m[1]) not in roots:raise ValueError('WALK before root')
            walk.append(dict(root=int(m[1]),result=int(m[2])))
        elif kind==10:
            if revision<3 or active is not None or inner_active is not None or len(roots)!=lim['roots']:raise ValueError('Invalid INNERROOT state')
            if any(len(r['path'])!=r['length'] for r in roots.values()):raise ValueError('Incomplete root path before INNERROOT')
            if current_inner_root is not None and len(inner_roots[current_inner_root]['path'])!=inner_roots[current_inner_root]['length']:
                raise ValueError('Incomplete inner root path')
            index,cid,length,result=map(int,m.groups())
            if index!=len(inner_roots) or index>=lim['inner_max_roots'] or not 0<length<512:raise ValueError('Invalid INNERROOT order/id')
            if revision==3:
                if cid not in container_by_id or container_by_id[cid]['identifier']!='com.apple.PosterBoard':
                    raise ValueError('INNERROOT is not com.apple.PosterBoard')
            else:
                if cid==0:
                    if expected_datastore is None:raise ValueError('Unexpected direct INNERROOT')
                else:
                    if cid not in container_by_id:raise ValueError('Invalid INNERROOT order/id')
                    c=container_by_id[cid]
                    if c['identifier'] not in ('com.apple.PaperBoard','com.apple.springboard') and not (c['root']==4 and _is_r4_plugin_target(c['identifier'])):
                        raise ValueError('INNERROOT is not an admitted r4 target')
            inner_roots[index]=dict(container_id=cid,length=length,result=result,path=bytearray());current_inner_root=index;in_inner=True
        elif kind==11:
            if revision<3 or not in_inner or inner_active is not None:raise ValueError('Invalid INNERENTRY state')
            ident,root,depth=int(m[1]),int(m[2]),int(m[3]);length,size,result=int(m[5]),int(m[6]),int(m[7])
            if ident!=len(inner_items)+1 or ident>lim['inner_max_entries'] or root!=current_inner_root or depth>lim['inner_max_depth'] or not 0<length<512:
                raise ValueError('Invalid inner item order/bounds')
            if inner_roots[root]['result'] or len(inner_roots[root]['path'])!=inner_roots[root]['length']:raise ValueError('Inner item in unopened root')
            inner_items[ident]=dict(root=root,depth=depth,kind=m[4],length=length,size=size,result=result,path=bytearray(),data=bytearray(),file_bytes=0,sha256=None,atx_stat=None)
            inner_active=ident
        elif kind==12:
            if revision<3 or not in_inner:raise ValueError('Invalid INNERFILE state')
            ident,length=int(m[1]),int(m[2])
            if ident!=inner_active:raise ValueError('Foreign INNERFILE')
            row=inner_items[ident]
            if row['kind']!='F' or row['result'] or row['sha256'] is not None or row['atx_stat'] is not None or length!=row['size'] or not 0<length<=65536 or len(row['path'])!=row['length']:
                raise ValueError('INNERFILE identity/bounds mismatch')
            row.update(file_bytes=length,sha256=m[3])
        elif kind==13:
            if revision<5 or not in_inner:raise ValueError('Invalid ATXSTAT state')
            ident,length=int(m[1]),int(m[2]);sha_hex=m[3]
            zero_b,nonzero_b,p_bytes,p_nonzero,p_min,p_max,head_b=map(int,(m[4],m[5],m[6],m[7],m[8],m[9],m[10]))
            head_hex=m[11];head_raw=bytes.fromhex(head_hex)
            if ident!=inner_active:raise ValueError('Foreign ATXSTAT')
            row=inner_items[ident]
            if row['kind']!='F' or row['result'] or row['sha256'] is not None or row['atx_stat'] is not None or length!=row['size'] or not 0<length<=lim['atx_max_bytes'] or len(row['path'])!=row['length']:
                raise ValueError('ATXSTAT identity/bounds mismatch')
            expected_head=min(length,lim['atx_head_bytes'])
            if head_b!=expected_head or len(head_raw)!=head_b:raise ValueError('ATXSTAT head length mismatch')
            if zero_b+nonzero_b!=length or p_bytes!=length-head_b or p_nonzero>p_bytes:
                raise ValueError('ATXSTAT byte count mismatch')
            head_nonzero=sum(1 for b in head_raw if b!=0)
            if nonzero_b!=head_nonzero+p_nonzero:raise ValueError('ATXSTAT head/payload nonzero mismatch')
            if p_bytes==0:
                if p_min!=0 or p_max!=0:raise ValueError('ATXSTAT empty payload min/max mismatch')
            else:
                if not (0<=p_min<=p_max<=255):raise ValueError('ATXSTAT payload min/max bounds')
                if p_nonzero==0 and (p_min!=0 or p_max!=0):raise ValueError('ATXSTAT zero payload min/max mismatch')
                if p_nonzero==p_bytes and p_min==0:raise ValueError('ATXSTAT all-nonzero payload min mismatch')
                if 0<p_nonzero<p_bytes and (p_min!=0 or p_max==0):raise ValueError('ATXSTAT mixed payload min/max mismatch')
            row['atx_stat']=dict(bytes=length,sha256=sha_hex,zero_bytes=zero_b,nonzero_bytes=nonzero_b,
                                 payload_bytes=p_bytes,payload_nonzero=p_nonzero,payload_min=p_min,payload_max=p_max,
                                 head_bytes=head_b,head_hex=head_hex,payload_all_zero=(p_nonzero==0))
        elif kind==14:
            if revision<3 or not in_inner:raise ValueError('Invalid INNEREND state')
            ident,result,captured,length=map(int,m.groups())
            if ident!=inner_active:raise ValueError('Foreign INNEREND')
            row=inner_items[ident]
            if len(row['path'])!=row['length']:raise ValueError('Missing inner path')
            name=path(bytes(row['path']));root_p=path(bytes(inner_roots[row['root']]['path']))
            if not name.startswith(root_p+'/'):raise ValueError('Inner item outside inner root')
            row['end_result']=result;row['decoded_path']=name;row['captured']=bool(captured)
            if row['result'] and result!=row['result']:raise ValueError('Inner catalog error changed')
            if row['atx_stat'] is not None:
                if result or captured or length or row['data'] or row['sha256'] is not None:
                    raise ValueError('ATXSTAT item has invalid INNEREND state')
                stat_rec=dict(path=name,**row['atx_stat'])
                atx_stats.append(stat_rec)
            elif captured:
                raw=bytes(row['data'])
                if result or len(raw)!=length or length!=row['file_bytes'] or hashlib.sha256(raw).hexdigest()!=row['sha256']:
                    raise ValueError('Inner file SHA/length/result mismatch')
                rec=dict(path=name,bytes=length,sha256=row['sha256'],metadata=_inner_metadata(raw))
                if keep_data:rec['data']=raw
                inner_files.append(rec)
            elif length or row['data'] or row['sha256'] is not None:raise ValueError('Uncaptured inner item has bytes')
            inner_active=None
        elif kind==15:
            if revision<3 or not in_inner or int(m[1]) not in inner_roots:raise ValueError('INNERWALK before inner root')
            inner_walk.append(dict(root=int(m[1]),result=int(m[2])))
        elif kind==16:
            if revision!=2:raise ValueError('Revision 2 END for non-r2 BEGIN')
            result,nroots,opened,examined,nfiles,total,skipped,errors=map(int,m.groups())
            if active is not None or nroots!=4 or len(roots)!=4 or any(len(r['path'])!=r['length'] for r in roots.values()):
                raise ValueError('Incomplete roots/items at END')
            if examined!=len(items) or nfiles!=len(files) or total!=sum(f['bytes'] for f in files) or nfiles>lim['max_files'] or total>lim['max_bytes']:
                raise ValueError('END count/limits mismatch')
            expected_errors=sum(r['result'] not in (0,-2) for r in roots.values())+len(walk)+sum(r['end_result']<0 for r in items.values())
            expected_skipped=sum(r['end_result']>=0 and r['sha256'] is None for r in items.values())
            if errors!=expected_errors or skipped!=expected_skipped:raise ValueError('END errors/skipped mismatch')
            if not errors and opened!=sum(r['result']==0 for r in roots.values()):raise ValueError('END opened mismatch')
            summary=dict(revision=2,result=result,roots=nroots,opened=opened,examined=examined,files=nfiles,bytes=total,skipped=skipped,errors=errors)
            ended=True
        else:
            if kind==17:
                if revision not in (3,4):raise ValueError('Revision 3/4 END for non-r3/r4 BEGIN')
                (result,nroots,opened,examined,nfiles,total,skipped,errors,
                 iroots,ientries,ifiles,ibytes,iskipped,ierrors,itrunc)=map(int,m.groups())
            else:
                if revision!=5:raise ValueError('Revision 5 END for non-r5 BEGIN')
                (result,nroots,opened,examined,nfiles,total,skipped,errors,
                 iroots,ientries,ifiles,ibytes,iskipped,ierrors,itrunc,atx_f,atx_b)=map(int,m.groups())
            if active is not None or inner_active is not None or nroots!=lim['roots'] or len(roots)!=lim['roots'] or any(len(r['path'])!=r['length'] for r in roots.values()):
                raise ValueError('Incomplete roots/items at END')
            if any(len(r['path'])!=r['length'] for r in inner_roots.values()):raise ValueError('Incomplete inner root path at END')
            if examined!=len(items) or nfiles!=len(files) or total!=sum(f['bytes'] for f in files) or nfiles>lim['max_files'] or total>lim['max_bytes']:
                raise ValueError('END count/limits mismatch')
            expected_errors=sum(r['result'] not in (0,-2) for r in roots.values())+len(walk)+sum(r['end_result']<0 for r in items.values())
            expected_skipped=sum(r['end_result']>=0 and r['sha256'] is None for r in items.values())
            if errors!=expected_errors or skipped!=expected_skipped:raise ValueError('END errors/skipped mismatch')
            if not errors and opened!=sum(r['result']==0 for r in roots.values()):raise ValueError('END opened mismatch')
            if iroots!=len(inner_roots) or ientries!=len(inner_items) or ifiles!=len(inner_files) or ibytes!=sum(f['bytes'] for f in inner_files):
                raise ValueError('END inner counts mismatch')
            if ifiles>lim['inner_max_files'] or ibytes>lim['inner_max_bytes']:raise ValueError('END inner limits exceeded')
            expected_ierrors=(sum(r['result']<0 and not (revision>=4 and r['container_id']==0 and r['result']==-2) for r in inner_roots.values())
                              +len(inner_walk)+sum(r['end_result']<0 for r in inner_items.values()))
            if ierrors!=expected_ierrors:raise ValueError('END inner errors mismatch')
            summary=dict(revision=revision,result=result,roots=nroots,opened=opened,examined=examined,files=nfiles,bytes=total,skipped=skipped,errors=errors,
                         inner_roots=iroots,inner_entries=ientries,inner_files=ifiles,inner_bytes=ibytes,inner_skipped=iskipped,inner_errors=ierrors,inner_truncated=bool(itrunc))
            if revision==5:
                if atx_f!=len(atx_stats) or atx_b!=sum(x['bytes'] for x in atx_stats) or atx_f>lim['atx_max_files']:
                    raise ValueError('END atx counts/limits mismatch')
                summary['atx_files']=atx_f;summary['atx_bytes']=atx_b
            ended=True
    if not ended:raise ValueError('Missing END')
    if expected_roots is None:expected_roots=ROOTS_R4 if revision>=4 else ROOTS
    decoded_roots=[dict(path=path(bytes(r['path'])),result=r['result']) for r in roots.values()]
    if [r['path'] for r in decoded_roots]!=list(expected_roots):raise ValueError('Root identity changed')
    exact=[f for f in files if f['identifier']=='com.apple.PosterBoard']
    relevant=[f for f in files if any(w in f['identifier'].lower() for w in ('poster','wallpaper','aegir','paperboard','lockscreen'))]
    complete=summary['result']==0 and summary['errors']==0
    result_obj=dict(summary=summary,roots=decoded_roots,containers=files,relevant_containers=relevant,
                exact_PosterBoard_containers=exact,exact_PosterBoard_identity_unique=complete and len(exact)==1,
                catalog_enumeration_complete=complete,
                readonly_complete_stream_checked=True,selected_wallpaper_not_inferred=True)
    if revision in (3,4,5):
        decoded_inner_roots=[]
        for idx,r in inner_roots.items():
            p=path(bytes(r['path']))
            if r['container_id']==0:
                if p!=expected_datastore:raise ValueError('Direct INNERROOT path differs from expected datastore')
                ident='PRBPosterExtensionDataStore'
            else:
                if p!=container_by_id[r['container_id']]['container_path']:raise ValueError('INNERROOT path differs from container path')
                ident=container_by_id[r['container_id']]['identifier']
            decoded_inner_roots.append(dict(index=idx,container_id=r['container_id'],identifier=ident,path=p,result=r['result']))
        decoded_inner_entries=[dict(id=i,root=r['root'],depth=r['depth'],kind=r['kind'],path=r['decoded_path'],
                                    size=r['size'],result=r['end_result'],captured=r['captured']) for i,r in inner_items.items()]
        if revision==3:
            result_obj['posterboard_inner']=dict(roots=decoded_inner_roots,entries=decoded_inner_entries,files=inner_files,
                                                 walk_errors=inner_walk,truncated=summary['inner_truncated'])
        else:
            result_obj['exact_PaperBoard_containers']=[f for f in files if f['identifier']=='com.apple.PaperBoard']
            result_obj['exact_SpringBoard_containers']=[f for f in files if f['identifier']=='com.apple.springboard']
            result_obj['relevant_pluginkit_containers']=[f for f in files if f['root']==4 and _is_r4_plugin_target(f['identifier'])]
            ti=dict(roots=decoded_inner_roots,entries=decoded_inner_entries,files=inner_files,
                    walk_errors=inner_walk,truncated=summary['inner_truncated'])
            if revision>=5:ti['atx_stats']=atx_stats
            result_obj['targeted_inner']=ti
    return result_obj


def inspect(text,token,expected_roots=None,keep_data=False,expected_datastore=DATASTORE_PATH_R4):
    if not isinstance(token,str) or not re.fullmatch('[0-9a-f]{16}',token):raise ValueError('Invalid current token')
    live='SWEET LOOP LIVE proto=1 token='+token;ack='SWEET LOOP ACK FASTBOOT token='+token
    live_records=list(re.finditer(re.escape(live)+r'(?=\s|$)',text))
    ack_records=list(re.finditer(re.escape(ack)+r'(?=\s|$)',text))
    if len(live_records)!=1 or len(ack_records)!=1 or live_records[0].start()>=ack_records[0].start():
        raise ValueError('Need one exact current LIVE before ACK')
    scope=text[live_records[0].start():ack_records[0].start()]
    result=inspect_scope(scope,expected_roots,keep_data=keep_data,expected_datastore=expected_datastore)
    png_end='SWEET CIF10 REFERENCE END result=0 cases=6 original_API=1 author_generated=1 original_UI_pixels_read=0 converter_installed=0'
    suite_end='SWEET METAL PROBES END process=backboardd result=0 prerequisite=0 full_suite=1 background=1'
    if scope.count(png_end)!=1 or scope.count(suite_end)!=1:raise ValueError('Need one PNG6 and full native suite end')
    if not scope.index(png_end)<scope.index('SWEET PCON BEGIN ')<scope.index('SWEET PCON END ')<scope.index(suite_end):
        raise ValueError('Native PNG6/metadata/suite boundary order changed')
    result['native_PNG6_then_metadata_then_suite_boundary_order_checked']=True
    return result
