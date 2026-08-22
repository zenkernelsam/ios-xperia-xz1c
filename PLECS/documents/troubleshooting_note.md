# PLECS 疑难杂症速查备忘

> 记录日期：2026-08-13
> 场景：Apple 虚拟化框架 VM（VirtualMac2,1）跑 macOS + PLECS

---

## 核心规则（先记住这条）

**PLECS 出现莫名其妙的 bug，先怀疑 host 主机 / VM 层，而不是 PLECS 本身。**

---

## 典型症状

- 拖拽组件到 components 失灵
- 主界面连线 / 移动组件失灵
- Library Browser 拖拽失效
- **macOS 系统级拖拽也坏**（拖任何东西都弹回原位）
- 现象是"开始能操作，过一会儿失效"（延迟触发）

---

## 关键判断信号（出现这些 = VM GPU 层问题）

| 信号 | 正常 | 异常 |
|---|---|---|
| `WindowServer` CPU | < 5% | **持续 20-25%**（软件渲染兜底） |
| `system_profiler SPDisplaysDataType` | 有显卡/Metal 信息 | **完全空白** |
| 拖拽范围 | 只有 PLECS | **系统全局都坏** |

---

## 正确解法（按顺序）

1. **重启整个 host 主机**（不是 guest 内重启 macOS，guest 重启动不了 paravirt GPU 层）
2. 重启 host 后再启动 VM，先验证 `SPDisplaysDataType` 恢复、系统拖拽正常
3. 最后开 PLECS 连续操作 3-5 分钟确认稳定

---

## 不要做的事（都是错误层面找答案）

- ❌ 不要清环境变量（`USE_SWIFTSHADER` 等）——根因不在环境变量
- ❌ 不要给 PLECS 加 `QTWEBENGINE_CHROMIUM_FLAGS` / `--disable-gpu`——PLECS 本来不需要
- ❌ 不要重装 PLECS——文件是完好的（跟 `.orig` 对比只有 patch 字节 + 签名块差异）

---

## 一句话总结

> PLECS 文件没坏、patch 没问题、环境变量干净时，还出拖拽/渲染 bug，
> 就是 **VM 的 paravirt GPU 合成层** 挂了 —— 重启 host 主机，别折腾应用层。

---

## 背景（完整排查链路，供回顾）

2026-08-13 排查：先怀疑 MATLAB 全局 `USE_SWIFTSHADER` 污染 → 清理后仍未解决 →
怀疑 VM 里多个 Chromium 应用抢 GPU → 退出 MATLAB/ChatGPT 仍未解决 →
最终发现 `WindowServer` CPU 飙高 + `SPDisplaysDataType` 空白 + 系统级拖拽也坏 →
定位为 VM paravirt GPU 层问题 → 重启整个 host 主机后恢复。

关键教训：**时间巧合 ≠ 因果关系**。"装 MATLAB 之前好好的"误导了整个排查方向，
真实原因是 VM GPU 状态恰好在那段时间恶化了。
