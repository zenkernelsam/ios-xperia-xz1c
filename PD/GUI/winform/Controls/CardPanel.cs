using System.Drawing.Drawing2D;
using System.Drawing.Text;
using Wujie14xBattery;

namespace winform.Controls;

/// <summary>
/// WMO 风格信息卡：圆角背景 + 1px 边框 + 内边距文本，仅用 System.Drawing 自绘。
/// </summary>
public sealed class CardPanel : Control
{
    public CardPanel()
    {
        SetStyle(
            ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer |
            ControlStyles.ResizeRedraw | ControlStyles.UserPaint | ControlStyles.SupportsTransparentBackColor,
            true);
        BackColor = AppTheme.Background;
        ForeColor = AppTheme.Text;
    }

    protected override void OnTextChanged(EventArgs e)
    {
        base.OnTextChanged(e);
        Invalidate();
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        Graphics graphics = e.Graphics;
        graphics.SmoothingMode = SmoothingMode.AntiAlias;
        graphics.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
        graphics.Clear(Parent?.BackColor ?? AppTheme.Background);

        Rectangle bodyRectangle = Rectangle.Inflate(ClientRectangle, -1, -1);
        int radius = Math.Max(6, (int)Math.Round(8F * DeviceDpi / 96F));
        using GraphicsPath bodyPath = CreateRoundedRectangle(bodyRectangle, radius);
        using SolidBrush bodyBrush = new(AppTheme.Card);
        graphics.FillPath(bodyBrush, bodyPath);
        using Pen borderPen = new(AppTheme.Border, DeviceDpi / 96F);
        graphics.DrawPath(borderPen, bodyPath);

        Rectangle textRectangle = Rectangle.Inflate(ClientRectangle, -14, -6);
        TextRenderer.DrawText(
            graphics,
            Text,
            Font,
            textRectangle,
            ForeColor,
            TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.WordBreak | TextFormatFlags.PreserveGraphicsClipping);
    }

    private static GraphicsPath CreateRoundedRectangle(Rectangle rectangle, int radius)
    {
        GraphicsPath path = new();
        path.AddArc(rectangle.Left, rectangle.Top, radius, radius, 180F, 180F);
        path.AddArc(rectangle.Right - radius, rectangle.Top, radius, radius, 270F, 180F);
        path.AddArc(rectangle.Right - radius, rectangle.Bottom - radius, radius, radius, 0F, 180F);
        path.AddArc(rectangle.Left, rectangle.Bottom - radius, radius, radius, 90F, 180F);
        path.CloseFigure();
        return path;
    }
}
