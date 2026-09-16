# 无人值守流水线结果

- 运行时间：2026-09-17 00:57:49
- 引擎库：未产出
- 流水线结果：失败
- 失败阶段：阶段 A：构建反复失败（已重启 3 次）
- 冒烟结果：未执行

## 关键日志

- 依赖/引擎编译：`work/logs/build_macos_outer.log`、`work/logs/engine_macos_release.log`
- 流水线全过程：`work/logs/unattended_pipeline.log`
- 冒烟快照：`dist/smoke/macos_smoke.log`、截图 `dist/smoke/macos_smoke.png`

## 冒烟断言摘要（尾部 40 行）

```
[23:47:25] 无人值守流水线启动（PID=85219）

===== 阶段 A：引擎构建 =====
[23:47:25] 检测到已有构建在运行，转为等待它结束（不重复启动）
[23:56:50] 心跳：仍在构建（Installing 100/126）；最后一行：-- Loading CMake variables from /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight
[00:04:09] 无人值守流水线启动（PID=9525）

===== 阶段 A：引擎构建 =====
[00:04:09] 检测到已有构建在运行，转为等待它结束（不重复启动）
[00:11:10] 构建进程已不在且未见产物 —— 第 1/3 次重启构建（已编好的包不会重编）
[00:13:41] 心跳：仍在构建（Installing 103/126）；最后一行：Downloading https://gitlab.freedesktop.org/cairo/cairo/-/archive/1.18.4/cairo-1.
[00:23:42] 心跳：仍在构建（Installing 103/126）；最后一行：-- Configuring arm64-osx-rel
[00:33:44] 心跳：仍在构建（Installing 103/126）；最后一行：-- Building arm64-osx-rel
[00:43:46] 心跳：仍在构建（Installing 103/126）；最后一行：-- Building arm64-osx-rel
[00:53:48] 心跳：仍在构建（Installing 103/126）；最后一行：-- Building arm64-osx-rel
[00:54:48] 构建进程已不在且未见产物 —— 第 2/3 次重启构建（已编好的包不会重编）
[00:56:18] 构建进程已不在且未见产物 —— 第 3/3 次重启构建（已编好的包不会重编）
[00:57:48] 已重启 3 次仍无产物，停止 —— 需人工看日志：/Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/work/logs/engine_macos_release.log

===== 阶段 D：写报告 + git 备份 =====

```
