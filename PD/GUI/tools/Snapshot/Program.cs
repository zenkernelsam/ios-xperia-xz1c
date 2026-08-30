using System.Drawing.Imaging;
using winform;
using winform.Controls;
using Wujie14xBattery;

internal static class SnapshotProgram
{
    // 画布与 Form1 的 LayoutGrid.CanvasSize 一致（96DPI 基准）。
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

        // ---- 标题栏（子控件挂 titleBar 内部，坐标相对）----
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

        // ---- 内容区：与 Form1.LayoutGrid 同一网格 ----
        ring.SetValues(85, 0.0, 45, false);
        slider.Minimum = 20;
        slider.Maximum = 100;
        slider.Value = 85;
        powerSlider.Minimum = 15;
        powerSlider.Maximum = 65;
        powerSlider.Value = 40;
        button.Text = "启用 40W 输入守护";
        button.Font = new Font("Microsoft YaHei UI", 12F, FontStyle.Bold);
        button.ForeColor = AppTheme.Text;
        button.BackColor = AppTheme.Background;

        usedCard.Font = new Font("Microsoft YaHei UI", 11F, FontStyle.Bold);
        availableCard.Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold);
        usedCard.Text = "  电量 85% · 电压 14,707 mV · 温度 35.8°C · 健康度 65%";
        availableCard.Text = "  充电 0.0 W · 电流 0 mA · 适配器 65W 级 · AC 在线 · 循环 100 次";

        ConfigureChoice(strategyStandard, "标准", LayoutGrid.StrategyButtonX(0), LayoutGrid.RowY(LayoutGrid.Row.Strategy), true);
        ConfigureChoice(strategyBalanced, "均衡", LayoutGrid.StrategyButtonX(1), LayoutGrid.RowY(LayoutGrid.Row.Strategy), false);
        ConfigureChoice(strategyStationary, "保养慢充", LayoutGrid.StrategyButtonX(2), LayoutGrid.RowY(LayoutGrid.Row.Strategy), false);
        ConfigureChoice(modeOffice, "办公 25W", LayoutGrid.StrategyButtonX(0), LayoutGrid.RowY(LayoutGrid.Row.Mode), false);
        ConfigureChoice(modeGaming, "游戏 45W", LayoutGrid.StrategyButtonX(1), LayoutGrid.RowY(LayoutGrid.Row.Mode), true);
        ConfigureChoice(modeTurbo, "极速 65W", LayoutGrid.StrategyButtonX(2), LayoutGrid.RowY(LayoutGrid.Row.Mode), false);

        ring.SetBounds(LayoutGrid.RingBounds().X, LayoutGrid.RingBounds().Y, LayoutGrid.RingBounds().Width, LayoutGrid.RingBounds().Height);
        Rectangle infoBounds = LayoutGrid.InfoCardBounds();
        usedCard.SetBounds(infoBounds.X, infoBounds.Y, infoBounds.Width, infoBounds.Height);
        Rectangle subBounds = LayoutGrid.SubCardBounds();
        availableCard.SetBounds(subBounds.X, subBounds.Y, subBounds.Width, subBounds.Height);
        Rectangle chargeBounds = LayoutGrid.ChargeSliderBounds();
        slider.SetBounds(chargeBounds.X, chargeBounds.Y, chargeBounds.Width, chargeBounds.Height);
        Rectangle powerBounds = LayoutGrid.PowerSliderBounds();
        powerSlider.SetBounds(powerBounds.X, powerBounds.Y, powerBounds.Width, powerBounds.Height);
        button.Checked = true;
        Rectangle actionBounds = LayoutGrid.ActionButtonBounds();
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
        Render(button, bitmap);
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

/// <summary>
/// 主窗唯一布局真值表（Form1 与 Snapshot 共用，同文件两份拷贝须同步）。
/// 行网格：内容区按固定行序排布，每行一个语义（环/卡1/卡2/策略/模式/滑条/按钮）。
/// </summary>
internal static class LayoutGrid
{
    public const int CanvasWidth = 700;
    public const int CanvasHeight = 916;

    public const int MarginX = 48;      // 左右边距
    public const int ContentWidth = CanvasWidth - MarginX * 2;   // 604

    // 环：窗宽 79% 居中（Wise 实测占比）
    public const int RingDiameter = 554;
    public const int RingTop = 70;

    // 行定义（y 为行顶）
    public static Rectangle RingBounds() => new((CanvasWidth - RingDiameter) / 2, RingTop, RingDiameter, RingDiameter);

    public enum Row
    {
        InfoCard,   // 主信息卡
        SubCard,    // 次信息卡
        Strategy,   // 充电策略
        Mode,       // 性能模式
        Sliders,    // 双滑条（标签行在滑条上方）
        Action,     // 主按钮
        Status,     // 状态栏
    }

    public const int CardHeight = 52;
    public const int SubCardHeight = 36;
    public const int SegmentHeight = 40;
    public const int SliderHeight = 34;
    public const int ActionHeight = 56;
    public const int StatusHeight = 22;
    public const int RowGap = 10;       // 行间距

    public static int RowY(Row row) => row switch
    {
        Row.InfoCard => 632,
        Row.SubCard => 632 + CardHeight + 6,          // 690
        Row.Strategy => 690 + SubCardHeight + 12,      // 738
        Row.Mode => 738 + SegmentHeight + 8,           // 786
        Row.Sliders => 786 + SegmentHeight + 8,        // 834
        Row.Action => 834 + SliderHeight + 22 + 8,     // 898
        Row.Status => CanvasHeight - StatusHeight - 4, // 890
        _ => 0,
    };

    public static Rectangle InfoCardBounds() => new(MarginX + 4, RowY(Row.InfoCard), ContentWidth - 8, CardHeight);
    public static Rectangle SubCardBounds() => new(MarginX + 4, RowY(Row.SubCard), ContentWidth - 8, SubCardHeight);
    public static Rectangle ActionButtonBounds() => new(138, RowY(Row.Action), 424, ActionHeight);

    // 分段按钮：3 列均分内容宽
    public static int StrategyButtonX(int index)
    {
        int buttonWidth = 158;
        int gap = (ContentWidth - buttonWidth * 3) / 2;
        return MarginX + index * (buttonWidth + gap);
    }

    public static Rectangle ChargeSliderBounds() => new(MarginX, RowY(Row.Sliders) + 22, 245, SliderHeight);
    public static Rectangle PowerSliderBounds() => new(MarginX + 282, RowY(Row.Sliders) + 22, 245, SliderHeight);
}
