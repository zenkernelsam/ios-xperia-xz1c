# 第 3 轮审计（R047 DNS）

## 背景

R047 已复核候选 `be17f4ca4c7d29209a4683f32a20975ac4d53197`，指纹 `18e053d7e53f2c2e0c9e0626e74d59fd08187c158d22708c1773429d369ec0e2`。DNS 语义修改通过 135 个定向测试和完整套件，但格式门禁未通过。

## 修复项

- [中] **R047-F01：`cargo fmt --check` 失败。** 项目本地命令 `cargo fmt --manifest-path .\\core\\Cargo.toml -- --check` exit 1，唯一差异在 `core/src/dns_tunnel.rs` 的 `Some(list) if !list.is_empty()` match-arm 布局。运行项目本地 fmt，确认 `cargo fmt --manifest-path .\\core\\Cargo.toml -- --check` exit 0。

保留 DNS 语义修复：count-0/nil dispatch、mDNS flag scope、`dns-direct-system` 位闸门、type-0 system 过滤和空完成语义。R046 的 W4 性能问题仍未关闭，不要宣称 PacketTunnel 性能等价。

## 严格交付门禁

修复后停止修改业务源，记录真实命令和 exit code；运行：

```text
python coordination/handoff.py ready
python coordination/probe.py
```

交付前必须满足：

- `DEVIN_STATUS.md` 的 `status: READY_FOR_REVIEW`；
- `candidate_head` 是当前 main 祖先；
- `candidate_fingerprint` 与 probe 完全一致；
- probe 输出 `candidate_matches: true`；
- `feedback_seen: R047`；
- Devin CLI 回复最后一行精确为 `(handover to codex now)`。

仅有 prose 总结、`WORKING`/`REVISING`/`UNSET` 或旧 fingerprint 都不算交付。完成后不要继续改源，等待 Codex。

(handover to codex now)
