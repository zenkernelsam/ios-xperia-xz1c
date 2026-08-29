using System.Globalization;
using System.Runtime.InteropServices;
using System.Text.Json;
using Wujie14xBattery;
using winform.Controls;

namespace winform;

internal sealed partial class Form1 : Form
{
    private const int WmPowerBroadcast = 0x0218;
    private const int PbtApmPowerStatusChange = 0x0A10;
    private const int PbtApmResumeAutomatic = 0x0012;

    private static readonly string ConfigPath = Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
        "Wujie14XBatteryHelper",
        "settings.json");

    private readonly EcBackend backend = new();
    private readonly ProgressRing progressRing = new();
    private readonly Label headline = new();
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
    private readonly Label modeLabel = new();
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
    private bool choicesLoaded;
    private int consecutiveAlerts;
    private bool allowClose;
    private byte? currentStrategy;
    private byte? currentMode;

    public Form1()
    {
        InitializeComponent();
        ConfigureWindow();
        ConfigureControls();
        ConfigureTray();
        ConfigureBackend();
        refreshTimer.Interval = 2000;
        refreshTimer.Tick += async (_, _) => await RefreshStatusAsync();
        refreshTimer.Start();
        _ = RefreshStatusAsync();
    }

    private void ConfigureWindow()
    {
        Text = "无界14X 电池助手";
        BackColor = AppTheme.Background;
        ForeColor = AppTheme.Text;
        DoubleBuffered = true;
        Font = new Font("Microsoft YaHei UI", 9.75F);
        MinimumSize = new Size(680, 852);
        ClientSize = new Size(700, 830);
        StartPosition = FormStartPosition.CenterScreen;
    }

    private void ConfigureControls()
    {
        headline.Font = new Font("Microsoft YaHei UI", 14F, FontStyle.Bold);
        headline.ForeColor = AppTheme.Text;
        headline.BackColor = Color.Transparent;
        headline.Text = "电源与电池";
        headline.SetBounds(32, 22, 320, 34);

        advancedButton.SetBounds(556, 20, 96, 38);
        advancedButton.Font = new Font("Microsoft YaHei UI", 9F, FontStyle.Bold);
        advancedButton.Text = "高级设置";
        advancedButton.Clicked += (_, _) => OpenAdvancedSettings();

        progressRing.SetBounds(210, 66, 240, 240);
        progressRing.Anchor = AnchorStyles.Top;

        usedCard.SetBounds(48, 308, 604, 80);
        usedCard.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        usedCard.Text = "  正在读取电池状态…";

        availableCard.SetBounds(48, 392, 604, 80);
        availableCard.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        availableCard.Text = "  监控数据刷新间隔 250 ms";

        statusCard.SetBounds(48, 476, 604, 80);
        statusCard.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        statusCard.Text = "  适配器状态…";

        strategyLabel.SetBounds(48, 566, 96, 28);
        strategyLabel.ForeColor = AppTheme.Text;
        strategyLabel.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        strategyLabel.Text = "充电策略";
        ConfigureChoiceButton(strategyStandard, "标准", 146, 560);
        ConfigureChoiceButton(strategyBalanced, "均衡", 312, 560);
        ConfigureChoiceButton(strategyStationary, "保养慢充", 478, 560);
        strategyStandard.Clicked += async (_, _) => await ApplyChargeStrategyAsync(0);
        strategyBalanced.Clicked += async (_, _) => await ApplyChargeStrategyAsync(1);
        strategyStationary.Clicked += async (_, _) => await ApplyChargeStrategyAsync(2);

        modeLabel.SetBounds(48, 614, 96, 28);
        modeLabel.ForeColor = AppTheme.Text;
        modeLabel.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        modeLabel.Text = "性能模式";
        ConfigureChoiceButton(modeOffice, "办公 25W", 146, 608);
        ConfigureChoiceButton(modeGaming, "游戏 45W", 312, 608);
        ConfigureChoiceButton(modeTurbo, "极速 65W", 478, 608);
        modeOffice.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Office);
        modeGaming.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Gaming);
        modeTurbo.Clicked += async (_, _) => await ApplyPerformanceModeAsync((byte)PerformanceMode.Turbo);

        chargeLimitLabel.SetBounds(48, 660, 245, 28);
        chargeLimitLabel.ForeColor = AppTheme.Text;
        chargeLimitLabel.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        chargeLimitLabel.Text = "充电上限";

        chargeLimitSlider.SetBounds(48, 688, 245, 42);
        chargeLimitSlider.Minimum = 20;
        chargeLimitSlider.Maximum = 100;
        chargeLimitSlider.ValueChanged += (_, _) => chargeLimitLabel.Text = $"充电上限 {chargeLimitSlider.Value}%";
        chargeLimitSlider.MouseUp += async (_, _) => await ApplyChargeLimitAsync();
        chargeLimitSlider.KeyUp += async (_, _) => await ApplyChargeLimitAsync();

        powerLimitLabel.SetBounds(330, 660, 245, 28);
        powerLimitLabel.ForeColor = AppTheme.Text;
        powerLimitLabel.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
        powerLimitLabel.Text = "功率上限";

        powerLimitSlider.SetBounds(330, 688, 245, 42);
        powerLimitSlider.Minimum = 15;
        powerLimitSlider.Maximum = 65;
        powerLimitSlider.ValueChanged += (_, _) =>
        {
            powerLimitLabel.Text = $"功率上限 {powerLimitSlider.Value}W";
            UpdateActionButtonText();
        };
        powerLimitSlider.MouseUp += async (_, _) => await ApplyPowerLimitAsync();
        powerLimitSlider.KeyUp += async (_, _) => await ApplyPowerLimitAsync();

        actionButton.SetBounds(48, 740, 604, 48);
        actionButton.BackColor = AppTheme.AccentButton;
        actionButton.ForeColor = AppTheme.Text;
        actionButton.Font = new Font("Microsoft YaHei UI", 12F, FontStyle.Bold);
        actionButton.Checked = true;
        actionButton.Text = "启用 45W 输入守护";
        actionButton.Clicked += async (_, _) => await TogglePowerGuardAsync();

        statusLine.SetBounds(48, 796, 604, 34);
        statusLine.ForeColor = AppTheme.SecondaryText;
        statusLine.Text = "正在检查 EC 通道…";

        Controls.AddRange(new Control[]
        {
            progressRing,
            headline,
            advancedButton,
            usedCard,
            availableCard,
            statusCard,
            strategyLabel,
            strategyStandard,
            strategyBalanced,
            strategyStationary,
            modeLabel,
            modeOffice,
            modeGaming,
            modeTurbo,
            chargeLimitLabel,
            chargeLimitSlider,
            powerLimitLabel,
            powerLimitSlider,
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
    }

    private static void ConfigureChoiceButton(PillButton button, string text, int x, int y)
    {
        button.Text = text;
        button.SetBounds(x, y, 158, 40);
        button.Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold);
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

        trayIcon.Icon = CreateTrayIcon();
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
        Close();
    }

    private void ConfigureBackend()
    {
        IReadOnlyList<string> conflicts = ProcessProbe.FindConflictingProcesses();
        if (conflicts.Count != 0)
        {
            statusLine.ForeColor = AppTheme.WarnAmber;
            statusLine.Text = $"检测到 {conflicts.Count} 个疑似 EC 并发进程，已暂停 EC 读取";
            actionButton.Text = "EC 被其他进程占用";
            actionButton.Enabled = false;
            return;
        }

        if (!backend.Initialize())
        {
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"EC 后端不可用：{backend.LastError}";
            actionButton.Text = "需要安装 / 启动 WinRing0 驱动";
            actionButton.Enabled = false;
            return;
        }

        bool selfValidationPassed = backend.SelfValidate();
        UpdateChannelStatus();
        if (!selfValidationPassed)
        {
            statusLine.ForeColor = AppTheme.BadRed;
            statusLine.Text = $"I2EC 自校验失败，高地址功能已锁定：{backend.LastError}";
            actionButton.Text = "EC 安全校验未通过";
            actionButton.Enabled = false;
            chargeLimitSlider.Enabled = false;
            return;
        }

        chargeLimitSlider.Enabled = true;
        actionButton.Enabled = true;
        if (settingsCache.ChargeLimitEnabled && !backend.IsChargeGateEnabled())
        {
            _ = RestoreChargeLimitThenStartGuardAsync();
        }
        else if (guardRequested)
        {
            _ = StartPowerGuardAsync();
        }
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
        if (operationBusy)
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
        if (operationBusy)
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
        if (operationBusy || !backend.IsI2ecTrusted)
        {
            return;
        }

        operationBusy = true;
        int target = chargeLimitSlider.Value;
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
                SaveSettings();
            }
        }
        finally
        {
            operationBusy = false;
        }
    }

    private async Task RestoreChargeLimitThenStartGuardAsync()
    {
        await RestoreChargeLimitAsync();
        if (guardRequested)
        {
            await StartPowerGuardAsync();
        }
    }
    private async Task RestoreChargeLimitAsync()
    {
        if (operationBusy)
        {
            return;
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
                SaveSettings();
            }
        }
        finally
        {
            operationBusy = false;
        }
    }
    private async Task TogglePowerGuardAsync()
    {
        if (operationBusy)
        {
            return;
        }

        operationBusy = true;
        try
        {
            if (powerGuard is { IsRunning: true })
            {
                await powerGuard.StopAsync();
                powerGuard.Dispose();
                powerGuard = null;
                guardRequested = false;
                UpdateActionButtonText();
                statusLine.ForeColor = AppTheme.SecondaryText;
                statusLine.Text = $"{powerLimitSlider.Value}W 输入守护已关闭（电压已恢复）";
            }
            else
            {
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
                statusLine.Text = powerGuard is null ? "45W 守护启动失败" : powerGuard.Report.Message;
            }

            SaveSettings();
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
        if (operationBusy)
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
        if (powerGuard is { IsRunning: true })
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
        statusLine.Text = powerGuard?.Report.Message ?? "45W 守护启动失败";
        SaveSettings();
    }

    private async Task RefreshStatusAsync()
    {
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
        if (!choicesLoaded)
        {
            choicesLoaded = true;
            _ = LoadInitialChoicesAsync();
        }

        if (backend.HasAcpiChannel || backend.HasI2ecChannel)
        {
            EcSnapshot snapshot = await Task.Run(backend.ReadSnapshot);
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

        if (powerGuard is { IsRunning: true })
        {
            PowerGuardReport report = powerGuard.Report;
            statusLine.ForeColor = report.State == PowerGuardState.WaitingForRescue ? AppTheme.WarnAmber : AppTheme.OkGreen;
            statusLine.Text = $"45W 守护 · {report.Message}";
            trayStatusItem.Text = "45W 守护：运行中";
        }
        else
        {
            trayStatusItem.Text = "45W 守护：未启动";
            if (statusLine.ForeColor != AppTheme.BadRed && statusLine.ForeColor != AppTheme.WarnAmber)
            {
                UpdateChannelStatus();
            }
        }
    }

    private void UpdateStatusCard(EcSnapshot snapshot)
    {
        bool apOnline = snapshot.ApExistRaw.HasValue && (snapshot.ApExistRaw.Value & 0x01) != 0;
        int? adapterLevel = snapshot.AdapterLevelRaw.HasValue ? (snapshot.AdapterLevelRaw.Value >> 3) & 0x0F : null;
        bool reachedLimit = snapshot.GateRaw.HasValue && (snapshot.GateRaw.Value & 0x04) != 0 && (snapshot.CurrentMa ?? 0) == 0;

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

        if (apOnline && adapterLevel == 0 && (snapshot.CurrentMa ?? 0) == 0 && !batteryAlert)
        {
            statusCard.ForeColor = AppTheme.WarnAmber;
            statusCard.Text = "  ⚠ 疑似线缆 e-marker 锁死：请换线或拔充电头 30 秒再插回";
            return;
        }

        statusCard.ForeColor = AppTheme.Text;
        statusCard.Text = reachedLimit
            ? $"  适配器：{FormatAdapterLevel(adapterLevel)}  ·  {FormatApState(apOnline)}  ·  已达上限停充（Windows：已接通电源）"
            : $"  适配器：{FormatAdapterLevel(adapterLevel)}  ·  {FormatApState(apOnline)}  ·  告警：无";
    }

    private void UpdateChannelStatus()
    {
        string channels = $"ACPIDriver {(backend.HasAcpiChannel ? "✓" : "×")} | WinRing0 {(backend.HasI2ecChannel ? "✓" : "×")}";
        string trust = backend.IsI2ecTrusted ? "I2EC 可信" : "I2EC 未验证";
        statusLine.ForeColor = backend.IsI2ecTrusted ? AppTheme.OkGreen : AppTheme.SecondaryText;
        statusLine.Text = $"{channels} · {trust} · 状态 {backend.Status}";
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

        double celsius = tenthsKelvin.Value / 10.0 - 273.15;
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

    protected override void WndProc(ref Message message)
    {
        if (message.Msg == WmPowerBroadcast)
        {
            if (message.WParam.ToInt32() == PbtApmPowerStatusChange ||
                message.WParam.ToInt32() == PbtApmResumeAutomatic)
            {
                // 安全铁律：拔/插电源后冻结 EC 访问 10 秒（防假数据/写入碰撞/蓝屏）。
                backend.EnterPowerEventCooldown(10);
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
        if (!allowClose && e.CloseReason == CloseReason.UserClosing)
        {
            // 守护依赖进程存活：关窗 = 缩到托盘继续守护。
            e.Cancel = true;
            Hide();
            trayIcon.ShowBalloonTip(1500, "无界14X 电池助手", "已最小化到托盘，守护继续运行。", ToolTipIcon.Info);
            return;
        }

        base.OnFormClosing(e);
    }

    protected override void OnFormClosed(FormClosedEventArgs e)
    {
        refreshTimer.Stop();
        if (powerGuard is { IsRunning: true })
        {
            powerGuard.StopAsync().GetAwaiter().GetResult();
        }

        powerGuard?.Dispose();
        trayMenu.Dispose();
        trayIcon.Visible = false;
        trayIcon.Dispose();
        backend.Dispose();
        base.OnFormClosed(e);
    }

    [DllImport("user32.dll", SetLastError = true)]
    private static extern bool DestroyIcon(IntPtr handle);

    private static Icon CreateTrayIcon()
    {
        using Bitmap bitmap = new(32, 32);
        using (Graphics graphics = Graphics.FromImage(bitmap))
        {
            graphics.SmoothingMode = System.Drawing.Drawing2D.SmoothingMode.AntiAlias;
            graphics.Clear(Color.Transparent);
            using SolidBrush bodyBrush = new(AppTheme.Card);
            using SolidBrush fillBrush = new(AppTheme.OkGreen);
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
