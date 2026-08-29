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
        set
        {
            minimum = Math.Max(0, value);
            if (maximum < minimum)
            {
                maximum = minimum;
            }

            this.value = Math.Clamp(this.value, minimum, maximum);
            valueRatio = GetRatio(this.value);
            Invalidate();
        }
    }

    [DesignerSerializationVisibility(DesignerSerializationVisibility.Hidden)]
    public int Maximum
    {
        get => maximum;
        set
        {
            maximum = Math.Max(Minimum, value);
            this.value = Math.Clamp(this.value, Minimum, maximum);
            valueRatio = GetRatio(this.value);
            Invalidate();
        }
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
        graphics.Clear(Parent?.BackColor ?? AppTheme.Background);

        const int trackHeight = 6;
        int thumbSize = (int)Math.Round(20F * DeviceDpi / 96F);
        int margin = thumbSize / 2;
        int trackY = (Height - trackHeight) / 2;
        int trackWidth = Math.Max(1, Width - margin * 2);
        Rectangle trackRectangle = new(margin, trackY, trackWidth, trackHeight);
        using GraphicsPath trackPath = CreateRoundedRectangle(trackRectangle, trackHeight / 2);
        using SolidBrush trackBrush = new(AppTheme.SliderTrack);
        graphics.FillPath(trackBrush, trackPath);

        float thumbCenterX = margin + valueRatio * trackWidth;
        float filledWidth = thumbCenterX - margin;
        if (filledWidth > 0F)
        {
            int fillWidth = Math.Clamp((int)Math.Ceiling(filledWidth), 1, trackRectangle.Width);
            Rectangle fillRectangle = new(trackRectangle.Left, trackY, fillWidth, trackHeight);
            using GraphicsPath fillPath = CreateRoundedRectangle(fillRectangle, trackHeight / 2);
            using SolidBrush fillBrush = new(AppTheme.SliderBlue);
            graphics.FillPath(fillBrush, fillPath);
        }

        int thumbX = (int)Math.Round(thumbCenterX - (thumbSize / 2F));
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
            int oldValue = Value;
            Value += delta;
            if (Value != oldValue)
            {
                ValueCommitted?.Invoke(this, EventArgs.Empty);
            }
        }
    }

    protected override void OnMouseDown(MouseEventArgs e)
    {
        base.OnMouseDown(e);
        if (Enabled && e.Button == MouseButtons.Left)
        {
            isDragging = true;
            Capture = true;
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
            Capture = false;
            CommitValue();
        }
    }

    private void SetRatioFromX(int x)
    {
        int margin = (int)Math.Round(10F * DeviceDpi / 96F);
        int width = Math.Max(1, Width - margin * 2);
        valueRatio = Math.Clamp((x - margin) / (float)width, 0F, 1F);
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
        radius = Math.Max(1, Math.Min(radius, Math.Min(rectangle.Width, rectangle.Height) / 2));
        int diameter = radius * 2;
        path.AddArc(rectangle.Left, rectangle.Top, diameter, diameter, 180F, 90F);
        path.AddArc(rectangle.Right - diameter, rectangle.Top, diameter, diameter, 270F, 90F);
        path.AddArc(rectangle.Right - diameter, rectangle.Bottom - diameter, diameter, diameter, 0F, 90F);
        path.AddArc(rectangle.Left, rectangle.Bottom - diameter, diameter, diameter, 90F, 90F);
        path.CloseFigure();
        return path;
    }

    protected override void OnMouseCaptureChanged(EventArgs e)
    {
        base.OnMouseCaptureChanged(e);
        if (!Capture)
        {
            if (isDragging)
            {
                isDragging = false;
                CommitValue();
            }
        }
    }

    private void CommitValue()
    {
        ValueCommitted?.Invoke(this, EventArgs.Empty);
    }

    protected override void OnResize(EventArgs e)
    {
        base.OnResize(e);
        valueRatio = GetRatio(Value);
        Invalidate();
    }
}






