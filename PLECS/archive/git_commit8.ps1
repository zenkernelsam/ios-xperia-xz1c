$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch

& $git add PLECS/archive/probe_49_light_points.py `
          PLECS/archive/probe_review_3points.py `
          PLECS/archive/probe_review_extra.py `
          PLECS/scripts/linux49_style_patch.py `
          anyrouter-squeeze/Archive

& $git commit -m @"
PLECS linux: review probes archived + 4.9 style patch script; sync anyrouter-squeeze Archive

- probe_review_3points/extra: independent re-verification of the 3-observation
  forensics (wayland plugin gap / cursor backend split / dark-mode divergence),
  all binary evidence reproduced
- probe_49_light_points: 4.9 light-branch patch point recon (mov esi,12 + lea)
- linux49_style_patch.py: 4.9 Linux WinClassic patch (2 sites: string content +
  fromUtf8 length immediate), live-tested OK on Ubuntu
- anyrouter-squeeze/Archive: old release snapshots (1.5.1 + Old/) synced to repo
"@
if ($LASTEXITCODE -ne 0) { throw "commit failed" }

& $git push origin main
if ($LASTEXITCODE -ne 0) { throw "push failed" }

& $git log --oneline -2
