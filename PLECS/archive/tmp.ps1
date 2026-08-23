$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch
& $git add -A
& $git commit -m "PLECS linux: xcb deps verified via XcbQpa symbol probe; 4.9 patch-point recon (Fusion also tail-merged with LLVM string)"
& $git push origin main
