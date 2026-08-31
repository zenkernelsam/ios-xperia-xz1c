namespace winform;

/// <summary>
/// 主窗唯一布局真值表（v5 = Wise DFM 坐标直采版）。
///
/// 数据来源：IDA + parse_dfm.py 完整解析 WiseMemoryOptimzer.exe 的
/// TFrmMOMain DFM（文件偏移 0xaea678），非截图目测。
///
/// Wise 设计稿：ClientWidth=836, ClientHeight=1064, PixelsPerInch=216。
/// 换算：物理像素 = DFM 坐标 × (DeviceDpi/216)。200% 屏 = ×0.889。
///
/// 控件 DFM 几何（权威）：
///   FoxProgressEx1(环): L=246 T=169 W=288 H=288   （34% 窗宽，水平居中）
///   BtnOpt(主按钮):     L=165 T=797 W=369 H=88
///   btn1(下拉):         L=536 T=797 W=79  H=88
///   WisePanel1/2(信息条): L=165 T=540/648 W=450 H=70
///   optinfo:            L=165 T=732 W=540 H=45
///   TextHeight=30（设计稿字号 30px@216DPI）
///
/// 我们的控制区（策略/模式/滑条）插在 optinfo 之后，画布加高到 1120。
/// </summary>
public static class LayoutGrid
{
    // ---- 画布（Wise 1064 + 控制区加高）----
    public const int CanvasWidth = 836;
    public const int CanvasHeight = 1120;

    // ---- 标题栏（自定义，Wise 用系统边框我们用自绘）----
    public const int TitleBarHeight = 48;

    // ---- 边距 ----
    public const int MarginX = 48;

    // ---- 环（DFM 原值）----
    public const int RingLeft = 246;
    public const int RingTop = 169;
    public const int RingDiameter = 288;

    // ---- Wise 信息面板（DFM 原值）----
    public const int PanelLeft = 165;
    public const int Panel1Top = 540;
    public const int Panel2Top = 648;
    public const int PanelWidth = 450;
    public const int PanelHeight = 70;

    // ---- optinfo 说明行（DFM 原值）----
    public const int OptInfoTop = 732;
    public const int OptInfoWidth = 540;
    public const int OptInfoHeight = 45;

    // ---- 控制区（我们的行，插在 optinfo 与按钮之间）----
    public const int StrategyRowY = 790;
    public const int ModeRowY = StrategyRowY + 58;      // 848
    public const int SliderLabelY = ModeRowY + 58;      // 906
    public const int SliderY = SliderLabelY + 30;       // 936
    public const int ActionTop = SliderY + 52;          // 988

    // ---- 行高（DFM 尺度）----
    public const int SegmentHeight = 50;
    public const int SliderLabelHeight = 22;
    public const int SliderHeight = 36;
    public const int ActionHeight = 88;                 // BtnOpt DFM 原值
    public const int StatusHeight = 30;
    public static int StatusTop => CanvasHeight - StatusHeight - 4;   // 1086

    // ---- 分区行：左标题 + 三按钮 ----
    public const int SectionTitleWidth = 96;
    public const int SegmentButtonWidth = 184;

    public static int SegmentButtonX(int index)
    {
        int startX = PanelLeft;   // 165 与 Wise 面板对齐
        int gap = 16;
        return startX + index * (SegmentButtonWidth + gap);
    }

    // ---- 滑条两列（对称）----
    public const int SliderColumnWidth = 300;
    public const int LeftSliderX = PanelLeft;                                    // 165
    public const int RightSliderX = CanvasWidth - PanelLeft - SliderColumnWidth; // 371

    // ---- 信息卡（用 Wise 面板几何）----
    public const int InfoCardX = PanelLeft;
    public const int InfoCardWidth = PanelWidth;

    // ---- 主按钮（DFM BtnOpt 原值）+ btn1 下拉 ----
    public const int ActionLeft = 165;
    public const int ActionWidth = 369;
    public const int DropLeft = 536;
    public const int DropWidth = 79;
    public static int ActionButtonX => ActionLeft;      // 165
    public static int ActionButtonWidth => ActionWidth; // 369

    // ---- 状态栏 ----
    public const int StatusX = PanelLeft;
    public const int StatusWidth = CanvasWidth - PanelLeft * 2;   // 506

    /// <summary>布局守恒断言：返回失败项（空串=通过）。</summary>
    public static string Validate()
    {
        var checks = new (string Name, bool Ok)[]
        {
            ("环在信息卡上方", RingTop + RingDiameter + 12 <= Panel1Top),
            ("面板1在面板2上方", Panel1Top + PanelHeight + 12 <= Panel2Top),
            ("面板2在策略上方", Panel2Top + PanelHeight + 12 <= StrategyRowY),
            ("策略行在模式上方", StrategyRowY + SegmentHeight + 8 <= ModeRowY),
            ("模式行在滑条上方", ModeRowY + SegmentHeight + 8 <= SliderLabelY),
            ("滑条在按钮上方", SliderY + SliderHeight + 12 <= ActionTop),
            ("按钮在状态栏上方", ActionTop + ActionHeight + 4 <= StatusTop),
            ("滑条右列不越界", RightSliderX + SliderColumnWidth <= CanvasWidth - 40),
            ("分段按钮不越界", SegmentButtonX(2) + SegmentButtonWidth <= CanvasWidth - 40),
            ("按钮不越界", ActionLeft + ActionWidth + DropWidth + 2 <= CanvasWidth - 20),
            ("状态栏贴底", StatusTop + StatusHeight + 4 <= CanvasHeight),
        };
        List<string> failures = new();
        foreach ((string name, bool ok) in checks)
        {
            if (!ok)
            {
                failures.Add(name);
            }
        }

        return failures.Count == 0 ? string.Empty : string.Join("; ", failures);
    }
}
