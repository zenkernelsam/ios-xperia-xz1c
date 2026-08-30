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
    private readonly PillButton actionButton = new();
    private readonly PillButton advancedButton = new();
    private readonly PillButton strategyStandard = new();
    private readonly PillButton strategyBalanced = new();
    private readonly PillButton strategyStationary = new();
    private readonly PillButton modeOffice = new();
    private readonly PillButton modeGaming = new();
    private readonly PillButton modeTurbo = new();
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
        Font = new Font("Microsoft YaHei UI", 9.75F);
        MinimumSize = new Size(700, 980);
        MaximumSize = new Size(700, 980);
        ClientSize = new Size(700, 980);
        StartPosition = FormStartPosition.CenterScreen;
    }

    private void ConfigureControls()
    {
        titleBar.BackColor = AppTheme.TitleBar;
        titleBar.SetBounds(0, 0, ClientSize.Width, 64);
        titleBar.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
        titleBar.MouseDown += BeginWindowDrag;

        titleBarMark.Font = new Font("Segoe UI Symbol", 16F, FontStyle.Bold);
        titleBarMark.ForeColor = AppTheme.OkGreen;
        titleBarMark.BackColor = AppTheme.TitleBar;
        titleBarMark.Text = "⚡";
        titleBarMark.TextAlign = ContentAlignment.MiddleCenter;
        titleBarMark.SetBounds(12, 10, 28, 38);
        titleBarMark.MouseDown += BeginWindowDrag;

        headline.Font = new Font("Microsoft YaHei UI", 14F, FontStyle.Bold);
        headline.ForeColor = AppTheme.Text;
        headline.BackColor = AppTheme.TitleBar;
        headline.Text = "无界14X 电池助手";
        headline.SetBounds(44, 8, 360, 32);
        headline.MouseDown += BeginWindowDrag;

        deviceLine.Font = new Font("Microsoft YaHei UI", 8.5F, FontStyle.Regular);
        deviceLine.ForeColor = AppTheme.SecondaryText;
        deviceLine.BackColor = AppTheme.TitleBar;
        deviceLine.Text = "电池健康 · 输入功率 · EC 状态";
        deviceLine.SetBounds(46, 38, 360, 20);
        deviceLine.MouseDown += BeginWindowDrag;

        advancedButton.SetBounds(474, 14, 104, 36);
        advancedButton.BackColor = AppTheme.TitleBar;
        advancedButton.Font = new Font("Microsoft YaHei UI", 9F, FontStyle.Bold);
        advancedButton.Text = "高级设置";
        advancedButton.Clicked += (_, _) => OpenAdvancedSettings();

        ConfigureTitleBarButton(titleBarMinimize, "—", 580, false);
        ConfigureTitleBarButton(titleBarClose, "×", 628, true);
        titleBarMinimize.Click += (_, _) => HideToTray(showTip: true);
        // Wise's close affordance is a tray minimize for this resident
        // helper; the actual exit remains explicit in the tray menu.
        titleBarClose.Click += (_, _) => HideToTray(showTip: true);

        ringCaption.Font = new Font("Microsoft YaHei UI", 9F, FontStyle.Bold);
        ringCaption.ForeColor = AppTheme.SecondaryText;
        ringCaption.BackColor = Color.Transparent;
        ringCaption.Text = "实时电池状态";
        ringCaption.TextAlign = ContentAlignment.MiddleCenter;
        ringCaption.SetBounds(210, 66, 240, 18);

        progressRing.SetBounds(210, 84, 240, 240);
        progressRing.Anchor = AnchorStyles.Top;

        usedCard.SetBounds(48, 326, 604, 76);
        usedCard.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        usedCard.Text = "  正在读取电池状态…";

        availableCard.SetBounds(48, 408, 604, 76);
        availableCard.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        availableCard.Text = "  监控数据刷新间隔 250 ms";

        statusCard.SetBounds(48, 490, 604, 76);
        statusCard.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        statusCard.Text = "  适配器状态…";

        chargeDivider.BackColor = AppTheme.Separator;
        chargeDivider.SetBounds(48, 578, 604, 1);
        chargeSectionLabel.SetBounds(48, 584, 604, 22);
        chargeSectionLabel.ForeColor = AppTheme.Text;
        chargeSectionLabel.Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold);
        chargeSectionLabel.Text = "充电守护";

        strategyLabel.SetBounds(48, 613, 96, 28);
        strategyLabel.ForeColor = AppTheme.Text;
        strategyLabel.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        strategyLabel.Text = "充电策略";
        ConfigureChoiceButton(strategyStandard, "标准", 146, 607);
        ConfigureChoiceButton(strategyBalanced, "均衡", 312, 607);
        ConfigureChoiceButton(strategyStationary, "保养慢充", 478, 607);
        strategyStandard.Clicked += async (_, _) => await ApplyChargeStrategyAsync(0);
        strategyBalanced.Clicked += async (_, _) => await ApplyChargeStrategyAsync(1);
        strategyStationary.Clicked += async (_, _) => await ApplyChargeStrategyAsync(2);

        strategyHint.SetBounds(146, 647, 506, 22);
        strategyHint.ForeColor = AppTheme.SecondaryText;
        strategyHint.Font = new Font("Microsoft YaHei UI", 8.5F, FontStyle.Regular);
        strategyHint.Text = "保养慢充：降低充电支路功率；按钮松开后才提交设置";

        powerDivider.BackColor = AppTheme.Separator;
        powerDivider.SetBounds(48, 678, 604, 1);
        powerSectionLabel.SetBounds(48, 684, 604, 22);
        powerSectionLabel.ForeColor = AppTheme.Text;
        powerSectionLabel.Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold);
        powerSectionLabel.Text = "输入功率守护";

        modeLabel.SetBounds(48, 713, 96, 28);
        modeLabel.ForeColor = AppTheme.Text;
        modeLabel.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        modeLabel.Text = "性能模式";
        ConfigureChoiceButton(modeOffice, "办公 25W", 146, 707);
        ConfigureChoiceButton(modeGaming, "游戏 45W", 312, 707);
        ConfigureChoiceButton(modeTurbo, "极速 65W", 478, 707);
        modeOffice.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Office);
        modeGaming.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Gaming);
        modeTurbo.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Turbo);

        modeHint.SetBounds(146, 747, 506, 22);
        modeHint.ForeColor = AppTheme.SecondaryText;
        modeHint.Font = new Font("Microsoft YaHei UI", 8.5F, FontStyle.Regular);
        modeHint.Text = "性能模式仅在接通适配器时由固件消费";

        chargeLimitLabel.SetBounds(48, 778, 245, 26);
        chargeLimitLabel.ForeColor = AppTheme.Text;
        chargeLimitLabel.Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold);
        chargeLimitLabel.Text = "充电上限";

        chargeLimitSlider.SetBounds(48, 806, 245, 38);
        chargeLimitSlider.Minimum = 20;
        chargeLimitSlider.Maximum = 100;
        chargeLimitSlider.ValueChanged += (_, _) => chargeLimitLabel.Text = $"充电上限 {chargeLimitSlider.Value}%";
        chargeLimitSlider.ValueCommitted += async (_, _) => await ApplyChargeLimitAsync();

        powerLimitLabel.SetBounds(330, 778, 245, 26);
        powerLimitLabel.ForeColor = AppTheme.Text;
        powerLimitLabel.Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold);
        powerLimitLabel.Text = "功率上限";

        powerLimitSlider.SetBounds(330, 806, 245, 38);
        powerLimitSlider.Minimum = 15;
        powerLimitSlider.Maximum = 65;
        powerLimitSlider.ValueChanged += (_, _) =>
        {
            powerLimitLabel.Text = $"功率上限 {powerLimitSlider.Value}W";
            UpdateActionButtonText();
        };
        powerLimitSlider.ValueCommitted += async (_, _) => await ApplyPowerLimitAsync();

        chargeLimitHint.SetBounds(48, 846, 245, 18);
        chargeLimitHint.ForeColor = AppTheme.SecondaryText;
        chargeLimitHint.Font = new Font("Microsoft YaHei UI", 8F, FontStyle.Regular);
        chargeLimitHint.Text = "两步触发 · 目标值写入后验证 gate";

        powerLimitHint.SetBounds(330, 846, 245, 18);
        powerLimitHint.ForeColor = AppTheme.SecondaryText;
        powerLimitHint.Font = new Font("Microsoft YaHei UI", 8F, FontStyle.Regular);
        powerLimitHint.Text = "45W / 滞回 2W / 采样 250ms";

        actionButton.SetBounds(48, 866, 604, 48);
        // The custom painter draws the orange gradient inside the rounded
        // path; the control's uncovered rectangle must remain page-colored.
        actionButton.BackColor = AppTheme.Background;
        actionButton.ForeColor = AppTheme.Text;
        actionButton.Font = new Font("Microsoft YaHei UI", 12F, FontStyle.Bold);
        actionButton.Checked = true;
        actionButton.Text = "启用 45W 输入守护";
        actionButton.Clicked += async (_, _) => await TogglePowerGuardAsync();

        statusLine.SetBounds(48, 920, 604, 40);
        statusLine.ForeColor = AppTheme.SecondaryText;
        statusLine.BackColor = AppTheme.TitleBar;
        statusLine.BorderStyle = BorderStyle.FixedSingle;
        statusLine.Padding = new Padding(10, 0, 10, 0);
        statusLine.TextAlign = ContentAlignment.MiddleLeft;
        statusLine.Text = "正在检查 EC 通道…";

        Controls.AddRange(new Control[]
        {
            progressRing,
            titleBar,
            titleBarMark,
            titleBarMinimize,
            titleBarClose,
            headline,
            deviceLine,
            ringCaption,
            advancedButton,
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

        settingsCache = LoadSettings();
        chargeLimitSlider.Value = Math.Clamp(settingsCache.ChargeLimitPercent, 20, 100);
        chargeLimitLabel.Text = $"充电上限 {chargeLimitSlider.Value}%";
        powerLimitSlider.Value = Math.Clamp(settingsCache.PowerGuardLimit, 15, 65);
        powerLimitLabel.Text = $"功率上限 {powerLimitSlider.Value}W";
        UpdateActionButtonText();
        guardRequested = settingsCache.PowerGuardEnabled;
        lastAppliedChargeLimit = chargeLimitSlider.Value;
    }

    private static void ConfigureChoiceButton(PillButton button, string text, int x, int y)
    {
        button.Text = text;
        button.SetBounds(x, y, 158, 40);
        button.Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold);
    }

    private static void ConfigureTitleBarButton(Label button, string text, int x, bool closeButton)
    {
        button.Text = text;
        button.SetBounds(x, 0, 48, 64);
        button.Font = new Font("Segoe UI", closeButton ? 24F : 18F, FontStyle.Regular);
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

        IReadOnlyList<string> conflicts = await Task.Run(ProcessProbe.FindConflictingProcesses);
        if (lifetime.IsCancellationRequested || IsDisposed)
        {
            return;
        }
        if (conflicts.Count != 0)
        {
            backendReady = false;
            refreshTimer.Stop();
            statusLine.ForeColor = AppTheme.WarnAmber;
            statusLine.Text = $"检测到 {conflicts.Count} 个疑似 EC/控制中心进程，已暂停 EC 访问；请先退出其它工具";
            actionButton.Text = "EC 被其他进程占用";
            deviceLine.Text = "检测到其它 EC 控制器 · 已暂停访问";
            SetTrayIcon(AppTheme.WarnAmber);
            return;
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

        bool initialized = await Task.Run(backend.Initialize);
        if (lifetime.IsCancellationRequested || IsDisposed)
        {
            return;
        }
        if (!initialized)
        {
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"EC 后端不可用：{backend.LastError}";
            actionButton.Text = "需要安装 / 启动 WinRing0 驱动";
            SetTrayIcon(AppTheme.BadRed);
            return;
        }

        bool selfValidationPassed = await Task.Run(backend.SelfValidate);
        if (lifetime.IsCancellationRequested || IsDisposed)
        {
            return;
        }
        backendReady = selfValidationPassed;
        UpdateChannelStatus();
        if (!selfValidationPassed)
        {
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"I2EC 自校验失败，高地址功能已锁定：{backend.LastError}";
            actionButton.Text = "EC 安全校验未通过";
            SetTrayIcon(AppTheme.BadRed);
        }
        else
        {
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

    private void UpdateActionButtonText()
    {
        actionButton.Text = powerGuard is { IsRunning: true }
            ? $"关闭 {powerGuard.LimitWatts:F0}W 输入守护"
            : $"启用 {powerLimitSlider.Value}W 输入守护";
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
        using AdvancedSettingsForm dialog = new(backend);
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
    public int ChargeLimitPercent { get; set; } = 80;
    public bool ChargeLimitEnabled { get; set; }
    public bool PowerGuardEnabled { get; set; }
    public int PowerGuardLimit { get; set; } = 45;
}
