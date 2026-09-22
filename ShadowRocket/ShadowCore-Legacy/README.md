# ShadowCore-Legacy

> **2026-09-22 改名 + 形状**：这个目录原来叫 `ShadowCore`，现在叫 `ShadowCore-Legacy`（Cargo 包名 `shadowcore-legacy`，
> 二进制仍叫 `shadowcore`，所以 `scripts/` 里所有的 `target/{debug,release}/shadowcore` 都没变）。改名是为了把
> “平台”从内核里拆出去：现在的形状是**一个内核、多个平台/前端**（同 v2ray-core / Xray-core / sing-box / mihomo）——
> `core/` 是 cargo workspace 根，`core/src/` 是内核库（不读 `argv`、不打印、不 `exit`），`core/cli/` 是命令前端成员，
> 两者之间是**公开 API**（`app::start` 把一份配置变成一个在运行的 `Tunnel`）。逐条对账在 `SUPER_HANDOVER.md`
> §8b-45…§8b-52。
> 并行会话的 Windows 树（`../ShadowCore-Windows`）不在本目录内，**本目录不改它**；它的文档里对
> `../ShadowCore` 的只读引用需要它自己改成新名（这是它的作者自己的文件）。

学习向、超快代理内核（自研）。基于对 ShadowRocket(PacketTunnel) 引擎的**架构级分析**从零实现，
目标：**逻辑等价 + 线协议互通**，用于学习与跨平台移植研究。

> 不搬运反编译代码；只复用"设计理解"。分析与证据链见 `../analysis/`（PORT_SPEC.md、语料库等）。

## 现状（v0.1 学习版）
- ✅ Go（仅标准库，零外部依赖）、单二进制。
- ✅ 入站：SOCKS5 CONNECT + HTTP CONNECT（mixed 自动嗅探）。
- ✅ 后端：`direct` / `Shadowsocks`(AEAD: aes-128/256-gcm) / `Trojan`(SHA224+TLS)。
- ✅ 后端注册表（对应 `+[DLWBackend initialize]` 的 type→class 字典）。
- ✅ 冒烟测试全绿（SOCKS5/HTTP CONNECT 端到端 + Go 单测含 SS AEAD 往返）。

## 快速开始
```bash
cd ShadowCore-Legacy
go build -o shadowcore ./cmd/shadowcore
./shadowcore -gen-config            # 生成 config.json 示例
./shadowcore -config config.json    # 启动（默认 mixed 127.0.0.1:1080）
curl --socks5-hostname 127.0.0.1:1080 http://example.com/
```

## 测试与跑分
```bash
bash scripts/smoke.sh     # 冒烟：SOCKS5 + HTTP CONNECT + go test
bash scripts/bench.sh     # 跑分：ShadowCore vs Xray-core vs sing-box（缺失则跳过）
```

## 架构（与规格书对应）
```
inbound(SOCKS5/HTTP) → backend(注册表: direct/SS/Trojan/...) → net.Conn
```
详见 `docs/ARCHITECTURE.md`；设计依据 `../analysis/PORT_SPEC.md`。

## 路线图（对应 PORT_CHECKLIST.md）
- M0 骨架 ✅ · M1 后端框架 ✅ · M2 SS/Trojan ✅ · M3 UDP+DNS+Fake-IP · M4 规则 · M5 Lua 脚本 · M6 多协议(SSR/VMess-VLESS/Hy2/TUIC/WG/KCP…)。

## 与 V2RayN 集成（说明）
V2RayN 通过外部内核 CLI + 配置文件工作。ShadowCore 提供等价的
`-config <json>` + SOCKS5/HTTP(mixed) 入站，可作为"自定义内核"接入；
更强的无缝集成（复刻 V2RayN 期望的 CLI/API）留待后续，见 docs/V2RAYN.md。

## License
仅用于个人学习与技术探索（非商业化）。请遵守原作者与各开源组件的许可。
