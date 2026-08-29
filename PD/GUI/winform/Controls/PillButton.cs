using System.Drawing.Drawing2D;
using System.Drawing.Text;
using Wujie14xBattery;

namespace winform.Controls;

public sealed class PillButton : Control
{
    private bool isHovered;
    private bool isPressed;
    private bool leftPressed;
    private bool isChecked;
    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public Color DisabledFill { get; set; } = AppTheme.DisabledButton;
    public event EventHandler? Clicked;

    /// <summary>选中态：点亮三层渐变；未选中：暗卡片样式（用于分段选择按钮）。</summary>
    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public bool Checked
    {
        get => isChecked;
        set
        {
            if (isChecked != value)
            {
                isChecked = value;
                Invalidate();
            }
        }
    }

    public PillButton()
    {
        SetStyle(
            ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer |
            ControlStyles.ResizeRedraw | ControlStyles.UserPaint | ControlStyles.SupportsTransparentBackColor,
            true);
        BackColor = AppTheme.Background;
        Cursor = Cursors.Hand;
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        Graphics graphics = e.Graphics;
        graphics.SmoothingMode = SmoothingMode.AntiAlias;
        graphics.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
        graphics.Clear(Parent?.BackColor ?? AppTheme.Background);

        Rectangle bodyRectangle = Rectangle.Inflate(ClientRectangle, -1, -1);
        int radius = Math.Max(1, bodyRectangle.Height / 2);
        radius = Math.Min(radius, Math.Min(bodyRectangle.Width, bodyRectangle.Height) / 2);
        using GraphicsPath bodyPath = CreateRoundedRectangle(bodyRectangle, radius);

        Color textColor;
        if (!Enabled)
        {
            textColor = AppTheme.SecondaryText;
            using SolidBrush disabledBrush = new(DisabledFill);
            graphics.FillPath(disabledBrush, bodyPath);
            using Pen disabledBorder = new(AppTheme.Border, DeviceDpi / 96F);
            graphics.DrawPath(disabledBorder, bodyPath);
        }
        else if (!isChecked)
        {
            textColor = AppTheme.SecondaryText;
            using SolidBrush cardBrush = new(AppTheme.Card);
            graphics.FillPath(cardBrush, bodyPath);
            using Pen cardBorder = new(AppTheme.Border, DeviceDpi / 96F);
            graphics.DrawPath(cardBorder, bodyPath);
        }
        else
        {
            textColor = AppTheme.RingText;
            Color top = isPressed
                ? ControlPaint.Dark(AppTheme.AccentButtonHighlight, 0.08F)
                : isHovered
                    ? ControlPaint.Light(AppTheme.AccentButtonHighlight, 0.12F)
                    : AppTheme.AccentButtonHighlight;
            Color mid = isPressed
                ? ControlPaint.Dark(AppTheme.AccentButton, 0.08F)
                : isHovered
                    ? ControlPaint.Light(AppTheme.AccentButton, 0.12F)
                    : AppTheme.AccentButton;
            Color bottom = isPressed
                ? ControlPaint.Dark(AppTheme.AccentButtonShadow, 0.08F)
                : isHovered
                    ? ControlPaint.Light(AppTheme.AccentButtonShadow, 0.12F)
                    : AppTheme.AccentButtonShadow;

            // WMO B.2: 三层纵向渐变 #FEE3B1 → #F8A005 → #DC8300
            using LinearGradientBrush bodyBrush = new(bodyRectangle, top, bottom, LinearGradientMode.Vertical);
            ColorBlend blend = new()
            {
                Colors = new[] { top, mid, bottom },
                Positions = new[] { 0F, 0.5F, 1F },
            };
            bodyBrush.InterpolationColors = blend;
            graphics.FillPath(bodyBrush, bodyPath);
            using Pen borderPen = new(AppTheme.AccentButtonBorder, DeviceDpi / 96F);
            graphics.DrawPath(borderPen, bodyPath);
        }

        TextRenderer.DrawText(
            graphics,
            Text,
            Font,
            ClientRectangle,
            textColor,
            TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis |
            TextFormatFlags.NoPrefix | TextFormatFlags.PreserveGraphicsClipping);
    }

    private static GraphicsPath CreateRoundedRectangle(Rectangle rectangle, int radius)
    {
        GraphicsPath path = new();
        int diameter = radius * 2;
        path.AddArc(rectangle.Left, rectangle.Top, diameter, diameter, 90F, 180F);
        path.AddArc(rectangle.Right - diameter, rectangle.Top, diameter, diameter, 270F, 180F);
        path.CloseFigure();
        return path;
    }

    protected override void OnTextChanged(EventArgs e)
    {
        base.OnTextChanged(e);
        Invalidate();
    }

    protected override void OnMouseEnter(EventArgs e)
    {
        base.OnMouseEnter(e);
        isHovered = true;
        Invalidate();
    }

    protected override void OnMouseLeave(EventArgs e)
    {
        base.OnMouseLeave(e);
        isHovered = false;
        isPressed = false;
        Invalidate();
    }

    protected override void OnMouseDown(MouseEventArgs e)
    {
        base.OnMouseDown(e);
        if (Enabled && e.Button == MouseButtons.Left)
        {
            leftPressed = true;
            isPressed = true;
            Capture = true;
            Invalidate();
        }
    }

    protected override void OnMouseUp(MouseEventArgs e)
    {
        base.OnMouseUp(e);
        bool activate = leftPressed && e.Button == MouseButtons.Left && ClientRectangle.Contains(e.Location);
        leftPressed = false;
        isPressed = false;
        Capture = false;
        if (activate && Enabled)
        {
            Clicked?.Invoke(this, EventArgs.Empty);
        }
        Invalidate();
    }

    protected override bool IsInputKey(Keys keyData) =>
        keyData is Keys.Enter or Keys.Space || base.IsInputKey(keyData);

    protected override void OnKeyDown(KeyEventArgs e)
    {
        base.OnKeyDown(e);
        if (Enabled && e.KeyCode is Keys.Enter or Keys.Space)
        {
            Clicked?.Invoke(this, EventArgs.Empty);
            e.Handled = true;
        }
    }

    protected override void OnMouseCaptureChanged(EventArgs e)
    {
        base.OnMouseCaptureChanged(e);
        if (!Capture && leftPressed)
        {
            leftPressed = false;
            isPressed = false;
            Invalidate();
        }
    }

    protected override void OnEnabledChanged(EventArgs e)
    {
        base.OnEnabledChanged(e);
        Invalidate();
    }
}
