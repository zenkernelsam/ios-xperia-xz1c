# -*- coding: utf-8 -*-
"""Form1 内容区 → LayoutGrid v5（DFM 坐标）安全补丁 v2。"""
import io
import os

path = r"D:\Desktop\Patch\PD\GUI\winform\Form1.cs"
with io.open(path, "r", encoding="utf-8") as f:
    src = f.read()

if len(src) < 50000:
    raise SystemExit(f"Form1.cs 太小({len(src)}B)，拒绝打补丁")

START = "        // ===== v3.2 行网格重构（LayoutGrid.cs = 唯一布局真值表）====="
END = "        // 布局网格守恒断言（重叠/越界在启动时即暴露，不再靠肉眼）。"
i0 = src.index(START)
i1 = src.index(END, i0)

new_block = '''        // ===== v5 DFM 对齐布局（LayoutGrid.cs，坐标源自 Wise TFrmMOMain DFM）=====
        // Wise 设计稿 836×1064@216DPI；环 288×288@34% 窗宽；面板 450×70 左对齐 165；
        // 字号基准 TextHeight=30@216DPI → 逻辑 px = 30 * uiScale（PixelFont 已乘）。
        int bodyFontPx = (int)Math.Round(20F / uiScale);   // 面板正文 20 物理px
        int subFontPx = (int)Math.Round(15F / uiScale);    // 次级文字 15 物理px
        int segFontPx = (int)Math.Round(17F / uiScale);    // 分段按钮 17 物理px
        int btnFontPx = (int)Math.Round(22F / uiScale);    // 主按钮 22 物理px（Wise -30）

        Place(progressRing, LayoutGrid.RingLeft, LayoutGrid.RingTop, LayoutGrid.RingDiameter, LayoutGrid.RingDiameter);
        progressRing.Anchor = AnchorStyles.Top;

        // 信息卡：WisePanel1/2 几何（450×70 @ x165），文本两行
        Place(usedCard, LayoutGrid.InfoCardX, LayoutGrid.Panel1Top, LayoutGrid.InfoCardWidth, LayoutGrid.PanelHeight);
        usedCard.Font = PixelFont("Microsoft YaHei UI", bodyFontPx, FontStyle.Bold);
        usedCard.Text = "  正在读取电池状态…";

        Place(availableCard, LayoutGrid.InfoCardX, LayoutGrid.Panel2Top, LayoutGrid.InfoCardWidth, LayoutGrid.PanelHeight);
        availableCard.Font = PixelFont("Microsoft YaHei UI", bodyFontPx, FontStyle.Bold);
        availableCard.Text = "  监控 250 ms · 守护待机";

        // 状态卡不再单独占行：e-marker/告警时覆盖显示在 availableCard。
        Place(statusCard, LayoutGrid.InfoCardX, LayoutGrid.Panel2Top, LayoutGrid.InfoCardWidth, LayoutGrid.PanelHeight);
        statusCard.Visible = false;

        // ---- optinfo 行位（Wise 165,732,540×45）：用于显示当前模式说明 ----
        Place(chargeSectionLabel, LayoutGrid.PanelLeft, LayoutGrid.OptInfoTop, LayoutGrid.OptInfoWidth, LayoutGrid.OptInfoHeight);
        chargeSectionLabel.ForeColor = AppTheme.SecondaryText;
        chargeSectionLabel.Font = PixelFont("Microsoft YaHei UI", subFontPx, FontStyle.Regular);
        chargeSectionLabel.Text = "  策略与模式修改立即写 EC；保养慢充降低充电支路功率";
        chargeDivider.Visible = false;
        chargeSectionLabel.TextAlign = ContentAlignment.MiddleLeft;

        // ---- 策略行（左标题 + 三按钮）----
        Place(strategyLabel, LayoutGrid.MarginX + 20, LayoutGrid.StrategyRowY + (LayoutGrid.SegmentHeight - 30) / 2, LayoutGrid.SectionTitleWidth, 30);
        strategyLabel.ForeColor = AppTheme.Text;
        strategyLabel.Font = PixelFont("Microsoft YaHei UI", subFontPx, FontStyle.Bold);
        strategyLabel.Text = "策略";
        ConfigureChoiceButton(strategyStandard, "标准", LayoutGrid.SegmentButtonX(0), LayoutGrid.StrategyRowY);
        ConfigureChoiceButton(strategyBalanced, "均衡", LayoutGrid.SegmentButtonX(1), LayoutGrid.StrategyRowY);
        ConfigureChoiceButton(strategyStationary, "保养慢充", LayoutGrid.SegmentButtonX(2), LayoutGrid.StrategyRowY);
        strategyStandard.Font = PixelFont("Microsoft YaHei UI", segFontPx, FontStyle.Bold);
        strategyBalanced.Font = PixelFont("Microsoft YaHei UI", segFontPx, FontStyle.Bold);
        strategyStationary.Font = PixelFont("Microsoft YaHei UI", segFontPx, FontStyle.Bold);
        strategyStandard.Clicked += async (_, _) => await ApplyChargeStrategyAsync(0);
        strategyBalanced.Clicked += async (_, _) => await ApplyChargeStrategyAsync(1);
        strategyStationary.Clicked += async (_, _) => await ApplyChargeStrategyAsync(2);
        strategyHint.Visible = false;

        // ---- 模式行 ----
        Place(modeLabel, LayoutGrid.MarginX + 20, LayoutGrid.ModeRowY + (LayoutGrid.SegmentHeight - 30) / 2, LayoutGrid.SectionTitleWidth, 30);
        modeLabel.ForeColor = AppTheme.Text;
        modeLabel.Font = PixelFont("Microsoft YaHei UI", subFontPx, FontStyle.Bold);
        modeLabel.Text = "模式";
        powerSectionLabel.Visible = false;
        powerDivider.Visible = false;
        ConfigureChoiceButton(modeOffice, "办公 25W", LayoutGrid.SegmentButtonX(0), LayoutGrid.ModeRowY);
        ConfigureChoiceButton(modeGaming, "游戏 45W", LayoutGrid.SegmentButtonX(1), LayoutGrid.ModeRowY);
        ConfigureChoiceButton(modeTurbo, "极速 65W", LayoutGrid.SegmentButtonX(2), LayoutGrid.ModeRowY);
        modeOffice.Font = PixelFont("Microsoft YaHei UI", segFontPx, FontStyle.Bold);
        modeGaming.Font = PixelFont("Microsoft YaHei UI", segFontPx, FontStyle.Bold);
        modeTurbo.Font = PixelFont("Microsoft YaHei UI", segFontPx, FontStyle.Bold);
        modeOffice.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Office);
        modeGaming.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Gaming);
        modeTurbo.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Turbo);
        modeHint.Visible = false;

        // ---- 滑条组：两列，标签在上滑条在下 ----
        Place(chargeLimitLabel, LayoutGrid.LeftSliderX, LayoutGrid.SliderLabelY, LayoutGrid.SliderColumnWidth, LayoutGrid.SliderLabelHeight);
        chargeLimitLabel.ForeColor = AppTheme.Text;
        chargeLimitLabel.Font = PixelFont("Microsoft YaHei UI", subFontPx, FontStyle.Bold);
        chargeLimitLabel.Text = "充电上限";
        Place(chargeLimitSlider, LayoutGrid.LeftSliderX, LayoutGrid.SliderY, LayoutGrid.SliderColumnWidth, LayoutGrid.SliderHeight);
        chargeLimitSlider.Minimum = 20;
        chargeLimitSlider.Maximum = 100;
        chargeLimitSlider.ValueChanged += (_, _) => chargeLimitLabel.Text = $"充电上限 {chargeLimitSlider.Value}%";
        chargeLimitSlider.ValueCommitted += async (_, _) => await ApplyChargeLimitAsync();

        Place(powerLimitLabel, LayoutGrid.RightSliderX, LayoutGrid.SliderLabelY, LayoutGrid.SliderColumnWidth, LayoutGrid.SliderLabelHeight);
        powerLimitLabel.ForeColor = AppTheme.Text;
        powerLimitLabel.Font = PixelFont("Microsoft YaHei UI", subFontPx, FontStyle.Bold);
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

        // ---- 主按钮（DFM BtnOpt 几何：165,988,369×88）----
        Place(actionButton, LayoutGrid.ActionLeft, LayoutGrid.ActionTopV5, LayoutGrid.ActionWidth, LayoutGrid.ActionHeight);
        actionButton.BackColor = AppTheme.Background;
        actionButton.ForeColor = AppTheme.Text;
        actionButton.Font = PixelFont("Microsoft YaHei UI", btnFontPx, FontStyle.Bold);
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
        Place(statusLine, LayoutGrid.StatusX, LayoutGrid.StatusTop, LayoutGrid.StatusWidth, LayoutGrid.StatusHeight);
        statusLine.Font = PixelFont("Microsoft YaHei UI", subFontPx, FontStyle.Regular);
        statusLine.ForeColor = AppTheme.SecondaryText;
        statusLine.BackColor = AppTheme.TitleBar;
        statusLine.BorderStyle = BorderStyle.FixedSingle;
        statusLine.Padding = new Padding(S(8), 0, S(8), 0);
        statusLine.TextAlign = ContentAlignment.MiddleLeft;
        statusLine.Text = "正在检查 EC 通道…";

'''

src_new = src[:i0] + new_block + src[i1:]
for token in ("LayoutGrid.ActionTopV5", "LayoutGrid.Panel1Top", "LayoutGrid.RingLeft"):
    assert token in src_new, f"缺少 token {token}"

tmp = path + ".tmp"
with io.open(tmp, "w", encoding="utf-8", newline="\n") as f:
    f.write(src_new)
os.replace(tmp, path)
print(f"patched OK, size={os.path.getsize(path)}")
