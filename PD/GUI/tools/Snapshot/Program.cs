using System.Drawing.Imaging;
using winform;
using winform.Controls;
using Wujie14xBattery;

internal static class SnapshotProgram
{
    // 画布尺寸与 Form1.ClientSize 的 96DPI 基准一致（700×916 Wise 对齐版），
    // 坐标也按 Form1.ConfigureControls 的 96DPI 基准摆放。
    private const int CanvasWidth = 700;
    private const int CanvasHeight = 916;

    [STAThread]
    private static int Main(string[] args)
    {
        if (args.Length != 1)
        {
            Console.Error.WriteLine("Usage: Snapshot <output-png>");
            return 1;
        }

        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);

        ProgressRing ring = new();
        SlimSlider slider = new();
        SlimSlider powerSlider = new();
        FoxButton button = new();
        FoxButton advanced = new();
        CardPanel usedCard = new();
        CardPanel availableCard = new();
        FoxButton strategyStandard = new();
        FoxButton strategyBalanced = new();
        FoxButton strategyStationary = new();
        FoxButton modeOffice = new();
        FoxButton modeGaming = new();
        FoxButton modeTurbo = new();

        // ---- 标题栏（与 Form1 相同：子控件挂在 titleBar 内部）----
        Panel titleBar = new() { BackColor = AppTheme.TitleBar, Width = CanvasWidth, Height = 64 };

        Label titleMark = new()
        {
            Text = "⚡",
            Font = new Font("Segoe UI Symbol", 16F, FontStyle.Bold),
            ForeColor = AppTheme.OkGreen,
            BackColor = AppTheme.TitleBar,
            TextAlign = ContentAlignment.MiddleCenter,
        };
        titleMark.SetBounds(12, 10, 28, 38);

        Label headline = new()
        {
            Text = "无界14X 电池助手",
            Font = new Font("Microsoft YaHei UI", 14F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.TitleBar,
        };
        headline.SetBounds(44, 8, 360, 32);

        Label deviceLine = new()
        {
            Text = "电池健康 · 输入功率 · EC 状态",
            Font = new Font("Microsoft YaHei UI", 8.5F),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.TitleBar,
        };
        deviceLine.SetBounds(46, 38, 360, 20);

        advanced.Text = "高级设置";
        advanced.Font = new Font("Microsoft YaHei UI", 9F, FontStyle.Bold);
        advanced.BackColor = AppTheme.TitleBar;
        advanced.SetBounds(474, 14, 104, 36);

        Label titleMinimize = new()
        {
            Text = "—",
            Font = new Font("Segoe UI", 18F),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.TitleBar,
            TextAlign = ContentAlignment.MiddleCenter,
        };
        titleMinimize.SetBounds(580, 0, 48, 64);

        Label titleClose = new()
        {
            Text = "×",
            Font = new Font("Segoe UI", 24F),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.TitleBar,
            TextAlign = ContentAlignment.MiddleCenter,
        };
        titleClose.SetBounds(628, 0, 48, 64);

        titleBar.Controls.AddRange(new Control[]
        {
            titleMark, headline, deviceLine, advanced, titleMinimize, titleClose,
        });

        // ---- 内容区（Wise 对齐版坐标，与 Form1 一一对应）----
        Panel chargeDivider = new() { BackColor = AppTheme.Separator };
        chargeDivider.SetBounds(48, 724, 604, 1);
        Label chargeSection = new()
        {
            Text = "充电守护",
            Font = new Font("Microsoft YaHei UI", 9F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        chargeSection.SetBounds(48, 728, 300, 18);
        Label strategyLabel = new()
        {
            Text = "充电策略",
            Font = new Font("Microsoft YaHei UI", 9.5F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        strategyLabel.SetBounds(48, 748, 88, 34);
        Label powerSection = new()
        {
            Text = "输入功率守护",
            Font = new Font("Microsoft YaHei UI", 9F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        powerSection.SetBounds(48, 786, 300, 18);
        Label modeLabel = new()
        {
            Text = "性能模式",
            Font = new Font("Microsoft YaHei UI", 9.5F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        modeLabel.SetBounds(48, 806, 88, 34);
        Label chargeLimitLabel = new()
        {
            Text = "充电上限 82%",
            Font = new Font("Microsoft YaHei UI", 9.5F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        chargeLimitLabel.SetBounds(100, 846, 245, 20);
        Label powerLimitLabel = new()
        {
            Text = "功率上限 45W",
            Font = new Font("Microsoft YaHei UI", 9.5F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        powerLimitLabel.SetBounds(360, 846, 245, 20);
        Label chargeHint = new()
        {
            Text = "两步触发 · 验证 gate",
            Font = new Font("Microsoft YaHei UI", 7.5F),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.Background,
        };
        chargeHint.SetBounds(100, 896, 245, 15);
        Label powerHint = new()
        {
            Text = "45W / 滞回 2W / 250ms",
            Font = new Font("Microsoft YaHei UI", 7.5F),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.Background,
        };
        powerHint.SetBounds(360, 896, 245, 15);
        Label statusLine = new()
        {
            Text = "ACPIDriver ✓ | WinRing0 ✓ · I2EC 可信",
            Font = new Font("Microsoft YaHei UI", 8F),
            ForeColor = AppTheme.OkGreen,
            BackColor = AppTheme.TitleBar,
            BorderStyle = BorderStyle.FixedSingle,
            TextAlign = ContentAlignment.MiddleLeft,
            Padding = new Padding(8, 0, 8, 0),
        };
        statusLine.SetBounds(48, 890, 604, 20);

        ring.SetValues(82, 0.0, 45, false);
        slider.Minimum = 20;
        slider.Maximum = 100;
        slider.Value = 82;
        powerSlider.Minimum = 15;
        powerSlider.Maximum = 65;
        powerSlider.Value = 45;
        button.Text = "启用 45W 输入守护";
        button.Font = new Font("Microsoft YaHei UI", 12F, FontStyle.Bold);
        button.ForeColor = AppTheme.Text;
        button.BackColor = AppTheme.Background;

        usedCard.Font = new Font("Microsoft YaHei UI", 11F, FontStyle.Bold);
        availableCard.Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold);
        usedCard.Text = "  电量 82% · 电压 14,707 mV · 温度 35.8°C · 健康度 65%";
        availableCard.Text = "  监控 250 ms · 守护待机 · 适配器 65W 级 · AC 在线";

        ConfigureChoice(strategyStandard, "标准", 138, 748, true);
        ConfigureChoice(strategyBalanced, "均衡", 306, 748, false);
        ConfigureChoice(strategyStationary, "保养慢充", 474, 748, false);
        ConfigureChoice(modeOffice, "办公 25W", 138, 806, false);
        ConfigureChoice(modeGaming, "游戏 45W", 306, 806, true);
        ConfigureChoice(modeTurbo, "极速 65W", 474, 806, false);

        ring.SetBounds(73, 70, 554, 554);
        usedCard.SetBounds(100, 632, 500, 52);
        availableCard.SetBounds(100, 688, 500, 30);
        strategyStandard.SetBounds(138, 748, 158, 34);
        strategyBalanced.SetBounds(306, 748, 158, 34);
        strategyStationary.SetBounds(474, 748, 158, 34);
        modeOffice.SetBounds(138, 806, 158, 34);
        modeGaming.SetBounds(306, 806, 158, 34);
        modeTurbo.SetBounds(474, 806, 158, 34);
        slider.SetBounds(100, 866, 245, 30);
        powerSlider.SetBounds(360, 866, 245, 30);
        button.Checked = true;
        button.SetBounds(138, 820, 424, 52);

        using Bitmap bitmap = new(CanvasWidth, CanvasHeight);
        using (Graphics graphics = Graphics.FromImage(bitmap))
        {
            graphics.Clear(AppTheme.Background);
        }

        // 标题栏先画（底板+子控件随后按各自位置渲染）。
        Render(titleBar, bitmap);
        foreach (Control titleChild in new Control[]
                 {
                     titleMark, headline, deviceLine, advanced, titleMinimize, titleClose,
                 })
        {
            RenderAt(titleChild, titleBar.Left + titleChild.Left, titleBar.Top + titleChild.Top, bitmap);
        }

        Render(ring, bitmap);
        Render(usedCard, bitmap);
        Render(availableCard, bitmap);
        Render(chargeDivider, bitmap);
        Render(chargeSection, bitmap);
        Render(strategyLabel, bitmap);
        Render(strategyStandard, bitmap);
        Render(strategyBalanced, bitmap);
        Render(strategyStationary, bitmap);
        Render(powerSection, bitmap);
        Render(modeLabel, bitmap);
        Render(modeOffice, bitmap);
        Render(modeGaming, bitmap);
        Render(modeTurbo, bitmap);
        Render(chargeLimitLabel, bitmap);
        Render(powerLimitLabel, bitmap);
        Render(slider, bitmap);
        Render(powerSlider, bitmap);
        Render(chargeHint, bitmap);
        Render(powerHint, bitmap);
        Render(button, bitmap);
        Render(statusLine, bitmap);
        bitmap.Save(args[0], ImageFormat.Png);
        return 0;
    }

    private static void ConfigureChoice(FoxButton button, string text, int x, int y, bool @checked)
    {
        button.Text = text;
        button.SetBounds(x, y, 158, 34);
        button.Font = new Font("Microsoft YaHei UI", 9.5F, FontStyle.Bold);
        button.Checked = @checked;
    }

    private static void Render(Control control, Bitmap bitmap) =>
        RenderAt(control, control.Left, control.Top, bitmap);

    private static void RenderAt(Control control, int left, int top, Bitmap bitmap)
    {
        using Bitmap controlBitmap = new(control.Width, control.Height);
        control.DrawToBitmap(controlBitmap, new Rectangle(0, 0, control.Width, control.Height));
        using Graphics graphics = Graphics.FromImage(bitmap);
        using Brush backgroundBrush = new SolidBrush(AppTheme.Background);
        graphics.FillRectangle(backgroundBrush, left, top, control.Width, control.Height);
        graphics.DrawImage(controlBitmap, new Point(left, top));
    }
}
