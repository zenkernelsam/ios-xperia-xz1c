$ErrorActionPreference = 'Stop'
$root = 'D:\Desktop\Patch\PLECS\Blockset_Patched'
$stage = "$root\_stage_v3"
$zipSrc = 'D:\Desktop\Patch\PLECS\work_blockset_win\zip_extract'
$newMex = 'D:\Desktop\Patch\PLECS\scripts\plecs.mexw64.v2'

New-Item -ItemType Directory -Force -Path "$stage\bin\win64" | Out-Null

# 1) exe variants (from the previously staged extract - both are license-patched)
Copy-Item "$zipSrc\bin\win64\PLECS.exe" "$stage\bin\win64\PLECS.exe" -Force
Copy-Item "$zipSrc\bin\win64\PLECS.windowsvista.uipatched.exe" "$stage\bin\win64\PLECS.windowsvista.uipatched.exe" -Force

# 2) rsim + Qt dll (license-patched)
Copy-Item "$zipSrc\bin\win64\plecsrsim.dll" "$stage\bin\win64\plecsrsim.dll" -Force
Copy-Item "$zipSrc\bin\win64\Qt6CorePlexim.dll" "$stage\bin\win64\Qt6CorePlexim.dll" -Force

# 3) NEW mex with Patch1+Patch5 (the viewer-mode fix)
Copy-Item $newMex "$stage\plecs.mexw64" -Force

# hash all staged files
Get-ChildItem -Recurse -File $stage | ForEach-Object {
  '{0}  {1,14:N0}B  {2}' -f $_.FullName.Replace($stage,''), $_.Length, (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLower()
}
