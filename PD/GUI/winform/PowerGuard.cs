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
    public double LimitWatts { get; init; } = 45D;
    public double HysteresisWatts { get; init; } = 2D;
    public int SampleIntervalMs { get; init; } = 250;
    public double IdleWatts { get; init; } = 20D;
    public double ScaleWatts { get; init; } = 25D;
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
    private readonly object stateLock = new();
    private Task? worker;
    private GuardChargeState chargeState = GuardChargeState.Charging;
    private double previousCpuTime;
    private double previousIdleTime;
    private PowerGuardReport latestReport = new(PowerGuardState.Stopped, 0, 0, 0, 0, null, "未启动");
    private int consecutiveFailures;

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

    public bool IsRunning => worker is not null && !worker.IsCompleted;

    public async Task<bool> StartAsync()
    {
        if (!backend.IsI2ecTrusted)
        {
            latestReport = new PowerGuardReport(PowerGuardState.Stopped, 0, 0, 0, 0, null, "I2EC 自校验未通过，守护拒绝启动");
            return false;
        }

        if (IsRunning)
        {
            return true;
        }

        if (!await RestoreNormalVoltageAsync())
        {
            return false;
        }

        chargeState = GuardChargeState.Charging;
        latestReport = new PowerGuardReport(PowerGuardState.Running, 0, 0, 0, 0, null, "守护已启动");
        worker = Task.Run(() => RunAsync(cancellation.Token));
        return true;
    }

    public async Task StopAsync()
    {
        cancellation.Cancel();
        Task current = worker ?? Task.CompletedTask;
        try
        {
            await current;
        }
        catch (OperationCanceledException)
        {
        }
        catch (Exception exception)
        {
            latestReport = new PowerGuardReport(PowerGuardState.WaitingForRescue, 0, 0, 0, 0, null, $"守护停止异常：{exception.Message}");
        }

        worker = null;
        await RestoreNormalVoltageAsync();
        latestReport = new PowerGuardReport(PowerGuardState.Stopped, 0, 0, 0, 0, null, "守护已停止，电压已恢复");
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
                PowerGuardReport report = await SampleOnceAsync(cancellationToken);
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
            }

            int delay = consecutiveFailures == 0
                ? options.SampleIntervalMs
                : Math.Min(options.SampleIntervalMs << Math.Min(consecutiveFailures, 4), 4000);
            int elapsed = (int)stopwatch.ElapsedMilliseconds;
            delay = Math.Max(0, delay - elapsed);
            await Task.Delay(delay, cancellationToken);
            if (consecutiveFailures > 0 && !cancellationToken.IsCancellationRequested)
            {
                consecutiveFailures = 0;
            }
        }
    }

    private async Task<PowerGuardReport> SampleOnceAsync(CancellationToken cancellationToken)
    {
        double currentTotalTime = GetTotalProcessorSeconds();
        double currentIdleTime = GetIdleProcessorSeconds();
        double deltaTime = currentTotalTime - previousCpuTime;
        double cpuUtilization = deltaTime <= 0D ? 0D : Math.Clamp(1D - (currentIdleTime - previousIdleTime) / deltaTime, 0D, 1D);
        previousCpuTime = currentTotalTime;
        previousIdleTime = currentIdleTime;

        EcSnapshot snapshot = await Task.Run(backend.ReadSnapshot, cancellationToken);
        double systemWatts = options.IdleWatts + options.ScaleWatts * cpuUtilization;
        double chargeWatts = snapshot.ChargeWatts ?? 0D;
        double totalWatts = systemWatts + chargeWatts;
        GuardChargeState nextState;
        string message;

        if (chargeState == GuardChargeState.Charging)
        {
            if (totalWatts > options.LimitWatts)
            {
                await SetVoltageAsync((snapshot.VoltageMv ?? 0) - StopMarginMillivolts, cancellationToken);
                nextState = GuardChargeState.StoppedByGuard;
                message = $"STOP：总功耗 {totalWatts:F1}W 超过 {options.LimitWatts:F0}W";
            }
            else
            {
                nextState = GuardChargeState.Charging;
                message = $"CHARGING：总功耗 {totalWatts:F1}W";
            }
        }
        else
        {
            if (snapshot.VoltageMv.HasValue && snapshot.VoltageMv.Value >= 8000)
            {
                int stoppedTarget = snapshot.VoltageMv.Value - StopMarginMillivolts;
                ushort? currentDesired = await ReadWordAsync(DesiredVoltageRegister, cancellationToken);
                ushort? currentQueued = await ReadWordAsync(QueuedVoltageRegister, cancellationToken);
                if (currentDesired != stoppedTarget || currentQueued != stoppedTarget)
                {
                    await SetVoltageAsync(stoppedTarget, cancellationToken);
                }
            }

            bool powerOk = systemWatts < options.LimitWatts - options.HysteresisWatts;
            if (powerOk)
            {
                await RestoreNormalVoltageAsync();
                nextState = GuardChargeState.Charging;
                message = $"RESUME：系统功耗 {systemWatts:F1}W 低于 {options.LimitWatts - options.HysteresisWatts:F0}W";
            }
            else
            {
                nextState = GuardChargeState.StoppedByGuard;
                message = $"维持停充：系统功耗 {systemWatts:F1}W";
            }
        }

        chargeState = nextState;
        return new PowerGuardReport(PowerGuardState.Running, systemWatts, chargeWatts, totalWatts, cpuUtilization, snapshot.Rsoc, message);
    }

    private async Task<ushort?> ReadWordAsync(ushort address, CancellationToken cancellationToken)
    {
        return await Task.Run(() => backend.ReadWordLittleEndian(address), cancellationToken);
    }

    private async Task SetVoltageAsync(int? millivolts, CancellationToken cancellationToken)
    {
        if (millivolts is not int voltage || voltage is < 8000 or > ushort.MaxValue)
        {
            return;
        }

        await Task.Run(async () =>
        {
            await WriteOrThrowAsync(DesiredVoltageRegister, (byte)(voltage & 0xFF), "desired low");
            await WriteOrThrowAsync((ushort)(DesiredVoltageRegister + 1), (byte)(voltage >> 8), "desired high");
            await WriteOrThrowAsync(QueuedVoltageRegister, (byte)(voltage & 0xFF), "queued low");
            await WriteOrThrowAsync((ushort)(QueuedVoltageRegister + 1), (byte)(voltage >> 8), "queued high");
            byte? originalPending = backend.ReadByte(PendingTriggerRegister);
            if (originalPending is null)
            {
                throw new InvalidOperationException("读取 pending 失败");
            }

            await WriteOrThrowAsync(PendingTriggerRegister, (byte)(originalPending.Value | 0x02), "pending trigger");
        }, cancellationToken);
    }

    private async Task WriteOrThrowAsync(ushort address, byte value, string label)
    {
        EcWriteResult result = await backend.SafeWriteByteAsync(address, value);
        if (!result.Success)
        {
            throw new InvalidOperationException($"写入 {label} 失败：{result.Message}");
        }
    }

    private async Task<bool> RestoreNormalVoltageAsync()
    {
        try
        {
            ushort? desired = await ReadWordAsync(DesiredVoltageRegister, CancellationToken.None);
            int normalVoltage = desired.HasValue && desired.Value >= 16000 ? desired.Value : EcBackend.NormalVoltageMv;
            await SetVoltageAsync(normalVoltage, CancellationToken.None);
            return true;
        }
        catch (Exception exception)
        {
            latestReport = new PowerGuardReport(PowerGuardState.WaitingForRescue, 0, 0, 0, 0, null, $"恢复电压失败：{exception.Message}");
            return false;
        }
    }

    public void Dispose()
    {
        cancellation.Cancel();
        try
        {
            worker?.Wait(TimeSpan.FromSeconds(2));
        }
        catch
        {
        }

        cancellation.Dispose();
        worker = null;
    }

    private enum GuardChargeState
    {
        Charging,
        StoppedByGuard,
    }
}
