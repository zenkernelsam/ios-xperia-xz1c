# ClientBench 第 4 轮审计（R3 原生构建复核）

review_id: R071
task_id: clientbench-r3-native-shadowcore-and-rejection
decision: APPROVED_WITH_LIMITS
target_pid: 20416
wrong_pid_not_used: 19428 (ShadowCore)

## 交付身份

- watchdog PID 20416：ClientBench，最终行 (handover to codex now)。
- 已使用重启后的 PID 20416 建立 relay baseline；没有向 PID 19428 发送 ClientBench 内容。
- R3 持久回执为 Benchmark/_relay/round-3-from-clientbench.md。

## 真实验证

本轮独立复跑：
- python -m pytest tests -m "not integration"：exit 0，155 passed；2 个 WinError 145 临时目录清理警告。
- python -m pytest tests -m integration：exit 0，3 passed；3 个同类清理警告。
- python -m pytest tests：exit 0，158 passed；4 个同类清理警告。

R3 回执记录的真实命令：
- clientbench doctor（stock PATH）：exit 0，三核 ok，ShadowCore sha256 45e24b09...，无 env_path_extra/missing_dlls。
- clientbench selftest --tests all：exit 1，artifacts/audit-r3/20261004-125138-8u9e。

## R3 artifacts 核对

summary.status_counts：
- 330 pass
- 4 fail
- 20 unsupported
- 0 timeout
- 0 unavailable
- 0 not_proxy_confirmed

per_core_status：
- shadowcore 112 pass / 2 fail / 2 unsupported
- sing-box 112 pass / 2 fail / 2 unsupported
- xray 100 pass / 0 fail / 16 unsupported
- runner 6 pass / 0 fail / 0 unsupported

四个 fail 全部保留为真实观测：
- ShadowCore l0_neg_port：bind_retry_loop_or_hang
- ShadowCore l0_neg_config：exit_0_on_bad_config
- sing-box l3_halfclose ×2：connect_failed

xray UDP ASSOCIATE reply 7 仍为 unsupported_by_core；没有被伪装成 pass。

Secret hygiene：nodes.json 只保留 password_sha256；configs-redacted 仅出现 *** 掩码密码；未发现明文 fixture secret。R3 文档已修正旧 libunwind unavailable 表述：当前原生 ShadowCore 构建仅依赖系统 DLL；PACKETTUNNEL_PERFORMANCE_UNVERIFIED、QUIC endpoint unsupported、真实订阅/公网未完成仍保留。

## 决定

APPROVED_WITH_LIMITS。R3 原生构建、状态分类、测试回归、脱敏和 durable receipt 通过。WinError 145 清理警告继续作为环境限制；4 个真实 fail、20 个 unsupported 和 PacketTunnel/公网限制继续保留。

下一交付要求：停止改源，运行真实 pytest/selftest，更新 TEST_REPORT.md/LIMITATIONS.md，明确 pass/fail/unsupported/unavailable，最后一行精确为 (handover to codex now)。
