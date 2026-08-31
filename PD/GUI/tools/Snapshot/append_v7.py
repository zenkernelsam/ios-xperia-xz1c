# -*- coding: utf-8 -*-
"""DEVELOPMENT_LOG 追加 v7 小节。"""
import io

path = r"D:\Desktop\Patch\PD\GUI\winform\DEVELOPMENT_LOG.md"
with io.open(path, encoding="utf-8") as f:
    content = f.read()

marker = "按钮四角完整+下方有背景（裁切修复）、按钮白像素 395（大字号生效，阈值 150）、\n环 282/288 DFM 坐标、圆心白字、双面板 79/80%、分段/滑条/状态栏/标题大字（305 白像素）。\n\n### 发布\n`publish\\winform.exe` 已更新。未执行任何 EC 写入。"

v7 = marker + """

## 2026-08-31 · v7：IDA 实测字号体系 + 行距拉开 + footer（用户四连反馈）

> 用户：顶部字还小/区域折叠重叠/缺 footer/高级设置末行被裁。"加大力度一把过"。

### IDA 字号体系实测（主窗 DFM 全量 Font.Height 分布）
{-30: 主按钮×1, -25: 面板文字×6, -13: 次级×1, -12: 次级×1, -11: 小字×2, -9: 小字×3}
→ 据此定 LayoutGrid.FontPx：Title=26 / Body=25 / Segment=20 / Label=20 /
  Sub=15 / Small=16 / Action=30（全部直传 PixelFont，禁止再除 uiScale）。

### 三处修复
1. **字号**：上一轮 `/uiScale` 预除 + PixelFont 内 `*uiScale` 相互抵消 → 全部
   改为直接传 FontPx 常量（编译期确定，无换算链）。
2. **重叠**：画布 1120 → **1260**；控制区行距 66→70（行间距 =70-58=12 满足断言）；
   按钮前间隙 58；Snapshot 网格断言两次抓到重叠（EXIT=2），数学复算后定稿。
3. **footer**：状态栏不再贴底——StatusTop = H-34-40，底部留 40px 呼吸区。

### 高级设置
画布 760→**880**；末行 lowerInfo 高 34→60 且距底 60px 空白（用户实测被裁）。

### 机器验证（verify_v7.py 17/17 PASS @836×1260）
环 282/288@34%、DFM 中心 390、圆心白字、双面板 76/75%、分段无重叠、双滑条、
按钮四角+间隔带+30px 大字（395 白像素）、状态栏、footer 空白、标题大字（560 白像素）。

### Snapshot 工程修正
LayoutGrid 引用改为 winform.dll（此前 Compile Include 与 dll 双份定义产生
CS0436 类型冲突警告 75 条——单一来源原则）。

### 发布
`publish\\winform.exe` 已更新。未执行任何 EC 写入。"""

assert marker in content
content = content.replace(marker, v7, 1)
with io.open(path, "w", encoding="utf-8", newline="\n") as f:
    f.write(content)
print("v7 log appended")
