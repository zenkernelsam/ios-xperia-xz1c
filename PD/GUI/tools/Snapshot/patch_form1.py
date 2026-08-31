# -*- coding: utf-8 -*-
"""Form1.ConfigureControls 手工布局段 → LayoutGrid 行网格重构（安全版补丁）。

安全措施：
  1. 先读全文、定位标记，任何定位失败立即退出且不写文件；
  2. 先写到临时文件再 os.replace（原子替换，不会出现半截/空文件）；
  3. 补丁后立即验证新内容包含关键 token。
"""
import io
import os

path = r"D:\Desktop\Patch\PD\GUI\winform\Form1.cs"
with io.open(path, "r", encoding="utf-8") as f:
    src = f.read()

if len(src) < 50000:
    raise SystemExit(f"Form1.cs 太小({len(src)}B)，疑似损坏，拒绝打补丁")

START = "        // ===== Wise 对齐布局"
END = "        Controls.AddRange(new Control[]"

if START not in src:
    raise SystemExit("找不到起始标记（可能已打过补丁）")
if END not in src:
    raise SystemExit("找不到结束标记")

i0 = src.index(START)
i1 = src.index(END, i0)  # 从 i0 之后找，避免匹配文件前部

new_block = '''        // ===== v3.2 行网格重构（LayoutGrid.cs = 唯一布局真值表）=====
        // 历史教训：手工散点坐标三轮翻车（撑爆全屏/标题栏被盖/滑条越界出屏）。
        // 现在每行 y 由上一行 y + 行高 + 行距推导，LayoutGrid.Validate()
        // 在启动时断言无重叠/无越界，断言结果写入 debug.log。
        Place(progressRing,
            (LayoutGrid.CanvasWidth - LayoutGrid.RingDiameter) / 2,
            LayoutGrid.RingY,
            LayoutGrid.RingDiameter,
            LayoutGrid.RingDiameter);
        progressRing.Anchor = AnchorStyles.Top;

        Place(usedCard, LayoutGrid.InfoCardX, LayoutGrid.InfoCardY, LayoutGrid.InfoCardWidth, LayoutGrid.CardHeight);
        usedCard.Font = PixelFont("Microsoft YaHei UI", 12F, FontStyle.Bold);
        usedCard.Text = "  正在读取电池状态…";

        Place(availableCard, LayoutGrid.InfoCardX, LayoutGrid.SubCardY, LayoutGrid.InfoCardWidth, LayoutGrid.SubCardHeight);
        availableCard.Font = PixelFont("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        availableCard.Text = "  监控 250 ms · 守护待机";

        // 状态卡不再单独占行：e-marker/告警时覆盖显示在 availableCard。
        Place(statusCard, LayoutGrid.InfoCardX, LayoutGrid.SubCardY, LayoutGrid.InfoCardWidth, LayoutGrid.SubCardHeight);
        statusCard.Visible = false;

        // ---- 策略行：左标题 88px + 右侧三按钮（同行）----
        Place(chargeSectionLabel, LayoutGrid.MarginX, LayoutGrid.StrategyRowY + (LayoutGrid.SegmentHeight - 20) / 2, LayoutGrid.SectionTitleWidth, 20);
        chargeSectionLabel.ForeColor = AppTheme.Text;
        chargeSectionLabel.Font = PixelFont("Microsoft YaHei UI", 10F, FontStyle.Bold);
        chargeSectionLabel.Text = "策略";
        chargeDivider.Visible = false;
        ConfigureChoiceButton(strategyStandard, "标准", LayoutGrid.SegmentButtonX(0), LayoutGrid.StrategyRowY);
        ConfigureChoiceButton(strategyBalanced, "均衡", LayoutGrid.SegmentButtonX(1), LayoutGrid.StrategyRowY);
        ConfigureChoiceButton(strategyStationary, "保养慢充", LayoutGrid.SegmentButtonX(2), LayoutGrid.StrategyRowY);
        strategyStandard.Clicked += async (_, _) => await ApplyChargeStrategyAsync(0);
        strategyBalanced.Clicked += async (_, _) => await ApplyChargeStrategyAsync(1);
        strategyStationary.Clicked += async (_, _) => await ApplyChargeStrategyAsync(2);
        strategyHint.Visible = false;

        // ---- 模式行 ----
        Place(modeLabel, LayoutGrid.MarginX, LayoutGrid.ModeRowY + (LayoutGrid.SegmentHeight - 20) / 2, LayoutGrid.SectionTitleWidth, 20);
        modeLabel.ForeColor = AppTheme.Text;
        modeLabel.Font = PixelFont("Microsoft YaHei UI", 10F, FontStyle.Bold);
        modeLabel.Text = "模式";
        powerSectionLabel.Visible = false;
        powerDivider.Visible = false;
        ConfigureChoiceButton(modeOffice, "办公 25W", LayoutGrid.SegmentButtonX(0), LayoutGrid.ModeRowY);
        ConfigureChoiceButton(modeGaming, "游戏 45W", LayoutGrid.SegmentButtonX(1), LayoutGrid.ModeRowY);
        ConfigureChoiceButton(modeTurbo, "极速 65W", LayoutGrid.SegmentButtonX(2), LayoutGrid.ModeRowY);
        modeOffice.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Office);
        modeGaming.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Gaming);
        modeTurbo.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Turbo);
        modeHint.Visible = false;

        // ---- 滑条组：两列，标签在上滑条在下 ----
        Place(chargeLimitLabel, LayoutGrid.LeftSliderX, LayoutGrid.SliderLabelY, LayoutGrid.SliderColumnWidth, LayoutGrid.SliderLabelHeight);
        chargeLimitLabel.ForeColor = AppTheme.Text;
        chargeLimitLabel.Font = PixelFont("Microsoft YaHei UI", 10F, FontStyle.Bold);
        chargeLimitLabel.Text = "充电上限";
        Place(chargeLimitSlider, LayoutGrid.LeftSliderX, LayoutGrid.SliderY, LayoutGrid.SliderColumnWidth, LayoutGrid.SliderHeight);
        chargeLimitSlider.Minimum = 20;
        chargeLimitSlider.Maximum = 100;
        chargeLimitSlider.ValueChanged += (_, _) => chargeLimitLabel.Text = $"充电上限 {chargeLimitSlider.Value}%";
        chargeLimitSlider.ValueCommitted += async (_, _) => await ApplyChargeLimitAsync();

        Place(powerLimitLabel, LayoutGrid.RightSliderX, LayoutGrid.SliderLabelY, LayoutGrid.SliderColumnWidth, LayoutGrid.SliderLabelHeight);
        powerLimitLabel.ForeColor = AppTheme.Text;
        powerLimitLabel.Font = PixelFont("Microsoft YaHei UI", 10F, FontStyle.Bold);
        powerLimitLabel.Text = "功率上限";
        Place(powerLimitSlider, LayoutGrid.RightSliderX, LayoutGrid.SliderY, LayoutGrid.SliderColumnWidth, LayoutGrid.SliderHeight);
        powerLimitSlider.Minimum = 15;
        powerLimitSlider.Maximum = 65;
        powerLimitSlider.ValueChanged += (_, _) =>
        {
            powerLimitLabel.Text = $"功率上限 {powerLimitSlider.Value}W";
            UpdateActionButtonText();
        };
        powerLimitSlider.ValueCommitted += async (_, _) => await ApplyPowerLimitAsync();

        chargeLimitHint.Visible = false;
        powerLimitHint.Visible = false;

        // ---- 主按钮（61% 窗宽居中，Wise 同款重心）----
        Place(actionButton, LayoutGrid.ActionButtonX, LayoutGrid.ActionY, LayoutGrid.ActionButtonWidth, LayoutGrid.ActionHeight);
        actionButton.BackColor = AppTheme.Background;
        actionButton.ForeColor = AppTheme.Text;
        actionButton.Font = PixelFont("Microsoft YaHei UI", 13F, FontStyle.Bold);
        actionButton.Checked = true;
        actionButton.Text = "启用 45W 输入守护";
        actionButton.Clicked += async (_, _) =>
        {
            if (conflictTakeoverPending)
            {
                await ResolveConflictByTakeoverAsync();
                return;
            }

            await TogglePowerGuardAsync();
        };

        // ---- 状态栏（贴底）----
        Place(statusLine, LayoutGrid.StatusX, LayoutGrid.StatusY, LayoutGrid.StatusWidth, LayoutGrid.StatusHeight);
        statusLine.Font = PixelFont("Microsoft YaHei UI", 9F, FontStyle.Regular);
        statusLine.ForeColor = AppTheme.SecondaryText;
        statusLine.BackColor = AppTheme.TitleBar;
        statusLine.BorderStyle = BorderStyle.FixedSingle;
        statusLine.Padding = new Padding(S(8), 0, S(8), 0);
        statusLine.TextAlign = ContentAlignment.MiddleLeft;
        statusLine.Text = "正在检查 EC 通道…";

        // 布局网格守恒断言（重叠/越界在启动时即暴露，不再靠肉眼）。
        string layoutIssues = LayoutGrid.Validate();
        DebugLog.Info(layoutIssues.Length == 0
            ? "布局网格校验通过（无重叠/越界）"
            : $"布局网格校验失败: {layoutIssues}");

'''

src_new = src[:i0] + new_block + src[i1:]

# 验证补丁结果
for token in ("LayoutGrid.Validate()", "LayoutGrid.SegmentButtonX(0)", "LayoutGrid.ActionY"):
    assert token in src_new, f"补丁后缺少 token: {token}"

tmp = path + ".tmp"
with io.open(tmp, "w", encoding="utf-8", newline="\n") as f:
    f.write(src_new)
os.replace(tmp, path)

size = os.path.getsize(path)
print(f"patched OK, new size = {size} bytes")
assert size > 50000
