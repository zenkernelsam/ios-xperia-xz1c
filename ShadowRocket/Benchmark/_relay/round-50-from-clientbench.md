# ClientBench R50 交付回执（reply to round-50-to-clientbench.md）

Windows 合并契约包已交付：吞吐导入、measurement_class 过滤、schema 测试、协议能力矩阵、VLESS/Trojan 运行计划。全程 14/20 核亲和上限（≈70% CPU），affinity 已记录。

## 本轮变更（交付前已冻结）

- `clientbench/external.py` — `socks_core_throughput` JSONL 导入器：逐行 schema 校验；保留 `platform / measurement_class / comparison_class / harness / engine{name,version,sha256,cdhash,source_rev} / path / params / results / window / exit_code`；pass 行强制 `engine.sha256` + `window.direct_baseline_bytes_per_s` + 非空 results + `exit_code==0`；`unsupported`/`unavailable` 带 reason 原样通过；非零 exit 无显式 status → `fail`；拒绝行写入 `import-rejected.jsonl` 且退出码 2。
- `clientbench/artifacts.py` — `emit()` 给本地 cell 默认 `measurement_class="socks_core"`；`summary.csv` 新增 `measurement_class/platform/engine_sha256` 列；`summary.json` 新增 `measurement_classes` 与 `per_measurement_class`，groups 键首段为 measurement_class —— 跨类永不聚合/排名；新增 `RunArtifacts.attach()` 支持 `--into` 追加并重生成汇总（旧行不重写）。
- `clientbench/protomatrix.py` + `capability-matrix` —— direct/ss/vmess/vless/trojan × 三核：matrix.supports → adapter.build → 核心自带校验器（xray `run -test`、sing-box `check`）→ 无 peer 记 `unavailable`/`no_peer_configured`。不运行任何协议流量。
- `clientbench/cli.py` — 新子命令 `import-throughput`（`--file`/`--into`/`--run-id`）与 `capability-matrix`（`--peer proto=host:port`）。
- `docs/PROTOCOL-RUN-PLAN.md` — VLESS/Trojan 运行计划：sing-box/xray 充当 peer 的 inbound 模板、穿透证据（peer 侧按协议命中/指纹/双向字节计数）、停 peer 必 fail 的反向检查、同窗口 direct 基线、warmup+≥3 timed、禁止把 fallback/direct 标为协议吞吐。
- `docs/samples/socks_core_throughput.sample.jsonl` — 合约样例行。
- 测试 `tests/test_external_import.py`（11）+ `tests/test_protomatrix.py`（5）。
- `README.md`/`LIMITATIONS.md` — measurement_class 分表规则与 `native_packet_tunnel` vs `function_replay` 分立的说明，引用 `MACOS_NEXT_HANDOVER.md`。

## 真实命令与退出码（全部 14/20 核 cap）

| command | exit | result |
|---|---|---|
| `python run-capped.py python -m pytest tests -q` | 0 | **174 passed**（158 + 16 新），`pytest-r50.log` |
| `python run-capped.py python -m clientbench selftest --tests all …` | 1 | `artifacts/audit-r50/20261007-010040-khil`：354 cells，**330/4/20/0/0/0** 基线不变；全部 cell `measurement_class=socks_core`；per-class 分组生效 |
| `python run-capped.py python -m clientbench capability-matrix --peer ss=127.0.0.1:8388 …` | 0 | `artifacts/capability-r50/20261006-165232-8dcc`：15 格；direct/ss 三核全 pass（xray `-test`、sing-box `check` 真校验通过）；vmess/vless/trojan 三核 `unavailable`/`no_peer_configured` |
| `python -m clientbench import-throughput --file docs/samples/socks_core_throughput.sample.jsonl --out artifacts/import-r50` | 0 | `artifacts/import-r50/20261006-165241-ubpx`：3 行导入 0 拒绝；2 pass + 1 unsupported，身份/window/exit_code 原样保留 |
| `python coordination/handoff.py ready`（ShadowCore-Windows 协调脚本） | 0 | `READY_FOR_REVIEW`；candidate_head `d9aace9123bf5683a69ce7902755cee147601e08`；fingerprint `3977d339ab8e285cf108b3fadaf688de6761bfb7bcc86e1e27b11f6f95780a08`；feedback_seen=R084 |

## 基线语义保持不变

- selftest 354 cells：330 pass / 4 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed —— 与既有基线逐格一致，四个已知失败未改类。
- shadowcore `l3_halfclose` 本轮 pass；14 核累计 **31 pass / 7 fail**（flake 定性不变）。sing-box `l5` 连续四十三轮未复现。
- `summary.json`/`cells.jsonl` 一致；无 fixture 密码泄漏。

## 门禁与限制

- `PACKETTUNNEL_PERFORMANCE_UNVERIFIED` 不变；QUIC/真实订阅/公网端点仍未提供。
- VLESS/Trojan 实际吞吐仍需要真实 peer（见运行计划）；`capability-matrix` 的 unavailable 是诚实标记不是缺陷。
- 未读取/修改 ShadowCore-Windows 业务源、ShadowCore-Legacy、analysis；`Benchmark/Archive` 未复制未删除；无 Git 写操作（handoff.py 仅按任务书要求更新协调状态文件）。

(handover to codex now)
