using System.Globalization;
using Wujie14xBattery;
using winform.Controls;

namespace winform;

/// <summary>
/// 高级设置对话框：CPU 功耗墙 PL override（实验）、TCC 温度目标、充电下限（FlexiCharge 条件功能）。
/// 全部为 EC 控制写入，失败信息会原样展示，不做静默忽略。
/// </summary>
internal sealed class AdvancedSettingsForm : Form
{
    private readonly EcBackend backend;
    private readonly Label plInfo = new();
    private readonly Label tccInfo = new();
    private readonly SlimSlider tccSlider = new();
    private readonly Label lowerInfo = new();
    private readonly float uiScale;

    public AdvancedSettingsForm(EcBackend backend, float uiScale = 1F)
    {
        this.backend = backend;
        this.uiScale = uiScale;
        Text = "高级设置";
        BackColor = AppTheme.Background;
        ForeColor = AppTheme.Text;
        // 与主窗同款布局体系：None + 像素字体 + 手工坐标，禁止框架二次缩放
        //（此前用默认 Font 缩放模式，200% 屏上标题/标签互相叠印，用户实测截图）。
        // 所有坐标/字号经 uiScale（主窗传入，保持观感一致）。
        AutoScaleMode = AutoScaleMode.None;
        Font = new Font("Microsoft YaHei UI", 9F);
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = false;
        MinimizeBox = false;
        StartPosition = FormStartPosition.CenterParent;
        // 字体整体上调 1.5 档（用户反馈"字体偏小"）：正文 10→12、小注 9→10.5、
        // 按钮 9.5→11、标题 14→16；对话框同步加高到 420。
        ClientSize = new Size(S(620), S(420));

        Label title = MakeLabel("高级设置（实验性功能）", 16F, FontStyle.Bold, AppTheme.Text, 24, 14, 340, 30);
        PillButton closeButton = MakeButton("关闭", 480, 14, 116, 34);
        closeButton.Clicked += (_, _) => Close();

        Label plTitle = MakeLabel("CPU 功耗墙 PL override（实验）", 12F, FontStyle.Bold, AppTheme.Text, 24, 62, 440, 26);
        plInfo = MakeLabel("读取中…", 11F, FontStyle.Regular, AppTheme.SecondaryText, 24, 92, 572, 24);
        PillButton plApply = MakeButton("应用 30/38/42", 24, 122, 150, 38);
        plApply.Clicked += async (_, _) => await ApplyPlAsync(30, 38, 42);
        PillButton plGate = MakeButton("启用门控", 184, 122, 124, 38);
        plGate.Clicked += async (_, _) => await EnablePlGateAsync();
        PillButton plBios = MakeButton("跟随 BIOS", 318, 122, 124, 38);
        plBios.Clicked += async (_, _) => await ApplyPlAsync(0, 0, 0);
        Label plNote = MakeLabel("门控：ApExist + Custom（0x0727.bit6）", 10.5F, FontStyle.Regular, AppTheme.SecondaryText, 452, 122, 148, 40);

        Label tccTitle = MakeLabel("TCC 温度目标", 12F, FontStyle.Bold, AppTheme.Text, 24, 174, 440, 26);
        tccSlider.SetBounds(S(24), S(204), S(380), S(42));
        tccSlider.Minimum = 60;
        tccSlider.Maximum = 100;
        tccSlider.Value = 95;
        tccInfo = MakeLabel("95°C", 11.5F, FontStyle.Bold, AppTheme.Text, 420, 208, 110, 26);
        tccSlider.ValueChanged += (_, _) => tccInfo.Text = $"{tccSlider.Value}°C";
        PillButton tccOn = MakeButton("启用", 24, 252, 124, 38);
        tccOn.Clicked += async (_, _) => await ApplyTccAsync(true);
        PillButton tccOff = MakeButton("关闭", 158, 252, 124, 38);
        tccOff.Clicked += async (_, _) => await ApplyTccAsync(false);
        Label tccNote = MakeLabel("目标 60-100°C，启用后写入 N|0x80；拦截裸 0x80", 10.5F, FontStyle.Regular, AppTheme.SecondaryText, 292, 252, 308, 40);

        Label lowerTitle = MakeLabel("充电下限（FlexiCharge 条件功能）", 12F, FontStyle.Bold, AppTheme.Text, 24, 304, 440, 26);
        lowerInfo = MakeLabel("检测中…", 11F, FontStyle.Regular, AppTheme.SecondaryText, 24, 334, 572, 30);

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

    private Label MakeLabel(string text, float size, FontStyle style, Color color, int x, int y, int w, int h)
    {
        Label label = new()
        {
            Text = text,
            // 像素字号：GraphicsUnit.Pixel + uiScale，不随系统 DPI/字体二次放大。
            Font = new Font("Microsoft YaHei UI", size * uiScale, style, GraphicsUnit.Pixel),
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
            Font = new Font("Microsoft YaHei UI", 11F * uiScale, FontStyle.Bold, GraphicsUnit.Pixel),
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
