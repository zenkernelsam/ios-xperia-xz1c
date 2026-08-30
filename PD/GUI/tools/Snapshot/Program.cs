using System.Drawing.Imaging;
using winform;
using winform.Controls;
using Wujie14xBattery;

internal static class SnapshotProgram
{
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

        // 画布尺寸与 Form1.ClientSize 一致，坐标也按 Form1 布局摆放。
        const int canvasWidth = 700;
        const int canvasHeight = 980;

        ProgressRing ring = new();
        SlimSlider slider = new();
        SlimSlider powerSlider = new();
        PillButton button = new();
        PillButton advanced = new();
        CardPanel usedCard = new();
        CardPanel availableCard = new();
        CardPanel statusCard = new();
        PillButton strategyStandard = new();
        PillButton strategyBalanced = new();
        PillButton strategyStationary = new();
        PillButton modeOffice = new();
        PillButton modeGaming = new();
        PillButton modeTurbo = new();

        Label headline = new()
        {
            Text = "无界14X 电池助手",
            Font = new Font("Microsoft YaHei UI", 14F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.TitleBar,
        };
        headline.SetBounds(44, 8, 360, 32);
        Label titleMark = new()
        {
            Text = "⚡",
            Font = new Font("Segoe UI Symbol", 16F, FontStyle.Bold),
            ForeColor = AppTheme.OkGreen,
            BackColor = AppTheme.TitleBar,
            TextAlign = ContentAlignment.MiddleCenter,
        };
        titleMark.SetBounds(12, 10, 28, 38);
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
        Label deviceLine = new()
        {
            Text = "电池健康 · 输入功率 · EC 状态",
            Font = new Font("Microsoft YaHei UI", 8.5F),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.TitleBar,
        };
        deviceLine.SetBounds(46, 38, 360, 20);
        Label ringCaption = new()
        {
            Text = "实时电池状态",
            Font = new Font("Microsoft YaHei UI", 9F, FontStyle.Bold),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.Background,
            TextAlign = ContentAlignment.MiddleCenter,
        };
        ringCaption.SetBounds(210, 66, 240, 18);
        Panel chargeDivider = new() { BackColor = AppTheme.Separator };
        chargeDivider.SetBounds(48, 578, 604, 1);
        Label chargeSection = new()
        {
            Text = "充电守护",
            Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        chargeSection.SetBounds(48, 584, 604, 22);
        Label strategyHint = new()
        {
            Text = "保养慢充：降低充电支路功率；按钮松开后才提交设置",
            Font = new Font("Microsoft YaHei UI", 8.5F),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.Background,
        };
        strategyHint.SetBounds(146, 647, 506, 22);
        Label strategyLabel = new()
        {
            Text = "充电策略",
            Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        strategyLabel.SetBounds(48, 613, 96, 28);
        Panel powerDivider = new() { BackColor = AppTheme.Separator };
        powerDivider.SetBounds(48, 678, 604, 1);
        Label powerSection = new()
        {
            Text = "输入功率守护",
            Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        powerSection.SetBounds(48, 684, 604, 22);
        Label modeHint = new()
        {
            Text = "性能模式仅在接通适配器时由固件消费",
            Font = new Font("Microsoft YaHei UI", 8.5F),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.Background,
        };
        modeHint.SetBounds(146, 747, 506, 22);
        Label modeLabel = new()
        {
            Text = "性能模式",
            Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        modeLabel.SetBounds(48, 713, 96, 28);
        Label chargeLimitLabel = new()
        {
            Text = "充电上限 82%",
            Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        chargeLimitLabel.SetBounds(48, 778, 245, 26);
        Label powerLimitLabel = new()
        {
            Text = "功率上限 45W",
            Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold),
            ForeColor = AppTheme.Text,
            BackColor = AppTheme.Background,
        };
        powerLimitLabel.SetBounds(330, 778, 245, 26);
        Label chargeHint = new()
        {
            Text = "两步触发 · 目标值写入后验证 gate",
            Font = new Font("Microsoft YaHei UI", 8F),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.Background,
        };
        chargeHint.SetBounds(48, 846, 245, 18);
        Label powerHint = new()
        {
            Text = "45W / 滞回 2W / 采样 250ms",
            Font = new Font("Microsoft YaHei UI", 8F),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.Background,
        };
        powerHint.SetBounds(330, 846, 245, 18);
        Label statusLine = new()
        {
            Text = "I2EC 可信 · 守护未启动",
            Font = new Font("Microsoft YaHei UI", 8.5F),
            ForeColor = AppTheme.SecondaryText,
            BackColor = AppTheme.TitleBar,
            BorderStyle = BorderStyle.FixedSingle,
            TextAlign = ContentAlignment.MiddleLeft,
            Padding = new Padding(10, 0, 10, 0),
        };
        statusLine.SetBounds(48, 920, 604, 40);

        ring.SetValues(72, 38.4, 45, true);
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
        advanced.Text = "高级设置";
        advanced.Font = new Font("Microsoft YaHei UI", 9F, FontStyle.Bold);
        advanced.BackColor = AppTheme.TitleBar;

        usedCard.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        availableCard.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        statusCard.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        usedCard.Text = "  电量：72%  ·  电压：15,645 mV\n  温度：28.5°C  ·  健康度：84%";
        availableCard.Text = "  充电功率：38.4 W  ·  电流：1,234 mA\n  设计容量：99,000 mAh  ·  循环：98 次";
        statusCard.Text = "  适配器：65W 级  ·  AC 在线  ·  告警：无";

        ConfigureChoice(strategyStandard, "标准", 146, 560, false);
        ConfigureChoice(strategyBalanced, "均衡", 312, 560, false);
        ConfigureChoice(strategyStationary, "保养慢充", 478, 560, true);
        ConfigureChoice(modeOffice, "办公 25W", 146, 608, false);
        ConfigureChoice(modeGaming, "游戏 45W", 312, 608, true);
        ConfigureChoice(modeTurbo, "极速 65W", 478, 608, false);

        ring.SetBounds(210, 84, 240, 240);
        advanced.SetBounds(474, 14, 104, 36);
        usedCard.SetBounds(48, 326, 604, 76);
        availableCard.SetBounds(48, 408, 604, 76);
        statusCard.SetBounds(48, 490, 604, 76);
        strategyStandard.SetBounds(146, 607, 158, 40);
        strategyBalanced.SetBounds(312, 607, 158, 40);
        strategyStationary.SetBounds(478, 607, 158, 40);
        modeOffice.SetBounds(146, 707, 158, 40);
        modeGaming.SetBounds(312, 707, 158, 40);
        modeTurbo.SetBounds(478, 707, 158, 40);
        slider.SetBounds(48, 806, 245, 38);
        powerSlider.SetBounds(330, 806, 245, 38);
        button.Checked = true;
        button.SetBounds(48, 866, 604, 48);

        using Bitmap bitmap = new(canvasWidth, canvasHeight);
        using (Graphics graphics = Graphics.FromImage(bitmap))
        {
            graphics.Clear(AppTheme.Background);
            using SolidBrush titleBrush = new(AppTheme.TitleBar);
            graphics.FillRectangle(titleBrush, 0, 0, canvasWidth, 64);
        }

        // The title bar background is painted directly so this detached
        // snapshot has the same full-width surface as the real Form1 parent.
        Render(titleMark, bitmap);
        Render(titleMinimize, bitmap);
        Render(titleClose, bitmap);
        Render(headline, bitmap);
        Render(deviceLine, bitmap);
        Render(ringCaption, bitmap);
        Render(advanced, bitmap);
        Render(ring, bitmap);
        Render(usedCard, bitmap);
        Render(availableCard, bitmap);
        Render(statusCard, bitmap);
        Render(chargeDivider, bitmap);
        Render(chargeSection, bitmap);
        Render(strategyStandard, bitmap);
        Render(strategyBalanced, bitmap);
        Render(strategyStationary, bitmap);
        Render(strategyLabel, bitmap);
        Render(strategyHint, bitmap);
        Render(powerDivider, bitmap);
        Render(powerSection, bitmap);
        Render(modeOffice, bitmap);
        Render(modeGaming, bitmap);
        Render(modeTurbo, bitmap);
        Render(modeLabel, bitmap);
        Render(modeHint, bitmap);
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

    private static void ConfigureChoice(PillButton button, string text, int x, int y, bool @checked)
    {
        button.Text = text;
        button.SetBounds(x, y, 158, 40);
        button.Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold);
        button.Checked = @checked;
    }

    private static void Render(Control control, Bitmap bitmap)
    {
        using Bitmap controlBitmap = new(control.Width, control.Height);
        control.DrawToBitmap(controlBitmap, new Rectangle(0, 0, control.Width, control.Height));
        using Graphics graphics = Graphics.FromImage(bitmap);
        using Brush backgroundBrush = new SolidBrush(AppTheme.Background);
        graphics.FillRectangle(backgroundBrush, control.Left, control.Top, control.Width, control.Height);
        graphics.DrawImage(controlBitmap, new Point(control.Left, control.Top));
    }
}
