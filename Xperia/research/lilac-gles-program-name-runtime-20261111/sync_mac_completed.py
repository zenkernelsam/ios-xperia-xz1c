from pathlib import Path
import hashlib
root=Path('Desktop/ios-xperia-xz1c');folder=root/'research/lilac-gles-program-name-runtime-20261111'
for name,digest in {'GPU-PROGRAM-LIFECYCLE-2026-11-11.md': 'b4db7dc52ac60e02118b07fd3b5b1bf8c06cc94879688d4961f44d33e186ee69', 'CONTINUE-GPU-PROGRAM-LIFE-2026-11-11.md': 'f00a521becabba4d1d042961cc4bab773c359b6effe4d612eb0d4f917cb605a3', 'completed-stages.json': 'e56ba563a8fa662867a30fee31c3b6850a48d7bc55d495bc79eb728f37991bea', 'lifecycle-actual-evidence.json': '77c18c54b22c50ac84c663f1ce9765379bc783fd02b35778d24b9ef57230e64b', 'panel-lifecycle-evidence.json': 'c739347f314c247b7dd01d8da8b768a579318b2dd878f710a40f10f7a58e561d', 'panel-observation.json': 'f78f56f98cc45339788d2a75d2e848e41b64c1d1bf88b12d83ba231bac1e8aee', 'cpu-actual-evidence.json': 'f3d37c7b4275c3aae841a8b3dac5e0b8c5159d1ccc9e06744711a4bae93f3fa7'}.items():assert hashlib.sha256((folder/name).read_bytes()).hexdigest()==digest,name
title='## 2026-11-11 v724 shader/program生命周期与真正名字复用实机PASS，面板UI未完成'
note=root/'NOTES.md';old=note.read_text(encoding='utf-8')
if title not in old:note.write_text(title+chr(10)*2+(folder/'GPU-PROGRAM-LIFECYCLE-2026-11-11.md').read_text(encoding='utf-8')+chr(10)+old,encoding='utf-8')
print('PROGRAM_LIFECYCLE_FIVE_STAGES_AND_VISUAL_INCOMPLETE_SYNCED')
