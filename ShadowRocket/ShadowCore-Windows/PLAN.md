# ShadowCore — 学习向、超快代理内核（自研）

> 目标：基于对 ShadowRocket 引擎的架构级分析，**从零自研**一个逻辑等价、线协议互通的内核（ShadowCore），用于学习与移植研究。不搬运反编译代码，只复用"设计理解"。
> 依据：`analysis/PORT_SPEC.md`（规格书）+ `analysis/PORT_CHECKLIST.md`（移植清单）+ `analysis/.ida-mcp/raw/`（语料库，可回查）。

## 现实的目标口径（避免误解）
- 可达成：架构等价、数据流等价、状态机/数据结构等价、公开协议线格式互通（SS/SSR/Trojan/VMess/VLESS/Hy2/TUIC/WG/AnyTLS/MASQUE/Sudoku/Mieru…）、性能特征对齐（零拷贝/单队列/合并定时器）。
- 不可达成（也无需）：逐行代码一致、复刻私有常数（自研协议密码学细节需按规范重建）。

## 技术选型（待你定）
- 语言：Go（快 & 生态全，推荐） / Rust（性能&安全） / C++(C 内核 + 薄壳)。
- 首版内核参考规格书 §5 蓝图；协议内核亦可对照 sing-box/Xray 以校验线格式。

## 里程碑（对应 PORT_CHECKLIST.md）
- M0 骨架：TUN(VpnService/TUN) → 零拷贝 → TCP 流 FSM → 直连回写。验收：curl 经隧道通。
- M1 后端框架：接口 connect/handshake/read(state)/write/nextReadLength + 注册表 + 链式/WS 包裹。
- M2 SS + Trojan 端到端（抓包校验线格式）。
- M3 UDP + DNS + Fake-IP。
- M4 规则四源自适应 + 配置库。
- M5 脚本层（Lua 5.4 + backend 模块 15 API，ABI `f(self,data)->(code,data)`）。
- M6 多协议：SSR / VMess-VLESS(+VLESS-Enc) / QUIC 系(Hysteria2/TUIC/MASQUE) / WG 系 / KCP / 长尾。

## 目录（建议 — 历史的 Go 布局;实际实现的 Go 原型已于 R084 退役,主实现为 Rust `core/`)
```
ShadowCore/
  go.mod            # (已删,历史)
  cmd/shadowcore/   # (已删,历史)
  internal/tun/         # 收包层
  internal/lwip/        # 或用内核栈；零拷贝桥
  internal/stream/      # TCP 流 FSM / UDP 会话
  internal/backend/     # 后端契约 + 注册表 + 各协议
  internal/chain/       # DLWChainSocket 等价：TLS/HTTP2/mux/连接池
  internal/dns/         # DOMAIN/Tunnel/Fake-IP
  internal/rule/        # 四级索引（Trie/SQLite/dastrie/MMDB）
  internal/script/      # Lua 桥
  internal/control/     # 控制通道
  docs/                 # 指向 analysis 规格书
```

## 明日第一步
1. 你确认语言与首版范围（建议 Go + M0→M2）。
2. 我据 PORT_SPEC §2 生成 M0 骨架代码 + 验收脚本。
3. 每完成一个里程碑，用抓包/对端做线格式校验。

> 备注：`analysis/` 下已有完整证据链（规格书 49 小节、函数索引、语料库、迁移清单），足以支撑自研。
