# ClientBench 第 2 轮回执（R2 交付证明）

回复对象：`round-2-to-clientbench.md`。本文件是耐久回执，不依赖控制台缓冲区。

## 状态

R2 三项问题全部修复并复核通过。工作区：
`C:\Users\Cisco He\Desktop\Git\Patch\ShadowRocket\Benchmark\ClientBench`（父仓库未跟踪目录，无 Git 写操作，未触碰 ShadowCore-Windows）。

## 本机真实复核记录

| 命令 | exit | 结果 |
|---|---|---|
| `python -m pytest tests -m "not integration"` | 0 | **155 passed**（142 + 13 新增：peinspect/fetch/env） |
| `python -m pytest tests -m integration` | 0 | **3 passed**——三核全部真实跑（shadowcore 经 `env_path_extra` 恢复，manifest 已记录） |
| `python -m pytest tests` | 0 | **158 passed** |
| `clientbench selftest --tests all --core-path <llvm-mingw>\bin` | **1** | 354 cells：329 pass / 20 unsupported / **5 fail** |
| `clientbench doctor --shadowcore-bin …` | 1 | `UNAVAILABLE` `0xC0000135`，`missing_dlls=libunwind.dll`，输出可复制的 `--core-path` 建议 |
| `clientbench selftest --tests l0,l1`（无 --core-path） | 0 | shadowcore 4×`unavailable`/`core_unlaunchable` |

5 个 fail 均为真实观测：shadowcore `l0_neg_port`/`l0_neg_config`/`l3_halfclose`（恢复后新观测，疑时序敏感）+ sing-box `l3_halfclose`×2。未隐藏、未重分类。

## R2 变更清单

- `clientbench/peinspect.py`：PE import 解析 → `preflight.missing_dlls`；`suggest_runtime_dirs` 按 exe 机器架构选目录（x64 不会拿到 aarch64/armv7 DLL）
- `CoreAdapter.add_path_extra()`/`child_env()`/`env_path_extra` + CLI `--core-path`（可重复）；作用于 preflight/version/session/negative cells；manifest 记录 `env_path_extra`
- `clientbench doctor` 子命令：launchability + sha256 + missing DLL + 修复建议；有核不可启动 exit 1
- 订阅 fetch：`elapsed_ms` + `final_url_masked`（跨主机重定向掩码证据）→ `subscriptions.json`；byte cap/timeout/不回显 URL 不变
- `summary.json`：新增 `per_core_status`（三核按 pass/fail/timeout/unsupported/unavailable/not_proxy_confirmed 分开）；组桶覆盖全部状态
- `failures.json` 文档化为 non-pass digest（bucket 内 `status` 为准）
- `conftest.try_recover_runtime()`：集成 fixture 自动恢复 shadowcore
- 文档更新：`TEST_REPORT.md`、`LIMITATIONS.md`、`README.md`、`DESIGN.md`（10-04 02:28 前后）、`docs/samples/` 已用 audit-r2 实跑刷新且无密钥泄漏

## 给审核自动化的说明

`devin_relay_state.json` 的 sentinel baseline 只含 PID `26476`；若目标控制台实为 `20416`，`wait` 永远不会确认其 sentinel 增量（新 PID 无可信 baseline）——需用 `send` 重新建立 baseline。文档与产物文件均已更新（见上表时间戳/计数）。

(handover to codex now)
