$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch

# 1) 从仓库与磁盘移除 loop 废稿（早前被 add -A 误扫进 2ffe06f）
$junk = @(
    "PLECS/archive/tmp.ps1",
    "PLECS/archive/tmp2.ps1",
    "PLECS/archive/tmp_anchor.py",
    "PLECS/archive/tmp_va.py",
    "PLECS/archive/ida_check.py",
    "PLECS/archive/ida_check_tmp.py",
    "PLECS/archive/ida_survey.py"
)
foreach ($f in $junk) {
    if (Test-Path $f) {
        & $git rm $f
        if ($LASTEXITCODE -ne 0) { throw "git rm failed: $f" }
        Write-Host "[rm] $f"
    }
}

& $git commit -m @"
cleanup: remove AI-loop artifacts accidentally swept into 2ffe06f

7 files deleted: tmp.ps1/tmp2.ps1 (draft commit scripts), tmp_anchor.py/tmp_va.py
(draft probes, buggy/mojibake), ida_check.py/ida_check_tmp.py (duplicate one-
liners), ida_survey.py (superseded by inline py_eval). No functional content
lost - all superseded by archived probes.
"@
if ($LASTEXITCODE -ne 0) { throw "cleanup commit failed" }

# 2) 把正经 git 操作脚本入库（会话操作凭证）
& $git add PLECS/archive/git_commit7.ps1 `
          PLECS/archive/git_commit8.ps1 `
          PLECS/archive/git_status_now.ps1 `
          PLECS/archive/git_which.ps1 `
          PLECS/archive/git_check_tmp.ps1

& $git commit -m "archive: git helper scripts from PLECS linux session (provenance for commits bd97ae7..2983517)"
if ($LASTEXITCODE -ne 0) { throw "provenance commit failed" }

& $git push origin main
& $git status --short
Write-Host "--- log ---"
& $git log --oneline -4
