$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch
& $git add PLECS/archive/probe_49_patch_points.py PLECS/archive/probe_49_patch_points2.py PLECS/archive/probe_49_fusion.py PLECS/archive/probe_49_fusion2.py PLECS/archive/probe_linux_deps.py .gitignore
& $git commit -m "PLECS linux: xcb deps verified via XcbQpa symbol probe; 4.9 patch-point recon (Fusion also tail-merged with LLVM string)"
& $git push origin main
& $git log --oneline -2
