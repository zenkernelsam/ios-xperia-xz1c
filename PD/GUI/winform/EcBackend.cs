using System.IO;
using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;

namespace Wujie14xBattery;

public enum EcBackendStatus
{
    NotInitialized,
    AcpiReady,
    I2ecReady,
    SelfValidationFailed,
}

public enum ChargeStrategy : byte
{
    Standard = 0b00,
    Balanced = 0b01,
    Stationary = 0b10,
}

public enum PerformanceMode : byte
{
    Gaming = 0x00,
    Turbo = 0x10,
    Office = 0xA0,
}

public sealed record EcWriteResult(bool Success, string Message, byte? Expected, byte? Actual);

public sealed record EcVoltageWriteResult(
    bool Success,
    string Message,
    int? ExpectedMillivolts,
    ushort? DesiredMillivolts,
    ushort? QueuedMillivolts);

public sealed record ChargeLimitState(
    byte? TargetPercent,
    bool TriggerHeld,
    bool GateEnabled,
    byte? TargetRaw,
    byte? TriggerRaw,
    byte? GateRaw);

public sealed record EcSnapshot(
    byte? Rsoc,
    int? CurrentMa,
    int? VoltageMv,
    double? ChargeWatts,
    int? BatteryTemperatureTenthsKelvin,
    int? CpuTemperature,
    int? DesignCapacityMah,
    int? FullChargeCapacityMah,
    int? CycleCount,
    byte? BatteryAlert,
    byte? AdapterLevelRaw,
    byte? ChargeTargetRaw,
    byte? GateRaw,
    byte? ApExistRaw,
    byte? PowerSourceRaw);

/// <summary>
/// Serializes every EC access, enforces the 250 ms safety interval, and routes
/// addresses above 0x7FF exclusively through the validated WinRing0 I2EC path.
/// </summary>
public sealed class EcBackend : IDisposable
{
    public const ushort LowAddressBoundary = 0x7FF;
    public const ushort ChargeTargetRegister = 0x07B9;
    public const ushort ChargeGateTriggerRegister = 0x07C3;
    public const ushort GateStatusRegister = 0x0742;
    public const ushort ChargeStrategyRegister = 0x07A6;
    public const ushort PerformanceModeRegister = 0x0751;
    public const ushort ApExistFlagRegister = 0x0741;
    public const ushort CustomGateRegister = 0x0727;
    public const ushort PlOverrideBaseRegister = 0x0783;
    public const ushort TccRegister = 0x0786;
    public const ushort FlexiChargeSlotRegister = 0x0773;
    public const ushort PowerSourceRegister = 0x0490;
    public const ushort StatusRegister = 0x0768;
    public const ushort SharedTriggerRegister = 0x0767;
    public const ushort UsbCPowerStateRegister = 0x07CC;
    public const ushort DesiredVoltageRegister = 0x0522;
    public const ushort QueuedVoltageRegister = 0x0836;
    public const ushort PendingVoltageRegister = 0x0832;
    public const ushort StoredLimitRegister = 0x087F;
    public const ushort FirmwareCounterRegister = 0x0802;
    public const ushort QueuedCurrentRegister = 0x0834;
    public const ushort NormalVoltageMv = 16600;
    public const int MinimumAccessIntervalMs = 250;

    private const string AcpiDevicePath = @"\\.\ACPIDriver";
    private const string WinRing0DevicePath = @"\\.\WinRing0_1_2_0";
    private const uint GenericRead = 0x80000000;
    private const uint GenericWrite = 0x40000000;
    private const uint FileShareRead = 1;
    private const uint FileShareWrite = 2;
    private const uint OpenExisting = 3;
    private const uint AcpiReadIoctl = 2621482120;
    private const uint AcpiWriteIoctl = 2621482124;
    private const uint ReadPortIoctl = 0x9C4060CC;
    private const uint WritePortIoctl = 0x9C40A0D8;
    private const ushort I2ecAddressHighPort = 0x681;
    private const ushort I2ecAddressLowPort = 0x682;
    private const ushort I2ecDataPort = 0x683;

    private readonly object accessGate = new();
    private readonly SemaphoreSlim writeQueue = new(1, 1);
    private SafeFileHandle? acpiHandle;
    private SafeFileHandle? winRing0Handle;
    private bool i2ecTrusted;
    private bool disposed;
    private bool handlesReady;
    private DateTime lastAccess = DateTime.MinValue;
    private DateTime powerCooldownUntil = DateTime.MinValue;
    private byte?[] i2ecSpctrlSamples = Array.Empty<byte?>();

    public EcBackendStatus Status { get; private set; } = EcBackendStatus.NotInitialized;
    public string LastError { get; private set; } = string.Empty;
    public bool HasAcpiChannel => acpiHandle is not null;
    public bool HasI2ecChannel => winRing0Handle is not null;
    public bool IsI2ecTrusted => i2ecTrusted;
    public bool IsElevated => Environment.IsPrivilegedProcess;
    public IReadOnlyList<byte?> I2ecSpctrlSamples => i2ecSpctrlSamples;

    public bool Initialize()
    {
        writeQueue.Wait();
        try
        {
            lock (accessGate)
            {
                if (disposed)
                {
                    LastError = "EC backend has already been disposed";
                    return false;
                }

                DisposeHandles();
                LastError = string.Empty;
                i2ecSpctrlSamples = Array.Empty<byte?>();

                try
                {
                    SafeFileHandle handle = NativeMethods.CreateFileW(
                        AcpiDevicePath,
                        GenericRead | GenericWrite,
                        FileShareRead | FileShareWrite,
                        IntPtr.Zero,
                        OpenExisting,
                        0,
                        IntPtr.Zero);
                    if (handle.IsInvalid)
                    {
                        handle.Dispose();
                    }
                    else
                    {
                        acpiHandle = handle;
                    }
                }
                catch (Exception exception)
                {
                    LastError = $"ACPIDriver unavailable: {exception.Message}";
                }

                try
                {
                    SafeFileHandle handle = NativeMethods.CreateFileW(
                        WinRing0DevicePath,
                        GenericRead | GenericWrite,
                        0,
                        IntPtr.Zero,
                        OpenExisting,
                        0,
                        IntPtr.Zero);
                    if (handle.IsInvalid)
                    {
                        handle.Dispose();
                        LastError = LastError.Length == 0
                            ? "WinRing0 not loaded"
                            : $"{LastError}; WinRing0 not loaded";
                    }
                    else
                    {
                        winRing0Handle = handle;
                    }
                }
                catch (Exception exception)
                {
                    LastError = LastError.Length == 0
                        ? $"WinRing0 unavailable: {exception.Message}"
                        : $"{LastError}; WinRing0 unavailable: {exception.Message}";
                }

                Status = acpiHandle is not null
                    ? EcBackendStatus.AcpiReady
                    : winRing0Handle is not null
                        ? EcBackendStatus.I2ecReady
                        : EcBackendStatus.NotInitialized;
                handlesReady = acpiHandle is not null || winRing0Handle is not null;
                return Status != EcBackendStatus.NotInitialized;
            }
        }
        finally
        {
            writeQueue.Release();
        }
    }

    /// <summary>
    /// Compares RSOC and the published charge target across both channels.
    /// A mismatch locks all high-address functionality.
    /// </summary>
    public bool SelfValidate()
    {
        if (disposed)
        {
            i2ecTrusted = false;
            Status = EcBackendStatus.NotInitialized;
            LastError = "EC backend has already been disposed";
            return false;
        }

        // Serialize validation with all other writes/reads.  It is normally
        // called before the worker starts, but this also makes an explicit
        // revalidation safe while the UI is open.
        writeQueue.Wait();
        try
        {
            return SelfValidateCore();
        }
        finally
        {
            writeQueue.Release();
        }
    }

    private bool SelfValidateCore()
    {
        if (disposed)
        {
            i2ecTrusted = false;
            Status = EcBackendStatus.NotInitialized;
            LastError = "EC backend has already been disposed";
            return false;
        }

        // A same-channel comparison is not a validation.  The reference
        // verifier requires a second, independent ACPIDriver result; without
        // it an I2EC half-load state could simply compare its own garbage to
        // itself and unlock high-address writes.
        if (!handlesReady || winRing0Handle is null || acpiHandle is null)
        {
            lock (accessGate)
            {
                i2ecTrusted = false;
                Status = HasAcpiChannel || HasI2ecChannel
                    ? EcBackendStatus.SelfValidationFailed
                    : EcBackendStatus.NotInitialized;
                LastError = "I2EC self-validation requires both I2EC and ACPIDriver channels";
            }
            return false;
        }

        lock (accessGate)
        {
            i2ecTrusted = false;
            LastError = string.Empty;

            foreach (ushort address in new[] { (ushort)0x04AB, ChargeTargetRegister })
            {
                Throttle();
                byte? viaI2ec = ReadI2ec(address);
                Throttle();
                byte? viaAcpi = ReadAcpi(address);
                if (viaI2ec is null || viaAcpi is null || viaI2ec.Value != viaAcpi.Value)
                {
                    Status = EcBackendStatus.SelfValidationFailed;
                    LastError = $"I2EC validation failed at 0x{address:X3} (I2EC={Format(viaI2ec)}, reference={Format(viaAcpi)})";
                    return false;
                }

                if (address == 0x04AB && (viaI2ec.Value > 100 || viaAcpi.Value > 100))
                {
                    Status = EcBackendStatus.SelfValidationFailed;
                    LastError = $"RSOC validation returned an implausible value (I2EC={viaI2ec.Value}, reference={viaAcpi.Value})";
                    return false;
                }
            }

            // SPCTRL1 can briefly expose a restricted mode while the EC
            // changes power state. Take the same three samples as the
            // authoritative Python verifier, but reject the known all-
            // 0x3F interleaved-garbage pattern even though its low bits
            // look writable.
            byte?[] samples = new byte?[3];
            for (int i = 0; i < samples.Length; i++)
            {
                Throttle();
                samples[i] = ReadI2ec(0x200D);
            }

            i2ecSpctrlSamples = samples;
            bool rwReady = samples.Any(sample =>
                sample.HasValue && (sample.Value & 0x03) == 0x03);
            bool allKnownGarbage = samples.All(sample =>
                sample.HasValue && (sample.Value & 0x3F) == 0x3F);
            bool healthyMode = samples.Any(sample => sample == 0xCB) ||
                               (rwReady && !allKnownGarbage);

            if (!healthyMode)
            {
                Status = EcBackendStatus.SelfValidationFailed;
                string samplesText = string.Join(", ", samples.Select(Format));
                LastError = $"I2EC control mode invalid (SPCTRL1 samples: {samplesText})";
                return false;
            }

            i2ecTrusted = true;
            Status = EcBackendStatus.I2ecReady;
            return true;
        }
    }

    public byte? ReadByte(ushort address)
    {
        lock (accessGate)
        {
            if (disposed)
            {
                return null;
            }

            Throttle();
            return ReadThroughRaw(address);
        }
    }

    public ushort? ReadWordLittleEndian(ushort address)
    {
        lock (accessGate)
        {
            if (disposed)
            {
                return null;
            }

            Throttle();
            return ReadWordRaw(address);
        }
    }

    public async Task<EcWriteResult> SafeWriteByteAsync(ushort address, byte value)
    {
        return await Task.Run(() => SafeWriteByte(address, value));
    }

    public async Task<byte?> ReadByteAsync(ushort address)
    {
        return await Task.Run(() => ReadByte(address));
    }
    public EcWriteResult SafeWriteByte(ushort address, byte value)
    {
        return ExecuteWriteTransaction(() => SafeWriteByteCore(address, value));
    }

    private EcWriteResult SafeWriteByteCore(
        ushort address,
        byte value,
        bool allowChargeLimitSequence = false,
        bool forceI2ec = false,
        bool allowStructuredWrite = false,
        bool allowVoltageLeverSequence = false)
    {
        if (!Environment.IsPrivilegedProcess)
        {
            LastError = "管理员权限是 EC 写入的前置条件";
            return new EcWriteResult(false, LastError, value, null);
        }

        if (!IsWritePolicyAllowed(
                address,
                value,
                allowChargeLimitSequence,
                allowStructuredWrite,
                allowVoltageLeverSequence,
                out string policyError))
        {
            LastError = policyError;
            return new EcWriteResult(false, policyError, value, null);
        }

        if (forceI2ec && !i2ecTrusted)
        {
            LastError = "I2EC is not trusted; the requested operation was blocked";
            return new EcWriteResult(false, LastError, value, null);
        }

        Throttle();
        byte? original = ReadThroughRaw(address, forceI2ec);
        if (original is null)
        {
            return new EcWriteResult(false, "Failed to read the original value before writing", value, null);
        }

        // D10 JUDGE step: do not touch an already-correct register.
        if (original == value)
        {
            return new EcWriteResult(true, $"Already 0x{value:X2}; no write needed", value, original);
        }

        Throttle();
        if (!WriteThrough(
                address,
                value,
                forceI2ec,
                allowChargeLimitSequence,
                allowStructuredWrite,
                allowVoltageLeverSequence))
        {
            return new EcWriteResult(false, "EC write request failed", value, original);
        }

        // D10 WAIT step: allow at least one firmware scheduling period before
        // judging the readback.
        Thread.Sleep(1000);
        Throttle();
        byte? verified = ReadThroughRaw(address, forceI2ec);
        return verified == value
            ? new EcWriteResult(true, $"Verified 0x{value:X2}", value, verified)
            : new EcWriteResult(false, $"Verification failed after write: expected 0x{value:X2}, found {Format(verified)}", value, verified);
    }

    public EcWriteResult SetChargeLimit(byte targetPercent)
    {
        // 范围说明：EC 寄存器支持 1-100；GUI 充电上限滑条限制为 20-100（产品决策，避免过低上限误锁充电）。
        if (targetPercent is < 20 or > 100)
        {
            return new EcWriteResult(false, "Charge limit must be between 20% and 100%", null, null);
        }

        if (!Environment.IsPrivilegedProcess)
        {
            return new EcWriteResult(false, "需要管理员权限才能设置充电上限", targetPercent, null);
        }

        // The verified two-step recipe is deliberately an I2EC transaction.
        // Keeping both writes on the same validated channel avoids mixing an
        // ACPIDriver read with an I2EC trigger while the EC is changing state.
        if (!IsI2ecTrusted)
        {
            return new EcWriteResult(false, "I2EC 自校验未通过，拒绝执行充电上限设置", null, null);
        }

        return ExecuteWriteTransaction(() => SetChargeLimitCore(targetPercent));
    }

    private EcWriteResult SetChargeLimitCore(byte targetPercent)
    {
        // D10 READ/JUDGE: the gate is a result indicator, never a write target.
        Throttle();
        byte? currentTarget = ReadThroughRaw(ChargeTargetRegister, forceI2ec: true);
        byte? currentTrigger = ReadThroughRaw(ChargeGateTriggerRegister, forceI2ec: true);
        byte? currentGate = ReadThroughRaw(GateStatusRegister, forceI2ec: true);
        byte? powerSource = ReadThroughRaw(PowerSourceRegister, forceI2ec: true);
        if (currentTarget is null || currentTrigger is null || currentGate is null || powerSource is null)
        {
            return new EcWriteResult(false, "读取充电上限状态失败，未执行写入", targetPercent, null);
        }

        if ((powerSource.Value & 0x01) == 0)
        {
            return new EcWriteResult(false, "适配器未在线，拒绝触发充电上限", targetPercent, powerSource);
        }

        // 0x07B9 bit7 is an EC-owned stop indicator.  Preserve it while
        // changing only bits 6:0, as required by apply_charge_targets.py.
        byte targetValue = (byte)((currentTarget.Value & 0x80) | targetPercent);
        bool targetAlreadyCorrect = (currentTarget.Value & 0x7F) == targetPercent;
        bool gateAlreadyEnabled = (currentGate.Value & 0x04) != 0;
        bool triggerAlreadyHeld = currentTrigger.Value == 0x04;
        if (targetAlreadyCorrect && gateAlreadyEnabled && triggerAlreadyHeld)
        {
            return new EcWriteResult(
                true,
                $"充电上限已是 {targetPercent}% 且 gate 已生效，无需写入",
                targetPercent,
                currentTarget);
        }

        // D10 WRITE: Step 1 publishes the target, Step 2 arms the gate and is
        // intentionally not restored afterwards.
        if (!targetAlreadyCorrect)
        {
            Throttle();
            if (!WriteThrough(ChargeTargetRegister, targetValue, forceI2ec: true, allowChargeLimitSequence: true))
            {
                return new EcWriteResult(false, "写入 0x07B9 失败", targetValue, currentTarget);
            }
        }

        Throttle();
        if (!WriteThrough(ChargeGateTriggerRegister, 0x04, forceI2ec: true, allowChargeLimitSequence: true))
        {
            return new EcWriteResult(false, "写入 0x07C3=0x04 失败", 0x04, currentTrigger);
        }

        // D10 WAIT: give the EC at least one scheduling period to consume the
        // trigger before inspecting the gate.
        Thread.Sleep(1000);
        Throttle();
        byte? verifiedTarget = ReadThroughRaw(ChargeTargetRegister, forceI2ec: true);
        byte? verifiedTrigger = ReadThroughRaw(ChargeGateTriggerRegister, forceI2ec: true);
        byte? verifiedGate = ReadThroughRaw(GateStatusRegister, forceI2ec: true);
        bool targetOk = verifiedTarget.HasValue && (verifiedTarget.Value & 0x7F) == targetPercent;
        bool triggerOk = verifiedTrigger == 0x04;
        bool gateOk = verifiedGate.HasValue && (verifiedGate.Value & 0x04) != 0;
        if (!targetOk || !triggerOk || !gateOk)
        {
            string gateText = verifiedGate.HasValue ? $"0x{verifiedGate.Value:X2}" : "读取失败";
            string triggerText = verifiedTrigger.HasValue ? $"0x{verifiedTrigger.Value:X2}" : "读取失败";
            return new EcWriteResult(
                false,
                $"充电上限写入未完成：target={(targetOk ? "OK" : "不符")}，trigger={triggerText}，gate={gateText}",
                targetPercent,
                verifiedTarget);
        }

        return new EcWriteResult(
            true,
            $"充电上限已应用为 {targetPercent}%；EC gate 已生效（0x07C3 保持 0x04）",
            targetPercent,
            verifiedTarget);
    }

    /// <summary>
    /// Applies the voltage-lever transaction used by the 45W guard.  All
    /// three control locations are forced through the validated I2EC path,
    /// including 0x0522 (which is below the ACPIDriver boundary), so a single
    /// guard action cannot mix two EC clients.
    /// </summary>
    public EcVoltageWriteResult SetVoltageLever(int millivolts)
    {
        if (millivolts is < 8000 or > ushort.MaxValue)
        {
            return new EcVoltageWriteResult(false, "充电电压目标超出安全范围", millivolts, null, null);
        }

        if (!Environment.IsPrivilegedProcess)
        {
            return new EcVoltageWriteResult(false, "需要管理员权限才能写入电压杠杆", millivolts, null, null);
        }

        if (!IsI2ecTrusted)
        {
            return new EcVoltageWriteResult(false, "I2EC 自校验未通过，拒绝电压杠杆写入", millivolts, null, null);
        }

        return ExecuteWriteTransaction(() => SetVoltageLeverCore(millivolts, waitForFirmwareCycle: true));
    }

    /// <summary>
    /// Maintains an already-running voltage-lever stop state.  The guard calls
    /// this on every 250 ms pass; unlike a user-initiated setting it must not
    /// sleep for a full firmware period after every hold write.  It still does
    /// READ → JUDGE → WRITE → paced VERIFY, while the next pass provides the
    /// continuous hold against the EC's approximately one-second rewrite.
    /// </summary>
    public EcVoltageWriteResult MaintainVoltageLever(int millivolts)
    {
        if (millivolts is < 8000 or > ushort.MaxValue)
        {
            return new EcVoltageWriteResult(false, "充电电压目标超出安全范围", millivolts, null, null);
        }

        if (!Environment.IsPrivilegedProcess)
        {
            return new EcVoltageWriteResult(false, "需要管理员权限才能维持电压杠杆", millivolts, null, null);
        }

        if (!IsI2ecTrusted)
        {
            return new EcVoltageWriteResult(false, "I2EC 自校验未通过，拒绝维持电压杠杆", millivolts, null, null);
        }

        return ExecuteWriteTransaction(() => SetVoltageLeverCore(millivolts, waitForFirmwareCycle: false));
    }

    private EcVoltageWriteResult SetVoltageLeverCore(int millivolts, bool waitForFirmwareCycle)
    {
        Throttle();
        ushort? desired = ReadWordRaw(DesiredVoltageRegister, forceI2ec: true);
        ushort? queued = ReadWordRaw(QueuedVoltageRegister, forceI2ec: true);
        byte? pending = ReadThroughRaw(PendingVoltageRegister, forceI2ec: true);
        if (desired is null || queued is null || pending is null)
        {
            return new EcVoltageWriteResult(false, "读取电压杠杆当前值失败，未执行写入", millivolts, desired, queued);
        }

        if (desired.Value == millivolts && queued.Value == millivolts)
        {
            return new EcVoltageWriteResult(true, "电压杠杆已是目标值，无需写入", millivolts, desired, queued);
        }

        Throttle();
        if (!WriteWordRaw(
                DesiredVoltageRegister,
                (ushort)millivolts,
                allowVoltageLeverSequence: true) ||
            !WriteWordRaw(
                QueuedVoltageRegister,
                (ushort)millivolts,
                allowVoltageLeverSequence: true) ||
            !WriteThrough(
                PendingVoltageRegister,
                (byte)(pending.Value | 0x02),
                forceI2ec: true,
                allowVoltageLeverSequence: true))
        {
            return new EcVoltageWriteResult(false, "电压杠杆写入失败", millivolts, desired, queued);
        }

        if (waitForFirmwareCycle)
        {
            // D10 WAIT for a user-visible setting transition.
            Thread.Sleep(1000);
        }

        Throttle();
        ushort? verifiedDesired = ReadWordRaw(DesiredVoltageRegister, forceI2ec: true);
        ushort? verifiedQueued = ReadWordRaw(QueuedVoltageRegister, forceI2ec: true);
        bool verified = verifiedDesired == millivolts && verifiedQueued == millivolts;
        return new EcVoltageWriteResult(
            verified,
            verified ? "电压杠杆已验证" : "电压杠杆回读不符",
            millivolts,
            verifiedDesired,
            verifiedQueued);
    }

    public (ushort? DesiredMillivolts, ushort? QueuedMillivolts) ReadVoltageLever()
    {
        lock (accessGate)
        {
            if (disposed || !i2ecTrusted)
            {
                return (null, null);
            }

            Throttle();
            return (
                ReadWordRaw(DesiredVoltageRegister, forceI2ec: true),
                ReadWordRaw(QueuedVoltageRegister, forceI2ec: true));
        }
    }

    /// <summary>Reads the EC power-source status bit without writing it.</summary>
    public bool? ReadAdapterOnline()
    {
        lock (accessGate)
        {
            if (disposed)
            {
                return null;
            }

            Throttle();
            byte? raw = ReadThroughRaw(PowerSourceRegister);
            return raw.HasValue ? (raw.Value & 0x01) != 0 : null;
        }
    }

    public bool IsChargeGateEnabled()
    {
        return ReadChargeLimitState().GateEnabled;
    }

    /// <summary>Reads the gate status without ever treating it as writable.</summary>
    public byte? ReadChargeGateStatus()
    {
        lock (accessGate)
        {
            if (disposed)
            {
                return null;
            }

            Throttle();
            return ReadThroughRaw(GateStatusRegister, forceI2ec: i2ecTrusted);
        }
    }

    public ChargeLimitState ReadChargeLimitState()
    {
        lock (accessGate)
        {
            if (disposed)
            {
                return new ChargeLimitState(null, false, false, null, null, null);
            }

            Throttle();
            bool forceI2ec = i2ecTrusted;
            byte? target = ReadThroughRaw(ChargeTargetRegister, forceI2ec);
            byte? trigger = ReadThroughRaw(ChargeGateTriggerRegister, forceI2ec);
            byte? gate = ReadThroughRaw(GateStatusRegister, forceI2ec);
            return new ChargeLimitState(
                target.HasValue ? (byte)(target.Value & 0x7F) : null,
                trigger == 0x04,
                gate.HasValue && (gate.Value & 0x04) != 0,
                target,
                trigger,
                gate);
        }
    }

    /// <summary>读取当前充电策略档位（0x07A6 bits5:4）。</summary>
    public byte? ReadChargeStrategy()
    {
        byte? raw = ReadByte(ChargeStrategyRegister);
        return raw.HasValue ? (byte)((raw.Value >> 4) & 0x03) : null;
    }

    /// <summary>
    /// 设置充电策略档位（RMW: 清 bits5:4，保留 bit3 触控板 LED 等其余位）。
    /// 前置：ApExist(0x0741.bit0)=1（适配器在线）。
    /// </summary>
    public EcWriteResult SetChargeStrategy(byte strategyBits)
    {
        if (strategyBits > 2)
        {
            return new EcWriteResult(false, "充电策略档位无效", null, null);
        }

        return ExecuteWriteTransaction(() =>
        {
            EcWriteResult onlineResult = EnsureAdapterOnlineCore();
            if (!onlineResult.Success)
            {
                return onlineResult;
            }

            EcWriteResult apResult = EnsureApExistCore();
            if (!apResult.Success)
            {
                return apResult;
            }

            Throttle();
            byte? current = ReadThroughRaw(ChargeStrategyRegister);
            if (!current.HasValue)
            {
                return new EcWriteResult(false, "读取充电策略失败", strategyBits, null);
            }

            // Keep every unrelated bit (notably the touchpad LED bit 3).
            byte target = (byte)((current.Value & 0xCF) | (strategyBits << 4));
            if (target == current.Value)
            {
                return new EcWriteResult(true, "充电策略已是目标档位", strategyBits, current.Value);
            }

            EcWriteResult result = SafeWriteByteCore(
                ChargeStrategyRegister,
                target,
                allowStructuredWrite: true);
            return result.Success
                ? new EcWriteResult(true, $"充电策略已设为档位 {strategyBits}（位域 0x{target:X2}）", target, result.Actual)
                : result;
        });
    }

    /// <summary>读取性能模式字节（0x0751）。</summary>
    public byte? ReadPerformanceMode()
    {
        return ReadByte(PerformanceModeRegister);
    }

    /// <summary>
    /// 设置性能模式（Office=0xA0 / Gaming=0x00 / Turbo=0x10）。
    /// 仅插电时固件会消费；电池模式下回读若不生效会在结果消息中说明。
    /// </summary>
    public EcWriteResult SetPerformanceMode(byte mode)
    {
        if (mode is not (0xA0 or 0x00 or 0x10))
        {
            return new EcWriteResult(false, "性能模式值无效", null, null);
        }

        return ExecuteWriteTransaction(() =>
        {
            EcWriteResult onlineResult = EnsureAdapterOnlineCore();
            if (!onlineResult.Success)
            {
                return onlineResult;
            }

            EcWriteResult apResult = EnsureApExistCore();
            if (!apResult.Success)
            {
                return apResult;
            }

            Throttle();
            byte? current = ReadThroughRaw(PerformanceModeRegister);
            if (current == mode)
            {
                return new EcWriteResult(true, "性能模式已是目标档位", mode, current);
            }

            EcWriteResult result = SafeWriteByteCore(PerformanceModeRegister, mode);
            return result.Success
                ? result
                : new EcWriteResult(
                    false,
                    "性能模式写入未生效（可能处于电池模式，仅插电生效）或写入被拒绝",
                    mode,
                    result.Actual);
        });
    }

    /// <summary>
    /// 读取 PL override 门控状态：返回 (ApExist, CustomGate)；
    /// 两者都满足才允许写 0x0783-85。
    /// </summary>
    public (bool ApExist, bool CustomGateEnabled) ReadPlGate()
    {
        lock (accessGate)
        {
            if (disposed)
            {
                return (false, false);
            }

            Throttle();
            return ReadPlGateCore();
        }
    }

    /// <summary>
    /// 启用 PL override 门控（蓝图 GUI_PLAN 4.2 启用顺序）：
    /// 先写 0x0741.bit0=1（ApExist），再写 0x0727|=0x40（CustomerModeLight），之后才写 PL。
    /// 参照权威 wujie14x_battery_tool.py（ensure_ap + 0x0727|=0x40）。
    /// </summary>
    public EcWriteResult EnablePlGate()
    {
        return ExecuteWriteTransaction(() =>
        {
            EcWriteResult onlineResult = EnsureAdapterOnlineCore();
            if (!onlineResult.Success)
            {
                return onlineResult;
            }

            EcWriteResult apResult = EnsureApExistCore();
            if (!apResult.Success)
            {
                return apResult;
            }

            Throttle();
            byte? customGate = ReadThroughRaw(CustomGateRegister);
            if (!customGate.HasValue)
            {
                return new EcWriteResult(false, "读取 Custom 门控失败", null, null);
            }

            if ((customGate.Value & 0x40) == 0)
            {
                EcWriteResult result = SafeWriteByteCore(
                    CustomGateRegister,
                    (byte)(customGate.Value | 0x40),
                    allowStructuredWrite: true);
                if (!result.Success)
                {
                    return new EcWriteResult(false, $"启用 Custom 门控失败：{result.Message}", null, null);
                }
            }

            return new EcWriteResult(true, "PL 门控已启用（ApExist + CustomerModeLight）", null, null);
        });
    }

    /// <summary>
    /// 写 CPU 功耗墙 PL override（0x0783/84/85，字节=W，0=跟随 BIOS）。
    /// 门控：ApExist=1 且 0x0727.bit6=1；任一不满足则拒绝写入（可先调 EnablePlGate）。
    /// PL4 双倍标志：0x0727.bit7=1 时写入值需 ÷2（EC 固件自动翻倍，参照 ec-mode-switch.md）。
    /// </summary>
    public EcWriteResult SetPlOverride(int? pl1, int? pl2, int? pl4)
    {
        if (pl1 is not null && pl1 is < 0 or > 100 ||
            pl2 is not null && pl2 is < 0 or > 100 ||
            pl4 is not null && pl4 is < 0 or > 100)
        {
            return new EcWriteResult(false, "PL override 值需在 0-100W 之间", null, null);
        }

        if (pl1 is null && pl2 is null && pl4 is null)
        {
            return new EcWriteResult(false, "没有需要写入的 PL 值", null, null);
        }

        return ExecuteWriteTransaction(() =>
        {
            EcWriteResult onlineResult = EnsureAdapterOnlineCore();
            if (!onlineResult.Success)
            {
                return onlineResult;
            }

            (bool apExist, bool customGate) = ReadPlGateCore();
            if (!apExist)
            {
                return new EcWriteResult(false, "ApExist 不在线（0x0741.bit0=0），PL 门控不满足（可先启用门控）", null, null);
            }

            if (!customGate)
            {
                return new EcWriteResult(false, "Custom 门控未启用（0x0727.bit6=0），PL 写入被拒绝（可先启用门控）", null, null);
            }

            Throttle();
            byte? customGateRaw = ReadThroughRaw(CustomGateRegister);
            if (!customGateRaw.HasValue)
            {
                return new EcWriteResult(false, "读取 PL4 双倍标志失败", null, null);
            }

            bool pl4Double = (customGateRaw.Value & 0x80) != 0;
            List<(ushort Address, byte Value)> writes = new();
            if (pl1.HasValue)
            {
                writes.Add((PlOverrideBaseRegister, (byte)pl1.Value));
            }

            if (pl2.HasValue)
            {
                writes.Add(((ushort)(PlOverrideBaseRegister + 1), (byte)pl2.Value));
            }

            if (pl4.HasValue)
            {
                byte pl4Value = (byte)(pl4Double ? Math.Max(0, pl4.Value / 2) : pl4.Value);
                writes.Add(((ushort)(PlOverrideBaseRegister + 2), pl4Value));
            }

            foreach ((ushort address, byte value) in writes)
            {
                EcWriteResult result = SafeWriteByteCore(address, value);
                if (!result.Success)
                {
                    return new EcWriteResult(false, $"PL 写入失败 @0x{address:X3}：{result.Message}", value, result.Actual);
                }
            }

            return new EcWriteResult(true, $"PL override 已应用（PL1={pl1?.ToString() ?? "保持不变"}，PL2={pl2?.ToString() ?? "保持不变"}，PL4={pl4?.ToString() ?? "保持不变"}{(pl4Double ? "，双倍标志=1 已÷2" : "")}）", null, null);
        });
    }

    /// <summary>读取 TCC 完整字节（0x0786）。</summary>
    public byte? ReadTcc()
    {
        return ReadByte(TccRegister);
    }

    /// <summary>
    /// 设置 TCC 温度目标（0x0786）：启用 = (目标°C & 0x7F) | 0x80；禁用 = 0x00。
    /// 拦截裸 0x80（目标 0 且启用是危险态）。
    /// </summary>
    public EcWriteResult SetTcc(byte? targetCelsius, bool enable)
    {
        if (enable)
        {
            if (!targetCelsius.HasValue || targetCelsius.Value == 0)
            {
                return new EcWriteResult(false, "禁止裸 0x80：TCC 目标温度不能为 0", null, null);
            }

            if (targetCelsius.Value > 100)
            {
                return new EcWriteResult(false, "TCC 目标需在 1-100°C 之间", null, null);
            }
        }

        return ExecuteWriteTransaction(() =>
        {
            EcWriteResult onlineResult = EnsureAdapterOnlineCore();
            if (!onlineResult.Success)
            {
                return onlineResult;
            }

            EcWriteResult apResult = EnsureApExistCore();
            if (!apResult.Success)
            {
                return apResult;
            }

            byte value = enable ? (byte)((targetCelsius!.Value & 0x7F) | 0x80) : (byte)0x00;
            Throttle();
            byte? current = ReadThroughRaw(TccRegister);
            if (current == value)
            {
                return new EcWriteResult(true, "TCC 已是目标状态", value, current);
            }

            return SafeWriteByteCore(TccRegister, value, allowStructuredWrite: true);
        });
    }

    /// <summary>读取 FlexiCharge 持久化槽（0x0773）；0xFF 表示未格式化（stock 固件）。</summary>
    public byte? ReadFlexiChargeSlot()
    {
        return ReadByte(FlexiChargeSlotRegister);
    }

    /// <summary>FlexiCharge 下限可用判定：bit7 有效且低限 bits6:0∈[1,95]（本机 0x0773=0xFF → False）。</summary>
    public bool IsFlexiChargeLowerLimitAvailable()
    {
        byte? slot = ReadFlexiChargeSlot();
        return slot.HasValue && (slot.Value & 0x80) != 0 && (slot.Value & 0x7F) is >= 1 and <= 95;
    }

    public EcSnapshot ReadSnapshot()
    {
        lock (accessGate)
        {
            if (disposed)
            {
                return EmptySnapshot();
            }

            // One complete monitor snapshot is one logical EC transaction.
            // The 250 ms gate is applied between transactions, while the
            // adjacent byte reads inside a word remain coherent and fast.
            Throttle();
            ushort? rawCurrent = ReadWordRaw(0x0434);
            ushort? rawVoltage = ReadWordRaw(0x0438);
            int? currentMa = rawCurrent.HasValue ? ToSigned16(rawCurrent.Value) : null;
            double? chargeWatts = CalculateChargeWatts(currentMa, rawVoltage);

            return new EcSnapshot(
                NormalizeRsoc(ReadThroughRaw(0x04AB)),
                currentMa,
                rawVoltage,
                chargeWatts,
                ReadWordRaw(0x04A2),
                ReadThroughRaw(0x043E),
                ReadWordRaw(0x0402),
                ReadWordRaw(0x0404),
                ReadWordRaw(0x04A6),
                ReadThroughRaw(0x0494),
                ReadThroughRaw(0x049F),
                ReadThroughRaw(ChargeTargetRegister),
                ReadThroughRaw(GateStatusRegister),
                ReadThroughRaw(ApExistFlagRegister),
                ReadThroughRaw(PowerSourceRegister));
        }
    }

    /// <summary>
    /// Fast, I2EC-only sample for the 250 ms power-guard loop.  The full UI
    /// snapshot contains many informational fields and must not be used by a
    /// control loop: doing so would turn the intended 250 ms cadence into a
    /// multi-second sequence of unrelated reads.
    /// </summary>
    public EcSnapshot ReadPowerGuardSnapshot()
    {
        lock (accessGate)
        {
            if (disposed || !i2ecTrusted)
            {
                throw new InvalidOperationException("I2EC is unavailable or no longer trusted");
            }

            Throttle();
            ushort? rawCurrent = ReadWordRaw(0x0434, forceI2ec: true);
            ushort? rawVoltage = ReadWordRaw(0x0438, forceI2ec: true);
            int? currentMa = rawCurrent.HasValue ? ToSigned16(rawCurrent.Value) : null;
            return new EcSnapshot(
                NormalizeRsoc(ReadThroughRaw(0x04AB, forceI2ec: true)),
                currentMa,
                rawVoltage,
                CalculateChargeWatts(currentMa, rawVoltage),
                ReadWordRaw(0x04A2, forceI2ec: true),
                null,
                null,
                null,
                null,
                null,
                null,
                ReadThroughRaw(ChargeTargetRegister, forceI2ec: true),
                ReadThroughRaw(GateStatusRegister, forceI2ec: true),
                ReadThroughRaw(ApExistFlagRegister, forceI2ec: true),
                ReadThroughRaw(PowerSourceRegister, forceI2ec: true));
        }
    }

    private byte? ReadThroughRaw(ushort address, bool forceI2ec = false)
    {
        if (address > LowAddressBoundary && !i2ecTrusted)
        {
            // High-address reads are just as untrustworthy as high-address
            // writes until the independent I2EC/ACPI comparison passes.
            // SelfValidateCore calls ReadI2ec directly for the probe itself.
            return null;
        }

        if (!forceI2ec && address <= LowAddressBoundary && HasAcpiChannel)
        {
            return ReadAcpi(address);
        }

        return ReadI2ec(address);
    }

    private ushort? ReadWordRaw(ushort address, bool forceI2ec = false)
    {
        byte? low = ReadThroughRaw(address, forceI2ec);
        byte? high = ReadThroughRaw((ushort)(address + 1), forceI2ec);
        return low.HasValue && high.HasValue
            ? (ushort)(low.Value | (high.Value << 8))
            : null;
    }

    private bool WriteWordRaw(
        ushort address,
        ushort value,
        bool allowVoltageLeverSequence = false)
    {
        return WriteThrough(
                   address,
                   (byte)value,
                   forceI2ec: true,
                   allowVoltageLeverSequence: allowVoltageLeverSequence) &&
               WriteThrough(
                   (ushort)(address + 1),
                   (byte)(value >> 8),
                   forceI2ec: true,
                   allowVoltageLeverSequence: allowVoltageLeverSequence);
    }

    private bool WriteThrough(
        ushort address,
        byte value,
        bool forceI2ec = false,
        bool allowChargeLimitSequence = false,
        bool allowStructuredWrite = false,
        bool allowVoltageLeverSequence = false)
    {
        if (!IsWritePolicyAllowed(
                address,
                value,
                allowChargeLimitSequence,
                allowStructuredWrite,
                allowVoltageLeverSequence,
                out string policyError))
        {
            LastError = policyError;
            return false;
        }

        if (address > LowAddressBoundary || forceI2ec)
        {
            if (!i2ecTrusted)
            {
                LastError = $"EC address 0x{address:X4} blocked because I2EC is untrusted";
                return false;
            }

            return WriteI2ec(address, value);
        }

        if (HasAcpiChannel)
        {
            return WriteAcpi(address, value);
        }

        if (i2ecTrusted)
        {
            return WriteI2ec(address, value);
        }

        LastError = $"EC address 0x{address:X4} has no usable channel";
        return false;
    }

    /// <summary>
    /// Read-only policy query used by diagnostics.  It intentionally does not
    /// open a device or attempt a write.
    /// </summary>
    public bool IsWritePolicyAllowed(ushort address, byte value, out string reason)
    {
        return IsWritePolicyAllowed(
            address,
            value,
            allowChargeLimitSequence: false,
            allowStructuredWrite: false,
            allowVoltageLeverSequence: false,
            out reason);
    }

    /// <summary>
    /// Read-only channel/policy check.  Unlike SafeWriteByte this method never
    /// opens a transaction and never touches the EC; it is suitable for the
    /// safety-check diagnostic command.
    /// </summary>
    public bool CanWriteAddress(ushort address, byte value, out string reason)
    {
        if (!IsWritePolicyAllowed(address, value, out reason))
        {
            return false;
        }

        if (address > LowAddressBoundary && !i2ecTrusted)
        {
            reason = $"高地址 0x{address:X4} 需要已验证的 I2EC 通道";
            return false;
        }

        if (address <= LowAddressBoundary && !HasAcpiChannel && !i2ecTrusted)
        {
            reason = $"地址 0x{address:X4} 没有可用 EC 通道";
            return false;
        }

        reason = string.Empty;
        return true;
    }

    private static bool IsWritePolicyAllowed(
        ushort address,
        byte value,
        bool allowChargeLimitSequence,
        bool allowStructuredWrite,
        bool allowVoltageLeverSequence,
        out string reason)
    {
        if (address is PowerSourceRegister or GateStatusRegister or StatusRegister)
        {
            reason = $"禁止写入状态寄存器 0x{address:X4}";
            return false;
        }

        if (address == UsbCPowerStateRegister)
        {
            reason = "禁止写入 0x07CC：该地址是固件维护的只读复合电源状态";
            return false;
        }

        bool isVoltageLeverRegister =
            address == DesiredVoltageRegister ||
            address == DesiredVoltageRegister + 1 ||
            address == QueuedVoltageRegister ||
            address == QueuedVoltageRegister + 1 ||
            address == PendingVoltageRegister;
        if (isVoltageLeverRegister && !allowVoltageLeverSequence)
        {
            reason = $"禁止裸写电压杠杆寄存器 0x{address:X4}；必须使用 desired+queued+pending 组合事务";
            return false;
        }

        bool isRmwRegister =
            address == ApExistFlagRegister ||
            address == CustomGateRegister ||
            address == ChargeStrategyRegister ||
            address == SharedTriggerRegister;
        if (isRmwRegister && !allowStructuredWrite)
        {
            reason = $"禁止直接覆盖复用寄存器 0x{address:X4}；必须先读值再按位 RMW";
            return false;
        }

        if (address == TccRegister && value == 0x80)
        {
            reason = "禁止写入裸 0x80（TCC 目标为 0 的危险状态）";
            return false;
        }

        if (address == TccRegister && value != 0x00 &&
            ((value & 0x80) == 0 || (value & 0x7F) == 0 || (value & 0x7F) > 100))
        {
            reason = "TCC 写入必须是 0x00（禁用）或有效目标值 | 0x80";
            return false;
        }

        if (address == PerformanceModeRegister && value is not (0xA0 or 0x00 or 0x10))
        {
            reason = $"性能模式值 0x{value:X2} 不在已验证枚举内";
            return false;
        }

        if (address >= PlOverrideBaseRegister && address <= PlOverrideBaseRegister + 2 && value > 100)
        {
            reason = "PL override 值不能超过 100W";
            return false;
        }

        if (address == FlexiChargeSlotRegister || address == 0x07D0)
        {
            reason = "未实现 FlexiCharge 固件能力，禁止写入充电下限槽";
            return false;
        }

        if (address is StoredLimitRegister or FirmwareCounterRegister or QueuedCurrentRegister or (ushort)(QueuedCurrentRegister + 1))
        {
            reason = $"地址 0x{address:X4} 属于已排除/不安全方案，禁止写入";
            return false;
        }

        if (!allowChargeLimitSequence &&
            (address == ChargeTargetRegister || address == ChargeGateTriggerRegister))
        {
            reason = $"禁止单独写入充电上限寄存器 0x{address:X4}；必须使用已验证的两步事务";
            return false;
        }

        reason = string.Empty;
        return true;
    }

    private byte? ReadAcpi(ushort address)
    {
        if (acpiHandle is null)
        {
            return null;
        }

        byte[] input = new byte[8];
        BitConverter.GetBytes((uint)address).CopyTo(input, 0);
        BitConverter.GetBytes(1u).CopyTo(input, 4);
        byte[] output = new byte[4];
        return TryDeviceIoControl(acpiHandle, AcpiReadIoctl, input, output) ? output[0] : null;
    }

    private bool WriteAcpi(ushort address, byte value)
    {
        if (acpiHandle is null)
        {
            return false;
        }

        byte[] input = new byte[8];
        BitConverter.GetBytes((uint)address).CopyTo(input, 0);
        BitConverter.GetBytes((uint)value).CopyTo(input, 4);
        byte[] output = new byte[4];
        return TryDeviceIoControl(acpiHandle, AcpiWriteIoctl, input, output);
    }

    private byte? ReadI2ec(ushort address)
    {
        if (winRing0Handle is null)
        {
            return null;
        }

        try
        {
            WritePort(I2ecAddressHighPort, (byte)(address >> 8));
            WritePort(I2ecAddressLowPort, (byte)address);
            return ReadPort(I2ecDataPort);
        }
        catch (IOException exception)
        {
            LastError = exception.Message;
            return null;
        }
    }

    private bool WriteI2ec(ushort address, byte value)
    {
        if (winRing0Handle is null)
        {
            return false;
        }

        try
        {
            WritePort(I2ecAddressHighPort, (byte)(address >> 8));
            WritePort(I2ecAddressLowPort, (byte)address);
            WritePort(I2ecDataPort, value);
            return true;
        }
        catch (IOException exception)
        {
            LastError = exception.Message;
            return false;
        }
    }

    private byte ReadPort(ushort port)
    {
        byte[] input = CreatePortReadInput(port);
        byte[] output = new byte[4];
        if (winRing0Handle is null || !TryDeviceIoControl(winRing0Handle, ReadPortIoctl, input, output))
        {
            throw new IOException($"WinRing0 port read failed at 0x{port:X2}");
        }
        return output[0];
    }

    private void WritePort(ushort port, byte value)
    {
        byte[] input = CreatePortWriteInput(port, value);
        byte[] output = new byte[4];
        if (winRing0Handle is null || !TryDeviceIoControl(winRing0Handle, WritePortIoctl, input, output))
        {
            throw new IOException($"WinRing0 port write failed at 0x{port:X2}");
        }
    }

    private void Throttle()
    {
        // 电源事件退避：拔/插后冻结 EC 访问（安全铁律，防止过渡期读到垃圾值或写入碰撞）。
        TimeSpan cooldown = powerCooldownUntil - DateTime.UtcNow;
        if (cooldown > TimeSpan.Zero)
        {
            Thread.Sleep(cooldown);
        }

        TimeSpan remaining = lastAccess.AddMilliseconds(MinimumAccessIntervalMs) - DateTime.UtcNow;
        if (remaining > TimeSpan.Zero)
        {
            Thread.Sleep(remaining);
        }

        lastAccess = DateTime.UtcNow;
    }

    /// <summary>
    /// 电源事件（拔/插适配器）后冻结一切 EC 访问，避免过渡期假数据与写入碰撞。
    /// </summary>
    public void EnterPowerEventCooldown(int seconds)
    {
        lock (accessGate)
        {
            DateTime requestedUntil = DateTime.UtcNow.AddSeconds(Math.Clamp(seconds, 5, 20));
            if (requestedUntil > powerCooldownUntil)
            {
                powerCooldownUntil = requestedUntil;
            }
        }
    }

    private EcWriteResult EnsureApExistCore()
    {
        Throttle();
        byte? apExist = ReadThroughRaw(ApExistFlagRegister);
        if (!apExist.HasValue)
        {
            return new EcWriteResult(false, "读取 ApExist 失败", null, null);
        }

        if ((apExist.Value & 0x01) != 0)
        {
            return new EcWriteResult(true, "ApExist 已置位", 0x01, apExist);
        }

        EcWriteResult result = SafeWriteByteCore(
            ApExistFlagRegister,
            (byte)(apExist.Value | 0x01),
            allowStructuredWrite: true);
        return result.Success
            ? new EcWriteResult(true, "ApExistFlag 已置位", 0x01, result.Actual)
            : new EcWriteResult(false, $"启用 ApExist 失败：{result.Message}", 0x01, result.Actual);
    }

    private EcWriteResult EnsureAdapterOnlineCore()
    {
        Throttle();
        byte? powerSource = ReadThroughRaw(PowerSourceRegister);
        if (!powerSource.HasValue)
        {
            return new EcWriteResult(false, "读取适配器状态失败，拒绝写入", null, null);
        }

        return (powerSource.Value & 0x01) != 0
            ? new EcWriteResult(true, "适配器在线", 0x01, powerSource)
            : new EcWriteResult(false, "适配器未在线，拒绝执行 EC 控制", 0x01, powerSource);
    }

    private (bool ApExist, bool CustomGateEnabled) ReadPlGateCore()
    {
        byte? apExist = ReadThroughRaw(ApExistFlagRegister);
        byte? customGate = ReadThroughRaw(CustomGateRegister);
        return (
            apExist.HasValue && (apExist.Value & 0x01) != 0,
            customGate.HasValue && (customGate.Value & 0x40) != 0);
    }

    private T ExecuteWriteTransaction<T>(Func<T> action)
    {
        if (disposed)
        {
            throw new ObjectDisposedException(nameof(EcBackend));
        }

        writeQueue.Wait();
        try
        {
            lock (accessGate)
            {
                if (disposed)
                {
                    throw new ObjectDisposedException(nameof(EcBackend));
                }

                return action();
            }
        }
        finally
        {
            writeQueue.Release();
        }
    }

    private static double? CalculateChargeWatts(int? currentMa, ushort? voltageMv)
    {
        if (!currentMa.HasValue || !voltageMv.HasValue)
        {
            return null;
        }

        return currentMa.Value > 0
            ? currentMa.Value * voltageMv.Value / 1_000_000.0
            : 0D;
    }

    private static byte? NormalizeRsoc(byte? value) =>
        value is >= 0 and <= 100 ? value : null;

    private static EcSnapshot EmptySnapshot() => new(
        null,
        null,
        null,
        null,
        null,
        null,
        null,
        null,
        null,
        null,
        null,
        null,
        null,
        null,
        null);

    private bool TryDeviceIoControl(SafeFileHandle handle, uint ioctl, byte[] input, byte[] output)
    {
        return NativeMethods.DeviceIoControl(
            handle,
            ioctl,
            input,
            input.Length,
            output,
            output.Length,
            out _,
            IntPtr.Zero);
    }

    private static byte[] CreatePortReadInput(ushort port)
    {
        byte[] input = new byte[6];
        BitConverter.GetBytes((uint)port).CopyTo(input, 0);
        BitConverter.GetBytes((ushort)0).CopyTo(input, 4);
        return input;
    }

    private static byte[] CreatePortWriteInput(ushort port, byte value)
    {
        byte[] input = new byte[5];
        BitConverter.GetBytes((uint)port).CopyTo(input, 0);
        input[4] = value;
        return input;
    }

    private static int ToSigned16(ushort value) => value > 0x7FFF ? value - 0x10000 : value;

    private static string Format(byte? value) => value.HasValue ? $"0x{value.Value:X2}" : "None";

    private void DisposeHandles()
    {
        acpiHandle?.Dispose();
        winRing0Handle?.Dispose();
        acpiHandle = null;
        winRing0Handle = null;
        handlesReady = false;
        i2ecTrusted = false;
    }

    public void Dispose()
    {
        // Mark the backend disposed before waiting for the write queue.  The
        // queue is acquired first by every transaction, so taking
        // accessGate and then waiting here would deadlock against a writer
        // that already owns the queue and is waiting for accessGate.
        lock (accessGate)
        {
            if (disposed)
            {
                return;
            }

            disposed = true;
        }

        // Wait for an in-flight write transaction before closing device
        // handles.  Do not hold accessGate while waiting: the transaction
        // needs that lock to finish.
        writeQueue.Wait();
        try
        {
            lock (accessGate)
            {
                DisposeHandles();
            }
        }
        finally
        {
            writeQueue.Release();
            // Do not dispose the semaphore here.  A caller that raced with
            // Dispose may already have passed the disposed check and be
            // waiting on it; releasing it lets that caller observe the
            // disposed state and exit without an ObjectDisposedException.
            // The process lifetime is bounded and the semaphore owns no
            // native EC handle.
        }
    }
}

internal static class NativeMethods
{
    [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode, ExactSpelling = true)]
    public static extern SafeFileHandle CreateFileW(
        string fileName,
        uint desiredAccess,
        uint shareMode,
        IntPtr securityAttributes,
        uint creationDisposition,
        uint flagsAndAttributes,
        IntPtr templateFile);

    [DllImport("kernel32.dll", SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    public static extern bool DeviceIoControl(
        SafeFileHandle device,
        uint ioControlCode,
        byte[] inBuffer,
        int inBufferSize,
        byte[] outBuffer,
        int outBufferSize,
        out int bytesReturned,
        IntPtr overlapped);
}
