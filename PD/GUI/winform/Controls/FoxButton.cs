using System.Drawing.Drawing2D;
using System.Drawing.Text;
using Wujie14xBattery;

namespace winform.Controls;

/// <summary>
/// Wise Memory Optimizer FoxButton 澶嶅埢锛堟姝ｆ柟鏂圭煩褰紝涓嶆槸鑳跺泭/妞渾锛夈€?
///
/// IDA 璇佹嵁锛圵iseMemoryOptimzer.exe.i64, 2026-08-30 鍙嶇紪璇戞牳瀵癸級锛?
///  - sub_C8CDB0锛氫富鎸夐挳缁樺埗 = sub_81F0E0(鐭╁舰濉厖 0x05A0F8=#F8A005) +
///    sub_81F240(澶栨墿 1px 鐭╁舰鎻忚竟 0x0497E6=#E69704)锛屼袱鑰呴兘鏄函鐭╁舰
///    锛坰ub_81F020 閫愯鐭╁舰濉厖銆乻ub_81F110 鐢讳笂/涓?宸?鍙冲洓鏉＄洿杈癸級锛?
///    鍏ㄧ▼鏃犲渾瑙掑姬绾胯皟鐢?鈫?鎸夐挳鏄洿瑙掔煩褰€?
///  - 鍒嗘鑿滃崟鎸夐挳锛堢瓥鐣?妯″紡锛夛細搴?#384050 鐭╁舰 + 閫変腑椤圭煩褰㈤珮浜紝
///    鍚屾牱鏃犲渾瑙掋€?
///  - 涓绘寜閽函鑹插～鍏?#F8A005锛涗笁灞傛笎鍙樹粎鐢ㄤ簬鍦嗙幆涓績鐜荤拑鎸夐挳锛圡enu.PNG锛夈€?
/// </summary>
public sealed class FoxButton : Control
{
    private bool isHovered;
    private bool leftPressed;
    private bool isChecked;
    private Color hoverFill = AppTheme.HoverFill;
    private Color disabledFill = AppTheme.DisabledButton;

    public FoxButton()
    {
        SetStyle(
            ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer |
            ControlStyles.ResizeRedraw | ControlStyles.UserPaint | ControlStyles.SupportsTransparentBackColor,
            true);
        BackColor = AppTheme.Background;
        Cursor = Cursors.Hand;
    }

    /// <summary>閫変腑鎬侊細姗欒壊瀹炲績锛涙湭閫変腑锛氭殫鍗＄墖鐭╁舰锛堢敤浜庣瓥鐣?妯″紡鍒嗘鎸夐挳锛夈€?/summary>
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

    /// <summary>閫変腑鎬佸～鍏呰壊锛堥粯璁?WMO 涓绘 #F8A005锛夈€?/summary>
    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public Color CheckedFill { get; set; } = AppTheme.AccentButton;

    /// <summary>閫変腑鎬佹弿杈硅壊锛堥粯璁ゅ鎵?1px 鎻忚竟 #E69704锛夈€?/summary>
    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public Color CheckedBorder { get; set; } = AppTheme.AccentButtonBorder;

    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public Color HoverFill
    {
        get => hoverFill;
        set
        {
            hoverFill = value;
            Invalidate();
        }
    }

    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public Color DisabledFill
    {
        get => disabledFill;
        set
        {
            disabledFill = value;
            Invalidate();
        }
    }

    public event EventHandler? Clicked;

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        Graphics graphics = e.Graphics;
        graphics.SmoothingMode = SmoothingMode.None; // FoxButton 鍏ㄧ▼绾煩褰紝涓嶉渶瑕佹姉閿娇
        graphics.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
        graphics.Clear(BackColor);

        int border = Math.Max(1, (int)Math.Round(DeviceDpi / 96F));
        Rectangle body = Rectangle.Inflate(ClientRectangle, -border, -border);
        Color textColor;

        if (!Enabled)
        {
            textColor = AppTheme.SecondaryText;
            using SolidBrush disabledBrush = new(disabledFill);
            graphics.FillRectangle(disabledBrush, body);
            using Pen disabledBorder = new(AppTheme.Border, border);
            graphics.DrawRectangle(disabledBorder, body);
        }
        else if (!isChecked)
        {
            textColor = AppTheme.Text;
            using SolidBrush fillBrush = new(isHovered ? AppTheme.Separator : AppTheme.Card);
            graphics.FillRectangle(fillBrush, body);
            using Pen borderPen = new(AppTheme.Border, border);
            graphics.DrawRectangle(borderPen, body);
        }
        else
        {
            textColor = AppTheme.RingText;
            // sub_C8CDB0: 濉厖 #F8A005锛涘鎵?1px 鐭╁舰鎻忚竟 #E69704锛堟棤娓愬彉銆佹棤鍦嗚锛夈€?
            using SolidBrush fillBrush = new(CheckedFill);
            graphics.FillRectangle(fillBrush, body);
            Rectangle outline = Rectangle.Inflate(ClientRectangle, -1, -1);
            using Pen borderPen = new(CheckedBorder, border);
            graphics.DrawRectangle(borderPen, outline);
            if (isHovered)
            {
                // B.2 鎮仠楂樺厜 #E6F0FD 浠ヤ綆閫忔槑搴﹁鐩栧湪姗欒壊瀹炲績涓娿€?
                using SolidBrush hoverBrush = new(Color.FromArgb(36, AppTheme.HoverFill));
                graphics.FillRectangle(hoverBrush, body);
            }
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
        
        Invalidate();
    }

    protected override void OnMouseDown(MouseEventArgs e)
    {
        base.OnMouseDown(e);
        if (Enabled && e.Button == MouseButtons.Left)
        {
            leftPressed = true;
            
            Capture = true;
            Invalidate();
        }
    }

    protected override void OnMouseUp(MouseEventArgs e)
    {
        base.OnMouseUp(e);
        bool activate = leftPressed && e.Button == MouseButtons.Left && ClientRectangle.Contains(e.Location);
        leftPressed = false;
        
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
            
            Invalidate();
        }
    }

    protected override void OnEnabledChanged(EventArgs e)
    {
        base.OnEnabledChanged(e);
        Invalidate();
    }
}

