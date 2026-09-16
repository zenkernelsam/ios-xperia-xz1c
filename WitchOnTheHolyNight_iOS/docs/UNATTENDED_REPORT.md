# 无人值守流水线结果

- 运行时间：2026-09-17 01:13:48
- 引擎库：已产出
- 流水线结果：完成
- 冒烟结果：有里程碑未命中（属于最需要人看的情况，见日志）

## 关键日志

- 依赖/引擎编译：`work/logs/build_macos_outer.log`、`work/logs/engine_macos_release.log`
- 流水线全过程：`work/logs/unattended_pipeline.log`
- 冒烟快照：`dist/smoke/macos_smoke.log`、截图 `dist/smoke/macos_smoke.png`

## 冒烟断言摘要（尾部 40 行）

```
  [32m✓[0m 未出现「资源未找到」
  [32m✓[0m 未出现「引擎不可用」
  [32m✓[0m 未出现「启动失败」
  [31m✗[0m 启动状态超时（引擎卡在资源/脚本加载）
[1m==> 截图（用于人工判定中文是否出字）[0m
    已保存：/Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/dist/smoke/macos_smoke.png
    看它就能判定 P0 报告里唯一未实测的结论：中文是出字，还是整屏方框。
[1m==> 日志尾部（便于一眼定位卡在哪）[0m
01:12:24.835 INFO  [engine:startup] [core] [debug] Loading Plugin: /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/build/macos/Build/Products/Release/witchontheholynight.app/Contents/Resources/game/plugin/savestruct.dll Success
01:12:24.835 INFO  [engine:startup] [core] [info] [TVP Console]  (info) Loading win32ole.dll
01:12:24.836 INFO  [engine:startup] [core] [warning] ncbAutoRegister::LoadModule('win32ole.dll'): module not found in internal plugin map
01:12:24.836 INFO  [engine:startup] [core] [error] Loading Plugin: /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/build/macos/Build/Products/Release/witchontheholynight.app/Contents/Resources/game/plugin/win32ole.dll Failed
01:12:24.836 INFO  [engine:startup] [core] [info] [TVP Console]  (info) Loading windowex.dll
01:12:24.836 INFO  [engine:startup] [core] [debug] Loading Plugin: /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/build/macos/Build/Products/Release/witchontheholynight.app/Contents/Resources/game/plugin/windowex.dll Success
01:12:24.836 INFO  [engine:startup] [core] [info] [TVP Console]  (info) Loading wuvorbis.dll
01:12:24.836 INFO  [engine:startup] [core] [debug] Loading Plugin: /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/build/macos/Build/Products/Release/witchontheholynight.app/Contents/Resources/game/plugin/wuvorbis.dll Success
01:12:24.836 INFO  [engine:startup] [core] [info] [TVP Console]  (info) Loading é­æ³ä½¿ãã®å¤.tpm
01:12:24.837 INFO  [engine:startup] [core] [warning] ncbAutoRegister::LoadModule('é­æ³ä½¿ãã®å¤.dll'): module not found in internal plugin map
01:12:24.837 INFO  [engine:startup] [core] [error] Loading Plugin: /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/build/macos/Build/Products/Release/witchontheholynight.app/Contents/Resources/game/plugin/é­æ³ä½¿ãã®å¤.tpm Failed
01:12:24.837 INFO  [engine:startup] [core] [debug] StartApplication: TVPSystemInit...
01:12:24.837 INFO  [engine:startup] [core] [info] [TVP Console]  (info) Total physical memory : 10200547328
01:12:24.837 INFO  [engine:startup] [core] [info] [TVP Console]  (info) Specified option(s) (earlier item has more priority) : (none)
01:12:24.837 INFO  [engine:startup] [core] [info] AutoMountXP3: TVPProjectDir=file://./users/ciscohe/desktop/patch/witchontheholynight_ios/app/build/macos/build/products/release/witchontheholynight.app/contents/resources/game//
01:12:24.838 INFO  [engine:startup] [core] [info] AutoMountXP3: parentStoragePath=file://./users/ciscohe/desktop/patch/witchontheholynight_ios/app/build/macos/build/products/release/witchontheholynight.app/contents/resources/
01:12:24.838 INFO  [engine:startup] [core] [info] AutoMountXP3: projBaseName=game
01:12:24.838 INFO  [engine:startup] [core] [info] AutoMountXP3: nativeParent=/Users/ciscohe/desktop/patch/witchontheholynight_ios/app/build/macos/build/products/release/witchontheholynight.app/contents/resources/
01:12:24.838 INFO  [engine:startup] [core] [info] [TVP Console]  (info) No sibling XP3 archives found
01:12:24.838 INFO  [engine:startup] [core] [debug] StartApplication: TVPInitializeStartupScript...
01:12:24.839 INFO  [engine:startup] [core] [debug] Loading Plugin: layereximage.dll Success
01:12:24.839 INFO  [engine:startup] [core] [warning] ncbAutoRegister::LoadModule('kirikiroid2.dll'): module not found in internal plugin map
01:12:24.839 INFO  [engine:startup] [core] [error] Loading Plugin: kirikiroid2.dll Failed
01:12:48.835 ERROR [engine] 等待启动状态超时（30s）—— 引擎可能卡在资源加载，见上面的引擎日志
01:12:48.835 ERROR [engine] 启动未成功，已放弃创建渲染面。请对照上面的引擎日志定位（脚本报错 / 资源缺失 / 滤镜异常）

[31m冒烟失败：4 项未命中 ✗[0m
日志快照：/Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/dist/smoke/macos_smoke.log
截图：/Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/dist/smoke/macos_smoke.png
[01:13:48] 冒烟未全部通过 —— 这正是需要人判断的部分，保留证据

===== 阶段 D：写报告 + git 备份 =====

```
