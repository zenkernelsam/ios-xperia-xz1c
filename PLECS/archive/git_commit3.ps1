$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch
& $git add -A
& $git commit -m "PLECS linux: live-test verdict - Windows key not registered in Linux Widgets static plugin table (fusion only); branch closed, docs updated"
& $git push origin main
& $git log --oneline -1
