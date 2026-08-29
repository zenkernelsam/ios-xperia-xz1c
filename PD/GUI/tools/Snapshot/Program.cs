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
        const int canvasHeight = 830;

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

        ring.SetValues(72, 38.4, 45, true);
        slider.Minimum = 20;
        slider.Maximum = 100;
        slider.Value = 82;
        powerSlider.Minimum = 15;
        powerSlider.Maximum = 65;
        powerSlider.Value = 45;
        button.Text = "启用 45W 输入守护";
        advanced.Text = "高级设置";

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

        ring.SetBounds(210, 66, 240, 240);
        advanced.SetBounds(556, 20, 96, 38);
        usedCard.SetBounds(48, 308, 604, 80);
        availableCard.SetBounds(48, 392, 604, 80);
        statusCard.SetBounds(48, 476, 604, 80);
        slider.SetBounds(48, 688, 245, 42);
        powerSlider.SetBounds(330, 688, 245, 42);
        button.Checked = true;
        button.SetBounds(48, 740, 604, 48);

        using Bitmap bitmap = new(canvasWidth, canvasHeight);
        using (Graphics graphics = Graphics.FromImage(bitmap))
        {
            graphics.Clear(AppTheme.Background);
        }

        Render(advanced, bitmap);
        Render(ring, bitmap);
        Render(usedCard, bitmap);
        Render(availableCard, bitmap);
        Render(statusCard, bitmap);
        Render(strategyStandard, bitmap);
        Render(strategyBalanced, bitmap);
        Render(strategyStationary, bitmap);
        Render(modeOffice, bitmap);
        Render(modeGaming, bitmap);
        Render(modeTurbo, bitmap);
        Render(slider, bitmap);
        Render(powerSlider, bitmap);
        Render(button, bitmap);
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
