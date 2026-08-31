using System.Drawing.Imaging;
using winform;
using winform.Controls;
using Wujie14xBattery;

internal static class SnapshotProgram
{
    // 画布与 winform.LayoutGrid 一致（836×1240 v7，96DPI 基准）。
    // LayoutGrid 经 <Compile Include> 源码共享（单一定义）。

    [STAThread]
    private static int Main(string[] args)
    {
        if (args.Length != 1)
        {
            Console.Error.WriteLine("Usage: Snapshot <output-png>");
            return 1;
        }

        string issues = winform.LayoutGrid.Validate();
        if (issues.Length > 0)
        {
            Console.Error.WriteLine($"LAYOUT GRID INVALID: {issues}");
            return 2;
        }
        Console.WriteLine("LAYOUT GRID OK");

        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);

        int W = winform.LayoutGrid.CanvasWidth;
        int H = winform.LayoutGrid.CanvasHeight;
        // 字号体系别名（LayoutGrid.FontPx 是静态类，用 using 别名替代）
        int FTitle = winform.LayoutGrid.FontPx.Title;
        int FSub = winform.LayoutGrid.FontPx.Sub;
        int FBody = winform.LayoutGrid.FontPx.Body;
        int FSeg = winform.LayoutGrid.FontPx.Segment;
        int FAction = winform.LayoutGrid.FontPx.Action;
        int FLabel = winform.LayoutGrid.FontPx.Label;
        int FSmall = winform.LayoutGrid.FontPx.Small;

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

        // ---- 标题栏（56px）----
        Panel titleBar = new() { BackColor = AppTheme.TitleBar, Width = W, Height = winform.LayoutGrid.TitleBarHeight };
        Label titleMark = new()
        {
            Text = "⚡",
            Font = new Font("Segoe UI Symbol", FTitle, FontStyle.Bold, GraphicsUnit.Pixel),
            ForeColor = AppTheme.OkGreen,
            BackColor = AppTheme.TitleBar,
            TextAlign = ContentAlignment.MiddleCenter,
        };
        titleMark.SetBounds(16, 8, 44, 48);
        Label headline = new()
        {
            Text = "无界14X 电池助手",
            Font = new Font("Microsoft YaHei UI", FTitle, FontStyle.Bold, GraphicsUnit.Pixel),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.TitleBar,
        };
        headline.SetBounds(68, 2, 480, 30);
        Label deviceLine = new()
        {
            Text = "电池健康 · 输入功率 · EC 状态",
            Font = new Font("Microsoft YaHei UI", FSub, FontStyle.Regular, GraphicsUnit.Pixel),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.TitleBar,
        };
        deviceLine.SetBounds(70, 34, 480, 22);
        advanced.Text = "高级设置";
        advanced.Font = new Font("Microsoft YaHei UI", FSub, FontStyle.Bold, GraphicsUnit.Pixel);
        advanced.BackColor = AppTheme.TitleBar;
        advanced.SetBounds(W - 340, 8, 210, 48);
        Label titleMinimize = new()
        {
            Text = "—",
            Font = new Font("Segoe UI", 34F, FontStyle.Regular, GraphicsUnit.Pixel),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.TitleBar,
            TextAlign = ContentAlignment.MiddleCenter,
        };
        titleMinimize.SetBounds(W - 230, 0, 100, winform.LayoutGrid.TitleBarHeight);
        Label titleClose = new()
        {
            Text = "×",
            Font = new Font("Segoe UI", 34F, FontStyle.Regular, GraphicsUnit.Pixel),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.TitleBar,
            TextAlign = ContentAlignment.MiddleCenter,
        };
        titleClose.SetBounds(W - 115, 0, 100, winform.LayoutGrid.TitleBarHeight);
        titleBar.Controls.AddRange(new Control[]
        {
            titleMark, headline, deviceLine, advanced, titleMinimize, titleClose,
        });

        // ---- 内容区 ----
        ring.SetValues(82, 36.9, 45, false);
        slider.Minimum = 20;
        slider.Maximum = 100;
        slider.Value = 85;
        powerSlider.Minimum = 15;
        powerSlider.Maximum = 65;
        powerSlider.Value = 40;
        button.Text = "启用 40W 输入守护";
        button.Font = new Font("Microsoft YaHei UI", FAction, FontStyle.Bold, GraphicsUnit.Pixel);
        button.ForeColor = AppTheme.Text;
        button.BackColor = AppTheme.Background;

        usedCard.Font = new Font("Microsoft YaHei UI", FBody, FontStyle.Bold, GraphicsUnit.Pixel);
        availableCard.Font = new Font("Microsoft YaHei UI", FBody, FontStyle.Bold, GraphicsUnit.Pixel);
        usedCard.Text = "  电量 82% · 电压 13,561 mV · 温度 34.8°C · 健康度 65%";
        availableCard.Text = "  充电 36.9 W · 电流 2,721 mA · 适配器 65W 级 · AC 在线";

        Rectangle R(int x, int y, int w, int h) => new(x, y, w, h);

        Rectangle ringB = R(winform.LayoutGrid.RingLeft, winform.LayoutGrid.RingTop, winform.LayoutGrid.RingDiameter, winform.LayoutGrid.RingDiameter);
        ring.SetBounds(ringB.X, ringB.Y, ringB.Width, ringB.Height);
        Rectangle infoB = R(winform.LayoutGrid.InfoCardX, winform.LayoutGrid.Panel1Top, winform.LayoutGrid.InfoCardWidth, winform.LayoutGrid.PanelHeight);
        usedCard.SetBounds(infoB.X, infoB.Y, infoB.Width, infoB.Height);
        Rectangle subB = R(winform.LayoutGrid.InfoCardX, winform.LayoutGrid.Panel2Top, winform.LayoutGrid.InfoCardWidth, winform.LayoutGrid.PanelHeight);
        availableCard.SetBounds(subB.X, subB.Y, subB.Width, subB.Height);

        ConfigureChoice(strategyStandard, "标准", winform.LayoutGrid.SegmentButtonX(0), winform.LayoutGrid.StrategyRowY, false);
        ConfigureChoice(strategyBalanced, "均衡", winform.LayoutGrid.SegmentButtonX(1), winform.LayoutGrid.StrategyRowY, false);
        ConfigureChoice(strategyStationary, "保养慢充", winform.LayoutGrid.SegmentButtonX(2), winform.LayoutGrid.StrategyRowY, true);
        ConfigureChoice(modeOffice, "办公 25W", winform.LayoutGrid.SegmentButtonX(0), winform.LayoutGrid.ModeRowY, true);
        ConfigureChoice(modeGaming, "游戏 45W", winform.LayoutGrid.SegmentButtonX(1), winform.LayoutGrid.ModeRowY, false);
        ConfigureChoice(modeTurbo, "极速 65W", winform.LayoutGrid.SegmentButtonX(2), winform.LayoutGrid.ModeRowY, false);

        Rectangle clB = R(winform.LayoutGrid.LeftSliderX, winform.LayoutGrid.SliderY, winform.LayoutGrid.SliderColumnWidth, winform.LayoutGrid.SliderHeight);
        slider.SetBounds(clB.X, clB.Y, clB.Width, clB.Height);
        Rectangle plB = R(winform.LayoutGrid.RightSliderX, winform.LayoutGrid.SliderY, winform.LayoutGrid.SliderColumnWidth, winform.LayoutGrid.SliderHeight);
        powerSlider.SetBounds(plB.X, plB.Y, plB.Width, plB.Height);

        button.Checked = true;
        Rectangle actionB = R(winform.LayoutGrid.ActionLeft, winform.LayoutGrid.ActionTop, winform.LayoutGrid.ActionWidth, winform.LayoutGrid.ActionHeight);
        button.SetBounds(actionB.X, actionB.Y, actionB.Width, actionB.Height);

        using Bitmap bitmap = new(W, H);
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

        // 行标题/标签/说明/状态
        Label optInfo = new()
        {
            Text = "  策略与模式修改立即写 EC；保养慢充降低充电支路功率",
            Font = new Font("Microsoft YaHei UI", FSub, FontStyle.Regular, GraphicsUnit.Pixel),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.Background,
        };
        optInfo.SetBounds(winform.LayoutGrid.PanelLeft, winform.LayoutGrid.OptInfoTop, winform.LayoutGrid.OptInfoWidth, winform.LayoutGrid.OptInfoHeight);
        Label strategyTitle = new()
        {
            Text = "策略",
            Font = new Font("Microsoft YaHei UI", FLabel, FontStyle.Bold, GraphicsUnit.Pixel),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        strategyTitle.SetBounds(winform.LayoutGrid.MarginX + 20, winform.LayoutGrid.StrategyRowY + 14, winform.LayoutGrid.SectionTitleWidth, 30);
        Label modeTitle = new()
        {
            Text = "模式",
            Font = new Font("Microsoft YaHei UI", FLabel, FontStyle.Bold, GraphicsUnit.Pixel),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        modeTitle.SetBounds(winform.LayoutGrid.MarginX + 20, winform.LayoutGrid.ModeRowY + 14, winform.LayoutGrid.SectionTitleWidth, 30);
        Label chargeLimitLabel = new()
        {
            Text = "充电上限 85%",
            Font = new Font("Microsoft YaHei UI", FLabel, FontStyle.Bold, GraphicsUnit.Pixel),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        chargeLimitLabel.SetBounds(winform.LayoutGrid.LeftSliderX, winform.LayoutGrid.SliderLabelY, winform.LayoutGrid.SliderColumnWidth, winform.LayoutGrid.SliderLabelHeight);
        Label powerLimitLabel = new()
        {
            Text = "功率上限 40W",
            Font = new Font("Microsoft YaHei UI", FLabel, FontStyle.Bold, GraphicsUnit.Pixel),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        powerLimitLabel.SetBounds(winform.LayoutGrid.RightSliderX, winform.LayoutGrid.SliderLabelY, winform.LayoutGrid.SliderColumnWidth, winform.LayoutGrid.SliderLabelHeight);
        Label statusLine = new()
        {
            Text = "ACPIDriver ✓ | WinRing0 ✓ · I2EC 可信 · GCUService 未检测",
            Font = new Font("Microsoft YaHei UI", FSmall, FontStyle.Regular, GraphicsUnit.Pixel),
            ForeColor = AppTheme.OkGreen,
            BackColor = AppTheme.TitleBar,
            BorderStyle = BorderStyle.FixedSingle,
            TextAlign = ContentAlignment.MiddleLeft,
            Padding = new Padding(8, 0, 8, 0),
        };
        statusLine.SetBounds(winform.LayoutGrid.StatusX, winform.LayoutGrid.StatusTop, winform.LayoutGrid.StatusWidth, winform.LayoutGrid.StatusHeight);

        Render(ring, bitmap);
        Render(usedCard, bitmap);
        Render(availableCard, bitmap);
        Render(optInfo, bitmap);
        Render(strategyTitle, bitmap);
        Render(strategyStandard, bitmap);
        Render(strategyBalanced, bitmap);
        Render(strategyStationary, bitmap);
        Render(modeTitle, bitmap);
        Render(modeOffice, bitmap);
        Render(modeGaming, bitmap);
        Render(modeTurbo, bitmap);
        Render(chargeLimitLabel, bitmap);
        Render(powerLimitLabel, bitmap);
        Render(slider, bitmap);
        Render(powerSlider, bitmap);
        Render(button, bitmap);
        Render(statusLine, bitmap);
        bitmap.Save(args[0], ImageFormat.Png);
        return 0;
    }

    private static void ConfigureChoice(FoxButton button, string text, int x, int y, bool @checked)
    {
        button.Text = text;
        button.SetBounds(x, y, winform.LayoutGrid.SegmentButtonWidth, winform.LayoutGrid.SegmentHeight);
        button.Font = new Font("Microsoft YaHei UI", winform.LayoutGrid.FontPx.Segment, FontStyle.Bold, GraphicsUnit.Pixel);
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
