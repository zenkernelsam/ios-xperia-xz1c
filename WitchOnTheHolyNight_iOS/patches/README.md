# 引擎侧补丁

本目录存放**对引擎（KrKr2-Next）源码的本地修改**，以标准 `git diff` 补丁形式保存。

## 为什么用补丁文件，而不是直接改 `_ref/` 里的源码

`_ref/KrKr2-Next` 是**生成物**（由 `tools/fetch_engine.sh` 按钉死的提交拉取），
本身不入库。如果只在里面手改，会出现两个问题：

1. 重新拉取（换提交、清目录重来）时改动**无声消失**，而且很难发现；
2. 别人克隆本仓库后无法复现你的构建 —— 这在本工程里尤其致命，
   因为「能不能出中文」取决于引擎侧有没有那段注册字体的代码。

所以：**改动一律落在本目录的 `.patch` 里**，由 `tools/fetch_engine.sh` 幂等应用
（已应用的会跳过；上游变了导致打不上会直接报错，不会静默跳过）。

## 命名与写法约定

- 命名：`NNNN-简短描述.patch`（如 `0001-register-cjk-font.patch`），按序应用；
- 每个补丁只做一件事，文件头注释写清**为什么**（现象、证据、影响面）；
- 生成方式：在 `_ref/KrKr2-Next` 里改完后
  ```bash
  cd _ref/KrKr2-Next
  git diff > ../../patches/0001-xxx.patch
  git checkout .          # 恢复工作区，保持「补丁是唯一真相」
  ```
- 应用验证：
  ```bash
  ./tools/fetch_engine.sh     # 会自动应用，并打印「已应用/跳过」
  ```

## 计划中的补丁

| 编号 | 目的 | 状态 |
|---|---|---|
| 0001 | **注册 CJK 字体**：启动早期把 `font/DroidSansFallback.ttf` 注册进字体系统（等价 `System.addFont`），否则中文整屏方框（依据见 `docs/P0_PROBE_REPORT.md` §6.2） | 待写（等 macOS 端到端结果确认） |
| 0002 | 评估项：为 iOS 补 `engine_set_render_target_iosurface`（当前仅 macOS 实现），把帧通路从 CPU 回读换成零拷贝 | 待评估（依据是面板记录的降级原因） |
