# iOS 段无人值守结果

- 运行时间：2026-10-04 16:08:07
- 静态库：已就绪
- 链条结果：完成
- IPA：两个 IPA 都已产出

## 产物

- `WitchOnTheHolyNight_1.0.60.ipa`（1.1G）
- `WitchOnTheHolyNight_1.0.62.ipa`（1.1G）
- `WitchOnTheHolyNight_1.0.64.ipa`（1.1G）
- `WitchOnTheHolyNight_1.0.66.ipa`（1.1G）
- `WitchOnTheHolyNight_1.0.68.ipa`（1.1G）
- `WitchOnTheHolyNight_1.0.70.ipa`（1.1G）
- `WitchOnTheHolyNight_1.0.72.ipa`（1.1G）
- `WitchOnTheHolyNight_1.0.74.ipa`（1.1G）
- `WitchOnTheHolyNight-lite_1.0.61.ipa`（ 63M）
- `WitchOnTheHolyNight-lite_1.0.63.ipa`（ 63M）
- `WitchOnTheHolyNight-lite_1.0.65.ipa`（ 63M）
- `WitchOnTheHolyNight-lite_1.0.67.ipa`（ 63M）
- `WitchOnTheHolyNight-lite_1.0.69.ipa`（ 63M）
- `WitchOnTheHolyNight-lite_1.0.71.ipa`（ 63M）
- `WitchOnTheHolyNight-lite_1.0.73.ipa`（ 63M）
- `WitchOnTheHolyNight-lite_1.0.75.ipa`（ 63M）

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
  [32m✓[0m App 内找到引擎符号 engine_open_game_async（在 flutter_engine_bridge）

[1m签名（必须是未签名，交给 LiveContainer 处理）[0m
  [32m✓[0m 确认未签名

[1mInfo.plist 关键键[0m
  [32m✓[0m 包名与两个形态一致（覆盖安装不丢数据容器）（CFBundleIdentifier=com.local.witchontheholynight）
  [32m✓[0m Documents 对文件 App 可见（lite 包资源放置的前提）（UIFileSharingEnabled=true）
  [32m✓[0m 支持原地打开 Documents 文件（LSSupportsOpeningDocumentsInPlace=true）
  [32m✓[0m 禁用 iPad 多任务缩放（避免画面被改成非 16:9）（UIRequiresFullScreen=true）
  [32m✓[0m 版本号合法：1.0.75
  [32m✓[0m 仅横屏方向

[1m资源[0m
  [32m✓[0m lite 形态未夹带资源（符合预期）

[1m结果：13 通过，0 失败，0 警告[0m
可以导入 LiveContainer ✓
[16:08:07] 自查通过：WitchOnTheHolyNight-lite_1.0.75.ipa

===== 阶段 D：写报告 + git 备份 =====

```
