$ErrorActionPreference = 'SilentlyContinue'
$inst = 'C:\Program Files\Plexim\PLECS Blockset 5.0 (64 bit)'

Write-Output '=== 1) installed file hashes (must match PATCHES.txt output sha256) ==='
foreach ($f in @('bin\win64\PLECS.exe','bin\win64\Qt6CorePlexim.dll','bin\win64\plecsrsim.dll','plecs.mexw64')) {
    $p = Join-Path $inst $f
    if (Test-Path $p) {
        '{0,-28} {1}' -f $f, (Get-FileHash $p -Algorithm SHA256).Hash.ToLower()
    } else {
        '{0,-28} MISSING' -f $f
    }
}

Write-Output ''
Write-Output '=== 2) other plecs.mexw64 copies on system (MATLAB may load a different one) ==='
$dirs = @('C:\Program Files', 'C:\Program Files (x86)', 'C:\ProgramData',
          "$env:USERPROFILE\Documents\MATLAB", "$env:APPDATA", "$env:LOCALAPPDATA",
          'D:\Program Files', 'D:\MATLAB', 'C:\MATLAB')
foreach ($d in $dirs) {
    if (Test-Path $d) {
        Get-ChildItem -Path $d -Recurse -Filter 'plecs.mexw64' -ErrorAction SilentlyContinue |
            ForEach-Object { '{0}  {1:N0}B  {2}' -f $_.FullName, $_.Length, (Get-FileHash $_.FullName -Algorithm SHA256).Hash.Substring(0,16) }
    }
}

Write-Output ''
Write-Output '=== 3) license dir contents ==='
$lic = "$env:LOCALAPPDATA\Plexim\PLECS\licenses"
if (Test-Path $lic) {
    Get-ChildItem $lic | ForEach-Object { $_.FullName + '  ' + $_.Length + 'B' }
} else { 'no license dir: ' + $lic }
$lic2 = 'C:\ProgramData\Plexim'
if (Test-Path $lic2) { Get-ChildItem $lic2 -Recurse -ErrorAction SilentlyContinue | Select-Object -First 20 | ForEach-Object { $_.FullName } }

Write-Output ''
Write-Output '=== 4) MATLAB path: which copy would "plecs" resolve to ==='
Get-ChildItem $inst -Filter 'plecs.m' | ForEach-Object { $_.FullName }
