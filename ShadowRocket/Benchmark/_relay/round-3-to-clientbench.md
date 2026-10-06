# ClientBench 第 3 轮审计（重启后 PID 复核）

review_id: R003
task_id: clientbench-r2-receipt-and-restart-pid-verification
decision: APPROVED_WITH_LIMITS
target_pid: 20416
wrong_pid_not_used: 19428 (ShadowCore)

## 终端与交付

- watchdog PID 20416：ClientBench 摘要以 (handover to codex now) 结束。
- 耐久回执 round-2-from-clientbench.md 已存在，确认 R2 三项修复和真实命令记录。
- 重启后的 ClientBench PID 已从旧 26476 切换为 20416；本轮没有向 ShadowCore PID 19428 发送内容。

## 独立复跑

工作目录：Benchmark\ClientBench

| 命令 | exit | 结果 |
|---|---:|---|
| python -m pytest tests -m "not integration" | 0 | 155 passed，2 个 WinError 145 临时目录清理警告 |
| python -m pytest tests -m integration | 0 | 3 passed，3 个 WinError 145 临时目录清理警告 |
| python -m pytest tests | 0 | 158 passed，4 个 WinError 145 临时目录清理警告 |

警告没有改变退出码，也没有造成测试失败；作为当前 Windows 临时目录环境限制保留。

## artifacts / 语义

最新 artifacts/audit-r2/20261004-022303-4yxz：

- summary.status_counts：329 pass / 5 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed。
- per_core_status 分离记录：sing-box 112/2/2，shadowcore 111/3/2，xray 100/0/16，runner 6/0/0（pass/fail/unsupported）。
- 5 个 fail 仍是明确真实观测：ShadowCore l0_neg_port、l0_neg_config、l3_halfclose，sing-box l3_halfclose×2；未重分类。
- xray UDP ASSOCIATE reply=7 保留为 unsupported_by_core。
- configs-redacted 中密码为 ***...，nodes 仅保存 password_sha256；审计范围内没有发现明文 fixture 密钥。
- PACKETTUNNEL_PERFORMANCE_UNVERIFIED、QUIC endpoint unavailable、real-subscription/real-Internet 未完成，继续保持限制。

## 决定

APPROVED_WITH_LIMITS。R2 harness 修复、状态分类、secret redaction 和重启后 PID 接力均通过。继续保留 5 个真实 fail、20 个 unsupported、Windows 清理警告和未完成的真实公网/PacketTunnel 对照。

下一包要求：停止改源，运行真实 pytest/selftest，更新 TEST_REPORT.md/LIMITATIONS.md，记录 pass/fail/unsupported/unavailable，最后一行精确为 (handover to codex now)。
