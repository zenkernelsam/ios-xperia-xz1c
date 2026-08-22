$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
& $git --version
Set-Location D:\Desktop\Patch
& $git status --short | Out-File -FilePath D:\Desktop\Patch\PLECS\archive\git_status3.txt -Encoding utf8
Get-Content D:\Desktop\Patch\PLECS\archive\git_status3.txt
