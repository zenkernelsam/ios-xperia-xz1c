# AI 万能字典 —— 无界14X 电池助手项目速查手册
# =============================================
# 生成: 2026-08-29 | 用途: 给接手此项目的 AI (及用户) 快速查证
# 内容: ① 迷路导航表(困惑时去哪找) ② Git 提交流程(防乱码)
# 原则: 混乱时先跑 check_now_v2.py 看现实, 再查本字典, 最后才动手改代码

---

# 第一部分: 迷路导航表 (按困惑场景分类)

## ① EC 寄存器语义/地址不确定时
| 资源 | 用途 |
|---|---|
| `src\mech-forza-control\docs\ec-register-map.md` | **寄存器权威表**（官方常量名+位定义，全项目最全） |
| `wujie14x_battery_tool.py` | 寄存器地址常量的现成 Python 参考（R_* 定义段），翻译成 C# enum 直接抄 |
| `GUI_PLAN.md` 附录 D1-D13 | 每个地址的**实测判决**（不是文档猜测，是实验结论） |
| `check_now_v2.py` | 一行跑出 RSOC/电流/电压/上限/gate 全套快照，混乱时先跑它看现实 |

## ② 双通道/I2EC/ACPIDriver 搞不清时
| 资源 | 用途 |
|---|---|
| `GUI_PLAN.md` 附录 D1/D2 | I2EC 并发污染真相 + ACPIDriver 假地址边界（0x7FF 精确分界） |
| `verify_gui_foundation.py` | **最佳代码参考**: RouterEC(按地址路由)、throttle()(250ms节流)、self_validate()(对拍自校验) |
| `charge_power_guard_win2.py` 的 I2EC 类 | I2EC 端口协议(0x681/682/683 三步)的**唯一可信实现**——曾自己重写类出 bug，抄这份原版 |

## ③ 充电上限(两步触发)逻辑混乱时
| 资源 | 用途 |
|---|---|
| `GUI_PLAN_TRAPS.md` §两步触发验证史 | 从"危险论"到"E2 实测成功"的完整结论链 |
| `force_charge_stop.py` | Step2(写 0x07C3=0x04 保持)的极简实现, 翻译成 C# 约 20 行 |
| `apply_charge_targets.py` | 两步+回读校验的完整流程(含 gate 检查) |
| `GUI_PLAN.md` 附录 D13 | 75%/82% 双验证的原始判决 |

## ④ 45W 守护逻辑/参数混乱时
| 资源 | 用途 |
|---|---|
| `charge_power_guard_win2.py` | **守护 v3.3 终版(45W)**, C# 守护线程就是翻译它 |
| **`charge_power_guard_40w.py`** | **⭐ 守护成熟范例(40W)**——最干净的单文件实现, 包含: 保守恢复线(避免STOP/RESUME高频振荡)、STOPPED态无条件维持电压(v3.1教训)、normal_mv残留检测(v3.2教训)、恢复条件只看当前系统功耗(v3.3教训)。新守护照这个改参数即可 |
| `GUI_PLAN_TRAPS.md` §守护 bug 修复链 | 三个历史 bug(v3.1振荡/v3.2卡死/v3.3不恢复), 改守护前必读 |
| `GUI_DEVELOPMENT_HANDOVER.md` §六 M1.3 | 守护功能接线的验收标准 |

## ⑤ "写 EC 前到底要注意什么"方法论混乱时
| 资源 | 用途 |
|---|---|
| `GUI_PLAN_TRAPS.md` 全文 | **最高优先级**: 三条致命陷阱 + 方法论最终版 |
| `GUI_PLAN.md` 附录 D10 | 五步闭环(READ→JUDGE→WRITE→WAIT→VERIFY) + 三个物理前提确认 |
| `verify_gui_foundation.py` | 五步闭环和自校验的可运行范例 |

## ⑥ UI 色卡/绘制细节不确定时
| 资源 | 用途 |
|---|---|
| `GUI_PLAN.md` 附录 B.2 | 16色57处代码命中 + 每个颜色所在 FoxUI 函数的对应关系 |
| `wise_assets\menu_analysis*.py` | 像素分析脚本(可复跑验证色值) |
| IDA MCP | 按 B.2 里的函数地址(sub_C7B600 等) py_val 反编译, 提取几何参数精确值 |

## ⑦ "这个方案到底排除了没"不确定时
| 资源 | 用途 |
|---|---|
| `GUI_PLAN.md` 附录 D12 | 充电上限10方案 + 功率限制8方案的穷尽清单(每个标 ✅/❌/🔬) |
| `FUTURE_RESEARCH.md` | 哪些"真没路了", 哪些"留给以后"(F1-F10) |

## ⑧ 需要更深层逆向资料时
| 资源 | 用途 |
|---|---|
| `src\ec_reverse\docs\` | EC 固件 8051 逆向全套(charging_judge、老化降额、FlexiCharge) |
| `src\mech-forza-control\docs\llm\ec-mode-switch.md` | 模式切换序列(PL override 门控细节) |
| `FINDINGS_LINUX.md` §九 | 三条杠杆的 Linux 实测(电压杠杆原理的原始证据) |

---

# 第二部分: Git 提交流程 (防乱码)

## 仓库结构
```
D:\Desktop\Patch\          ← git 仓库根(只有一个仓库!)
├── .git/
└── PD\                    ← 项目主目录(文档/脚本/winform 全在这)
    ├── GUI\winform\       ← ★ C# WinForms 项目
    ├── git_commit.py      ← ★ 防乱码提交脚本
    ├── fix_commit_msgs.py ← 乱码修复脚本(备用)
    └── GIT_GUIDE.md       ← 完整 Git 指引(详细版)
```

## 黄金规则(三条, 违反会乱码)
1. **永远用 `git_commit.py` 提交**, 不要直接敲 `git commit -m`(cmd 是 GBK, 会乱码)
2. commit message **推荐纯英文 ASCII**(中文虽不乱码但英文最保险)
3. **绝不 force push**。push 被拒就 `pull --rebase` 再 push

## 标准提交流程
```powershell
cd D:\Desktop\Patch\PD
python git_commit.py "feat: add ring gauge control with 45W guard thread" --push
```
脚本自动做: `git add -A` → `git commit -m "<消息>"`(Python 传参防乱码) → 可选 push

## 消息格式建议
```
feat: xxx      → 新功能
fix: xxx       → 修 bug
docs: xxx      → 文档
chore: xxx     → 杂项(路径修正/清理)
refactor: xxx  → 重构
```

## 脚本两个注意点
1. GIT 路径硬编码: `C:\Users\Cisco He\AppData\Local\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe`
   - GitHub Desktop 更新后此路径会失效 → 改用 VS2022 的 git(见下)或更新脚本
2. TOP 路径: `TOP = r"D:\Desktop\Patch"` 指向仓库根, 项目搬家就改这里

## 手动 git 兜底(不用脚本时)
```powershell
$git = "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\TeamFoundation\Team Explorer\Git\cmd\git.exe"
& $git status
& $git add -A
& $git commit -m "ASCII only message, NO Chinese"
& $git push origin main
```
**手动提交 message 必须纯 ASCII**, 否则 cmd 的 GBK 会乱码

## push 被拒(stale info / rejected)怎么办
```powershell
cd D:\Desktop\Patch
& $git pull --rebase origin main
& $git push origin main
```
**不要** `push -f`(共享仓库, 会抹掉别人的提交)

## 已经乱码了怎么办
```powershell
cd D:\Desktop\Patch\PD
python fix_commit_msgs.py   # 修一批历史消息
```
历史乱码不影响功能, 不修也行。重点是**新提交别再乱码**。

## GUI/winform 项目专属
1. `bin/`、`obj/` 已被 `.gitignore` 排除(`GUI\winform\.gitignore` 和 `GUI\.gitignore`)
2. `winform.csproj.user` 也被忽略
3. 每次提交前跑 `dotnet build` 确认能编译
4. GitHub Desktop 是给人看图看 diff 的; AI 用命令行 git_commit.py 提交;
   两者同一仓库互不冲突, 用户 Fetch 刷新就能看到 AI 的提交

## 提交前自检清单(30秒)
- [ ] `dotnet build` 通过?
- [ ] commit message 是英文/简短?
- [ ] 用的 git_commit.py 而非裸 git commit?
- [ ] push 被拒时没冲动 force push?

---

# 附: 项目当前状态快照 (2026-08-29)

| 项 | 状态 |
|---|---|
| 架构定稿 | 充电上限=两步触发(0x07B9+0x07C3=0x04) / 功率限制=守护电压杠杆(45W/2W滞回/250ms) |
| WinForms 项目 | `PD\GUI\winform\` (.NET 10, 构建通过, 自绘控件齐全) |
| 色卡 | 16色57处代码级确认(见 GUI_PLAN.md B.2) |
| 守护终版 | v3.3 (三个历史 bug 修复链已文档化) |
| 待办 | 审计报告 5 个 P0/P1 问题待新 Agent 修复(见对话上下文) |
| 长线 | FUTURE_RESEARCH.md F1-F10 |
