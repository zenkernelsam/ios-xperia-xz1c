using System.ComponentModel;
using System.Drawing.Drawing2D;
using Wujie14xBattery;

namespace winform.Controls;

public sealed class SlimSlider : Control
{
    private float valueRatio = 0.5F;
    private int minimum;
    private int maximum = 100;
    private int value = 50;
    private bool isDragging;

    public event EventHandler? ValueChanged;
    public event EventHandler? ValueCommitted;

    [DesignerSerializationVisibility(DesignerSerializationVisibility.Hidden)]
    public int Minimum
    {
        get => minimum;
        set => minimum = Math.Max(0, value);
    }

    [DesignerSerializationVisibility(DesignerSerializationVisibility.Hidden)]
    public int Maximum
    {
        get => maximum;
        set => maximum = Math.Max(Minimum, value);
    }

    [DesignerSerializationVisibility(DesignerSerializationVisibility.Hidden)]
    public int Value
    {
        get => value;
        set
        {
            int clamped = Math.Clamp(value, Minimum, Maximum);
            if (this.value == clamped)
            {
                return;
            }

            this.value = clamped;
            valueRatio = GetRatio(clamped);
            Invalidate();
            ValueChanged?.Invoke(this, EventArgs.Empty);
        }
    }

    public SlimSlider()
    {
        SetStyle(
            ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer |
            ControlStyles.ResizeRedraw | ControlStyles.UserPaint | ControlStyles.SupportsTransparentBackColor,
            true);
        BackColor = AppTheme.Background;
        Cursor = Cursors.Hand;
        TabStop = true;
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        Graphics graphics = e.Graphics;
        graphics.SmoothingMode = SmoothingMode.AntiAlias;

        const int trackHeight = 6;
        int thumbSize = (int)Math.Round(20F * DeviceDpi / 96F);
        int margin = thumbSize / 2;
        int trackY = (Height - trackHeight) / 2;
        Rectangle trackRectangle = new(margin, trackY, Width - margin * 2, trackHeight);
        using GraphicsPath trackPath = CreateRoundedRectangle(trackRectangle, trackHeight);
        using SolidBrush trackBrush = new(AppTheme.SliderTrack);
        graphics.FillPath(trackBrush, trackPath);

        float filledWidth = valueRatio * (Width - thumbSize);
        if (filledWidth >= 1F)
        {
            int fillWidth = Math.Min((int)Math.Ceiling(filledWidth), trackRectangle.Width);
            Rectangle fillRectangle = new(trackRectangle.Left, trackY, fillWidth, trackHeight);
            using GraphicsPath fillPath = CreateRoundedRectangle(fillRectangle, trackHeight);
            using SolidBrush fillBrush = new(AppTheme.SliderBlue);
            graphics.FillPath(fillBrush, fillPath);
        }

        int thumbX = (int)Math.Round(margin + filledWidth - (thumbSize / 2F));
        Rectangle thumbRectangle = new(thumbX, (Height - thumbSize) / 2, thumbSize, thumbSize);
        using SolidBrush thumbBrush = new(AppTheme.Text);
        using Pen thumbBorderPen = new(AppTheme.SliderThumbBorder, DeviceDpi / 96F);
        graphics.FillEllipse(thumbBrush, thumbRectangle);
        graphics.DrawEllipse(thumbBorderPen, thumbRectangle);
    }

    protected override bool IsInputKey(Keys keyData) =>
        keyData is Keys.Left or Keys.Right or Keys.Up or Keys.Down;

    protected override void OnKeyDown(KeyEventArgs e)
    {
        base.OnKeyDown(e);
        int delta = e.KeyCode switch
        {
            Keys.Left or Keys.Down => -1,
            Keys.Right or Keys.Up => 1,
            _ => 0,
        };
        if (delta != 0)
        {
            Value += delta;
            ValueCommitted?.Invoke(this, EventArgs.Empty);
        }
    }

    protected override void OnMouseDown(MouseEventArgs e)
    {
        base.OnMouseDown(e);
        if (e.Button == MouseButtons.Left)
        {
            isDragging = true;
            SetRatioFromX(e.Location.X);
        }
    }

    protected override void OnMouseMove(MouseEventArgs e)
    {
        base.OnMouseMove(e);
        if (isDragging)
        {
            SetRatioFromX(e.Location.X);
        }
    }

    protected override void OnMouseUp(MouseEventArgs e)
    {
        base.OnMouseUp(e);
        if (isDragging && e.Button == MouseButtons.Left)
        {
            isDragging = false;
            ValueCommitted?.Invoke(this, EventArgs.Empty);
        }
    }

    private void SetRatioFromX(int x)
    {
        const int margin = 10;
        valueRatio = Math.Clamp((x - margin) / (float)(Width - margin * 2), 0F, 1F);
        int newValue = (int)Math.Round(Minimum + valueRatio * (Maximum - Minimum));
        if (Value == newValue)
        {
            return;
        }

        Value = newValue;
        Invalidate();
    }

    private float GetRatio(int itemValue) =>
        Maximum == Minimum ? 0F : (itemValue - Minimum) / (float)(Maximum - Minimum);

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






