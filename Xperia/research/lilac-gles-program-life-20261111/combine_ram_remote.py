import hashlib,json,os,shutil,struct,subprocess,zlib
from pathlib import Path
here=Path(__file__).resolve().parent
old=here.parent/"lilac-geocompat-v692/ramfs"
prior=json.loads((old/"manifest.json").read_text())
current=json.loads((here/"ramfs/manifest.json").read_text())
sha=lambda p:hashlib.sha256(Path(p).read_bytes()).hexdigest()
assert sha(old/"glram.raw")==prior["raw_image_sha256"]=="89885f08e9badb4bdba85fbc1b98dc9a892dade32899b4060cb6ee624a62c6db"
assert prior["helper_sha256"]=="e65bdc7b70d098725918c637cc8cb1c25a8a544186d0f4468b399fda52024898"
out=here/"ramfs-render";assert not out.exists();out.mkdir()
raw=out/"glram.raw";shutil.copy2(old/"glram.raw",raw)
mount=here/"mount-render";mount.mkdir()
def attach(readonly):
    cmd=["hdiutil","attach","-imagekey","diskimage-class=CRawDiskImage","-nobrowse","-owners","on","-mountpoint",str(mount)]
    if readonly:cmd+=["-readonly"]
    subprocess.run(cmd+[str(raw)],check=True,capture_output=True)
def detach():subprocess.run(["hdiutil","detach",str(mount)],check=True,capture_output=True)
attach(False)
try:
    assert sha(mount/"georead.dylib")==prior["helper_sha256"]
    assert (mount/"m").stat().st_ino==(mount/"sweetgl.dylib").stat().st_ino
    for name in ("sweetgl.dylib","libglapi.0.dylib"):
        shutil.copyfile(here/"ramfs"/name,mount/name)
    assert sha(mount/"m")==current["library_sha256"]
    assert sha(mount/"g")==prior["helper_sha256"]
    subprocess.run(["sync"],check=True)
finally:detach()
attach(True)
try:
    assert os.statvfs(mount).f_flag&os.ST_RDONLY
    assert sha(mount/"m")==sha(mount/"sweetgl.dylib")==current["library_sha256"]
    assert sha(mount/"g")==sha(mount/"georead.dylib")==prior["helper_sha256"]
    assert sha(mount/"libglapi.0.dylib")==current["api_sha256"]
    assert (mount/"m").stat().st_ino==(mount/"sweetgl.dylib").stat().st_ino
    assert (mount/"g").stat().st_ino==(mount/"georead.dylib").stat().st_ino
finally:detach()
data=raw.read_bytes();assert len(data)==32<<20 and data[1024:1026]==b"H+"
fnv=14695981039346656037
for byte in data:fnv=((fnv^byte)*1099511628211)&0xffffffffffffffff
packed=zlib.compress(data,6)
blob=struct.pack("<8sIIQQQ",b"SGLZ0001",1,40,len(data),len(packed),fnv)+packed
assert len(blob)<=8<<20
(out/"glram.zblob").write_bytes(blob)
manifest={**current,"raw_image_sha256":sha(raw),"raw_image_fnv64":f"{fnv:016x}",
    "blob_bytes":len(blob),"blob_sha256":hashlib.sha256(blob).hexdigest(),
    "helper_sha256":prior["helper_sha256"],"helper_bytes":prior["helper_bytes"],
    "original_v692_image_unchanged":sha(old/"glram.raw")==prior["raw_image_sha256"],
    "readonly_host_verified":True,"aliases":{"m":{"source":"sweetgl.dylib","hard_link":True,"sha256":current["library_sha256"]},
    "g":{"source":"georead.dylib","hard_link":True,"sha256":prior["helper_sha256"]}}}
(out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n",encoding="utf-8")
print(json.dumps(manifest),flush=True)
