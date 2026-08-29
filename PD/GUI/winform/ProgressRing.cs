using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Globalization;
using Wujie14xBattery;

namespace winform;

public sealed class ProgressRing : Control
{
    private byte? percentage;
    private double? watts;
    private double limitWatts = 45D;
    private bool charging;

    public void SetValues(byte? newPercentage, double? newWatts, double newLimitWatts, bool isCharging)
    {
        percentage = newPercentage;
        watts = newWatts;
        limitWatts = newLimitWatts;
        charging = isCharging;
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        Graphics graphics = e.Graphics;
        graphics.SmoothingMode = SmoothingMode.AntiAlias;
        graphics.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
        graphics.Clear(Parent?.BackColor ?? AppTheme.Background);

        // WMO 风格实心饼盘：整圆轨道 + 实心扇形前景（起始角 -90°）。
        int inset = 10;
        Rectangle pieRectangle = new(inset, inset, Width - inset * 2, Height - inset * 2);
        (Color progressColor, Color trackColor) = SelectColors();
        using SolidBrush trackBrush = new(trackColor);
        graphics.FillEllipse(trackBrush, pieRectangle);
        float sweep = percentage.HasValue ? percentage.Value * 3.6F : 0F;
        if (charging || sweep > 0F)
        {
            using SolidBrush progressBrush = new(progressColor);
            graphics.FillPie(progressBrush, pieRectangle, -90F, sweep);
        }

        string centerTop = percentage.HasValue ? $"{percentage.Value}%" : "—";
        string centerBottom = watts.HasValue ? $"{watts.Value.ToString("F1", CultureInfo.CurrentCulture)} W" : "等待数据";
        using Font largeFont = new("Microsoft YaHei UI", Height / 8F, FontStyle.Bold, GraphicsUnit.Pixel);
        using Font smallFont = new("Microsoft YaHei UI", Height / 22F, FontStyle.Bold, GraphicsUnit.Pixel);
        DrawCenteredText(graphics, centerTop, largeFont, AppTheme.RingText, Height / 2 - Height / 8);
        DrawCenteredText(graphics, centerBottom, smallFont, AppTheme.SecondaryText, Height / 2 + Height / 22);
    }

    private (Color Progress, Color Track) SelectColors()
    {
        if (!charging)
        {
            return (AppTheme.OkGreen, AppTheme.OkTrack);
        }

        if (watts.HasValue && watts.Value >= limitWatts)
        {
            return (AppTheme.BadRed, AppTheme.BadTrack);
        }

        if (watts.HasValue && watts.Value >= limitWatts - 5D)
        {
            return (AppTheme.WarnAmber, AppTheme.WarnTrack);
        }

        return (AppTheme.OkGreen, AppTheme.OkTrack);
    }

    private void DrawCenteredText(Graphics graphics, string text, Font font, Color color, int top)
    {
        SizeF size = graphics.MeasureString(text, font);
        using SolidBrush brush = new(color);
        graphics.DrawString(text, font, brush, (Width - size.Width) / 2F, top);
    }

    protected override CreateParams CreateParams
    {
        get
        {
            CreateParams createParams = base.CreateParams;
            createParams.ExStyle |= 0x00000020;
            return createParams;
        }
    }
}


