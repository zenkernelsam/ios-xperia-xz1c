# VirtualMacOniPad 1.2 试验方案（OpenGL/OpenCL 加速 vs MATLAB 补丁）

> 目标：验证 VM 的 OpenGL/OpenCL 加速能否让 MATLAB **无需补丁**正常工作。
> 原则：**全程保留当前可用的 MATLAB**，随时可回滚。
> 更新：2026-08-24（1.2 试验完成，结论见 §六）

---

## 🚀 下次 VM 新版快速重试入口（先看这个）

1. **看 changelog 找关键词**：`MSAA` / `VBO` / `shader` / `OpenGL` / `GL renderer`
   - 有 → 值得试（1.2 失败就是因为没修这些）
   - 只有游戏/视频类修复 → 大概率对 MATLAB 无用，跳过
2. **先跑 3 连测**（全部通过才继续）：
   ```matlab
   plot(1:10); drawnow;                 % 第 1 次
   plot(1:10, (1:10).^2); drawnow;      % 第 2 次（1.2 时这次就坏了）
   plot(rand(50)); drawnow;             % 第 3 次
   ```
   - 3 次都显示曲线 → OpenGL 可用，继续
   - 任何一次空白 → 立即停，结论同 1.2
3. **通过后切 OpenGL**：
   ```matlab
   set(groot,'defaultFigureRenderer','opengl');
   set(groot,'defaultFigureWindowStyle','normal');
   ```
   写入 `~/Documents/MATLAB/startup.m` 并重启验证
4. **回滚资产**在 `~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/backups/`（大二进制仅磁盘）
5. **记录结论**：追加到本文档 §六

---

## 六、试验最终结论（2026-08-24 完成）

### 试验结果汇总

| 试验 | 结果 | 结论 |
|---|---|---|
| A: 1.2 升级后带补丁 MATLAB | ✅ 正常启动 | 补丁与 1.2 兼容 |
| B: OpenGL 加速下 figure | ⚠️ **半成功** | 坐标轴/网格/刻度/标签正常，**曲线(line)不显示**；关闭 GraphicsSmoothing 后**仅第一次** plot 成功（极慢+卡顿），之后 GL 管线损坏全部空白 |
| C: 去 GPU 补丁对照 | 未执行（B 未通过，无需进行） | — |
| D: JIT 无补丁对照 | 未执行（B 未通过） | JIT 补丁继续保留 |

### 关键诊断发现

1. **离屏渲染正常**：`print` 导出 PNG 有完整内容（曲线在）→ 数据、渲染管线、坐标变换全对，只有"屏幕上屏"失败。
2. **OpenGLPVGCompat 源码分析**（1.2 核心兼容层）：
   - 它 hook Metal 的 `supportsFamily:` 谎报 Apple7，让 GLD 走"现代 agx2 路径"
   - 只处理了两个场景：清除 FSAA 采样设置（Ventura 序列化器拒绝）+ Rosetta 顶点缓冲内联
   - **未覆盖 MATLAB 复杂渲染管线**（VBO+着色器+MSAA resolve 组合）
3. **症状模式**：第一次画图勉强成功→之后 GL 上下文损坏→全部空白 = 兼容层的 MSAA/采样处理与 MATLAB 图形引擎深层不兼容。
4. **USE_SWIFTSHADER 排查**：曾误判"注入未清除"，实为诊断命令自污染（`grep USE_SWIFTSHADER=1` 的命令行字符串被 `ps eww` 捕获）。用 MATLAB 内 `getenv()` 验证才是可靠的。

### 最终决策

**回滚到稳定方案，维持全部补丁**：

| 项 | 状态 |
|---|---|
| `startup.m` | ✅ Painters + docked（OpenGL 路线在 VM 1.2 不可用） |
| `USE_SWIFTSHADER=1` | ✅ 恢复注入（v2 wrapper + 删除 NO_SWIFTSHADER 标记） |
| JIT 补丁 | ✅ 保留（1.2 未修 Hypervisor 层） |
| GPU 字符串补丁 | ✅ 保留（Live Editor/Preferences 需要） |
| 增强补丁（NOP×3 + SwiftShader 强制） | ✅ 保留 |

### 对未来 VM 版本的建议

- 关注 changelog 是否提到 **MSAA resolve / 着色器 / VBO 兼容性修复**，
  那才是 MATLAB 图形引擎需要的。
- 简单游戏（Chess/Preview）能用 ≠ MATLAB 能用：MATLAB 的 GL 管线复杂度高得多。
- 下次升级后，先跑单测：`plot(1:10)` 连续画 3 次都正常，再考虑切 OpenGL。

---

## 〇、备份资产清单（已完成 ✅）

所有备份位于 `~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/backups/`：

| 文件 | 说明 | 大小 |
|---|---|---|
| `CEF_UNPATCHED_original` | **原始未补丁 CEF**（JIT 检查还原为 bl） | 164MB |
| `CEF_PATCHED_working` | 当前已补丁可工作的 CEF | 164MB |
| `libmwcef_common_UNPATCHED_original` | 原始未补丁版 | 487KB |
| `libmwcef_common_PATCHED_working` | 已补丁工作版 | 487KB |
| `libmwmatlabwindowlib_UNPATCHED_original` | 原始未补丁版 | 1.6MB |
| `libmwmatlabwindowlib_PATCHED_working` | 已补丁工作版 | 1.6MB |
| `libmwwebwindow_extprocess_UNPATCHED_original` | 原始未补丁版 | 846KB |
| `libmwwebwindow_extprocess_PATCHED_working` | 已补丁工作版 | 846KB |
| `MATLAB_wrapper_launcher` | 启动器 wrapper（注入 USE_SWIFTSHADER） | 52KB |
| `MATLAB_original_binary` | 原 MATLAB 主程序二进制 | 142KB |
| `Info.plist.backup` | 含 LSEnvironment 的 Info.plist | 39KB |
| `startup.m.backup` | figure 渲染配置 | 1KB |
| `com.user.matlab-vm-fix.plist` | LaunchAgent 配置副本 | 1KB |
| `SHA256SUMS.txt` / `PATCHED_CURRENT.sha256` | 完整性指纹 | — |

**原始未补丁 CEF 已通过字节级验证**（0x1F53C0=`d7 fc ff 95`、0x688BF0=`cb ae ed 95`，
与历史补丁前记录完全一致）。

⚠️ **注意**：尚未做整个 MATLAB app 的完整备份（约 14GB）。若要做"核弹级"回滚保障，
执行：
```bash
pkill -f "/Applications/MATLAB_R2024a.app"
ditto /Applications/MATLAB_R2024a.app ~/MATLAB_R2024a_BACKUP.app
```
磁盘剩余 390GB，空间充足。

---

## 一、背景分析

### VM 1.2 更新了什么
- 引入 OpenGL/OpenCL 加速（通过修改版 `GLDRendererMetal`，运行时库注入）
- 菜单栏可按应用开关 OpenGL/OpenCL 加速

### 对 MATLAB 补丁问题的影响预判

| 问题 | 根因 | 1.2 是否可能修复 |
|---|---|---|
| ① TS_PROCESS_CRASHED | CEF 调用 `pthread_jit_write_protect_supported_np` 返回 0 → CHECK 崩溃 | ❌ 大概率无关（Hypervisor JIT 层，非图形层） |
| ② GPU 合成不完整（Live Editor/Preferences） | VM 虚拟 GPU 合成路径缺陷 | ⚠️ 可能改善，但 CEF 走 ANGLE-on-Metal，未必命中 OpenGL 注入路径 |
| ③ figure 空白（现用 Painters 兜底） | VM GPU OpenGL 不完整 + undocked bug | ✅ **最可能受益**——figure 的 OpenGL 渲染器是传统 OpenGL |

---

## 二、试验流程

### 试验 A：升级后先测现有带补丁 MATLAB（零风险）

1. Sileo 升级 Virtual Mac 到 1.2，启动 macOS 虚拟机
2. 启动 `/Applications/MATLAB_R2024a.app`
3. 判定：
   - ✅ 正常启动、桌面可用 → 进入试验 B
   - ❌ 新崩溃/异常 → 执行 §四 回滚手册 R1

### 试验 B：开启 OpenGL/OpenCL 加速，验证渲染改善

1. 在 VM 菜单栏找到 **OpenGL/OpenCL acceleration** 开关，为 MATLAB 开启
   （若默认全局开启则确认即可）
2. 重启 MATLAB 使注入生效
3. 检查 CEF GPU 进程参数变化：
   ```bash
   ps aux | grep -E "type=gpu-process" | grep -v grep | grep -oE "\-\-use-gl=[a-z]+|\-\-use-angle=[a-z-]+"
   ```
4. 功能判定（逐项打勾）：
   - [ ] Live Editor 打字实时显示
   - [ ] 右键菜单正常
   - [ ] Preferences 切换/滚动/不重叠
   - [ ] Ribbon 选项卡稳定
5. **figure GPU 加速试验**（最有价值）：
   ```matlab
   % 临时切回 OpenGL 渲染器测试
   f = figure; plot(rand(100)); drawnow;
   % 若显示正常 → 尝试改 startup.m: set(groot,'defaultFigureRenderer','opengl')
   ```

### 试验 C：去掉 GPU 补丁对照（仅当 B 通过）

目的：判断 GPU 补丁是否还需要。

```bash
# 1. 退出 MATLAB
pkill -f "/Applications/MATLAB_R2024a.app"

# 2. 备份当前已补丁版（保险）
B=~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/backups
cp /Applications/MATLAB_R2024a.app/bin/maca64/libmwcef_common.dylib "$B/libmwcef_common.PRE_EXP_C"
cp /Applications/MATLAB_R2024a.app/bin/maca64/libmwmatlabwindowlib.dylib "$B/libmwmatlabwindowlib.PRE_EXP_C"

# 3. 换上原始未补丁版
cp "$B/libmwcef_common_UNPATCHED_original" /Applications/MATLAB_R2024a.app/bin/maca64/libmwcef_common.dylib
cp "$B/libmwmatlabwindowlib_UNPATCHED_original" /Applications/MATLAB_R2024a.app/bin/maca64/libmwmatlabwindowlib.dylib
chmod 755 /Applications/MATLAB_R2024a.app/bin/maca64/libmw*.dylib

# 4. 重新签名这两个文件
codesign --force --sign - --timestamp=none /Applications/MATLAB_R2024a.app/bin/maca64/libmwcef_common.dylib
codesign --force --sign - --timestamp=none /Applications/MATLAB_R2024a.app/bin/maca64/libmwmatlabwindowlib.dylib

# 5. 启动 MATLAB，重复试验 B 第 3-4 步
```

**决策矩阵**：

| 对照结果 | 结论 | 行动 |
|---|---|---|
| 无补丁也全部正常 | 1.2 彻底修复 GPU 路径 | 移除 GPU 补丁（保留 JIT 补丁） |
| 无补丁异常，有补丁正常 | 补丁仍必要 | 恢复补丁版（见 §四 R2） |
| 有补丁反而异常 | 冲突 | 回滚（§四 R2） |

### 试验 D：JIT 无补丁对照（可选，需谨慎）

⚠️ 仅在完成 A-C 后进行。JIT 补丁保留无害，此试验纯为求知。

```bash
# 1. 退出 MATLAB
pkill -f "/Applications/MATLAB_R2024a.app"

# 2. 备份当前补丁版
B=~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/backups
CEF_DIR="/Applications/MATLAB_R2024a.app/bin/maca64/Frameworks/Chromium Embedded Framework.framework"
cp "$CEF_DIR/Chromium Embedded Framework" "$B/CEF_PATCHED.PRE_EXP_D"

# 3. 换上未补丁原始版
cp "$B/CEF_UNPATCHED_original" "$CEF_DIR/Chromium Embedded Framework"
chmod 755 "$CEF_DIR/Chromium Embedded Framework"
codesign --force --sign - --timestamp=none "$CEF_DIR"

# 4. 启动 MATLAB 观察是否 TS_PROCESS_CRASHED
open /Applications/MATLAB_R2024a.app
# 若崩溃 → 证实 1.2 未修 JIT 问题；执行恢复：
# cp "$B/CEF_PATCHED.PRE_EXP_D" "$CEF_DIR/Chromium Embedded Framework"
# codesign --force --sign - --timestamp=none "$CEF_DIR"
```

---

## 三、试验结果记录表

| 项目 | 结果 | 备注 |
|---|---|---|
| A: 1.2 升级后带补丁 MATLAB 启动 | ☐ | |
| B: Live Editor 打字/右键菜单 | ☐ | |
| B: Preferences 切换/滚动/重叠 | ☐ | |
| B: Ribbon 选项卡稳定性 | ☐ | |
| B: figure 用 opengl 渲染器显示 | ☐ | |
| B: GPU 进程 use-gl 参数变化 | ☐ | |
| C: 去 GPU 补丁对照 | ☐ | |
| D: JIT 无补丁对照（可选） | ☐ | |

---

## 四、回滚手册

### R0：轻量回滚——恢复单个文件（最常用）

```bash
B=~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/backups
pkill -f "/Applications/MATLAB_R2024a.app"

# 恢复任意一个文件（示例：libmwcef_common）
sudo cp "$B/libmwcef_common_PATCHED_working" /Applications/MATLAB_R2024a.app/bin/maca64/libmwcef_common.dylib
chmod 755 /Applications/MATLAB_R2024a.app/bin/maca64/libmwcef_common.dylib
codesign --force --sign - --timestamp=none /Applications/MATLAB_R2024a.app/bin/maca64/libmwcef_common.dylib
```

### R1：中量回滚——重跑补丁脚本（幂等，自动处理所有文件）

```bash
pkill -f "/Applications/MATLAB_R2024a.app"
bash ~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/matlab_vm_fix.sh
open /Applications/MATLAB_R2024a.app
```

### R2：恢复 GPU 补丁（撤销试验 C）

```bash
B=~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/backups
pkill -f "/Applications/MATLAB_R2024a.app"
cp "$B/libmwcef_common_PATCHED_working" /Applications/MATLAB_R2024a.app/bin/maca64/libmwcef_common.dylib
cp "$B/libmwmatlabwindowlib_PATCHED_working" /Applications/MATLAB_R2024a.app/bin/maca64/libmwmatlabwindowlib.dylib
chmod 755 /Applications/MATLAB_R2024a.app/bin/maca64/libmw*.dylib
codesign --force --sign - --timestamp=none /Applications/MATLAB_R2024a.app/bin/maca64/libmwcef_common.dylib
codesign --force --sign - --timestamp=none /Applications/MATLAB_R2024a.app/bin/maca64/libmwmatlabwindowlib.dylib
```

### R3：核弹级回滚——整 app 恢复（需先有完整备份）

```bash
pkill -9 -f "/Applications/MATLAB_R2024a.app"
rm -rf /Applications/MATLAB_R2024a.app
ditto ~/MATLAB_R2024a_BACKUP.app /Applications/MATLAB_R2024a.app
bash ~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/matlab_vm_fix.sh
open /Applications/MATLAB_R2024a.app
```

### 回滚后完整性校验

```bash
cd ~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/backups
shasum -a 256 -c PATCHED_CURRENT.sha256 --ignore-missing 2>/dev/null || \
shasum -a 256 /Applications/MATLAB_R2024a.app/bin/maca64/libmw*.dylib
```

---

## 五、预期与建议

1. **最可能的结局**：① JIT 崩溃仍需补丁；② GPU 渲染可能改善但未必
   （CEF 走 ANGLE-on-Metal）；③ **figure 最可能受益于 OpenGL 加速**。
2. **最有价值的试验点**：若 OpenGL 加速生效，把 startup.m 改回
   `set(groot,'defaultFigureRenderer','opengl')` 获得 GPU 加速绘图。
3. **不要急着删补丁**：跑完 B/C 对照用数据说话。
4. **JIT 补丁建议永久保留**：无害、幂等、且 1.2 changelog 未提 Hypervisor 改动。
