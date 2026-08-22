$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch

# 1) 确认 .gitignore 生效：大文件不应出现在 untracked 列表
$status = & $git status --short
$bad = $status | Select-String -Pattern "\.bin|\.exe|\.i64|linux_extract|\.tar\.gz"
if ($bad) {
    Write-Host "[!] WARNING: large files still tracked:"
    $bad
} else {
    Write-Host "[OK] no large binaries in status"
}

# 2) add 全部（.gitignore 已挡住大二进制）
& $git add -A
if ($LASTEXITCODE -ne 0) { throw "git add failed" }

# 3) commit
& $git commit -m @"

PLECS UI style branch: win506 native style restore + linux feasibility + 4.9 archaeology

- Windows 5.0.6: 27-byte exe patch restores native windowsvista look
  (verified on machine). Factory plecs_style_factory hardcoded Fusion;
  modernwindows plugin carries windowsvista+windows11 dual keys.
- Tools: win506_native_style_patch.py (fixed offsets),
  win506_style_patch_auto.py v2 (version-adaptive, 4-style alias menu,
  arbitrary skin switching), win506_style_probe.py (forensic probe).
- Linux 5.0.6: feasibility confirmed via IDA MCP; Fusion string is a
  tail-merged slice of LLVM 'Loop Fusion' (why byte probes missed it);
  linux506_style_patch_auto.py produced (22 bytes / 3 sites), Win98
  classic variant built, awaiting Ubuntu live test.
- 4.9 Linux archaeology: candidate-list mechanism proven
  (setStyle(WindowsVista) -> fallback Fusion); AppearanceProxyStyle
  dark-mode wrapper identified; explains cross-version UX divergence.
- Docs: conclusion_win506_ui_style.md, linux506_style_feasibility_note.md,
  WIN506_UI_STYLE_HANDOVER.md closed out, HANDOVER.md indexed.
"@
if ($LASTEXITCODE -ne 0) { throw "git commit failed" }

# 4) push
& $git push origin main
if ($LASTEXITCODE -ne 0) { throw "git push failed" }

Write-Host "=== ALL DONE ==="
