# backups/ — MATLAB VM 修复回滚资产

> 本目录**不进 git**（大二进制）。仅存于本机磁盘，作为故障回滚资产。
> 完整性校验：SHA256SUMS.txt（原始版） / PATCHED_CURRENT.sha256（补丁版）

## 文件用途

| 文件 | 说明 | 何时使用 |
|---|---|---|
| CEF_UNPATCHED_original | 未补丁原始 CEF（JIT 崩溃会复现） | 试验 D：验证 VM 是否修了 JIT |
| CEF_PATCHED_working | 已补丁可工作 CEF | 回滚：恢复 JIT 补丁 |
| libmwcef_common_UNPATCHED_original | 原始 dylib | 试验 C：去 GPU 补丁对照 |
| libmwcef_common_PATCHED_working | 已补丁 dylib | 回滚：恢复 GPU 补丁 |
| libmwmatlabwindowlib_UNPATCHED_original | 原始 dylib | 试验 C |
| libmwmatlabwindowlib_PATCHED_working | 已补丁 dylib | 回滚 |
| libmwwebwindow_extprocess_UNPATCHED_original | 原始 dylib | 试验（去 SwiftShader 强制） |
| libmwwebwindow_extprocess_PATCHED_working | 已补丁 dylib | 回滚 |
| MATLAB_wrapper_v1 | v1 wrapper（无条件注入） | 回滚 wrapper |
| MATLAB_original_binary | 原 MATLAB 主程序（即 MATLAB_real 的副本） | 回滚主程序 |
| Info.plist.backup | 含 LSEnvironment 的旧 Info.plist | 参考（不建议恢复） |
| startup.m.backup | Painters+docked 配置 | 回滚 startup.m |
| com.user.matlab-vm-fix.plist | LaunchAgent 配置副本 | 参考 |
