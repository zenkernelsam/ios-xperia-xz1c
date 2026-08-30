using System.Diagnostics;
using System.Runtime.InteropServices;
using Wujie14xBattery;

namespace Wujie14xBattery;

public enum PowerGuardState
{
    Stopped,
    Running,
    WaitingForRescue,
}

public sealed record PowerGuardReport(
    PowerGuardState State,
    double SystemWatts,
    double ChargeWatts,
    double TotalWatts,
    double CpuUtilization,
    byte? BatteryPercentage,
    string Message);

public sealed class PowerGuardOptions
{
    /// <summary>总输入功率上限（W），运行中可被 SetLimitWatts 动态调整。</summary>
    public double LimitWatts { get; set; } = 45D;
    public double HysteresisWatts { get; init; } = 2D;
    public int SampleIntervalMs { get; init; } = 250;
    public double IdleWatts { get; init; } = 20D;
    public double ScaleWatts { get; init; } = 25D;
    /// <summary>可选 SOC 兜底：RSOC 达到该值即停充（两步触发 gate 之外的双保险）。null=不启用。</summary>
    public byte? SocLimitPercent { get; set; }
    /// <summary>电池温度保护：超过该温度（°C）主动停充。</summary>
    public double TemperatureLimitCelsius { get; init; } = 50D;
    /// <summary>温度恢复阈值（°C）：低于该值才允许恢复充电（滞回）。</summary>
    public double TemperatureResumeCelsius { get; init; } = 45D;
}

public sealed class PowerGuard : IDisposable
{
    public const ushort DesiredVoltageRegister = 0x0522;
    public const ushort QueuedVoltageRegister = 0x0836;
    public const ushort PendingTriggerRegister = 0x0832;
    public const int StopMarginMillivolts = 1000;

    private readonly EcBackend backend;
    private readonly PowerGuardOptions options;
    private readonly CancellationTokenSource cancellation = new();
    private readonly SemaphoreSlim lifecycleGate = new(1, 1);
    private readonly object stateLock = new();
    private Task? worker;
    private GuardChargeState chargeState = GuardChargeState.Charging;
    private double previousCpuTime;
    private double previousIdleTime;
    private PowerGuardReport latestReport = new(PowerGuardState.Stopped, 0, 0, 0, 0, null, "未启动");
    private int consecutiveFailures;
    private bool disposed;
    private bool stoppedAndRestored;
    private bool started;
    private bool normalVoltageInitialized;
    private bool normalVoltageNeedsRescue;
    private int normalVoltageMillivolts = EcBackend.NormalVoltageMv;
    private bool previousNativeGateStopped;
    private bool nativeGateObserved;
    private bool nativeGatePreservedOnStop;

    public PowerGuard(EcBackend backend, PowerGuardOptions? options = null)
    {
        this.backend = backend;
        this.options = options ?? new PowerGuardOptions();
    }

    public PowerGuardReport Report
    {
        get
        {
            lock (stateLock)
            {
                return latestReport;
            }
        }
    }

    /// <summary>当前功率上限（W），供 UI 显示。</summary>
    public double LimitWatts
    {
        get
        {
            lock (stateLock)
            {
                return options.LimitWatts;
            }
        }
    }

    /// <summary>
    /// 动态调整功率上限（运行中立即生效，无需重启守护）。
    /// </summary>
    public void SetLimitWatts(double watts)
    {
        lock (stateLock)
        {
            options.LimitWatts = Math.Clamp(watts, 15, 65);
        }
    }

    public (double HysteresisWatts, int SampleIntervalMs) Timing
    {
        get
        {
            lock (stateLock)
            {
                return (options.HysteresisWatts, Math.Max(EcBackend.MinimumAccessIntervalMs, options.SampleIntervalMs));
            }
        }
    }

    /// <summary>
    /// Updates the optional SOC fallback without restarting the guard.  A
    /// slider commit in the main window must update this value; otherwise the
    /// running guard would silently continue enforcing the previous target.
    /// </summary>
    public void SetSocLimitPercent(byte? percent)
    {
        lock (stateLock)
        {
            options.SocLimitPercent = percent is >= 20 and < 100 ? percent : null;
        }
    }

    public void MarkConfigurationChanged()
    {
        lock (stateLock)
        {
            // Force the next pass to re-evaluate the threshold from the
            // current telemetry rather than carrying a stale transition.
            if (chargeState == GuardChargeState.StoppedByGuard)
            {
                latestReport = latestReport with { Message = "配置已更新，正在重新评估守护条件" };
            }
        }
    }

    /// <summary>
    /// Invalidates the cached normal-voltage baseline after an adapter
    /// detach/attach event.  The next post-cooldown sample will capture it
    /// again, while the power-event cooldown itself remains read/write-free.
    /// </summary>
    public void ResetVoltageBaseline()
    {
        lock (stateLock)
        {
            normalVoltageInitialized = false;
            normalVoltageNeedsRescue = false;
            normalVoltageMillivolts = EcBackend.NormalVoltageMv;
            previousNativeGateStopped = false;
            nativeGateObserved = false;
        }
    }

    public bool IsRunning
    {
        get
        {
            lock (stateLock)
            {
                return worker is not null && !worker.IsCompleted;
            }
        }
    }

    /// <summary>
    /// Indicates whether the most recent stop/cleanup completed the normal
    /// voltage restoration (or correctly determined that the adapter was
    /// already absent and no write was required).
    /// </summary>
    public bool StopRestored
    {
        get
        {
            lock (stateLock)
            {
                return stoppedAndRestored;
            }
        }
    }

    /// <summary>True when stop cleanup deliberately left an active EC-owned charge-limit gate untouched.</summary>
    public bool NativeGatePreservedOnStop
    {
        get
        {
            lock (stateLock)
            {
                return nativeGatePreservedOnStop;
            }
        }
    }

    public async Task<bool> StartAsync()
    {
        await lifecycleGate.WaitAsync().ConfigureAwait(false);
        try
        {
            if (disposed || cancellation.IsCancellationRequested)
            {
                latestReport = new PowerGuardReport(PowerGuardState.Stopped, 0, 0, 0, 0, null, "守护对象已停止，不能重复启动");
                return false;
            }

            if (!backend.IsI2ecTrusted)
            {
                latestReport = new PowerGuardReport(PowerGuardState.Stopped, 0, 0, 0, 0, null, "I2EC 自校验未通过，守护拒绝启动");
                return false;
            }

            if (!backend.IsElevated)
            {
                latestReport = new PowerGuardReport(PowerGuardState.Stopped, 0, 0, 0, 0, null, "需要管理员权限，守护拒绝启动");
                return false;
            }

            if (IsRunning)
            {
                return true;
            }

            // Startup is read-only with respect to the voltage lever.  The
            // first sample decides whether a stale stop-voltage residue needs
            // rescue, avoiding an unconditional write that could disturb the
            // native SOC gate.

            chargeState = GuardChargeState.Charging;
            stoppedAndRestored = false;
            started = true;
            normalVoltageInitialized = false;
            normalVoltageNeedsRescue = false;
            normalVoltageMillivolts = EcBackend.NormalVoltageMv;
            nativeGatePreservedOnStop = false;
            latestReport = new PowerGuardReport(PowerGuardState.Running, 0, 0, 0, 0, null, "守护已启动");
            worker = Task.Run(() => RunAsync(cancellation.Token));
            return true;
        }
        finally
        {
            lifecycleGate.Release();
        }
    }

    public async Task StopAsync()
    {
        await lifecycleGate.WaitAsync().ConfigureAwait(false);
        try
        {
            if (disposed)
            {
                return;
            }

            if (!started)
            {
                cancellation.Cancel();
                stoppedAndRestored = true;
                latestReport = new PowerGuardReport(PowerGuardState.Stopped, 0, 0, 0, 0, null, "守护未启动");
                return;
            }

            cancellation.Cancel();
            Task current = worker ?? Task.CompletedTask;
            try
            {
                await current.ConfigureAwait(false);
            }
            catch (OperationCanceledException)
            {
            }
            catch (Exception exception)
            {
                latestReport = new PowerGuardReport(PowerGuardState.WaitingForRescue, 0, 0, 0, 0, null, $"守护停止异常：{exception.Message}");
            }

            worker = null;
            bool? nativeGateActive = await ReadNativeGateForStopAsync().ConfigureAwait(false);
            if (nativeGateActive == true)
            {
                // The EC-owned two-step charge limit is still in force.  Do
                // not restore 16600 mV over it; that would fight the native
                // gate and could resume charging above the requested target.
                stoppedAndRestored = true;
                nativeGatePreservedOnStop = true;
                latestReport = new PowerGuardReport(
                    PowerGuardState.Stopped,
                    0,
                    0,
                    0,
                    0,
                    null,
                    "守护已停止，保留 EC 充电上限 gate（未改动电压）");
            }
            else if (nativeGateActive is null)
            {
                // If the gate state cannot be established, fail closed rather
                // than issuing a voltage write that might override it.
                stoppedAndRestored = false;
                nativeGatePreservedOnStop = false;
                latestReport = new PowerGuardReport(
                    PowerGuardState.WaitingForRescue,
                    0,
                    0,
                    0,
                    0,
                    null,
                    "守护已停止，但无法确认原生 gate 状态，未执行电压恢复");
            }
            else
            {
                bool restored = await RestoreNormalVoltageWithRetriesAsync().ConfigureAwait(false);
                stoppedAndRestored = restored;
                nativeGatePreservedOnStop = false;
                latestReport = restored
                    ? new PowerGuardReport(PowerGuardState.Stopped, 0, 0, 0, 0, null, "守护已停止，电压已恢复")
                    : new PowerGuardReport(PowerGuardState.WaitingForRescue, 0, 0, 0, 0, null, "守护已停止，但正常充电电压恢复失败");
            }
        }
        finally
        {
            lifecycleGate.Release();
        }
    }

    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool GetSystemTimes(out long idleTime, out long kernelTime, out long userTime);

    private static double GetTotalProcessorSeconds()
    {
        GetSystemTimes(out long idleTime, out long kernelTime, out long userTime);
        return (kernelTime + userTime) / 10_000_000D;
    }

    private static double GetIdleProcessorSeconds()
    {
        GetSystemTimes(out long idleTime, out _, out _);
        return idleTime / 10_000_000D;
    }
    private async Task RunAsync(CancellationToken cancellationToken)
    {
        Stopwatch stopwatch = Stopwatch.StartNew();
        previousCpuTime = GetTotalProcessorSeconds(); previousIdleTime = GetIdleProcessorSeconds();

        while (!cancellationToken.IsCancellationRequested)
        {
            stopwatch.Restart();
            bool sampleSucceeded = false;
            try
            {
                PowerGuardReport report = await SampleOnceAsync(cancellationToken).ConfigureAwait(false);
                lock (stateLock)
                {
                    if (latestReport.Message != report.Message)
                    {
                        DebugLog.Info($"[Guard] {report.State} 总={report.TotalWatts:F1}W 充电={report.ChargeWatts:F1}W: {report.Message}");
                    }

                    latestReport = report;
                }
                sampleSucceeded = true;
            }
            catch (OperationCanceledException)
            {
                throw;
            }
            catch (Exception exception)
            {
                lock (stateLock)
                {
                    latestReport = latestReport with { State = PowerGuardState.WaitingForRescue, Message = $"采样失败：{exception.Message}" };
                }

                consecutiveFailures++;
                // Keep the previous charge state.  A failed sample/write is
                // not evidence that a stop transaction succeeded; switching
                // to STOPPED here could make the next pass write a synthetic
                // stop voltage without a validated trigger.  The report is
                // already WaitingForRescue and the loop backs off before retry.
            }

            int configuredInterval;
            lock (stateLock)
            {
                configuredInterval = options.SampleIntervalMs;
            }

            int baseInterval = Math.Max(EcBackend.MinimumAccessIntervalMs, configuredInterval);
            int delay = consecutiveFailures == 0
                ? baseInterval
                : Math.Min(baseInterval << Math.Min(consecutiveFailures, 4), 4000);
            int elapsed = (int)stopwatch.ElapsedMilliseconds;
            delay = Math.Max(0, delay - elapsed);
            await Task.Delay(delay, cancellationToken).ConfigureAwait(false);
            if (sampleSucceeded && consecutiveFailures > 0 && !cancellationToken.IsCancellationRequested)
            {
                consecutiveFailures = 0;
            }
        }
    }

    private static double? BatteryCelsius(EcSnapshot snapshot)
    {
        return snapshot.BatteryTemperatureTenthsKelvin.HasValue
            ? snapshot.BatteryTemperatureTenthsKelvin.Value / 10.0 - 273.2
            : null;
    }

    private async Task<PowerGuardReport> SampleOnceAsync(CancellationToken cancellationToken)
    {
        double currentTotalTime = GetTotalProcessorSeconds();
        double currentIdleTime = GetIdleProcessorSeconds();
        double deltaTime = currentTotalTime - previousCpuTime;
        double cpuUtilization = deltaTime <= 0D ? 0D : Math.Clamp(1D - (currentIdleTime - previousIdleTime) / deltaTime, 0D, 1D);
        previousCpuTime = currentTotalTime;
        previousIdleTime = currentIdleTime;

        // The guard must use the compact I2EC-only sample.  A full UI
        // snapshot contains many informational reads and would make a 250 ms
        // control loop impossible.
        EcSnapshot snapshot = await Task.Run(backend.ReadPowerGuardSnapshot, cancellationToken).ConfigureAwait(false);
        double limitWatts;
        double hysteresisWatts;
        double temperatureLimit;
        double temperatureResume;
        byte? socLimit;
        lock (stateLock)
        {
            limitWatts = options.LimitWatts;
            hysteresisWatts = options.HysteresisWatts;
            temperatureLimit = options.TemperatureLimitCelsius;
            temperatureResume = options.TemperatureResumeCelsius;
            socLimit = options.SocLimitPercent;
        }

        if (!snapshot.VoltageMv.HasValue || !snapshot.CurrentMa.HasValue || !snapshot.ChargeWatts.HasValue ||
            !snapshot.BatteryTemperatureTenthsKelvin.HasValue || !snapshot.Rsoc.HasValue ||
            !snapshot.PowerSourceRaw.HasValue)
        {
            throw new InvalidOperationException("电池电压/电流遥测不完整，守护进入救援等待");
        }

        double idleWatts;
        double scaleWatts;
        lock (stateLock)
        {
            idleWatts = options.IdleWatts;
            scaleWatts = options.ScaleWatts;
        }

        double systemWatts = idleWatts + scaleWatts * cpuUtilization;
        double chargeWatts = snapshot.ChargeWatts.Value;
        double totalWatts = systemWatts + chargeWatts;
        double? batteryCelsius = BatteryCelsius(snapshot);
        byte? currentSoc = snapshot.Rsoc;
        bool adapterOnline = (snapshot.PowerSourceRaw.Value & 0x01) != 0;
        bool nativeGateConfigured = IsNativeGateConfigured(snapshot);
        lock (stateLock)
        {
            nativeGateObserved = nativeGateConfigured;
        }
        bool nativeGateStopped = adapterOnline &&
                                 snapshot.CurrentMa.Value <= 0 &&
                                 snapshot.ChargeTargetRaw.HasValue &&
                                 (snapshot.GateRaw.GetValueOrDefault() & 0x04) != 0 &&
                                 (snapshot.ChargeTargetRaw.Value & 0x7F) is > 0 and <= 100 &&
                                 snapshot.Rsoc.Value >= (snapshot.ChargeTargetRaw.Value & 0x7F);
        GuardChargeState nextState;
        string message;

        if (!adapterOnline && chargeState == GuardChargeState.Charging)
        {
            ResetVoltageBaselineCore();
            return new PowerGuardReport(
                PowerGuardState.Running,
                systemWatts,
                chargeWatts,
                totalWatts,
                cpuUtilization,
                snapshot.Rsoc,
                "适配器已断开，功率守护待机");
        }

        // The native two-step SOC gate owns this state.  Do not interpret its
        // intentionally lowered voltage as a stale guard residue and do not
        // fight it with the software voltage lever.
        if (nativeGateStopped)
        {
            previousNativeGateStopped = true;
            chargeState = GuardChargeState.Charging;
            return new PowerGuardReport(
                PowerGuardState.Running,
                systemWatts,
                chargeWatts,
                totalWatts,
                cpuUtilization,
                snapshot.Rsoc,
                $"EC 充电上限 gate 已生效（{snapshot.Rsoc.Value}%），功率守护等待");
        }

        if (previousNativeGateStopped)
        {
            previousNativeGateStopped = false;
            normalVoltageInitialized = true;
            normalVoltageMillivolts = EcBackend.NormalVoltageMv;
            normalVoltageNeedsRescue = true;
            if (!await RestoreNormalVoltageAsync(forceKnownNormal: true).ConfigureAwait(false))
            {
                normalVoltageInitialized = false;
                normalVoltageNeedsRescue = true;
                throw new InvalidOperationException("EC 充电上限 gate 已释放，但正常充电电压恢复失败");
            }
        }

        if (chargeState == GuardChargeState.Charging)
        {
            if (adapterOnline)
            {
                // Capture the normal voltage once per guard session.  The
                // reference v3.2 fix deliberately uses 16600 mV when the
                // previous desired/queued values are stop-voltage residue;
                // reading them on every 250 ms pass both slows the loop and
                // risks treating residue as the new normal value.
                if (!normalVoltageInitialized)
                {
                    (ushort? desired, ushort? queued) = await Task.Run(backend.ReadVoltageLever, cancellationToken).ConfigureAwait(false);
                    if (!desired.HasValue || !queued.HasValue)
                    {
                        throw new InvalidOperationException("电压杠杆回读失败，拒绝执行停充决策");
                    }

                    normalVoltageNeedsRescue = desired.Value < 16000 || queued.Value < 16000 ||
                                               desired.Value != queued.Value;
                    normalVoltageMillivolts = !normalVoltageNeedsRescue && desired.Value >= 16000
                        ? desired.Value
                        : EcBackend.NormalVoltageMv;
                    normalVoltageInitialized = true;
                }

                if (normalVoltageNeedsRescue)
                {
                    if (!await RestoreNormalVoltageAsync().ConfigureAwait(false))
                    {
                        // Keep the baseline invalid so the next pass retries
                        // the READ -> JUDGE -> WRITE -> VERIFY rescue path.
                        normalVoltageInitialized = false;
                        normalVoltageNeedsRescue = true;
                        throw new InvalidOperationException("检测到停充残留，但正常充电电压恢复失败");
                    }

                    normalVoltageNeedsRescue = false;
                }
            }

            // The voltage lever is meaningful only during an active adapter
            // session.  On battery power it must never write a synthetic
            // stop voltage.
            bool overPower = adapterOnline && totalWatts > limitWatts;
            // If a configured safety sensor disappears, fail closed instead
            // of converting the missing value to zero.
            bool overSoc = !nativeGateStopped && socLimit.HasValue &&
                           (!currentSoc.HasValue || currentSoc.Value >= socLimit.Value);
            bool overTemp = adapterOnline && (!batteryCelsius.HasValue || batteryCelsius.Value >= temperatureLimit);
            if (adapterOnline && (overPower || overSoc || overTemp))
            {
                int stoppedTarget = snapshot.VoltageMv.Value - StopMarginMillivolts;
                if (stoppedTarget < 8000)
                {
                    throw new InvalidOperationException("电池电压异常，拒绝生成停充目标");
                }

                // Enter the fail-safe state before issuing the write.  If the
                // transaction fails halfway (or its verification is lost),
                // subsequent passes will keep attempting the stop/hold path
                // instead of silently returning to an unguarded charging
                // state.
                chargeState = GuardChargeState.StoppedByGuard;
                EcVoltageWriteResult voltageResult = await SetVoltageAsync(stoppedTarget, cancellationToken).ConfigureAwait(false);
                if (!voltageResult.Success)
                {
                    throw new InvalidOperationException(voltageResult.Message);
                }

                nextState = GuardChargeState.StoppedByGuard;
                string reason = overTemp
                    ? batteryCelsius.HasValue
                        ? $"电池温度 {batteryCelsius.Value:F1}°C 超过 {temperatureLimit:F0}°C"
                        : "电池温度遥测不可用"
                    : overSoc
                        ? currentSoc.HasValue
                            ? $"电量 {currentSoc.Value}% 达到 SOC 上限 {socLimit}%"
                            : "电量遥测不可用，保持停充"
                        : $"总功耗 {totalWatts:F1}W 超过 {limitWatts:F0}W";
                message = $"STOP：{reason}";
            }
            else
            {
                nextState = GuardChargeState.Charging;
                message = $"CHARGING：总功耗 {totalWatts:F1}W";
            }
        }
        else
        {
            if (nativeGateStopped)
            {
                previousNativeGateStopped = true;
                chargeState = GuardChargeState.Charging;
                return new PowerGuardReport(
                    PowerGuardState.Running,
                    systemWatts,
                    chargeWatts,
                    totalWatts,
                    cpuUtilization,
                    snapshot.Rsoc,
                    $"EC 充电上限 gate 已生效（{snapshot.Rsoc.Value}%），功率守护等待");
            }

            if (!adapterOnline)
            {
                // Once the adapter is gone, leave all EC voltage registers
                // untouched.  The next adapter attach event starts a fresh
                // state evaluation; this avoids writing during the unstable
                // detach transition.
                chargeState = GuardChargeState.Charging;
                ResetVoltageBaselineCore();
                return new PowerGuardReport(
                    PowerGuardState.Running,
                    systemWatts,
                    chargeWatts,
                    totalWatts,
                    cpuUtilization,
                    snapshot.Rsoc,
                    "适配器已断开，功率守护待机");
            }

            // v3.1 修复：STOPPED 态无条件维持停充电压（固件 ~1s 覆盖，需每轮重写）。
            int stoppedTarget = snapshot.VoltageMv.Value - StopMarginMillivolts;
            if (stoppedTarget < 8000)
            {
                throw new InvalidOperationException("电池电压异常，拒绝维持停充目标");
            }

            EcVoltageWriteResult holdResult = await MaintainVoltageAsync(stoppedTarget, cancellationToken).ConfigureAwait(false);
            if (!holdResult.Success)
            {
                throw new InvalidOperationException(holdResult.Message);
            }

            bool powerOk = !adapterOnline || systemWatts < limitWatts - hysteresisWatts;
            bool socOk = !socLimit.HasValue ||
                         (currentSoc.HasValue && currentSoc.Value < socLimit.Value - 5); // v3 5% hysteresis
            bool tempOk = !adapterOnline || (batteryCelsius.HasValue && batteryCelsius.Value < temperatureResume);
            if (powerOk && socOk && tempOk)
            {
                if (!await RestoreNormalVoltageAsync(forceKnownNormal: true).ConfigureAwait(false))
                {
                    throw new InvalidOperationException("恢复正常充电电压失败");
                }

                normalVoltageNeedsRescue = false;

                nextState = GuardChargeState.Charging;
                message = $"RESUME：系统功耗 {systemWatts:F1}W 低于 {limitWatts - hysteresisWatts:F0}W，温度/电量条件满足";
            }
            else
            {
                nextState = GuardChargeState.StoppedByGuard;
                string holdReason = !tempOk
                    ? batteryCelsius.HasValue
                        ? $"电池温度 {batteryCelsius.Value:F1}°C 未降至 {temperatureResume:F0}°C"
                        : "电池温度遥测不可用"
                    : !socOk
                        ? currentSoc.HasValue
                            ? $"电量 {currentSoc.Value}% 仍高于 SOC 上限 {socLimit}%"
                            : "电量遥测不可用"
                        : $"系统功耗 {systemWatts:F1}W";
                message = $"维持停充：{holdReason}";
            }
        }

        chargeState = nextState;
        return new PowerGuardReport(PowerGuardState.Running, systemWatts, chargeWatts, totalWatts, cpuUtilization, snapshot.Rsoc, message);
    }

    private async Task<EcVoltageWriteResult> SetVoltageAsync(int millivolts, CancellationToken cancellationToken)
    {
        // Once a control transaction starts, let it finish its READ → WRITE
        // → VERIFY sequence.  Cancelling the Task.Run wrapper midway could
        // otherwise leave the EC changed while the guard still believes it is
        // in the previous state.
        cancellationToken.ThrowIfCancellationRequested();
        return await Task.Run(() => backend.SetVoltageLever(millivolts)).ConfigureAwait(false);
    }

    private async Task<EcVoltageWriteResult> MaintainVoltageAsync(int millivolts, CancellationToken cancellationToken)
    {
        cancellationToken.ThrowIfCancellationRequested();
        return await Task.Run(() => backend.MaintainVoltageLever(millivolts)).ConfigureAwait(false);
    }

    private async Task<bool> RestoreNormalVoltageAsync(bool forceKnownNormal = false)
    {
        try
        {
            // Never write the voltage lever while the adapter is absent (or
            // its status cannot be read).  The EC is in a transient state
            // around detach/attach, and the reference workflow treats that
            // period as read-only.
            bool? adapterOnline = await Task.Run(backend.ReadAdapterOnline).ConfigureAwait(false);
            if (adapterOnline != true)
            {
                return adapterOnline == false;
            }

            if (!normalVoltageInitialized)
            {
                (ushort? desired, ushort? queued) = await Task.Run(backend.ReadVoltageLever).ConfigureAwait(false);
                if (!desired.HasValue || !queued.HasValue)
                {
                    return false;
                }

                normalVoltageNeedsRescue = desired.Value < 16000 || queued.Value < 16000 ||
                                           desired.Value != queued.Value;
                normalVoltageMillivolts = !normalVoltageNeedsRescue && desired.Value >= 16000
                    ? desired.Value
                    : EcBackend.NormalVoltageMv;
                normalVoltageInitialized = true;
            }

            if (!forceKnownNormal && !normalVoltageNeedsRescue)
            {
                return true;
            }

            // v3.2: never reuse a previous stop-voltage residue as the
            // "normal" value; use the known safe 16600 mV constant instead.
            int normalVoltage = normalVoltageMillivolts >= 16000
                ? normalVoltageMillivolts
                : EcBackend.NormalVoltageMv;
            EcVoltageWriteResult result = await SetVoltageAsync(normalVoltage, CancellationToken.None).ConfigureAwait(false);
            if (result.Success)
            {
                normalVoltageNeedsRescue = false;
            }
            else
            {
                // A failed verification must not poison the cached baseline:
                // a later pass/stop cleanup needs to retry the rescue write.
                normalVoltageInitialized = false;
                normalVoltageNeedsRescue = true;
            }

            return result.Success;
        }
        catch (Exception exception)
        {
            latestReport = new PowerGuardReport(PowerGuardState.WaitingForRescue, 0, 0, 0, 0, null, $"恢复电压失败：{exception.Message}");
            return false;
        }
    }

    private async Task<bool> RestoreNormalVoltageWithRetriesAsync()
    {
        const int maxAttempts = 3;
        for (int attempt = 1; attempt <= maxAttempts; attempt++)
        {
            if (await RestoreNormalVoltageAsync(forceKnownNormal: true).ConfigureAwait(false))
            {
                return true;
            }

            if (attempt < maxAttempts)
            {
                // The backend still enforces the global 250 ms interval; this
                // pause gives a transient EC/driver failure another bounded
                // chance without turning shutdown into an unbounded wait.
                await Task.Delay(300).ConfigureAwait(false);
            }
        }

        return false;
    }

    private async Task<bool?> ReadNativeGateForStopAsync()
    {
        try
        {
            EcSnapshot snapshot = await Task.Run(backend.ReadPowerGuardSnapshot).ConfigureAwait(false);
            bool active = IsNativeGateConfigured(snapshot);
            lock (stateLock)
            {
                nativeGateObserved = active;
            }

            return active;
        }
        catch
        {
            lock (stateLock)
            {
                return nativeGateObserved ? true : null;
            }
        }
    }

    private static bool IsNativeGateConfigured(EcSnapshot snapshot)
    {
        if (snapshot.PowerSourceRaw is not byte powerRaw || (powerRaw & 0x01) == 0 ||
            snapshot.ChargeTargetRaw is not byte targetRaw ||
            (snapshot.GateRaw.GetValueOrDefault() & 0x04) == 0)
        {
            return false;
        }

        int target = targetRaw & 0x7F;
        // The gate bit itself is the EC-owned enable/result indicator.  Do not
        // require RSOC to have reached the target here: during a transition
        // or immediately after enabling, preserving the active gate is safer
        // than restoring 16600 mV over it.
        return target is > 0 and <= 100;
    }

    private void ResetVoltageBaselineCore()
    {
        normalVoltageInitialized = false;
        normalVoltageNeedsRescue = false;
        normalVoltageMillivolts = EcBackend.NormalVoltageMv;
    }

    public void Dispose()
    {
        if (disposed)
        {
            return;
        }

        try
        {
            // StopAsync is deliberately context-free, so this synchronous
            // cleanup is safe even when Dispose is called from FormClosing on
            // the UI thread.  It also guarantees the normal voltage rescue
            // runs before EcBackend is disposed.
            if (!stoppedAndRestored)
            {
                StopAsync().GetAwaiter().GetResult();
            }
        }
        catch
        {
            cancellation.Cancel();
            try
            {
                worker?.Wait(TimeSpan.FromSeconds(2));
            }
            catch
            {
            }
        }

        disposed = true;
        worker = null;
        cancellation.Dispose();
        lifecycleGate.Dispose();
    }

    private enum GuardChargeState
    {
        Charging,
        StoppedByGuard,
    }
}
