from pathlib import Path
import hashlib
root=Path('Desktop/ios-xperia-xz1c');folder=root/'research/lilac-gles-ca-state-runtime-20261111'
for name,digest in {'GPU-CA-STATE-2026-11-11.md': '4c789c994996da3abf5ff5dbc4997667db079a4c1a1c6206696080531e474b7d', 'CONTINUE-GPU-CA-STATE-2026-11-11.md': '504b882527769598d4bdc64155ea15557622595253f098709ecc939dc6db8157', 'completed-stages.json': '853f29070043d1d9a2a1b78adf82d6dfd69ff506254ade004ecd9eed91d3a238', 'state-actual-evidence.json': '51fd0b49b0dfba0fea3ba91a6724e2cd4d4dcc8912a219fa759e701bd024e1c9', 'cpu-actual-evidence.json': 'fa60a4ebcc629bb8ac01c9e460c97e5dab4ff44b290fc4cc82b1c8f3b40703e2'}.items():assert hashlib.sha256((folder/name).read_bytes()).hexdigest()==digest,name
title='## 2026-11-11 v724 + CA上下文隔离新库实机PASS'
note=root/'NOTES.md';old=note.read_text(encoding='utf-8')
if title not in old:note.write_text(title+chr(10)*2+(folder/'GPU-CA-STATE-2026-11-11.md').read_text(encoding='utf-8')+chr(10)+old,encoding='utf-8')
print('CA_STATE_COMPLETED_MAC_NOTES_SYNCED; no device operations')
