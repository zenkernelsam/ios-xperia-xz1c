"""Recover the exact first-build sources from the recorded change and enforce their original SHA."""
import hashlib,json,re
from pathlib import Path
here=Path(__file__).resolve().parent;saved=here/'first-build-uniform-pattern'
m=json.loads((saved/'source-manifest.json').read_text(encoding='utf-8'))
recovered={}
for name,digest in m['sources'].items():
    raw=(here/name).read_bytes()
    if hashlib.sha256(raw).hexdigest()==digest:recovered[name]=raw;continue
    text=raw.decode('utf-8').replace('\r\n','\n')
    if name=='sources/eagl.c':
        at=text.index('void sweetgl_bridge_probe_swizzle(');text=text[:at]
    elif name=='sources/bridge_state_probe.c':
        text=text.replace('void sweetgl_bridge_probe_swizzle(void *,bool);\n','')
        start=text.index('        unsigned x=i%IOSurfaceGetWidth(s),y=i/IOSurfaceGetWidth(s);')
        end=text.index('\n    }',start)
        text=text[:start]+'        p[i*4]=selected?23:201;p[i*4+1]=pass?177:43;p[i*4+2]=selected?219:67;p[i*4+3]=255;'+text[end:]
        text=text.replace('        sweetgl_bridge_probe_swizzle(ctx[i],i==0);\n','')
        start=text.index('        uint64_t hash=14695981039346656037ull;')
        end=text.index('        sweetgl_bridge_probe_counts(',start)
        text=text[:start]+'''        for(unsigned p=0;p<OUT*OUT;++p)
            mismatch+=pixels[p*4]!=(i?23:201)||pixels[p*4+1]!=(pass?177:43)||pixels[p*4+2]!=(i?219:67)||pixels[p*4+3]!=255;
'''+text[end:]
        text=text.replace('mismatches=%u err=%x hash=%016llx","','mismatches=%u err=%x","')
        text=text.replace('mismatches=%u err=%x hash=%016llx",','mismatches=%u err=%x",')
        text=text.replace('images,updates,mismatch,err,(unsigned long long)hash);','images,updates,mismatch,err);')
    else:raise AssertionError('Unexpected changed source '+name)
    choices=[]
    for trailing in (text,text.rstrip('\n')+'\n',text.rstrip('\n')+'\n\n'):
        choices.extend((trailing.encode(),trailing.replace('\n','\r\n').encode()))
    matches=[data for data in choices if hashlib.sha256(data).hexdigest()==digest]
    assert matches,name
    recovered[name]=matches[0]
for name,raw in recovered.items():
    out=saved/name;out.parent.mkdir(parents=True,exist_ok=True);assert not out.exists()
    out.write_bytes(raw)
print('EXACT_FIRST_BUILD_SOURCES_RECOVERED_SHA_VERIFIED: '+str(len(recovered)))
