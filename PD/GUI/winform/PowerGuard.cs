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

    public (double HysteresisWatts, int SampleIntervalMs) Timing =>
        (options.HysteresisWatts, Math.Max(EcBackend.MinimumAccessIntervalMs, options.SampleIntervalMs));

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

            if (worker is null && cancellation.IsCancellationRequested)
            {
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
            bool restored = await RestoreNormalVoltageAsync(forceKnownNormal: true).ConfigureAwait(false);
            stoppedAndRestored = restored;
            latestReport = restored
                ? new PowerGuardReport(PowerGuardState.Stopped, 0, 0, 0, 0, null, "守护已停止，电压已恢复")
                : new PowerGuardReport(PowerGuardState.WaitingForRescue, 0, 0, 0, 0, null, "守护已停止，但正常充电电压恢复失败");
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
            try
            {
                PowerGuardReport report = await SampleOnceAsync(cancellationToken).ConfigureAwait(false);
                lock (stateLock)
                {
                    latestReport = report;
                }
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
            if (consecutiveFailures > 0 && !cancellationToken.IsCancellationRequested)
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
        GuardChargeState nextState;
        string message;

        if (!adapterOnline && chargeState == GuardChargeState.Charging)
        {
            return new PowerGuardReport(
                PowerGuardState.Running,
                systemWatts,
                chargeWatts,
                totalWatts,
                cpuUtilization,
                snapshot.Rsoc,
                "适配器已断开，功率守护待机");
        }

        if (chargeState == GuardChargeState.Charging)
        {
            // v3.2 rescue: if a previous instance left a stop-voltage residue,
            // restore the known normal target before evaluating fresh power.
            (ushort? desired, ushort? queued) = await Task.Run(backend.ReadVoltageLever, cancellationToken).ConfigureAwait(false);
            if (adapterOnline && (!desired.HasValue || !queued.HasValue))
            {
                throw new InvalidOperationException("电压杠杆回读失败，拒绝执行停充决策");
            }

            if (adapterOnline && ((desired.HasValue && desired.Value < 16000) ||
                (queued.HasValue && queued.Value < 16000)))
            {
                if (!await RestoreNormalVoltageAsync().ConfigureAwait(false))
                {
                    throw new InvalidOperationException("检测到停充残留，但正常充电电压恢复失败");
                }
            }

            // The voltage lever is meaningful only during an active adapter
            // session.  On battery power it must never write a synthetic
            // stop voltage.
            bool overPower = adapterOnline && totalWatts > limitWatts;
            // If a configured safety sensor disappears, fail closed instead
            // of converting the missing value to zero.
            bool overSoc = socLimit.HasValue &&
                           (!currentSoc.HasValue || currentSoc.Value >= socLimit.Value);
            bool overTemp = adapterOnline && (!batteryCelsius.HasValue || batteryCelsius.Value >= temperatureLimit);
            if (adapterOnline && (overPower || overSoc || overTemp))
            {
                int stoppedTarget = snapshot.VoltageMv.Value - StopMarginMillivolts;
                if (stoppedTarget < 8000)
                {
                    throw new InvalidOperationException("电池电压异常，拒绝生成停充目标");
                }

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
            if (!adapterOnline)
            {
                // Once the adapter is gone, leave all EC voltage registers
                // untouched.  The next adapter attach event starts a fresh
                // state evaluation; this avoids writing during the unstable
                // detach transition.
                chargeState = GuardChargeState.Charging;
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
                if (!await RestoreNormalVoltageAsync().ConfigureAwait(false))
                {
                    throw new InvalidOperationException("恢复正常充电电压失败");
                }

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
        return await Task.Run(() => backend.SetVoltageLever(millivolts), cancellationToken).ConfigureAwait(false);
    }

    private async Task<EcVoltageWriteResult> MaintainVoltageAsync(int millivolts, CancellationToken cancellationToken)
    {
        return await Task.Run(() => backend.MaintainVoltageLever(millivolts), cancellationToken).ConfigureAwait(false);
    }

    private async Task<bool> RestoreNormalVoltageAsync(bool forceKnownNormal = false)
    {
        try
        {
            (ushort? desired, ushort? queued) = await Task.Run(backend.ReadVoltageLever).ConfigureAwait(false);
            if (!forceKnownNormal && desired.HasValue && queued.HasValue &&
                desired.Value == queued.Value && desired.Value >= 16000)
            {
                return true;
            }

            // v3.2: never reuse a previous stop-voltage residue as the
            // "normal" value; use the known safe 16600 mV constant instead.
            int normalVoltage = desired.HasValue && desired.Value >= 16000
                ? desired.Value
                : EcBackend.NormalVoltageMv;
            EcVoltageWriteResult result = await SetVoltageAsync(normalVoltage, CancellationToken.None).ConfigureAwait(false);
            return result.Success;
        }
        catch (Exception exception)
        {
            latestReport = new PowerGuardReport(PowerGuardState.WaitingForRescue, 0, 0, 0, 0, null, $"恢复电压失败：{exception.Message}");
            return false;
        }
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
