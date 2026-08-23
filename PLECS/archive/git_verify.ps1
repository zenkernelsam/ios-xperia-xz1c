$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch
& $git fetch origin
& $git status -sb
& $git log --oneline -3
