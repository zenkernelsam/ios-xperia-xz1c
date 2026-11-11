import subprocess
from pathlib import Path
here=Path('Desktop/ios-xperia-xz1c/research/lilac-gles-ca-state-20261111').resolve()
info=subprocess.run(['hdiutil','info'],capture_output=True,text=True,check=True).stdout
assert str(here) not in info, 'Do not move mounted RAM image or mount directory'
saved=here/'first-build-uniform-pattern';saved.mkdir(exist_ok=True)
for name in ('ramfs','ramfs-render','mount','mount-render'):
    src=here/name;dst=saved/name
    if src.exists():
        assert src.resolve().parent==here and dst.resolve().parent==saved and not dst.exists()
        src.rename(dst)
print('PREVIOUS_REMOTE_RAM_CANDIDATES_PRESERVED')
