using System.Globalization;
using System.Runtime.InteropServices;
using System.Text.Json;
using Wujie14xBattery;
using winform.Controls;

namespace winform;

internal sealed partial class Form1 : Form
{
    private const int WmPowerBroadcast = 0x0218;
    private const int WmNcLButtonDown = 0x00A1;
    private const int PbtPowerSettingChange = 0x8013;
    private static readonly IntPtr HtCaption = new(2);
    private const int PbtApMpowerStatusChange = 0x000A;
    private const int PbtApMresumeAutomatic = 0x0012;

    private static readonly string ConfigPath = Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
        "Wujie14XBatteryHelper",
        "settings.json");

    private readonly EcBackend backend = new();
    private readonly ProgressRing progressRing = new();
    /// <summary>布局统一缩放因子（96DPI 基准）。ConfigureWindow 里按实际 DPI
    /// 赋值一次，保证 125%/150% DPI 下所有绝对坐标只缩放一次。</summary>
    private float uiScale = 1F;
    /// <summary>启动时读取一次的配置（含 UiScale 手动覆盖），供 SaveSettings 保留未知字段。</summary>
    private AppSettings startupSettings = new();
    private readonly Label headline = new();
    private readonly Label deviceLine = new();
    private readonly Label ringCaption = new();
    private readonly CardPanel usedCard = new();
    private readonly CardPanel availableCard = new();
    private readonly CardPanel statusCard = new();
    private readonly Label chargeLimitLabel = new();
    private readonly SlimSlider chargeLimitSlider = new();
    private readonly Label powerLimitLabel = new();
    private readonly SlimSlider powerLimitSlider = new();
    private readonly FoxButton actionButton = new();
    private readonly FoxButton advancedButton = new();
    private readonly FoxButton strategyStandard = new();
    private readonly FoxButton strategyBalanced = new();
    private readonly FoxButton strategyStationary = new();
    private readonly FoxButton modeOffice = new();
    private readonly FoxButton modeGaming = new();
    private readonly FoxButton modeTurbo = new();
    private readonly Label strategyLabel = new();
    private readonly Label strategyHint = new();
    private readonly Label modeLabel = new();
    private readonly Label modeHint = new();
    private readonly Label chargeSectionLabel = new();
    private readonly Label powerSectionLabel = new();
    private readonly Label chargeLimitHint = new();
    private readonly Label powerLimitHint = new();
    private readonly Panel chargeDivider = new();
    private readonly Panel powerDivider = new();
    private readonly Panel titleBar = new();
    private readonly Label titleBarMark = new();
    private readonly Label titleBarMinimize = new();
    private readonly Label titleBarClose = new();
    private readonly Label statusLine = new();
    private readonly System.Windows.Forms.Timer refreshTimer = new();
    private readonly NotifyIcon trayIcon = new();
    private readonly ContextMenuStrip trayMenu = new();
    private readonly ToolStripMenuItem trayStatusItem = new();
    private PowerGuard? powerGuard;
    private bool guardRequested;
    private AppSettings settingsCache = new();
    private bool operationBusy;
    private bool refreshing;
    private int consecutiveAlerts;
    private bool allowClose;
    private bool backendReady;
    private IReadOnlyList<string> conflictingServices = Array.Empty<string>();
    private IReadOnlyList<string> conflicts = Array.Empty<string>();
    /// <summary>True=主按钮当前是"结束占用进程并接管 EC"动作（用户反馈 #4）。</summary>
    private bool conflictTakeoverPending;
    private readonly CancellationTokenSource lifetime = new();
    private string? transientStatusMessage;
    private Color transientStatusColor = AppTheme.SecondaryText;
    private DateTime powerEventCooldownUntil = DateTime.MinValue;
    private DateTime nextChargeLimitRestoreUtc = DateTime.MinValue;
    private bool chargeLimitRestorePending;
    private bool closing;
    private Icon? trayImage;
    private int lastAppliedChargeLimit;
    private byte? currentStrategy;
    private byte? currentMode;

    public Form1()
    {
        InitializeComponent();
        ConfigureWindow();
        ConfigureControls();
        ConfigureTray();
        refreshTimer.Interval = 2000;
        refreshTimer.Tick += async (_, _) => await RefreshStatusAsync();
        Load += async (_, _) =>
        {
            try
            {
                await InitializeBackendAsync();
            }
            catch (Exception exception)
            {
                DebugLog.Error($"初始化失败: {exception}");
                backendReady = false;
                SetWriteControlsEnabled(false);
                statusLine.ForeColor = AppTheme.BadRed;
                statusLine.Text = $"初始化失败：{exception.Message}";
            }
        };
    }

    private void ConfigureWindow()
    {
        Text = "无界14X 电池助手";
        BackColor = AppTheme.Background;
        ForeColor = AppTheme.Text;
        DoubleBuffered = true;
        FormBorderStyle = FormBorderStyle.None;
        MaximizeBox = false;
        // 错位根因修复：整窗布局基于 96DPI 像素坐标手工摆放（含大量像素级
        // 字号与固定点阵控件）。AutoScaleMode.Font 会按字体行高把"缩放后"
        // 的坐标再乘一次系统字体比，且分级缩放（125%/150%…）误差累积，
        // 导致实机窗口全部错位。改为 Dpi 模式：本窗体先按系统 DPI 一次性
        // 缩放一次，代码内所有坐标/尺寸再乘同一个 uiScale，两者严格一致。
        AutoScaleMode = AutoScaleMode.None;
        // ===== v5：Wise DFM 实测对齐（parse_dfm.py / extract_layout.py）=====
        // Wise 的 DFM 设计稿：主窗 836×1064 @ PixelsPerInch=216（150% 屏上设计）。
        // 换算公式：物理像素 = DFM 坐标 × (DeviceDpi / 216)。
        // 我们画布直接采用 DFM 原坐标（836×1120，含我们的控制区 56px），
        // uiScale=DeviceDpi/216：200% 屏 → 窗口 743×995 物理、环 256px —— 与
        // Wise 实机运行观感一致。
        // （BUG 修复记录：此前 ConfigureWindow 高度硬编码 1064 未随 LayoutGrid
        //  画布 1120 更新，窗口矮 56 逻辑像素 → 主按钮底部被裁掉，用户实测。）
        AutoScaleMode = AutoScaleMode.None;
        Font = new Font("Microsoft YaHei UI", 9F);
        startupSettings = LoadSettings();
        float dpiScale = DeviceDpi / 96F;
        // Wise 设计基准 216DPI：uiScale = DeviceDpi/216；用户可覆盖。
        float wiseScale = DeviceDpi / 216F;
        uiScale = startupSettings.UiScale.HasValue
            ? Math.Clamp(startupSettings.UiScale.Value, 0.5F, 3F)
            : wiseScale;
        // 兜底：窗口必须完整放进工作区（下限放宽到 0.5，小屏可缩）。
        Rectangle workArea = Screen.PrimaryScreen!.WorkingArea;
        float fitScale = Math.Min((workArea.Width - 40F) / 836F, (workArea.Height - 24F) / 1120F);
        uiScale = Math.Min(uiScale, Math.Max(0.5F, fitScale));
        DebugLog.Info($"DPI={DeviceDpi} dpiScale={dpiScale:F2} uiScale={uiScale:F2} (Wise 216DPI 基准, DFM 836x1120)");
        // 画布尺寸必须从 LayoutGrid 单一来源读取（防止再次与网格定义漂移）。
        int width = (int)Math.Round(LayoutGrid.CanvasWidth * uiScale);
        int height = (int)Math.Round(LayoutGrid.CanvasHeight * uiScale);
        MinimumSize = new Size(width, height);
        MaximumSize = new Size(width, height);
        ClientSize = new Size(width, height);
        StartPosition = FormStartPosition.CenterScreen;
    }

    /// <summary>96DPI 基准坐标 → 当前 DPI 实际坐标（统一一次缩放）。</summary>
    private int S(float value) => (int)Math.Round(value * uiScale);

    /// <summary>按 96DPI 基准值设置控件位置与尺寸（内部统一换算 DPI）。</summary>
    private void Place(Control control, float x, float y, float w, float h) =>
        control.SetBounds(S(x), S(y), S(w), S(h));

    /// <summary>Place 的父容器相对坐标版：挂在 parent 下时坐标以 parent 为原点。</summary>
    private void PlaceIn(Control parent, Control control, float x, float y, float w, float h) =>
        control.SetBounds(S(x), S(y), S(w), S(h));

    private void ConfigureControls()
    {
        titleBar.BackColor = AppTheme.TitleBar;
        Place(titleBar, 0, 0, LayoutGrid.CanvasWidth, LayoutGrid.TitleBarHeight);
        titleBar.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
        titleBar.MouseDown += BeginWindowDrag;

        // 标题栏子元素统一挂在 titleBar 内部（坐标=相对 titleBar）。
        // 上一版它们与 titleBar 平级，而 WinForms 的 z-order 是"先 Add 的在上"，
        // 不透明 titleBar 反而把 headline/最小化/关闭按钮全部盖住（用户实测：
        // 找不到关闭键）。改为父子关系 + titleBar.SendToBack() 后不再依赖
        // Add 顺序。
        // 字号按 DFM TextHeight=30@216DPI 折算：20px 物理@200% → 20/uiScale px 逻辑。
        int titleFontPx = LayoutGrid.FontPx.Title;   // IDA 实测体系
        titleBarMark.Font = PixelFont("Segoe UI Symbol", LayoutGrid.FontPx.Title, FontStyle.Bold);
        titleBarMark.ForeColor = AppTheme.OkGreen;
        titleBarMark.BackColor = AppTheme.TitleBar;
        titleBarMark.Text = "⚡";
        titleBarMark.TextAlign = ContentAlignment.MiddleCenter;
        PlaceIn(titleBar, titleBarMark, 16, 4, 40, 40);
        titleBarMark.MouseDown += BeginWindowDrag;

        headline.Font = PixelFont("Microsoft YaHei UI", titleFontPx, FontStyle.Bold);
        headline.ForeColor = AppTheme.Text;
        headline.BackColor = AppTheme.TitleBar;
        headline.Text = "无界14X 电池助手";
        PlaceIn(titleBar, headline, 64, 2, 480, 26);
        headline.MouseDown += BeginWindowDrag;

        deviceLine.Font = PixelFont("Microsoft YaHei UI", LayoutGrid.FontPx.Sub, FontStyle.Regular);
        deviceLine.ForeColor = AppTheme.SecondaryText;
        deviceLine.BackColor = AppTheme.TitleBar;
        deviceLine.Text = "电池健康 · 输入功率 · EC 状态";
        PlaceIn(titleBar, deviceLine, 66, 26, 480, 18);
        deviceLine.MouseDown += BeginWindowDrag;

        PlaceIn(titleBar, advancedButton, LayoutGrid.CanvasWidth - 260, 6, 160, 36);
        advancedButton.BackColor = AppTheme.TitleBar;
        advancedButton.Font = PixelFont("Microsoft YaHei UI", LayoutGrid.FontPx.Sub, FontStyle.Bold);
        advancedButton.Text = "高级设置";
        advancedButton.Clicked += (_, _) => OpenAdvancedSettings();

        ConfigureTitleBarButton(titleBarMinimize, "—", LayoutGrid.CanvasWidth - 190, false);
        ConfigureTitleBarButton(titleBarClose, "×", LayoutGrid.CanvasWidth - 100, true);
        titleBarMinimize.Click += (_, _) => HideToTray(showTip: true);
        // Wise's close affordance is a tray minimize for this resident
        // helper; the actual exit remains explicit in the tray menu.
        titleBarClose.Click += (_, _) => HideToTray(showTip: true);
        titleBar.Controls.AddRange(new Control[]
        {
            titleBarMark,
            headline,
            deviceLine,
            advancedButton,
            titleBarMinimize,
            titleBarClose,
        });
        // titleBar 本身压到窗体 z-order 最底；其子控件的 z-order 封闭在
        // titleBar 内部，因此标题栏元素永远可见、也永远盖不住内容区。
        titleBar.SendToBack();

        ringCaption.Font = PixelFont("Microsoft YaHei UI", 9F, FontStyle.Bold);
        ringCaption.ForeColor = AppTheme.SecondaryText;
        ringCaption.BackColor = Color.Transparent;
        ringCaption.Text = "实时电池状态";
        ringCaption.TextAlign = ContentAlignment.MiddleCenter;
        Place(ringCaption, 210, 66, 240, 18);
        ringCaption.Visible = false; // 紧凑布局：圆环自带"等待数据"标签，去掉页首小标题

        // ===== v5 DFM 对齐布局（LayoutGrid.cs，坐标源自 Wise TFrmMOMain DFM）=====
        // Wise 设计稿 836×1064@216DPI；环 288×288@34% 窗宽；面板 450×70 左对齐 165；
        // 字号基准 TextHeight=30@216DPI → 逻辑 px = 30 * uiScale（PixelFont 已乘）。
        int bodyFontPx = LayoutGrid.FontPx.Body;    // IDA 实测 -25
        int subFontPx = LayoutGrid.FontPx.Label;    // 行标题/标签
        int segFontPx = LayoutGrid.FontPx.Segment;  // 分段按钮
        int btnFontPx = LayoutGrid.FontPx.Action;   // 主按钮 = DFM -30

        Place(progressRing, LayoutGrid.RingLeft, LayoutGrid.RingTop, LayoutGrid.RingDiameter, LayoutGrid.RingDiameter);
        progressRing.Anchor = AnchorStyles.Top;

        // 信息卡：WisePanel1/2 几何（450×70 @ x165），文本两行
        Place(usedCard, LayoutGrid.InfoCardX, LayoutGrid.Panel1Top, LayoutGrid.InfoCardWidth, LayoutGrid.PanelHeight);
        usedCard.Font = PixelFont("Microsoft YaHei UI", bodyFontPx, FontStyle.Bold);
        usedCard.Text = "  正在读取电池状态…";

        Place(availableCard, LayoutGrid.InfoCardX, LayoutGrid.Panel2Top, LayoutGrid.InfoCardWidth, LayoutGrid.PanelHeight);
        availableCard.Font = PixelFont("Microsoft YaHei UI", bodyFontPx, FontStyle.Bold);
        availableCard.Text = "  监控 250 ms · 守护待机";

        // 状态卡不再单独占行：e-marker/告警时覆盖显示在 availableCard。
        Place(statusCard, LayoutGrid.InfoCardX, LayoutGrid.Panel2Top, LayoutGrid.InfoCardWidth, LayoutGrid.PanelHeight);
        statusCard.Visible = false;

        // ---- optinfo 行位（Wise 165,732,540×45）：用于显示当前模式说明 ----
        Place(chargeSectionLabel, LayoutGrid.PanelLeft, LayoutGrid.OptInfoTop, LayoutGrid.OptInfoWidth, LayoutGrid.OptInfoHeight);
        chargeSectionLabel.ForeColor = AppTheme.SecondaryText;
        chargeSectionLabel.Font = PixelFont("Microsoft YaHei UI", subFontPx, FontStyle.Regular);
        chargeSectionLabel.Text = "  策略与模式修改立即写 EC；保养慢充降低充电支路功率";
        chargeDivider.Visible = false;
        chargeSectionLabel.TextAlign = ContentAlignment.MiddleLeft;

        // ---- 策略行（左标题 + 三按钮）----
        Place(strategyLabel, LayoutGrid.MarginX + 20, LayoutGrid.StrategyRowY + (LayoutGrid.SegmentHeight - 30) / 2, LayoutGrid.SectionTitleWidth, 30);
        strategyLabel.ForeColor = AppTheme.Text;
        strategyLabel.Font = PixelFont("Microsoft YaHei UI", subFontPx, FontStyle.Bold);
        strategyLabel.Text = "策略";
        ConfigureChoiceButton(strategyStandard, "标准", LayoutGrid.SegmentButtonX(0), LayoutGrid.StrategyRowY);
        ConfigureChoiceButton(strategyBalanced, "均衡", LayoutGrid.SegmentButtonX(1), LayoutGrid.StrategyRowY);
        ConfigureChoiceButton(strategyStationary, "保养慢充", LayoutGrid.SegmentButtonX(2), LayoutGrid.StrategyRowY);
        strategyStandard.Font = PixelFont("Microsoft YaHei UI", segFontPx, FontStyle.Bold);
        strategyBalanced.Font = PixelFont("Microsoft YaHei UI", segFontPx, FontStyle.Bold);
        strategyStationary.Font = PixelFont("Microsoft YaHei UI", segFontPx, FontStyle.Bold);
        strategyStandard.Clicked += async (_, _) => await ApplyChargeStrategyAsync(0);
        strategyBalanced.Clicked += async (_, _) => await ApplyChargeStrategyAsync(1);
        strategyStationary.Clicked += async (_, _) => await ApplyChargeStrategyAsync(2);
        strategyHint.Visible = false;

        // ---- 模式行 ----
        Place(modeLabel, LayoutGrid.MarginX + 20, LayoutGrid.ModeRowY + (LayoutGrid.SegmentHeight - 30) / 2, LayoutGrid.SectionTitleWidth, 30);
        modeLabel.ForeColor = AppTheme.Text;
        modeLabel.Font = PixelFont("Microsoft YaHei UI", subFontPx, FontStyle.Bold);
        modeLabel.Text = "模式";
        powerSectionLabel.Visible = false;
        powerDivider.Visible = false;
        ConfigureChoiceButton(modeOffice, "办公 25W", LayoutGrid.SegmentButtonX(0), LayoutGrid.ModeRowY);
        ConfigureChoiceButton(modeGaming, "游戏 45W", LayoutGrid.SegmentButtonX(1), LayoutGrid.ModeRowY);
        ConfigureChoiceButton(modeTurbo, "极速 65W", LayoutGrid.SegmentButtonX(2), LayoutGrid.ModeRowY);
        modeOffice.Font = PixelFont("Microsoft YaHei UI", segFontPx, FontStyle.Bold);
        modeGaming.Font = PixelFont("Microsoft YaHei UI", segFontPx, FontStyle.Bold);
        modeTurbo.Font = PixelFont("Microsoft YaHei UI", segFontPx, FontStyle.Bold);
        modeOffice.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Office);
        modeGaming.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Gaming);
        modeTurbo.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Turbo);
        modeHint.Visible = false;

        // ---- 滑条组：两列，标签在上滑条在下 ----
        Place(chargeLimitLabel, LayoutGrid.LeftSliderX, LayoutGrid.SliderLabelY, LayoutGrid.SliderColumnWidth, LayoutGrid.SliderLabelHeight);
        chargeLimitLabel.ForeColor = AppTheme.Text;
        chargeLimitLabel.Font = PixelFont("Microsoft YaHei UI", subFontPx, FontStyle.Bold);
        chargeLimitLabel.Text = "充电上限";
        Place(chargeLimitSlider, LayoutGrid.LeftSliderX, LayoutGrid.SliderY, LayoutGrid.SliderColumnWidth, LayoutGrid.SliderHeight);
        chargeLimitSlider.Minimum = 20;
        chargeLimitSlider.Maximum = 100;
        chargeLimitSlider.ValueChanged += (_, _) => chargeLimitLabel.Text = $"充电上限 {chargeLimitSlider.Value}%";
        chargeLimitSlider.ValueCommitted += async (_, _) => await ApplyChargeLimitAsync();

        Place(powerLimitLabel, LayoutGrid.RightSliderX, LayoutGrid.SliderLabelY, LayoutGrid.SliderColumnWidth, LayoutGrid.SliderLabelHeight);
        powerLimitLabel.ForeColor = AppTheme.Text;
        powerLimitLabel.Font = PixelFont("Microsoft YaHei UI", subFontPx, FontStyle.Bold);
        powerLimitLabel.Text = "功率上限";
        Place(powerLimitSlider, LayoutGrid.RightSliderX, LayoutGrid.SliderY, LayoutGrid.SliderColumnWidth, LayoutGrid.SliderHeight);
        powerLimitSlider.Minimum = 15;
        powerLimitSlider.Maximum = 65;
        powerLimitSlider.ValueChanged += (_, _) =>
        {
            powerLimitLabel.Text = $"功率上限 {powerLimitSlider.Value}W";
            UpdateActionButtonText();
        };
        powerLimitSlider.ValueCommitted += async (_, _) => await ApplyPowerLimitAsync();

        chargeLimitHint.Visible = false;
        powerLimitHint.Visible = false;

        // ---- 主按钮（DFM BtnOpt 几何：165,988,369×88）----
        Place(actionButton, LayoutGrid.ActionLeft, LayoutGrid.ActionTop, LayoutGrid.ActionWidth, LayoutGrid.ActionHeight);
        actionButton.BackColor = AppTheme.Background;
        actionButton.ForeColor = AppTheme.Text;
        actionButton.Font = PixelFont("Microsoft YaHei UI", btnFontPx, FontStyle.Bold);
        actionButton.Checked = true;
        actionButton.Text = "启用 45W 输入守护";
        actionButton.Clicked += async (_, _) =>
        {
            if (conflictTakeoverPending)
            {
                await ResolveConflictByTakeoverAsync();
                return;
            }

            await TogglePowerGuardAsync();
        };

        // ---- 状态栏（贴底）----
        Place(statusLine, LayoutGrid.StatusX, LayoutGrid.StatusTop, LayoutGrid.StatusWidth, LayoutGrid.StatusHeight);
        statusLine.Font = PixelFont("Microsoft YaHei UI", LayoutGrid.FontPx.Small, FontStyle.Regular);
        statusLine.ForeColor = AppTheme.SecondaryText;
        statusLine.BackColor = AppTheme.TitleBar;
        statusLine.BorderStyle = BorderStyle.FixedSingle;
        statusLine.Padding = new Padding(S(8), 0, S(8), 0);
        statusLine.TextAlign = ContentAlignment.MiddleLeft;
        statusLine.Text = "正在检查 EC 通道…";

        // 布局网格守恒断言（重叠/越界在启动时即暴露，不再靠肉眼）。
        string layoutIssues = LayoutGrid.Validate();
        DebugLog.Info(layoutIssues.Length == 0
            ? "布局网格校验通过（无重叠/越界）"
            : $"布局网格校验失败: {layoutIssues}");

        Controls.AddRange(new Control[]
        {
            progressRing,
            titleBar,
            ringCaption,
            usedCard,
            availableCard,
            statusCard,
            chargeDivider,
            chargeSectionLabel,
            strategyLabel,
            strategyStandard,
            strategyBalanced,
            strategyStationary,
            strategyHint,
            powerDivider,
            powerSectionLabel,
            modeLabel,
            modeOffice,
            modeGaming,
            modeTurbo,
            modeHint,
            chargeLimitLabel,
            chargeLimitSlider,
            chargeLimitHint,
            powerLimitLabel,
            powerLimitSlider,
            powerLimitHint,
            actionButton,
            statusLine,
        });

        settingsCache = startupSettings;
        chargeLimitSlider.Value = Math.Clamp(settingsCache.ChargeLimitPercent, 20, 100);
        chargeLimitLabel.Text = $"充电上限 {chargeLimitSlider.Value}%";
        powerLimitSlider.Value = Math.Clamp(settingsCache.PowerGuardLimit, 15, 65);
        powerLimitLabel.Text = $"功率上限 {powerLimitSlider.Value}W";
        UpdateActionButtonText();
        guardRequested = settingsCache.PowerGuardEnabled;
        lastAppliedChargeLimit = chargeLimitSlider.Value;
    }

    /// <summary>按 96DPI 基准字号生成像素级字体（pt≈px，与 Wise 像素分析一致）。</summary>
    private Font PixelFont(string family, float sizePx, FontStyle style) =>
        new(family, sizePx * uiScale, style, GraphicsUnit.Pixel);

    private void ConfigureChoiceButton(FoxButton button, string text, int x96, int y96)
    {
        button.Text = text;
        Place(button, x96, y96, LayoutGrid.SegmentButtonWidth, LayoutGrid.SegmentHeight);
        button.Font = PixelFont("Microsoft YaHei UI", 18F, FontStyle.Bold);
    }

    private void ConfigureTitleBarButton(Label button, string text, int x96, bool closeButton)
    {
        button.Text = text;
        PlaceIn(titleBar, button, x96, 0, 88, LayoutGrid.TitleBarHeight);
        button.Font = PixelFont("Segoe UI", 26F, FontStyle.Regular);
        button.ForeColor = AppTheme.SecondaryText;
        button.BackColor = AppTheme.TitleBar;
        button.TextAlign = ContentAlignment.MiddleCenter;
        button.Cursor = Cursors.Hand;
        button.MouseEnter += (_, _) =>
        {
            button.BackColor = closeButton ? AppTheme.BadRed : AppTheme.Border;
            button.ForeColor = AppTheme.Text;
        };
        button.MouseLeave += (_, _) =>
        {
            button.BackColor = AppTheme.TitleBar;
            button.ForeColor = AppTheme.SecondaryText;
        };
    }

    /// <summary>把占用进程列表压成短摘要（名称去重，最多 3 个）。</summary>
    private string DescribeConflicts()
    {
        IEnumerable<string> names = conflicts
            .Select(item => item.Split(" (PID")[0].Trim())
            .Select(Path.GetFileNameWithoutExtension)
            .Where(name => !string.IsNullOrWhiteSpace(name))
            .Select(name => name!)
            .Distinct(StringComparer.OrdinalIgnoreCase)
            .Take(3);
        return string.Join("/", names);
    }

    /// <summary>主操作按钮（守护开关）文案。</summary>
    private void UpdateActionButtonText()
    {
        if (conflictTakeoverPending)
        {
            actionButton.Text = $"结束 {conflicts.Count} 个占用进程并接管 EC";
        }
        else if (backendReady)
        {
            actionButton.Text = powerGuard is { IsRunning: true }
                ? $"关闭 {powerGuard.LimitWatts:F0}W 输入守护"
                : $"启用 {powerLimitSlider.Value}W 输入守护";
        }
        else if (conflicts.Count > 0)
        {
            actionButton.Text = "EC 被其他进程占用";
        }
        else
        {
            actionButton.Text = "需要安装 / 启动 WinRing0 驱动";
        }
    }

    private void HideToTray(bool showTip)
    {
        Hide();
        if (showTip)
        {
            trayIcon.ShowBalloonTip(1200, "无界14X 电池助手", "已最小化到托盘，后台守护仍在运行。", ToolTipIcon.Info);
        }
    }

    private void BeginWindowDrag(object? sender, MouseEventArgs e)
    {
        if (e.Button != MouseButtons.Left)
        {
            return;
        }

        ReleaseCapture();
        SendMessage(Handle, WmNcLButtonDown, HtCaption, IntPtr.Zero);
    }

    private void ConfigureTray()
    {
        trayStatusItem.Text = "45W 守护：未启动";
        ToolStripMenuItem showItem = new("显示主界面");
        showItem.Click += (_, _) => ShowFromTray();
        ToolStripMenuItem exitItem = new("退出（恢复电压）");
        exitItem.Click += (_, _) => ExitFromTray();
        trayMenu.Items.Add(showItem);
        trayMenu.Items.Add(trayStatusItem);
        trayMenu.Items.Add(new ToolStripSeparator());
        trayMenu.Items.Add(exitItem);
        trayMenu.BackColor = AppTheme.Card;
        trayMenu.ForeColor = AppTheme.Text;
        trayMenu.Renderer = new ToolStripProfessionalRenderer(new DarkColorTable());

        SetTrayIcon(AppTheme.IconBlue);
        trayIcon.Text = "无界14X 电池助手";
        trayIcon.ContextMenuStrip = trayMenu;
        trayIcon.DoubleClick += (_, _) => ShowFromTray();
        trayIcon.Visible = true;
    }

    private void ShowFromTray()
    {
        Show();
        WindowState = FormWindowState.Normal;
        Activate();
    }

    private void ExitFromTray()
    {
        allowClose = true;
        closing = true;
        Close();
    }

    private async Task InitializeBackendAsync()
    {
        if (lifetime.IsCancellationRequested)
        {
            return;
        }

        SetWriteControlsEnabled(false);
        statusLine.ForeColor = AppTheme.SecondaryText;
        statusLine.Text = "正在检查 EC 通道与并发占用…";

        conflicts = await Task.Run(ProcessProbe.FindConflictingProcesses);
        if (lifetime.IsCancellationRequested || IsDisposed)
        {
            return;
        }
        // 用户反馈 #2 改策：不再因占用进程锁死 EC（字典实测 charge_power_guard_40w.py
        // 与机械革命控制中心共存也能正常实现 40W/75% 上限）。
        // I2EC 自校验是权威裁决——对拍通过就继续，读数污染会在这里现形。
        if (conflicts.Count != 0)
        {
            DebugLog.Info($"检测到疑似 EC 占用进程 {conflicts.Count} 个: {string.Join(" | ", conflicts.Take(5))}");
            conflictTakeoverPending = true;
            refreshTimer.Stop();
            statusLine.ForeColor = AppTheme.WarnAmber;
            statusLine.Text = $"检测到 {conflicts.Count} 个疑似 EC 进程（{DescribeConflicts()}）· 继续运行，读数异常时请退出对方";
            actionButton.Text = $"结束 {conflicts.Count} 个占用进程并接管 EC";
            actionButton.Enabled = true;
            actionButton.Checked = true;
            actionButton.CheckedFill = AppTheme.BadRed;
            actionButton.CheckedBorder = AppTheme.BadRed;
            deviceLine.Text = "与其它 EC 工具共存 · 自校验裁决";
            SetTrayIcon(AppTheme.WarnAmber);
            // 不 return：继续走 Initialize→SelfValidate 链，自校验通过就正常用。
        }

        conflictingServices = await Task.Run(ProcessProbe.FindConflictingServices);
        if (lifetime.IsCancellationRequested || IsDisposed)
        {
            return;
        }
        if (conflictingServices.Count != 0)
        {
            transientStatusColor = AppTheme.WarnAmber;
            transientStatusMessage = $"检测到 GCUService（{conflictingServices.Count} 个）可能覆盖 EC 模式；请避免并行控制";
            deviceLine.Text = "检测到厂商控制中心 · 请避免并行控制";
        }

        bool initialized = await EnsureWinRing0DriverAsync();
        if (lifetime.IsCancellationRequested || IsDisposed)
        {
            return;
        }
        if (!initialized)
        {
            DebugLog.Error($"EC 后端不可用: {backend.LastError}");
            statusLine.ForeColor = AppTheme.BadRed;
            if (statusLine.Text.StartsWith("正在", StringComparison.Ordinal) || statusLine.Text.StartsWith("WinRing0", StringComparison.Ordinal))
            {
                statusLine.Text = $"EC 后端不可用：{backend.LastError}";
            }
            actionButton.Text = "需要安装 / 启动 WinRing0 驱动";
            actionButton.CheckedFill = AppTheme.AccentButton;
            actionButton.CheckedBorder = AppTheme.AccentButtonBorder;
            SetTrayIcon(AppTheme.BadRed);
            return;
        }

        bool selfValidationPassed = await Task.Run(backend.SelfValidate);
        if (lifetime.IsCancellationRequested || IsDisposed)
        {
            return;
        }
        backendReady = selfValidationPassed;
        DebugLog.Info($"I2EC 自校验: {(selfValidationPassed ? "PASS" : "FAIL - " + backend.LastError)}");
        UpdateChannelStatus();
        if (!selfValidationPassed)
        {
            conflictTakeoverPending = false;
            actionButton.CheckedFill = AppTheme.AccentButton;
            actionButton.CheckedBorder = AppTheme.AccentButtonBorder;
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"I2EC 自校验失败，高地址功能已锁定：{backend.LastError}";
            actionButton.Text = "EC 安全校验未通过";
            SetTrayIcon(AppTheme.BadRed);
        }
        else
        {
            // 自校验通过 = 与占用进程共存被实测数据背书，接管按钮复位为守护开关。
            conflictTakeoverPending = false;
            actionButton.CheckedFill = AppTheme.AccentButton;
            actionButton.CheckedBorder = AppTheme.AccentButtonBorder;
            SetWriteControlsEnabled(Environment.IsPrivilegedProcess);
            if (!Environment.IsPrivilegedProcess)
            {
                statusLine.ForeColor = AppTheme.WarnAmber;
                statusLine.Text = "当前为非管理员权限：仅允许读取，控制功能已锁定";
            }
            await LoadInitialChoicesAsync();
            if (lifetime.IsCancellationRequested || IsDisposed)
            {
                return;
            }

            // The trigger byte is volatile across a real EC power loss.  Only
            // repair it when the user previously enabled the feature; first
            // launch remains strictly read-only until the user commits a
            // setting.
            ChargeLimitState chargeState = await Task.Run(backend.ReadChargeLimitState);
            if (lifetime.IsCancellationRequested || IsDisposed)
            {
                return;
            }
            bool chargeStateMatchesSettings =
                chargeState.TargetPercent == chargeLimitSlider.Value &&
                chargeState.TriggerHeld &&
                chargeState.GateEnabled;
            bool? adapterOnline = await Task.Run(backend.ReadAdapterOnline);
            if (!settingsCache.ChargeLimitEnabled || chargeStateMatchesSettings)
            {
                chargeLimitRestorePending = false;
            }
            else if (adapterOnline == true && Environment.IsPrivilegedProcess)
            {
                bool restored = await RestoreChargeLimitAsync();
                chargeLimitRestorePending = !restored;
                nextChargeLimitRestoreUtc = restored
                    ? DateTime.MinValue
                    : DateTime.UtcNow.AddSeconds(10);
                if (!restored)
                {
                    // Do not silently start a previously persisted guard while
                    // the native charge-limit gate is known to be out of sync.
                    // The pending restore remains eligible for a later stable
                    // retry, and the user can explicitly start the guard again.
                    guardRequested = false;
                    SaveSettings();
                }
            }
            else
            {
                chargeLimitRestorePending = true;
                nextChargeLimitRestoreUtc = DateTime.UtcNow.AddSeconds(10);
                statusLine.ForeColor = AppTheme.WarnAmber;
                statusLine.Text = adapterOnline == false
                    ? "充电上限 gate 待适配器接入后自动恢复"
                    : "无法确认适配器状态，暂缓恢复充电上限";
            }

            if (guardRequested && Environment.IsPrivilegedProcess)
            {
                await StartPowerGuardAsync();
            }
            else if (guardRequested)
            {
                statusLine.ForeColor = AppTheme.WarnAmber;
                statusLine.Text = "已保存守护配置；请以管理员权限重新启动以恢复守护";
            }
        }

        refreshTimer.Start();
        DebugLog.Info("初始化完成，监控定时器已启动");
        await RefreshStatusAsync();
    }

    private void SetWriteControlsEnabled(bool enabled)
    {
        bool canWrite = enabled && backendReady;
        advancedButton.Enabled = canWrite;
        chargeLimitSlider.Enabled = canWrite;
        powerLimitSlider.Enabled = canWrite;
        actionButton.Enabled = canWrite;
        strategyStandard.Enabled = canWrite;
        strategyBalanced.Enabled = canWrite;
        strategyStationary.Enabled = canWrite;
        modeOffice.Enabled = canWrite;
        modeGaming.Enabled = canWrite;
        modeTurbo.Enabled = canWrite;
    }

    private async Task LoadInitialChoicesAsync()
    {
        byte? strategy = await Task.Run(backend.ReadChargeStrategy);
        byte? mode = await Task.Run(backend.ReadPerformanceMode);
        currentStrategy = strategy;
        currentMode = mode;
        SyncChoiceButtons();
    }

    private void SyncChoiceButtons()
    {
        strategyStandard.Checked = currentStrategy == 0;
        strategyBalanced.Checked = currentStrategy == 1;
        strategyStationary.Checked = currentStrategy == 2;
        modeOffice.Checked = currentMode == (byte)PerformanceMode.Office;
        modeGaming.Checked = currentMode == (byte)PerformanceMode.Gaming;
        modeTurbo.Checked = currentMode == (byte)PerformanceMode.Turbo;
    }

    private async Task ApplyChargeStrategyAsync(byte strategy)
    {
        if (operationBusy || !backendReady)
        {
            return;
        }

        operationBusy = true;
        try
        {
            statusLine.ForeColor = AppTheme.SecondaryText;
            statusLine.Text = "正在写入充电策略…";
            EcWriteResult result = await Task.Run(() => backend.SetChargeStrategy(strategy));
            statusLine.ForeColor = result.Success ? AppTheme.OkGreen : AppTheme.BadRed;
            statusLine.Text = result.Success
                ? $"充电策略已应用：{StrategyName(strategy)}"
                : $"充电策略失败：{result.Message}";
            if (result.Success)
            {
                currentStrategy = strategy;
                SyncChoiceButtons();
            }
        }
        catch (Exception exception)
        {
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"充电策略失败：{exception.Message}";
        }
        finally
        {
            operationBusy = false;
        }
    }

    private static string StrategyName(byte strategy) => strategy switch
    {
        0 => "标准",
        1 => "均衡",
        2 => "保养慢充（stationary）",
        _ => $"档位 {strategy}",
    };

    private async Task ApplyPerformanceModeAsync(byte mode)
    {
        if (operationBusy || !backendReady)
        {
            return;
        }

        operationBusy = true;
        try
        {
            statusLine.ForeColor = AppTheme.SecondaryText;
            statusLine.Text = "正在写入性能模式…";
            EcWriteResult result = await Task.Run(() => backend.SetPerformanceMode(mode));
            statusLine.ForeColor = result.Success ? AppTheme.OkGreen : AppTheme.BadRed;
            statusLine.Text = result.Success
                ? $"性能模式已应用：{PerformanceModeName(mode)}（仅插电生效）"
                : $"性能模式失败：{result.Message}";
            if (result.Success)
            {
                currentMode = mode;
                SyncChoiceButtons();
            }
        }
        catch (Exception exception)
        {
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"性能模式失败：{exception.Message}";
        }
        finally
        {
            operationBusy = false;
        }
    }

    private static string PerformanceModeName(byte mode) => mode switch
    {
        (byte)PerformanceMode.Office => "办公 25W",
        (byte)PerformanceMode.Gaming => "游戏 45W",
        (byte)PerformanceMode.Turbo => "极速 65W",
        _ => $"模式 0x{mode:X2}",
    };

    private async Task ApplyChargeLimitAsync()
    {
        if (operationBusy || !backendReady || !backend.IsI2ecTrusted)
        {
            return;
        }

        int requestedTarget = chargeLimitSlider.Value;
        if (!settingsCache.ChargeLimitEnabled)
        {
            DialogResult confirmation = MessageBox.Show(
                this,
                $"将设置充电上限为 {requestedTarget}%。\n\n" +
                "该操作会写入目标值并保持 EC gate 触发状态（0x07C3=0x04），" +
                "系统会在回读 target、trigger 和 gate 全部成功后才报告完成。\n\n继续吗？",
                "确认启用充电上限",
                MessageBoxButtons.YesNo,
                MessageBoxIcon.Warning,
                MessageBoxDefaultButton.Button2);
            if (confirmation != DialogResult.Yes)
            {
                chargeLimitSlider.Value = lastAppliedChargeLimit;
                return;
            }
        }

        operationBusy = true;
        int target = requestedTarget;
        statusLine.ForeColor = AppTheme.SecondaryText;
        statusLine.Text = $"正在写入充电上限 {target}%…";
        try
        {
            EcWriteResult result = await Task.Run(() => backend.SetChargeLimit((byte)target));
            statusLine.ForeColor = result.Success ? AppTheme.OkGreen : AppTheme.BadRed;
            statusLine.Text = result.Success
                ? $"充电上限已应用：{result.Message}"
                : $"充电上限失败：{result.Message}";
            if (result.Success)
            {
                settingsCache = settingsCache with { ChargeLimitEnabled = true };
                lastAppliedChargeLimit = target;
                chargeLimitRestorePending = false;
                nextChargeLimitRestoreUtc = DateTime.MinValue;
                powerGuard?.SetSocLimitPercent(target < 100 ? (byte)target : null);
                SaveSettings();
            }
            else
            {
                chargeLimitSlider.Value = lastAppliedChargeLimit;
            }
        }
        catch (Exception exception)
        {
            chargeLimitSlider.Value = lastAppliedChargeLimit;
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"充电上限失败：{exception.Message}";
            DebugLog.Error($"充电上限失败: {exception}");
        }
        finally
        {
            operationBusy = false;
        }
    }

    private async Task<bool> RestoreChargeLimitAsync()
    {
        if (operationBusy || !backendReady || !backend.IsI2ecTrusted)
        {
            return false;
        }

        operationBusy = true;
        try
        {
            byte target = (byte)chargeLimitSlider.Value;
            statusLine.ForeColor = AppTheme.SecondaryText;
            statusLine.Text = $"检测到充电 gate 未启用，正在恢复 {target}% 上限…";
            EcWriteResult result = await Task.Run(() => backend.SetChargeLimit(target));
            statusLine.ForeColor = result.Success ? AppTheme.OkGreen : AppTheme.BadRed;
            statusLine.Text = result.Success ? $"充电上限已恢复：{result.Message}" : $"充电上限恢复失败：{result.Message}";
            if (result.Success)
            {
                settingsCache = settingsCache with { ChargeLimitEnabled = true };
                chargeLimitRestorePending = false;
                nextChargeLimitRestoreUtc = DateTime.MinValue;
                powerGuard?.SetSocLimitPercent(target < 100 ? target : null);
                SaveSettings();
                return true;
            }

            return false;
        }
        catch (Exception exception)
        {
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"充电上限恢复失败：{exception.Message}";
            return false;
        }
        finally
        {
            operationBusy = false;
        }
    }
    private async Task TogglePowerGuardAsync()
    {
        if (operationBusy || !backendReady)
        {
            return;
        }

        operationBusy = true;
        try
        {
            if (powerGuard is { IsRunning: true })
            {
                PowerGuard stoppedGuard = powerGuard;
                await stoppedGuard.StopAsync();
                stoppedGuard.Dispose();
                bool restored = stoppedGuard.StopRestored;
                bool preservedNativeGate = stoppedGuard.NativeGatePreservedOnStop;
                powerGuard = null;
                guardRequested = false;
                UpdateActionButtonText();
                statusLine.ForeColor = restored ? AppTheme.SecondaryText : AppTheme.BadRed;
                statusLine.Text = preservedNativeGate
                    ? $"{powerLimitSlider.Value}W 输入守护已关闭（保留 EC 充电上限 gate）"
                    : restored
                        ? $"{powerLimitSlider.Value}W 输入守护已关闭（电压已恢复）"
                        : $"{powerLimitSlider.Value}W 输入守护已关闭，但正常电压恢复失败；请保持适配器在线后重试";
            }
            else
            {
                if (powerGuard is not null)
                {
                    PowerGuard staleGuard = powerGuard;
                    powerGuard = null;
                    await Task.Run(staleGuard.Dispose);
                }

                powerGuard = new PowerGuard(backend, CreateGuardOptions());
                bool started = await powerGuard.StartAsync();
                guardRequested = started;
                if (!started)
                {
                    powerGuard.Dispose();
                    powerGuard = null;
                }

                UpdateActionButtonText();
                statusLine.ForeColor = started ? AppTheme.OkGreen : AppTheme.BadRed;
                statusLine.Text = powerGuard is null
                    ? $"{powerLimitSlider.Value}W 守护启动失败"
                    : powerGuard.Report.Message;
            }

            SaveSettings();
        }
        catch (Exception exception)
        {
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"功率守护操作失败：{exception.Message}";
            DebugLog.Error($"功率守护操作失败: {exception}");
        }
        finally
        {
            operationBusy = false;
        }
    }

    private PowerGuardOptions CreateGuardOptions()
    {
        // 充电上限滑条（两步触发）为 EC 主方案；同时把同一 SOC 作为守护兜底（双保险）。
        byte? socLimit = settingsCache.ChargeLimitEnabled && chargeLimitSlider.Value < 100
            ? (byte)chargeLimitSlider.Value
            : null;
        return new PowerGuardOptions
        {
            LimitWatts = powerLimitSlider.Value,
            SocLimitPercent = socLimit,
        };
    }

    private async Task ApplyPowerLimitAsync()
    {
        if (operationBusy || !backendReady)
        {
            return;
        }

        operationBusy = true;
        try
        {
            int target = powerLimitSlider.Value;
            if (powerGuard is { IsRunning: true })
            {
                powerGuard.SetLimitWatts(target);
                powerGuard.MarkConfigurationChanged();
                statusLine.ForeColor = AppTheme.OkGreen;
                statusLine.Text = $"守护功率上限已动态调整为 {target}W";
            }
            else
            {
                statusLine.ForeColor = AppTheme.SecondaryText;
                statusLine.Text = $"功率上限已设为 {target}W（点击下方按钮启动守护）";
            }

            UpdateActionButtonText();
            SaveSettings();
        }
        finally
        {
            operationBusy = false;
        }
    }

    private async Task StartPowerGuardAsync()
    {
        if (!backendReady || powerGuard is { IsRunning: true })
        {
            return;
        }

        powerGuard = new PowerGuard(backend, CreateGuardOptions());
        bool started = await powerGuard.StartAsync();
        if (!started)
        {
            powerGuard.Dispose();
            powerGuard = null;
            guardRequested = false;
        }

        UpdateActionButtonText();
        statusLine.ForeColor = started ? AppTheme.OkGreen : AppTheme.BadRed;
        statusLine.Text = powerGuard?.Report.Message ?? $"{powerLimitSlider.Value}W 守护启动失败";
        SaveSettings();
    }

    /// <summary>
    /// 用户反馈 #4：检测到其它 EC/控制中心进程时，经用户确认后结束进程/停止服务，
    /// 让本工具独占 EC（dominate）。保守策略：
    ///  - 服务（GCUService 等）→ sc stop + 禁用启动类型？否：只 stop 不改启动类型，
    ///    重启后系统恢复原状，避免永久破坏厂商功能；
    ///  - 进程（GCUBridge/OSDTpDetect 等）→ 先 CloseMainWindow 礼貌关闭，3 秒后仍存活才 Kill；
    ///  - 只处理 ProcessProbe 报告出来的名单，绝不扩大范围；
    ///  - 任一步失败即中止并提示，不会带着残留占用强行初始化 EC。
    /// </summary>
    private async Task ResolveConflictByTakeoverAsync()
    {
        if (operationBusy)
        {
            return;
        }

        DialogResult confirmation = MessageBox.Show(
            this,
            "以下进程/服务正在访问本机 EC，可能与本工具冲突：\n\n" +
            string.Join("\n", conflicts.Concat(conflictingServices).Take(8).Select(item => "  · " + item)) +
            "\n\n将尝试停止这些服务并结束这些进程，随后本工具将独占 EC 控制。\n\n" +
            "注意：结束 Control Center 后风扇/灯光等厂商功能将暂时失效，重启电脑后自动恢复。\n\n继续吗？",
            "接管 EC 控制权",
            MessageBoxButtons.YesNo,
            MessageBoxIcon.Warning,
            MessageBoxDefaultButton.Button2);
        if (confirmation != DialogResult.Yes)
        {
            return;
        }

        operationBusy = true;
        statusLine.ForeColor = AppTheme.SecondaryText;
        statusLine.Text = "正在停止占用进程/服务…";
        try
        {
            (int stopped, int failed) = await Task.Run(ProcessProbe.StopConflictingControllers);
            if (failed > 0)
            {
                statusLine.ForeColor = AppTheme.BadRed;
                statusLine.Text = $"接管未完成：{failed} 个占用项停止失败（可能需要管理员权限），请手动处理后重试";
                return;
            }

            statusLine.ForeColor = AppTheme.SecondaryText;
            statusLine.Text = $"已停止 {stopped} 个占用项，正在重新初始化 EC 通道…";
            conflictTakeoverPending = false;
            actionButton.CheckedFill = AppTheme.AccentButton;
            actionButton.CheckedBorder = AppTheme.AccentButtonBorder;
            await Task.Delay(1500);
            await InitializeBackendAsync();
        }
        catch (Exception exception)
        {
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"接管失败：{exception.Message}";
        }
        finally
        {
            operationBusy = false;
            UpdateActionButtonText();
        }
    }

    /// <summary>
    /// 用户反馈 #2：发布版内嵌 WinRing0x64.sys；若服务未加载（重启后服务丢失，
    /// 见 TRAPS §驱动生命周期），以管理员身份自动重装并启动，再继续初始化。
    /// </summary>
    private async Task<bool> EnsureWinRing0DriverAsync()
    {
        // 先按当前状态尝试一次（服务已在跑时零成本）。
        if (backend.Initialize())
        {
            return true;
        }

        if (!Environment.IsPrivilegedProcess)
        {
            statusLine.ForeColor = AppTheme.WarnAmber;
            statusLine.Text = "WinRing0 驱动未加载且当前非管理员权限；请右键『以管理员身份运行』";

            return false;
        }

        statusLine.ForeColor = AppTheme.SecondaryText;
        statusLine.Text = "正在释放并安装内嵌 WinRing0 驱动…";
        string? driverPath = await Task.Run(DriverBroker.ExtractEmbeddedDriverAsync);
        if (driverPath is null)
        {
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"释放内嵌驱动失败：{DriverBroker.LastError}";
            return false;
        }

        statusLine.ForeColor = AppTheme.SecondaryText;
        statusLine.Text = "正在加载 WinRing0 服务…";
        bool installed = await Task.Run(() => DriverBroker.EnsureServiceRunning(driverPath));
        if (!installed)
        {
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"WinRing0 服务加载失败：{DriverBroker.LastError}";
            return false;
        }

        bool initialized = await Task.Run(backend.Initialize);
        if (!initialized)
        {
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"驱动已加载但 EC 后端仍不可用：{backend.LastError}";
        }

        return initialized;
    }

    private async Task RefreshStatusAsync()
    {
        if (lifetime.IsCancellationRequested || IsDisposed)
        {
            return;
        }

        // 快照读取约 5s（多寄存器 × 250ms 节流），未完成前不派发下一轮，避免任务堆积。
        if (refreshing)
        {
            return;
        }

        refreshing = true;
        try
        {
            await RefreshStatusCoreAsync();
        }
        catch (Exception exception)
        {
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"刷新失败：{exception.Message}";
            DebugLog.Error($"刷新失败: {exception}");
        }
        finally
        {
            refreshing = false;
        }
    }

    private async Task RefreshStatusCoreAsync()
    {
        if (DateTime.UtcNow < powerEventCooldownUntil)
        {
            statusLine.ForeColor = AppTheme.SecondaryText;
            statusLine.Text = $"检测到电源事件，EC 访问冷却至 {powerEventCooldownUntil.ToLocalTime():HH:mm:ss}";
            return;
        }

        EcSnapshot? snapshotForRestore = null;
        if (backend.HasAcpiChannel || backend.IsI2ecTrusted)
        {
            EcSnapshot snapshot = await Task.Run(backend.ReadSnapshot);
            snapshotForRestore = snapshot;
            double limit = powerGuard?.LimitWatts ?? 45D;
            progressRing.SetValues(
                snapshot.Rsoc,
                snapshot.ChargeWatts,
                limit,
                snapshot.CurrentMa.HasValue && snapshot.CurrentMa.Value > 0);
            progressRing.Invalidate();

            usedCard.ForeColor = AppTheme.Text;
            usedCard.Text = $"  电量：{FormatPercent(snapshot.Rsoc)}  ·  电压：{FormatMillivolts(snapshot.VoltageMv)}\n" +
                $"  温度：{FormatTemperature(snapshot.BatteryTemperatureTenthsKelvin)}  ·  健康度：{FormatHealth(snapshot)}";
            availableCard.Text = $"  充电功率：{FormatWatts(snapshot.ChargeWatts)}  ·  电流：{FormatCurrent(snapshot.CurrentMa)}\n" +
                $"  设计容量：{FormatCapacity(snapshot.DesignCapacityMah)}  ·  循环：{(snapshot.CycleCount.HasValue ? $"{snapshot.CycleCount.Value:N0} 次" : "—")}";
            UpdateStatusCard(snapshot);
        }

        ReconcileGuardLifecycle();

        if (transientStatusMessage is not null && powerGuard is not { IsRunning: true })
        {
            statusLine.ForeColor = transientStatusColor;
            statusLine.Text = transientStatusMessage;
        }
        else if (powerGuard is { IsRunning: true })
        {
            PowerGuardReport report = powerGuard.Report;
            statusLine.ForeColor = report.State == PowerGuardState.WaitingForRescue ? AppTheme.WarnAmber : AppTheme.OkGreen;
            (double hysteresis, int sampleInterval) = powerGuard.Timing;
            statusLine.Text = $"{powerGuard.LimitWatts:F0}W 守护 · 滞回 {hysteresis:F0}W · {sampleInterval}ms · {report.Message}";
            SetTrayIcon(report.State == PowerGuardState.WaitingForRescue ? AppTheme.WarnAmber : AppTheme.OkGreen);
            trayStatusItem.Text = conflictingServices.Count == 0
                ? $"{powerGuard.LimitWatts:F0}W 守护：运行中"
                : $"{powerGuard.LimitWatts:F0}W 守护：运行中 · GCUService ⚠";
        }
        else
        {
            trayStatusItem.Text = $"{powerLimitSlider.Value}W 守护：未启动";
            SetTrayIcon(backend.IsI2ecTrusted ? AppTheme.IconBlue : AppTheme.SecondaryText);
            if (transientStatusMessage is null && statusLine.ForeColor != AppTheme.BadRed && statusLine.ForeColor != AppTheme.WarnAmber)
            {
                UpdateChannelStatus();
            }
        }

        if (chargeLimitRestorePending &&
            settingsCache.ChargeLimitEnabled &&
            backendReady &&
            backend.IsI2ecTrusted &&
            Environment.IsPrivilegedProcess &&
            DateTime.UtcNow >= nextChargeLimitRestoreUtc &&
            (powerGuard is null || powerGuard.IsRunning) &&
            !operationBusy)
        {
            // Use the already-read power-source bit from this snapshot.  The
            // actual restore method performs its own READ/JUDGE/WRITE/WAIT/
            // VERIFY transaction before touching either charge-limit register.
            bool adapterOnline = false;
            if (snapshotForRestore?.PowerSourceRaw is byte powerRaw)
            {
                adapterOnline = (powerRaw & 0x01) != 0;
            }

            if (adapterOnline)
            {
                bool restored = await RestoreChargeLimitAsync();
                chargeLimitRestorePending = !restored;
                nextChargeLimitRestoreUtc = restored
                    ? DateTime.MinValue
                    : DateTime.UtcNow.AddSeconds(10);
            }
        }
    }

    private void ReconcileGuardLifecycle()
    {
        if (powerGuard is not null && !powerGuard.IsRunning && guardRequested && !operationBusy)
        {
            // A worker that exits unexpectedly must not leave the persisted
            // setting claiming that the 45W guard is still active.
            guardRequested = false;
            transientStatusColor = AppTheme.WarnAmber;
            transientStatusMessage = "功率守护线程已停止，请检查状态后重新启动";
            SaveSettings();
        }

        UpdateActionButtonText();
    }

    private void UpdateStatusCard(EcSnapshot snapshot)
    {
        bool apOnline = snapshot.ApExistRaw.HasValue && (snapshot.ApExistRaw.Value & 0x01) != 0;
        bool acOnline = snapshot.PowerSourceRaw.HasValue
            ? (snapshot.PowerSourceRaw.Value & 0x01) != 0
            : apOnline;
        int? adapterLevel = snapshot.AdapterLevelRaw.HasValue ? (snapshot.AdapterLevelRaw.Value >> 3) & 0x0F : null;
        bool reachedLimit = acOnline && snapshot.GateRaw.HasValue &&
                            (snapshot.GateRaw.Value & 0x04) != 0 &&
                            (snapshot.CurrentMa ?? 0) == 0;

        // 0x0494 偶尔镜像 RSOC 造成假告警：连续 3 次非零才判定为真告警。
        bool rawAlert = snapshot.BatteryAlert.HasValue && snapshot.BatteryAlert.Value != 0;
        consecutiveAlerts = rawAlert ? consecutiveAlerts + 1 : 0;
        bool batteryAlert = consecutiveAlerts >= 3;

        if (batteryAlert)
        {
            statusCard.ForeColor = AppTheme.BadRed;
            statusCard.Text = $"  电池告警：0x{snapshot.BatteryAlert!.Value:X2}  ·  适配器：{FormatAdapterLevel(adapterLevel)}";
            return;
        }

        if (acOnline && adapterLevel == 0 && (snapshot.CurrentMa ?? 0) == 0 && !batteryAlert)
        {
            statusCard.ForeColor = AppTheme.WarnAmber;
            statusCard.Text = "  ⚠ 疑似线缆 e-marker 锁死：请换线或拔充电头 30 秒再插回";
            return;
        }

        statusCard.ForeColor = AppTheme.Text;
        statusCard.Text = reachedLimit
            ? $"  适配器：{FormatAdapterLevel(adapterLevel)}  ·  {FormatApState(acOnline)}  ·  已达上限停充（Windows：已接通电源）"
            : $"  适配器：{FormatAdapterLevel(adapterLevel)}  ·  {FormatApState(acOnline)}  ·  告警：无";
    }

    private void UpdateChannelStatus()
    {
        string channels = $"ACPIDriver {(backend.HasAcpiChannel ? "✓" : "×")} | WinRing0 {(backend.HasI2ecChannel ? "✓" : "×")}";
        string trust = backend.IsI2ecTrusted ? "I2EC 可信" : "I2EC 未验证";
        string service = conflictingServices.Count == 0
            ? "GCUService 未检测"
            : $"GCUService ⚠ {conflictingServices.Count} 个运行中";
        statusLine.ForeColor = backend.IsI2ecTrusted ? AppTheme.OkGreen : AppTheme.SecondaryText;
        statusLine.Text = $"{channels} · {trust} · {service} · 状态 {backend.Status}";
    }

    private static AppSettings LoadSettings()
    {
        try
        {
            if (!File.Exists(ConfigPath))
            {
                return new AppSettings();
            }

            return JsonSerializer.Deserialize<AppSettings>(File.ReadAllText(ConfigPath)) ?? new AppSettings();
        }
        catch
        {
            return new AppSettings();
        }
    }

    private void SaveSettings()
    {
        try
        {
            Directory.CreateDirectory(Path.GetDirectoryName(ConfigPath)!);
            AppSettings settings = new()
            {
                // 保留用户手写的 UiScale 覆盖（SaveSettings 不产生该字段，
                // 只在用户手动编辑 settings.json 时出现）。
                UiScale = settingsCache.UiScale,
                ChargeLimitPercent = chargeLimitSlider.Value,
                ChargeLimitEnabled = settingsCache.ChargeLimitEnabled,
                PowerGuardEnabled = guardRequested,
                PowerGuardLimit = powerLimitSlider.Value,
            };
            File.WriteAllText(ConfigPath, JsonSerializer.Serialize(settings, new JsonSerializerOptions { WriteIndented = true }));
        }
        catch
        {
            // Configuration persistence is best effort; EC control remains gated by validation.
        }
    }

    private static string FormatPercent(byte? value) => value.HasValue ? $"{value.Value}%" : "—";

    private static string FormatMillivolts(int? value) => value.HasValue ? $"{value.Value:N0} mV" : "—";

    private static string FormatWatts(double? value) => value.HasValue ? $"{value.Value.ToString("F1", CultureInfo.CurrentCulture)} W" : "—";

    private static string FormatCurrent(int? value) => value.HasValue ? $"{value.Value:N0} mA" : "—";

    private static string FormatTemperature(int? tenthsKelvin)
    {
        if (!tenthsKelvin.HasValue)
        {
            return "—";
        }

        // The EC register map defines the raw unit as 0.1 K with an offset of
        // 273.2 K (2732 raw), so keep the same conversion as the reference
        // tools rather than silently mixing a 273.15 approximation.
        double celsius = tenthsKelvin.Value / 10.0 - 273.2;
        return $"{celsius.ToString("F1", CultureInfo.CurrentCulture)}°C";
    }

    private static string FormatCapacity(int? mah) => mah.HasValue ? $"{mah.Value:N0} mAh" : "—";

    private static string FormatHealth(EcSnapshot snapshot)
    {
        if (!snapshot.FullChargeCapacityMah.HasValue || !snapshot.DesignCapacityMah.HasValue || snapshot.DesignCapacityMah.Value == 0)
        {
            return "—";
        }

        double health = snapshot.FullChargeCapacityMah.Value * 100.0 / snapshot.DesignCapacityMah.Value;
        return $"{health.ToString("F0", CultureInfo.CurrentCulture)}%";
    }

    private static string FormatAdapterLevel(int? level)
    {
        if (!level.HasValue || level.Value == 0)
        {
            return "未识别";
        }

        return level switch
        {
            1 => "65W 级",
            2 => "90W 级",
            3 => "100W 级",
            _ => $"等级 {level.Value}",
        };
    }

    private static string FormatApState(bool apOnline) => apOnline ? "AC 在线" : "电池模式";

    protected override void OnPaintBackground(PaintEventArgs e)
    {
        e.Graphics.Clear(BackColor);
    }

    protected override void WndProc(ref Message message)
    {
        if (message.Msg == WmPowerBroadcast)
        {
            int eventCode = message.WParam.ToInt32();
            if (eventCode == PbtApMpowerStatusChange ||
                eventCode == PbtApMresumeAutomatic ||
                eventCode == PbtPowerSettingChange)
            {
                // 安全铁律：拔/插电源后冻结 EC 访问 10 秒（防假数据/写入碰撞/蓝屏）。
                backend.EnterPowerEventCooldown(10);
                powerEventCooldownUntil = DateTime.UtcNow.AddSeconds(10);
                powerGuard?.ResetVoltageBaseline();
                if (settingsCache.ChargeLimitEnabled)
                {
                    // 0x07C3 is volatile across a real power transition.  Do
                    // not write during the cooldown; queue a re-application for
                    // the first stable post-attach snapshot instead.
                    chargeLimitRestorePending = true;
                    nextChargeLimitRestoreUtc = powerEventCooldownUntil;
                }
                if (statusLine.ForeColor == AppTheme.SecondaryText || statusLine.ForeColor == AppTheme.OkGreen)
                {
                    statusLine.ForeColor = AppTheme.SecondaryText;
                    statusLine.Text = "检测到电源事件，EC 访问冷却 10 秒…";
                }
            }
        }

        base.WndProc(ref message);
    }

    protected override void OnFormClosing(FormClosingEventArgs e)
    {
        if (!allowClose && !closing && e.CloseReason == CloseReason.UserClosing)
        {
            // 守护依赖进程存活：关窗 = 缩到托盘继续守护。
            e.Cancel = true;
            HideToTray(showTip: true);
            return;
        }

        base.OnFormClosing(e);
    }

    protected override void OnFormClosed(FormClosedEventArgs e)
    {
        closing = true;
        lifetime.Cancel();
        refreshTimer.Stop();
        if (powerGuard is not null)
        {
            powerGuard.Dispose();
            powerGuard = null;
        }
        trayMenu.Dispose();
        trayIcon.Visible = false;
        trayIcon.Dispose();
        trayImage?.Dispose();
        trayImage = null;
        backend.Dispose();
        base.OnFormClosed(e);
    }

    [DllImport("user32.dll", SetLastError = true)]
    private static extern bool DestroyIcon(IntPtr handle);

    [DllImport("user32.dll")]
    private static extern bool ReleaseCapture();

    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    private static extern IntPtr SendMessage(IntPtr handle, int message, IntPtr wParam, IntPtr lParam);

    private void SetTrayIcon(Color fill)
    {
        if (closing)
        {
            return;
        }

        Icon next = CreateTrayIcon(fill);
        Icon? previous = trayImage;
        trayImage = next;
        trayIcon.Icon = next;
        previous?.Dispose();
    }

    private static Icon CreateTrayIcon(Color fill)
    {
        using Bitmap bitmap = new(32, 32);
        using (Graphics graphics = Graphics.FromImage(bitmap))
        {
            graphics.SmoothingMode = System.Drawing.Drawing2D.SmoothingMode.AntiAlias;
            graphics.Clear(Color.Transparent);
            using SolidBrush bodyBrush = new(AppTheme.Card);
            using SolidBrush fillBrush = new(fill);
            using SolidBrush capBrush = new(AppTheme.Border);
            graphics.FillRectangle(bodyBrush, 7, 8, 17, 16);
            graphics.FillRectangle(fillBrush, 9, 10, 13, 12);
            graphics.FillRectangle(capBrush, 24, 12, 3, 8);
        }

        IntPtr handle = bitmap.GetHicon();
        try
        {
            using Icon icon = Icon.FromHandle(handle);
            return (Icon)icon.Clone();
        }
        finally
        {
            DestroyIcon(handle);
        }
    }

    private void OpenAdvancedSettings()
    {
        using AdvancedSettingsForm dialog = new(backend, uiScale);
        dialog.ShowDialog(this);
        UpdateChannelStatus();
        Refresh();
    }

    private sealed class DarkColorTable : ProfessionalColorTable
    {
        public override Color MenuItemSelected => AppTheme.Border;
        public override Color MenuItemBorder => AppTheme.Border;
        public override Color ToolStripDropDownBackground => AppTheme.Card;
        public override Color ImageMarginGradientBegin => AppTheme.Card;
        public override Color ImageMarginGradientMiddle => AppTheme.Card;
        public override Color ImageMarginGradientEnd => AppTheme.Card;
        public override Color MenuBorder => AppTheme.Border;
    }
}

internal sealed record AppSettings
{
    /// <summary>UI 缩放覆盖。null=自动（min(DPI比,1.5)）；例如 2.0 更大 / 1.25 更小。</summary>
    public float? UiScale { get; set; }
    public int ChargeLimitPercent { get; set; } = 80;
    public bool ChargeLimitEnabled { get; set; }
    public bool PowerGuardEnabled { get; set; }
    public int PowerGuardLimit { get; set; } = 45;
}
