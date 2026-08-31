namespace winform;

/// <summary>
/// 主窗唯一布局真值表（v7 = 行距拉开 + 字号实测体系 + footer）。
///
/// 数据来源：IDA 解析 Wise TFrmMOMain DFM（0xaea678）：
///   设计稿 836×1064 @ 216DPI；环 288×288@34% 窗宽；面板 450×70；
///   字号体系（Font.Height 实测分布）：主按钮 -30、面板 -25×6、
///   次级 -13/-12、小注 -11/-9。
///
/// v7 变化（用户实测反馈：区域折叠遮挡/无 footer）：
///   1. 画布 1120 → 1240（行距全面拉开，控制区行距 58→70）；
///   2. 状态栏下新增 40px footer 呼吸区（状态栏不再贴死底边）；
///   3. 主按钮与状态栏间距加倍。
/// </summary>
public static class LayoutGrid
{
    // ---- 画布（v7.1：1240 → 1260，控制区行距全部满足 ≥12 断言）----
    public const int CanvasWidth = 836;
    public const int CanvasHeight = 1260;

    // ---- 标题栏 ----
    public const int TitleBarHeight = 56;

    // ---- 边距 ----
    public const int MarginX = 48;

    // ---- 环（DFM 原值）----
    public const int RingLeft = 246;
    public const int RingTop = 190;         // 169 → 190（标题栏下多留空气，对齐 Wise 视觉重心）
    public const int RingDiameter = 288;

    // ---- 信息面板（DFM 原值）----
    public const int PanelLeft = 165;
    public const int Panel1Top = 560;        // 540 → 560
    public const int Panel2Top = 672;        // 648 → 672（间隙 640→672=+32）
    public const int PanelWidth = 450;
    public const int PanelHeight = 84;       // 70 → 84（两行 25px 字需要）

    // ---- 说明行 ----
    public const int OptInfoTop = 780;       // 732 → 780
    public const int OptInfoWidth = 540;
    public const int OptInfoHeight = 50;

    // ---- 控制区（v7.2：行距 70（行间距=70-58=12 满足断言），按钮前 58）----
    public const int StrategyRowY = 850;
    public const int ModeRowY = StrategyRowY + 70;       // 920
    public const int SliderLabelY = ModeRowY + 70;       // 990
    public const int SliderY = SliderLabelY + 30;        // 1020
    public const int ActionTop = SliderY + 58;           // 1078

    // ---- 行高（DFM 尺度）----
    public const int SegmentHeight = 58;
    public const int SliderLabelHeight = 26;
    public const int SliderHeight = 42;
    public const int ActionHeight = 96;                 // DFM 88 → 96 稍加高配 30px 字
    public const int StatusHeight = 34;

    // footer 呼吸区：状态栏底边到画布底 = 40px（用户要求"底部留一点 footer 位置"）
    public const int FooterHeight = 40;
    public static int StatusTop => CanvasHeight - FooterHeight - StatusHeight;   // 1166

    // ---- 分区行 ----
    public const int SectionTitleWidth = 100;
    public const int SegmentButtonWidth = 184;

    public static int SegmentButtonX(int index)
    {
        int startX = PanelLeft;
        int gap = 16;
        return startX + index * (SegmentButtonWidth + gap);
    }

    // ---- 滑条两列 ----
    public const int SliderColumnWidth = 300;
    public const int LeftSliderX = PanelLeft;
    public const int RightSliderX = CanvasWidth - PanelLeft - SliderColumnWidth; // 371

    // ---- 信息卡 ----
    public const int InfoCardX = PanelLeft;
    public const int InfoCardWidth = PanelWidth;

    // ---- 主按钮 ----
    public const int ActionLeft = 165;
    public const int ActionWidth = 369;
    public const int DropLeft = 536;
    public const int DropWidth = 79;
    public static int ActionButtonX => ActionLeft;
    public static int ActionButtonWidth => ActionWidth;

    // ---- 状态栏 ----
    public const int StatusX = PanelLeft;
    public const int StatusWidth = CanvasWidth - PanelLeft * 2;

    /// <summary>字号体系（IDA 实测 Font.Height @216DPI，直传 PixelFont）。</summary>
    public static class FontPx
    {
        public const int Title = 26;      // 标题栏主标题（介于面板25与按钮30之间）
        public const int Sub = 15;        // 标题栏副行/小注（DFM -13/-12 档）
        public const int Body = 25;       // 信息面板正文（DFM -25）
        public const int Segment = 20;    // 分段按钮（25 与 13 之间的档）
        public const int Action = 30;     // 主按钮（DFM -30 原值）
        public const int Label = 20;      // 行标题/滑条标签
        public const int Small = 16;      // 状态栏（DFM -11/-9 档，取大）
    }

    /// <summary>布局守恒断言。</summary>
    public static string Validate()
    {
        var checks = new (string Name, bool Ok)[]
        {
            ("环在面板上方(留足间距)", RingTop + RingDiameter + 20 <= Panel1Top),
            ("面板1在面板2上方", Panel1Top + PanelHeight + 20 <= Panel2Top),
            ("面板2在说明行上方", Panel2Top + PanelHeight + 16 <= OptInfoTop),
            ("说明行在策略上方", OptInfoTop + OptInfoHeight + 12 <= StrategyRowY),
            ("策略行在模式上方", StrategyRowY + SegmentHeight + 12 <= ModeRowY),
            ("模式行在滑条上方", ModeRowY + SegmentHeight + 12 <= SliderLabelY),
            ("滑条在按钮上方", SliderY + SliderHeight + 16 <= ActionTop),
            ("按钮在状态栏上方", ActionTop + ActionHeight + 12 <= StatusTop),
            ("状态栏上方留 footer", StatusTop + StatusHeight + FooterHeight == CanvasHeight),
            ("滑条右列不越界", RightSliderX + SliderColumnWidth <= CanvasWidth - 40),
            ("分段按钮不越界", SegmentButtonX(2) + SegmentButtonWidth <= CanvasWidth - 40),
            ("按钮不越界", ActionLeft + ActionWidth + DropWidth + 2 <= CanvasWidth - 20),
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
