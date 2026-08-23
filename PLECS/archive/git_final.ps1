$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch
& $git add PLECS/archive/git_cleanup.ps1
& $git commit -m "archive: cleanup script itself (one-shot, provenance)"
& $git push origin main
& $git status --short
Write-Host "--- clean? ---"
& $git log --oneline -1
