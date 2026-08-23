$env:Path = "$env:USERPROFILE\.local\bin;$env:Path"
Write-Output "=== uv version ==="
& "$env:USERPROFILE\.local\bin\uv.exe" --version

Write-Output ""
Write-Output "=== Installing Python 3.12 via uv ==="
& "$env:USERPROFILE\.local\bin\uv.exe" python install 3.12

Write-Output ""
Write-Output "=== Locate python 3.12 ==="
& "$env:USERPROFILE\.local\bin\uv.exe" python find 3.12
