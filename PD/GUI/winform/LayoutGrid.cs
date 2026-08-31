namespace winform;

/// <summary>
/// 主窗唯一布局真值表（行网格系统 v3.2 终版）。
/// Form1.ConfigureControls 与 tools/Snapshot/Program.cs 共用；改这里必须同步快照侧。
///
/// 行序（自上而下推导，行 y = 上一行 y + 行高 + 行距）：
///   环 → 主信息卡 → 次信息卡 → [策略行] → [模式行] → [滑条组] → 主按钮 → 状态栏
/// 分区标题与控件同行（左标题 88px + 右侧控件），节省垂直空间。
///
/// 网格守恒：ActionY + ActionHeight + 6 + StatusHeight + 4 == CanvasHeight（文件底部断言）。
/// 环 540px = 77% 窗宽居中（Wise 实测 79%，5px 内对齐）。
/// </summary>
public static class LayoutGrid
{
    public const int CanvasWidth = 700;
    public const int CanvasHeight = 966;

    public const int MarginX = 48;
    public const int ContentWidth = CanvasWidth - MarginX * 2;   // 604

    // ---- 环 ----
    public const int RingDiameter = 540;   // 77% 窗宽（Wise 79%）
    public const int RingTop = 70;

    // ---- 行高 ----
    public const int CardHeight = 52;
    public const int SubCardHeight = 30;
    public const int SegmentHeight = 40;
    public const int SliderLabelHeight = 18;
    public const int SliderHeight = 30;
    public const int ActionHeight = 54;
    public const int StatusHeight = 22;

    // ---- 行距 ----
    public const int GapRingCard = 12;
    public const int GapCardCard = 6;
    public const int GapCardRow = 12;
    public const int GapRows = 10;
    public const int GapActionStatus = 6;

    // ---- 行 y ----
    public static readonly int RingY = RingTop;                                          // 70
    public static readonly int InfoCardY = RingY + RingDiameter + GapRingCard;           // 622
    public static readonly int SubCardY = InfoCardY + CardHeight + GapCardCard;          // 680
    public static readonly int StrategyRowY = SubCardY + SubCardHeight + GapCardRow;     // 722
    public static readonly int ModeRowY = StrategyRowY + SegmentHeight + GapRows;        // 772
    public static readonly int SliderLabelY = ModeRowY + SegmentHeight + GapRows;        // 822
    public static readonly int SliderY = SliderLabelY + SliderLabelHeight;               // 840
    public static readonly int ActionY = SliderY + SliderHeight + GapRows;               // 880
    public static readonly int StatusY = ActionY + ActionHeight + GapActionStatus;       // 940
    // 状态栏底边 = StatusY + 22 + 4 = 966 = CanvasHeight ✓ - 22 = 918

    // ---- 分区行内部布局 ----
    // 标题 88px 靠左垂直居中，三按钮 158×40 均分剩余宽度。
    public const int SectionTitleWidth = 88;
    public const int SegmentButtonWidth = 158;
    public const int SegmentButtonHeight = SegmentHeight;

    public static int SegmentButtonX(int index)
    {
        int totalButtons = SegmentButtonWidth * 3;
        int freeSpace = CanvasWidth - MarginX - SectionTitleWidth - 8 - totalButtons - MarginX;
        int gap = freeSpace / 2;
        int startX = MarginX + SectionTitleWidth + 8;
        return startX + index * (SegmentButtonWidth + gap);
    }

    // ---- 滑条组 ----
    // 两列各 288px：左列贴左边距，右列贴右边距（对称，中缝自然形成）。
    public const int SliderColumnWidth = 288;
    public const int LeftSliderX = MarginX;                                  // 48
    public const int RightSliderX = CanvasWidth - MarginX - SliderColumnWidth; // 364

    // ---- 主按钮（61% 窗宽居中，Wise 同款）----
    public const int ActionButtonWidth = 424;
    public static int ActionButtonX => (CanvasWidth - ActionButtonWidth) / 2;  // 138

    // ---- 信息卡 ----
    public const int InfoCardX = 100;
    public const int InfoCardWidth = CanvasWidth - InfoCardX * 2;  // 500

    // ---- 状态栏 ----
    public const int StatusX = MarginX;
    public const int StatusWidth = ContentWidth;

    // ---- 网格守恒断言（编译期不可用，运行时由 Snapshot/单元测试调用）----
    public static string Validate()
    {
        var checks = new (string Name, bool Ok)[]
        {
            ("状态栏底边=画布", StatusY + StatusHeight + 4 == CanvasHeight),
            ("主按钮底边在状态栏上方", ActionY + ActionHeight + GapActionStatus <= StatusY),
            ("滑条行在按钮上方", SliderY + SliderHeight + 10 <= ActionY),
            ("模式行在滑条上方", ModeRowY + SegmentHeight + 10 <= SliderLabelY),
            ("策略行在模式上方", StrategyRowY + SegmentHeight + 10 <= ModeRowY),
            ("次卡在策略上方", SubCardY + SubCardHeight + 12 <= StrategyRowY),
            ("主卡在次卡上方", InfoCardY + CardHeight + 6 <= SubCardY),
            ("环在主卡上方", RingY + RingDiameter + 12 <= InfoCardY),
            ("环不撞标题栏", RingY >= 64),
            ("滑条右列不越界", RightSliderX + SliderColumnWidth <= CanvasWidth - MarginX),
            ("分段按钮不越界", SegmentButtonX(2) + SegmentButtonWidth <= CanvasWidth - MarginX),
            ("按钮居中", Math.Abs(ActionButtonX + ActionButtonWidth / 2 - CanvasWidth / 2) < 2),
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
