# extract_drivers.py - 解压 LHM 内嵌驱动 (剥混淆头 + gzip解压)
import gzip
import io
import os
import sys

dll = r"C:\Program Files (x86)\FanControl\LibreHardwareMonitorLib.dll"
outdir = r"D:\Desktop\Patch\Patch\PD\winring0"
os.makedirs(outdir, exist_ok=True)

# 用 .NET 反射读内嵌资源(比手动解析PE简单)
import subprocess, json

ps = r"""
$dll = 'C:\Program Files (x86)\FanControl\LibreHardwareMonitorLib.dll'
$asm = [System.Reflection.Assembly]::LoadFrom($dll)
$names = $asm.GetManifestResourceNames()
foreach ($n in $names) {
    $s = $asm.GetManifestResourceStream($n)
    $len = $s.Length
    $buf = New-Object byte[] $len
    $s.Read($buf, 0, $len) | Out-Null
    # 剥掉首字节(0xFF混淆) 然后解压gzip
    $clean = New-Object byte[] ($len-1)
    [Array]::Copy($buf, 1, $clean, 0, $len-1)
    $ms = New-Object System.IO.MemoryStream(,$clean)
    $gz = New-Object System.IO.Compression.GZipStream($ms, [System.IO.Compression.CompressionMode]::Decompress)
    $outms = New-Object System.IO.MemoryStream
    $gz.CopyTo($outms)
    $result = $outms.ToArray()
    Write-Output ("{0}|{1}" -f $n, [Convert]::ToBase64String($result))
}
"""

r = subprocess.run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass",
                    "-Command", ps], capture_output=True, text=True)
if r.returncode != 0:
    print("PS error:", r.stderr[:500])
    sys.exit(1)

for line in r.stdout.strip().splitlines():
    if "|" not in line:
        continue
    name, b64 = line.split("|", 1)
    data = __import__("base64").b64decode(b64)
    # 根据资源名定输出文件名
    if "WinRing0x64" in name:
        fn = "WinRing0x64.sys"
    elif "WinRing0" in name:
        fn = "WinRing0.sys"
    elif "inpoutx64" in name:
        fn = "inpoutx64.sys"
    else:
        fn = "inpout32.sys"
    outpath = os.path.join(outdir, fn)
    with open(outpath, "wb") as f:
        f.write(data)
    print(f"{fn}: {len(data)} bytes  <- {name}")

print("\ndone")
