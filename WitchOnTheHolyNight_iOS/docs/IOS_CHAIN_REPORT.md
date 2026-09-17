# iOS 段无人值守结果

- 运行时间：2026-09-17 15:12:51
- 静态库：已就绪
- 链条结果：完成
- IPA：两个 IPA 都已产出

## 产物

- `WitchOnTheHolyNight_1.0.0.ipa`（1.1G）
- `WitchOnTheHolyNight-lite_1.0.1.ipa`（ 62M）

## 关键日志

- 引擎构建：`work/logs/engine_ios_release.log`
- 链条全程：`work/logs/chain_ios_pipeline.log`

## 尾部摘要（最后 30 行）

```
形态（按文件名判断）：lite（不含资源）

[1m结构[0m
  [32m✓[0m 存在 Payload/Runner.app
  [32m✓[0m 存在 Info.plist

[1m主程序与引擎[0m
  [32m✓[0m 存在主程序 Runner
  [32m✓[0m 架构为 arm64（真机可装）
  [31m✗[0m 主二进制里找不到引擎符号 —— FFI 会起不来（表现：App 能开但一直说引擎不可用）

[1m签名（必须是未签名，交给 LiveContainer 处理）[0m
  [32m✓[0m 确认未签名

[1mInfo.plist 关键键[0m
  [32m✓[0m 包名与两个形态一致（覆盖安装不丢数据容器）（CFBundleIdentifier=com.local.witchontheholynight）
  [32m✓[0m Documents 对文件 App 可见（lite 包资源放置的前提）（UIFileSharingEnabled=true）
  [32m✓[0m 支持原地打开 Documents 文件（LSSupportsOpeningDocumentsInPlace=true）
  [32m✓[0m 禁用 iPad 多任务缩放（避免画面被改成非 16:9）（UIRequiresFullScreen=true）
  [32m✓[0m 版本号合法：1.0.1
  [32m✓[0m 仅横屏方向

[1m资源[0m
  [32m✓[0m lite 形态未夹带资源（符合预期）

[1m结果：12 通过，1 失败，0 警告[0m
有必须修复的问题，先别导入 LiveContainer。
[15:12:51] 自查有问题：WitchOnTheHolyNight-lite_1.0.1.ipa（见日志；这属于最需要人看的情况）

===== 阶段 D：写报告 + git 备份 =====

```
