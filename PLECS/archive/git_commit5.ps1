$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch
& $git add -A
& $git commit -m "PLECS linux: cross-AI report audit - 3 evidence hammers verified correct (keys() appends Windows, create() builtin branch, tail-merge slice aQmdiareaClosea+0x15 byte-verified), but its causal guess (case-sensitivity) wrong; real cause remains fromUtf8 len=6 truncation. Doc restructured."
& $git push origin main
& $git log --oneline -1
