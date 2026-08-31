using System.Globalization;
using Wujie14xBattery;
using winform.Controls;

/// <summary>
/// 高级设置对话框（v2 = Wise TfrmSettings DFM 对齐版）。
///
/// DFM 权威数据（parse_settings_dfm.py，文件偏移 0xB08078）：
///   TfrmSettings 914×1109 @ 216DPI；CheckBox 高 45；Button 225×56；
///   ComboBox 高 52；TrackBar 449×49；正文字号 = 窗体 TextHeight 30px 级。
///
/// 我们收纳三个功能块（PL/TCC/下限），纵向紧凑为 940×700@216 口径；
/// 字号：标题 30、正文 22、按钮 22、小注 17（DFM px，乘 uiScale）。
/// 布局仍走行距推导 + S() 缩放，AutoScaleMode.None 禁止框架二次缩放。
/// </summary>
internal sealed class AdvancedSettingsForm : Form
{
    private readonly EcBackend backend;
    private readonly Label plInfo = new();
    private readonly Label tccInfo = new();
    private readonly SlimSlider tccSlider = new();
    private readonly Label lowerInfo = new();
    private readonly float uiScale;

    // ---- DFM 尺度行高（乘 uiScale 使用）----
    private const int RowTitleH = 40;      // 区块标题
    private const int RowInfoH = 34;       // 信息行
    private const int RowButtonH = 62;     // DFM 按钮 225×56 → 高 62
    private const int RowGap = 18;
    private const int SliderH = 56;        // DFM TrackBar 49 → 56

    public AdvancedSettingsForm(EcBackend backend, float uiScale = 1F)
    {
        this.backend = backend;
        this.uiScale = uiScale;
        Text = "高级设置";
        BackColor = AppTheme.Background;
        ForeColor = AppTheme.Text;
        AutoScaleMode = AutoScaleMode.None;
        Font = new Font("Microsoft YaHei UI", 9F);
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = false;
        MinimizeBox = false;
        StartPosition = FormStartPosition.CenterParent;
        // TfrmSettings 914×1109@216；我们三块功能 → 940×880（底部留 60px 空白，
        // 末行文字完整可见——用户实测此前 760 底部被裁）。
        ClientSize = new Size(S(940), S(880));

        int x = 36;
        int y = 20;

        Label title = MakeLabel("高级设置（实验性功能）", 30, FontStyle.Bold, AppTheme.Text, x, y, 500, 44);
        PillButton closeButton = MakeButton("关闭", 770, y, 134, 56);
        closeButton.Clicked += (_, _) => Close();
        y += RowTitleH + RowGap;

        Label plTitle = MakeLabel("CPU 功耗墙 PL override（实验）", 24, FontStyle.Bold, AppTheme.Text, x, y, 560, 34);
        y += RowTitleH;
        plInfo = MakeLabel("读取中…", 20, FontStyle.Regular, AppTheme.SecondaryText, x, y, 860, 32);
        y += RowInfoH + 8;
        PillButton plApply = MakeButton("应用 30/38/42", x, y, 210, RowButtonH);
        plApply.Clicked += async (_, _) => await ApplyPlAsync(30, 38, 42);
        PillButton plGate = MakeButton("启用门控", x + 226, y, 180, RowButtonH);
        plGate.Clicked += async (_, _) => await EnablePlGateAsync();
        PillButton plBios = MakeButton("跟随 BIOS", x + 422, y, 180, RowButtonH);
        plBios.Clicked += async (_, _) => await ApplyPlAsync(0, 0, 0);
        Label plNote = MakeLabel("门控：ApExist + Custom（0x0727.bit6）", 17, FontStyle.Regular, AppTheme.SecondaryText, x + 618, y, 270, 62);
        y += RowButtonH + RowGap + 8;

        Label tccTitle = MakeLabel("TCC 温度目标", 24, FontStyle.Bold, AppTheme.Text, x, y, 440, 34);
        y += RowTitleH;
        tccSlider.SetBounds(S(x), S(y), S(600), S(SliderH));
        tccSlider.Minimum = 60;
        tccSlider.Maximum = 100;
        tccSlider.Value = 95;
        tccInfo = MakeLabel("95°C", 22, FontStyle.Bold, AppTheme.Text, x + 620, y + 10, 120, 36);
        tccSlider.ValueChanged += (_, _) => tccInfo.Text = $"{tccSlider.Value}°C";
        y += SliderH + 10;
        PillButton tccOn = MakeButton("启用", x, y, 180, RowButtonH);
        tccOn.Clicked += async (_, _) => await ApplyTccAsync(true);
        PillButton tccOff = MakeButton("关闭", x + 196, y, 180, RowButtonH);
        tccOff.Clicked += async (_, _) => await ApplyTccAsync(false);
        Label tccNote = MakeLabel("目标 60-100°C，启用后写入 N|0x80；拦截裸 0x80", 17, FontStyle.Regular, AppTheme.SecondaryText, x + 392, y, 470, 62);
        y += RowButtonH + RowGap + 8;

        Label lowerTitle = MakeLabel("充电下限（FlexiCharge 条件功能）", 24, FontStyle.Bold, AppTheme.Text, x, y, 560, 34);
        y += RowTitleH;
        // 末行信息给足高度（两行小注空间），且距窗底 ≥60px 空白
        lowerInfo = MakeLabel("检测中…", 20, FontStyle.Regular, AppTheme.SecondaryText, x, y, 860, 60);

        Controls.AddRange(new Control[]
        {
            title,
            closeButton,
            plTitle,
            plInfo,
            plApply,
            plGate,
            plBios,
            plNote,
            tccTitle,
            tccSlider,
            tccInfo,
            tccOn,
            tccOff,
            tccNote,
            lowerTitle,
            lowerInfo,
        });

        Load += async (_, _) =>
        {
            try
            {
                await RefreshInfoAsync();
            }
            catch (Exception exception)
            {
                lowerInfo.ForeColor = AppTheme.BadRed;
                lowerInfo.Text = $"高级设置读取失败：{exception.Message}";
            }
        };
    }

    /// <summary>96DPI 基准 → 实际像素（与主窗 uiScale 一致）。</summary>
    private int S(float value) => (int)Math.Round(value * uiScale);

    private Label MakeLabel(string text, int sizePx, FontStyle style, Color color, int x, int y, int w, int h)
    {
        Label label = new()
        {
            Text = text,
            // DFM 像素字号：GraphicsUnit.Pixel + uiScale（同主窗 PixelFont 口径）。
            Font = new Font("Microsoft YaHei UI", sizePx * uiScale, style, GraphicsUnit.Pixel),
            ForeColor = color,
            BackColor = Color.Transparent,
        };
        label.SetBounds(S(x), S(y), S(w), S(h));
        return label;
    }

    private PillButton MakeButton(string text, int x, int y, int w, int h)
    {
        PillButton button = new()
        {
            Text = text,
            Font = new Font("Microsoft YaHei UI", 22F * uiScale, FontStyle.Bold, GraphicsUnit.Pixel),
        };
        button.SetBounds(S(x), S(y), S(w), S(h));
        return button;
    }

    private async Task ApplyPlAsync(int? pl1, int? pl2, int? pl4)
    {
        if (MessageBox.Show(
                this,
                "PL override 属于实验性 EC 控制，可能改变平台功耗与温度行为。\n\n继续吗？",
                "确认实验性功耗墙设置",
                MessageBoxButtons.YesNo,
                MessageBoxIcon.Warning,
                MessageBoxDefaultButton.Button2) != DialogResult.Yes)
        {
            return;
        }

        try
        {
            EcWriteResult result = await Task.Run(() => backend.SetPlOverride(pl1, pl2, pl4));
            plInfo.ForeColor = result.Success ? AppTheme.OkGreen : AppTheme.BadRed;
            plInfo.Text = result.Success ? $"已应用：{result.Message}" : $"失败：{result.Message}";
            await RefreshPlAsync();
        }
        catch (Exception exception)
        {
            plInfo.ForeColor = AppTheme.BadRed;
            plInfo.Text = $"失败：{exception.Message}";
        }
    }

    private async Task EnablePlGateAsync()
    {
        if (MessageBox.Show(
                this,
                "这会把 ApExist 和 Custom 门控交给本工具管理，可能与厂商控制中心冲突。\n\n继续吗？",
                "确认启用 PL 门控",
                MessageBoxButtons.YesNo,
                MessageBoxIcon.Warning,
                MessageBoxDefaultButton.Button2) != DialogResult.Yes)
        {
            return;
        }

        try
        {
            EcWriteResult result = await Task.Run(backend.EnablePlGate);
            plInfo.ForeColor = result.Success ? AppTheme.OkGreen : AppTheme.BadRed;
            plInfo.Text = result.Success ? $"门控已启用：{result.Message}" : $"启用失败：{result.Message}";
            await RefreshPlAsync();
        }
        catch (Exception exception)
        {
            plInfo.ForeColor = AppTheme.BadRed;
            plInfo.Text = $"启用失败：{exception.Message}";
        }
    }

    private async Task ApplyTccAsync(bool enable)
    {
        if (MessageBox.Show(
                this,
                enable
                    ? $"将启用 TCC 温度目标 {tccSlider.Value}°C。\n\n继续吗？"
                    : "将关闭 AP 侧 TCC 温度目标。\n\n继续吗？",
                "确认 TCC 设置",
                MessageBoxButtons.YesNo,
                MessageBoxIcon.Warning,
                MessageBoxDefaultButton.Button2) != DialogResult.Yes)
        {
            return;
        }

        try
        {
            EcWriteResult result = await Task.Run(() => backend.SetTcc((byte)tccSlider.Value, enable));
            tccInfo.ForeColor = result.Success ? AppTheme.OkGreen : AppTheme.BadRed;
            tccInfo.Text = result.Success
                ? $"{(enable ? "已启用" : "已禁用")}（{tccSlider.Value}°C）"
                : $"失败：{result.Message}";
        }
        catch (Exception exception)
        {
            tccInfo.ForeColor = AppTheme.BadRed;
            tccInfo.Text = $"失败：{exception.Message}";
        }
    }

    private async Task RefreshInfoAsync()
    {
        await RefreshPlAsync();

        byte? tcc = await Task.Run(backend.ReadTcc);
        if (tcc.HasValue)
        {
            bool enabled = (tcc.Value & 0x80) != 0;
            byte target = (byte)(tcc.Value & 0x7F);
            tccInfo.Text = $"当前：{(enabled ? "启用" : "关闭")}（{(enabled ? target.ToString() : "—")}°C）";
            if (enabled && target is >= 60 and <= 100)
            {
                tccSlider.Value = target;
            }
        }

        bool flexAvailable = await Task.Run(backend.IsFlexiChargeLowerLimitAvailable);
        byte? slot = await Task.Run(backend.ReadFlexiChargeSlot);
        lowerInfo.Text = flexAvailable
            ? $"已检测到 FlexiCharge 槽（0x0773=0x{slot!.Value:X2}），支持充电下限。"
            : $"未检测到 FlexiCharge 固件槽（0x0773={(slot.HasValue ? $"0x{slot.Value:X2}" : "读取失败")}），本机不支持充电下限。";
        lowerInfo.ForeColor = flexAvailable ? AppTheme.OkGreen : AppTheme.SecondaryText;
    }

    private async Task RefreshPlAsync()
    {
        (bool apExist, bool customGate) = await Task.Run(backend.ReadPlGate);
        byte? pl1 = await Task.Run(() => backend.ReadByte(EcBackend.PlOverrideBaseRegister));
        byte? pl2 = await Task.Run(() => backend.ReadByte((ushort)(EcBackend.PlOverrideBaseRegister + 1)));
        byte? pl4 = await Task.Run(() => backend.ReadByte((ushort)(EcBackend.PlOverrideBaseRegister + 2)));
        string current = $"门控 ApExist={(apExist ? "✓" : "×")} Custom={(customGate ? "✓" : "×")} · " +
            $"当前 PL1={pl1?.ToString(CultureInfo.InvariantCulture) ?? "—"}  PL2={pl2?.ToString(CultureInfo.InvariantCulture) ?? "—"}  PL4={pl4?.ToString(CultureInfo.InvariantCulture) ?? "—"}";
        if (!plInfo.Text.StartsWith("失败") && !plInfo.Text.StartsWith("已应用"))
        {
            plInfo.Text = current;
            plInfo.ForeColor = AppTheme.SecondaryText;
        }
    }
}
