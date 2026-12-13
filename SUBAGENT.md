# SUBAGENT.md — Entry Pointer (`lilac` / `BH905ND69G`)

本仓库的子代理操作规范与跨端接力已统一收敛至本地 untracked `_relay/` 3+1 互斥 SSOT 架构：

1. **静态协议、红线、工具坐标与零记忆启动模板**：`_relay/SUBAGENT.md`
2. **实时基线、近轮诊断与下一步**：`_relay/ACTIVE-RELAY.md`
3. **P0/P1/P2 待办路线与 DTS 验收门槛**：`_relay/PLAN.md`
4. **单持有者硬件锁**：`_relay/LOCK.json`
5. **6 道护栏三端同步脚本**：`py -3.12 _relay/sync_3way.py`（`check` / `commit` / `push-sync` / `verify-artifact`）

- **正式仓库红线与里程碑**：`AGENTS.md`、`docs/STATUS.md`、`docs/INDEX.md`
- **2026-12-07 原文归档（原字节保留）**：[docs/archive/20261213/SUBAGENT-20261207-archive.md](docs/archive/20261213/SUBAGENT-20261207-archive.md)（`36,641 B`，SHA-256 `7c3ff525714ab89a2a8561accfb310847f1d6ade7332a510206bad3192765636`）
