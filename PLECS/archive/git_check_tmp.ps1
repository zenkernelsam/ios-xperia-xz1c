$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch
& $git status --short
Write-Host "--- branch ---"
& $git log --oneline -5
