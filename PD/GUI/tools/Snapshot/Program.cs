using System.Drawing.Imaging;
using winform;
using winform.Controls;
using Wujie14xBattery;

internal static class SnapshotProgram
{
    // 画布与 winform.LayoutGrid.CanvasSize 一致（700×966，96DPI 基准）。
    // LayoutGrid 通过 <Compile Include> 源码级共享（单一定义）；
    // 控件类型（ProgressRing 等）来自 winform.dll 引用。
    private static int CanvasWidth => winform.LayoutGrid.CanvasWidth;
    private static int CanvasHeight => winform.LayoutGrid.CanvasHeight;

    [STAThread]
    private static int Main(string[] args)
    {
        if (args.Length != 1)
        {
            Console.Error.WriteLine("Usage: Snapshot <output-png>");
            return 1;
        }

        // 布局网格守恒断言（重叠/越界立即退出）。
        string issues = winform.LayoutGrid.Validate();
        if (issues.Length > 0)
        {
            Console.Error.WriteLine($"LAYOUT GRID INVALID: {issues}");
            return 2;
        }
        Console.WriteLine("LAYOUT GRID OK");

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

        // ---- 标题栏 ----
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

        // ---- 内容区：LayoutGrid ----
        ring.SetValues(85, 0.0, 45, false);
        slider.Minimum = 20;
        slider.Maximum = 100;
        slider.Value = 85;
        powerSlider.Minimum = 15;
        powerSlider.Maximum = 65;
        powerSlider.Value = 40;
        button.Text = "启用 40W 输入守护";
        button.Font = new Font("Microsoft YaHei UI", 13F, FontStyle.Bold);
        button.ForeColor = AppTheme.Text;
        button.BackColor = AppTheme.Background;

        usedCard.Font = new Font("Microsoft YaHei UI", 12F, FontStyle.Bold);
        availableCard.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        usedCard.Text = "  电量 85% · 电压 14,707 mV · 温度 35.8°C · 健康度 65%";
        availableCard.Text = "  充电 0.0 W · 电流 0 mA · 适配器 65W 级 · AC 在线";

        ConfigureChoice(strategyStandard, "标准", winform.LayoutGrid.SegmentButtonX(0), winform.LayoutGrid.StrategyRowY, true);
        ConfigureChoice(strategyBalanced, "均衡", winform.LayoutGrid.SegmentButtonX(1), winform.LayoutGrid.StrategyRowY, false);
        ConfigureChoice(strategyStationary, "保养慢充", winform.LayoutGrid.SegmentButtonX(2), winform.LayoutGrid.StrategyRowY, false);
        ConfigureChoice(modeOffice, "办公 25W", winform.LayoutGrid.SegmentButtonX(0), winform.LayoutGrid.ModeRowY, false);
        ConfigureChoice(modeGaming, "游戏 45W", winform.LayoutGrid.SegmentButtonX(1), winform.LayoutGrid.ModeRowY, true);
        ConfigureChoice(modeTurbo, "极速 65W", winform.LayoutGrid.SegmentButtonX(2), winform.LayoutGrid.ModeRowY, false);

        Rectangle ringBounds = new(
            (CanvasWidth - winform.LayoutGrid.RingDiameter) / 2,
            winform.LayoutGrid.RingY,
            winform.LayoutGrid.RingDiameter,
            winform.LayoutGrid.RingDiameter);
        ring.SetBounds(ringBounds.X, ringBounds.Y, ringBounds.Width, ringBounds.Height);

        Rectangle infoBounds = new(
            winform.LayoutGrid.InfoCardX,
            winform.LayoutGrid.InfoCardY,
            winform.LayoutGrid.InfoCardWidth,
            winform.LayoutGrid.CardHeight);
        usedCard.SetBounds(infoBounds.X, infoBounds.Y, infoBounds.Width, infoBounds.Height);

        Rectangle subBounds = new(
            winform.LayoutGrid.InfoCardX,
            winform.LayoutGrid.SubCardY,
            winform.LayoutGrid.InfoCardWidth,
            winform.LayoutGrid.SubCardHeight);
        availableCard.SetBounds(subBounds.X, subBounds.Y, subBounds.Width, subBounds.Height);

        Rectangle chargeBounds = new(
            winform.LayoutGrid.LeftSliderX,
            winform.LayoutGrid.SliderY,
            winform.LayoutGrid.SliderColumnWidth,
            winform.LayoutGrid.SliderHeight);
        slider.SetBounds(chargeBounds.X, chargeBounds.Y, chargeBounds.Width, chargeBounds.Height);

        Rectangle powerBounds = new(
            winform.LayoutGrid.RightSliderX,
            winform.LayoutGrid.SliderY,
            winform.LayoutGrid.SliderColumnWidth,
            winform.LayoutGrid.SliderHeight);
        powerSlider.SetBounds(powerBounds.X, powerBounds.Y, powerBounds.Width, powerBounds.Height);

        button.Checked = true;
        Rectangle actionBounds = new(
            winform.LayoutGrid.ActionButtonX,
            winform.LayoutGrid.ActionY,
            winform.LayoutGrid.ActionButtonWidth,
            winform.LayoutGrid.ActionHeight);
        button.SetBounds(actionBounds.X, actionBounds.Y, actionBounds.Width, actionBounds.Height);

        using Bitmap bitmap = new(CanvasWidth, CanvasHeight);
        using (Graphics graphics = Graphics.FromImage(bitmap))
        {
            graphics.Clear(AppTheme.Background);
        }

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
        // 策略/模式行（左标题 + 三按钮）
        Label strategyTitle = new()
        {
            Text = "策略",
            Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        strategyTitle.SetBounds(winform.LayoutGrid.MarginX, winform.LayoutGrid.StrategyRowY + (winform.LayoutGrid.SegmentHeight - 20) / 2, winform.LayoutGrid.SectionTitleWidth, 20);
        Label modeTitle = new()
        {
            Text = "模式",
            Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        modeTitle.SetBounds(winform.LayoutGrid.MarginX, winform.LayoutGrid.ModeRowY + (winform.LayoutGrid.SegmentHeight - 20) / 2, winform.LayoutGrid.SectionTitleWidth, 20);
        Render(strategyTitle, bitmap);
        Render(strategyStandard, bitmap);
        Render(strategyBalanced, bitmap);
        Render(strategyStationary, bitmap);
        Render(modeTitle, bitmap);
        Render(modeOffice, bitmap);
        Render(modeGaming, bitmap);
        Render(modeTurbo, bitmap);

        // 滑条组（标签 + 轨道）
        Label chargeLimitLabel = new()
        {
            Text = "充电上限 85%",
            Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        chargeLimitLabel.SetBounds(winform.LayoutGrid.LeftSliderX, winform.LayoutGrid.SliderLabelY, winform.LayoutGrid.SliderColumnWidth, winform.LayoutGrid.SliderLabelHeight);
        Label powerLimitLabel = new()
        {
            Text = "功率上限 40W",
            Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        powerLimitLabel.SetBounds(winform.LayoutGrid.RightSliderX, winform.LayoutGrid.SliderLabelY, winform.LayoutGrid.SliderColumnWidth, winform.LayoutGrid.SliderLabelHeight);
        Render(chargeLimitLabel, bitmap);
        Render(powerLimitLabel, bitmap);
        Render(slider, bitmap);
        Render(powerSlider, bitmap);

        Render(button, bitmap);

        // 状态栏（贴底）
        Label statusLine = new()
        {
            Text = "ACPIDriver ✓ | WinRing0 ✓ · I2EC 可信",
            Font = new Font("Microsoft YaHei UI", 9F),
            ForeColor = AppTheme.OkGreen,
            BackColor = AppTheme.TitleBar,
            BorderStyle = BorderStyle.FixedSingle,
            TextAlign = ContentAlignment.MiddleLeft,
            Padding = new Padding(8, 0, 8, 0),
        };
        statusLine.SetBounds(winform.LayoutGrid.StatusX, winform.LayoutGrid.StatusY, winform.LayoutGrid.StatusWidth, winform.LayoutGrid.StatusHeight);
        Render(statusLine, bitmap);

        bitmap.Save(args[0], ImageFormat.Png);
        return 0;
    }

    private static void ConfigureChoice(FoxButton button, string text, int x, int y, bool @checked)
    {
        button.Text = text;
        button.SetBounds(x, y, 158, 40);
        button.Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold);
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
