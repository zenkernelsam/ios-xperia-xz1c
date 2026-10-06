# 与 V2RayN 集成说明

## 背景
V2RayN（Windows）本身是 GUI，通过**外部内核**（如 xray.exe / sing-box.exe）工作：
它写入内核配置文件并以 CLI 启动，内核提供 SOCKS/HTTP(mixed) 入站。

## ShadowCore 现状
- CLI：`shadowcore -config <json>`（JSON 含 inbounds/servers）。
- 入站：`mixed` = SOCKS5 + HTTP CONNECT（自动嗅探）；端口可配。
- 出站：direct / Shadowsocks / Trojan（更多协议在路线图）。

## 接入方式（当前可行）
1. 在 V2RayN 中新增"自定义内核"或直接用系统代理指向 ShadowCore 的 mixed 端口；
2. 用 ShadowCore 的 JSON 描述出站节点（host/port/password/method）。
3. 或在 V2RayN 里选 "自定义配置" 让其拉起 `shadowcore.exe`（WSL/Windows 构建）。

## 无缝集成（后续）
若要"一键嵌进 V2RayN"，需复刻 V2RayN 期望的 CLI 契约（如 `-config`、日志路径、退出码、
以及可能的 core 类型识别）。这是 M6 之后的增强项。

## 构建（Windows）
v0.1 Go 原型已于 R084 退役；当前实现为 Rust `core/`：
```powershell
cd core
cargo build --release   # 产物: core/target/release/shadowcore.exe
```
