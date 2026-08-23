$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch
& $git add PLECS/verify/linux506_style_feasibility_note.md PLECS/archive/probe_user3points.py PLECS/archive/probe_cursor_layer.py PLECS/archive/probe_cursor_dynsym.py PLECS/archive/probe_wayland_origin.py
& $git commit -m "PLECS linux: 3 user observations forensically verified - wayland warn = plugin gap (4.9 ships zero wayland runtime); cursor B/W root cause CORRECTED to platform backend split (dynsym: xcb cursor imports identical across Qt 6.5/6.8, only 5.0 has QWaylandCursor/wl_cursor pipeline); dark-mode divergence IDA-backed; old Qt-6.8-xcb-cursor-theme attribution retracted"
& $git push origin main
& $git log --oneline -1
