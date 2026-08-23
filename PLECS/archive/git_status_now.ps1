$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch
& $git status --short | Select-Object -First 50
Write-Host "---"
& $git log --oneline -3
