# extract_winring0.ps1 - 解压 FanControl 内置的 WinRing0 内核驱动
$dll = 'C:\Program Files (x86)\FanControl\LibreHardwareMonitorLib.dll'
$outdir = 'D:\Desktop\Patch\Patch\PD\winring0'
New-Item -ItemType Directory -Force -Path $outdir | Out-Null

$asm = [System.Reflection.Assembly]::LoadFrom($dll)
# 解压嵌入的驱动资源(gzip)
foreach ($resName in @('LibreHardwareMonitor.Resources.WinRing0x64.gz',
                       'LibreHardwareMonitor.Resources.WinRing0.gz')) {
    $stream = $asm.GetManifestResourceStream($resName)
    if ($stream) {
        $gz = New-Object System.IO.Compression.GZipStream($stream,
            [System.IO.Compression.CompressionMode]::Decompress)
        $outName = if ($resName -match 'x64') { 'WinRing0x64.sys' } else { 'WinRing0.sys' }
        $outFile = Join-Path $outdir $outName
        $fs = [System.IO.File]::Create($outFile)
        $gz.CopyTo($fs)
        $fs.Close(); $gz.Close()
        Write-Host "extracted: $outFile ($((Get-Item $outFile).Length) bytes)"
    } else {
        Write-Host "resource not found: $resName"
    }
}
# 列出所有资源名供参考
Write-Host ""
Write-Host "=== 全部内嵌资源 ==="
$asm.GetManifestResourceNames()
