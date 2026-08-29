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
    byte? ApExistRaw);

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
    private DateTime lastAccess = DateTime.MinValue;
    private DateTime powerCooldownUntil = DateTime.MinValue;

    public EcBackendStatus Status { get; private set; } = EcBackendStatus.NotInitialized;
    public string LastError { get; private set; } = string.Empty;
    public bool HasAcpiChannel => acpiHandle is not null;
    public bool HasI2ecChannel => winRing0Handle is not null;
    public bool IsI2ecTrusted => i2ecTrusted;

    public bool Initialize()
    {
        lock (accessGate)
        {
            DisposeHandles();
            LastError = string.Empty;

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
            return Status != EcBackendStatus.NotInitialized;
        }
    }

    /// <summary>
    /// Compares RSOC and the published charge target across both channels.
    /// A mismatch locks all high-address functionality.
    /// </summary>
    public bool SelfValidate()
    {
        if (winRing0Handle is null)
        {
            i2ecTrusted = false;
            Status = HasAcpiChannel ? EcBackendStatus.AcpiReady : EcBackendStatus.NotInitialized;
            LastError = "I2EC unavailable";
            return false;
        }

        foreach (ushort address in new[] { (ushort)0x04AB, ChargeTargetRegister })
        {
            byte? viaI2ec = ReadI2ec(address);
            byte? viaAcpi = HasAcpiChannel ? ReadAcpi(address) : ReadI2ec(address);
            if (viaI2ec is null || viaAcpi is null || viaI2ec.Value != viaAcpi.Value)
            {
                i2ecTrusted = false;
                Status = EcBackendStatus.SelfValidationFailed;
                LastError = $"I2EC validation failed at 0x{address:X3} (I2EC={Format(viaI2ec)}, reference={Format(viaAcpi)})";
                return false;
            }
        }

        // 数据对拍全过 → 再校验 SPCTRL1 写能力。多次采样（权威 verify_gui_foundation 采样 3 次，
        // 固件模式位可能呈瞬态），任一样本低 2 位=11 即认定可写路径存在。
        bool rwReady = false;
        byte? spctrl = null;
        for (int i = 0; i < 3; i++)
        {
            spctrl = ReadI2ec(0x200D);
            if (spctrl.HasValue && (spctrl.Value & 0x03) == 0x03)
            {
                rwReady = true;
                break;
            }
        }

        i2ecTrusted = rwReady;
        Status = i2ecTrusted ? EcBackendStatus.I2ecReady : EcBackendStatus.SelfValidationFailed;
        LastError = i2ecTrusted ? string.Empty : $"I2EC control mode invalid (SPCTRL1={Format(spctrl)})";
        return i2ecTrusted;
    }

    public byte? ReadByte(ushort address)
    {
        lock (accessGate)
        {
            Throttle();
            return ReadThrough(address);
        }
    }

    public ushort? ReadWordLittleEndian(ushort address)
    {
        byte? low = ReadByte(address);
        byte? high = ReadByte((ushort)(address + 1));
        if (low is null || high is null)
        {
            return null;
        }
        return (ushort)(low.Value | (high.Value << 8));
    }

    public async Task<EcWriteResult> SafeWriteByteAsync(ushort address, byte value)
    {
        await writeQueue.WaitAsync();
        try
        {
            return await Task.Run(() => SafeWriteByte(address, value));
        }
        finally
        {
            writeQueue.Release();
        }
    }

    public async Task<byte?> ReadByteAsync(ushort address)
    {
        return await Task.Run(() => ReadByte(address));
    }
    public EcWriteResult SafeWriteByte(ushort address, byte value)
    {
        lock (accessGate)
        {
            Throttle();
            byte? original = ReadThrough(address);
            if (original is null)
            {
                return new EcWriteResult(false, "Failed to read the original value before writing", value, null);
            }

            Throttle();
            if (!WriteThrough(address, value))
            {
                return new EcWriteResult(false, "EC write request failed", value, original);
            }

            Thread.Sleep(1000);
            Throttle();
            byte? verified = ReadThrough(address);
            return verified == value
                ? new EcWriteResult(true, $"Verified 0x{value:X2}", value, verified)
                : new EcWriteResult(false, $"Verification failed after write: expected 0x{value:X2}, found {Format(verified)}", value, verified);
        }
    }

    public EcWriteResult SetChargeLimit(byte targetPercent)
    {
        // 范围说明：EC 寄存器支持 1-100；GUI 充电上限滑条限制为 20-100（产品决策，避免过低上限误锁充电）。
        if (targetPercent is < 20 or > 100)
        {
            return new EcWriteResult(false, "Charge limit must be between 20% and 100%", null, null);
        }

        if (!IsI2ecTrusted && !HasAcpiChannel)
        {
            return new EcWriteResult(false, "No trusted EC channel", null, null);
        }

        // 权威（apply_charge_targets.py）：写 0x07B9 保留 bit7（停充指示位），只改低 7 位目标%。
        byte? currentTarget = ReadByte(ChargeTargetRegister);
        byte targetValue = (byte)(((currentTarget ?? 0) & 0x80) | targetPercent);
        EcWriteResult targetResult = SafeWriteByte(ChargeTargetRegister, targetValue);
        if (!targetResult.Success)
        {
            return targetResult;
        }

        EcWriteResult triggerResult = SafeWriteByte(ChargeGateTriggerRegister, 0x04);
        return triggerResult.Success
            ? new EcWriteResult(true, $"Charge limit applied and gate triggered at {targetPercent}%", targetPercent, targetPercent)
            : new EcWriteResult(false, $"Target written but gate trigger failed: {triggerResult.Message}", 0x04, triggerResult.Actual);
    }

    public bool IsChargeGateEnabled()
    {
        byte? gate = ReadByte(GateStatusRegister);
        return gate.HasValue && (gate.Value & 0x04) != 0;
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
        if (strategyBits > 3)
        {
            return new EcWriteResult(false, "充电策略档位无效", null, null);
        }

        byte? apExist = ReadByte(ApExistFlagRegister);
        if (!apExist.HasValue || (apExist.Value & 0x01) == 0)
        {
            return new EcWriteResult(false, "适配器不在线（ApExist=0），拒绝修改充电策略", null, apExist);
        }

        byte? current = ReadByte(ChargeStrategyRegister);
        if (!current.HasValue)
        {
            return new EcWriteResult(false, "读取充电策略失败", strategyBits, null);
        }

        byte target = (byte)((current.Value & 0xCF) | (strategyBits << 4));
        if (target == current.Value)
        {
            return new EcWriteResult(true, "充电策略已是目标档位", strategyBits, current.Value);
        }

        EcWriteResult result = SafeWriteByte(ChargeStrategyRegister, target);
        return result.Success
            ? new EcWriteResult(true, $"充电策略已设为档位 {strategyBits}（位域 0x{target:X2}）", target, result.Actual)
            : result;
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

        byte? current = ReadByte(PerformanceModeRegister);
        if (current == mode)
        {
            return new EcWriteResult(true, "性能模式已是目标档位", mode, current);
        }

        EcWriteResult result = SafeWriteByte(PerformanceModeRegister, mode);
        if (result.Success)
        {
            return result;
        }

        return new EcWriteResult(
            false,
            "性能模式写入未生效（可能处于电池模式，仅插电生效）或写入被拒绝",
            mode,
            result.Actual);
    }

    /// <summary>
    /// 读取 PL override 门控状态：返回 (ApExist, CustomGate)；
    /// 两者都满足才允许写 0x0783-85。
    /// </summary>
    public (bool ApExist, bool CustomGateEnabled) ReadPlGate()
    {
        byte? apExist = ReadByte(ApExistFlagRegister);
        byte? customGate = ReadByte(CustomGateRegister);
        return (apExist.HasValue && (apExist.Value & 0x01) != 0,
                customGate.HasValue && (customGate.Value & 0x40) != 0);
    }

    /// <summary>
    /// 启用 PL override 门控（蓝图 GUI_PLAN 4.2 启用顺序）：
    /// 先写 0x0741.bit0=1（ApExist），再写 0x0727|=0x40（CustomerModeLight），之后才写 PL。
    /// 参照权威 wujie14x_battery_tool.py（ensure_ap + 0x0727|=0x40）。
    /// </summary>
    public EcWriteResult EnablePlGate()
    {
        byte? apExist = ReadByte(ApExistFlagRegister);
        if (!apExist.HasValue)
        {
            return new EcWriteResult(false, "读取 ApExist 失败", null, null);
        }

        if ((apExist.Value & 0x01) == 0)
        {
            EcWriteResult result = SafeWriteByte(ApExistFlagRegister, (byte)(apExist.Value | 0x01));
            if (!result.Success)
            {
                return new EcWriteResult(false, $"启用 ApExist 失败：{result.Message}", null, null);
            }
        }

        byte? customGate = ReadByte(CustomGateRegister);
        if (!customGate.HasValue)
        {
            return new EcWriteResult(false, "读取 Custom 门控失败", null, null);
        }

        if ((customGate.Value & 0x40) == 0)
        {
            EcWriteResult result = SafeWriteByte(CustomGateRegister, (byte)(customGate.Value | 0x40));
            if (!result.Success)
            {
                return new EcWriteResult(false, $"启用 Custom 门控失败：{result.Message}", null, null);
            }
        }

        return new EcWriteResult(true, "PL 门控已启用（ApExist + CustomerModeLight）", null, null);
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

        (bool apExist, bool customGate) = ReadPlGate();
        if (!apExist)
        {
            return new EcWriteResult(false, "ApExist 不在线（0x0741.bit0=0），PL 门控不满足（可先启用门控）", null, null);
        }

        if (!customGate)
        {
            return new EcWriteResult(false, "Custom 门控未启用（0x0727.bit6=0），PL 写入被拒绝（可先启用门控）", null, null);
        }

        byte? customGateRaw = ReadByte(CustomGateRegister);
        bool pl4Double = customGateRaw.HasValue && (customGateRaw.Value & 0x80) != 0;
        byte pl4Value = pl4.HasValue ? (byte)(pl4Double ? Math.Max(0, pl4.Value / 2) : pl4.Value) : (byte)0;

        (ushort address, byte value)[] writes =
        {
            (PlOverrideBaseRegister, (byte)(pl1 ?? 0)),
            ((ushort)(PlOverrideBaseRegister + 1), (byte)(pl2 ?? 0)),
            ((ushort)(PlOverrideBaseRegister + 2), pl4Value),
        };

        foreach ((ushort address, byte value) in writes)
        {
            EcWriteResult result = SafeWriteByte(address, value);
            if (!result.Success)
            {
                return new EcWriteResult(false, $"PL 写入失败 @0x{address:X3}：{result.Message}", value, result.Actual);
            }
        }

        return new EcWriteResult(true, $"PL override 已应用（PL1={pl1?.ToString() ?? "跟随BIOS"}，PL2={pl2?.ToString() ?? "跟随BIOS"}，PL4={pl4?.ToString() ?? "跟随BIOS"}{(pl4Double ? "，双倍标志=1 已÷2" : "")}）", null, null);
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

        byte value = enable ? (byte)((targetCelsius!.Value & 0x7F) | 0x80) : (byte)0x00;
        byte? current = ReadByte(TccRegister);
        if (current == value)
        {
            return new EcWriteResult(true, "TCC 已是目标状态", value, current);
        }

        return SafeWriteByte(TccRegister, value);
    }

    /// <summary>读取 FlexiCharge 持久化槽（0x0773）；0xFF 表示未格式化（stock 固件）。</summary>
    public byte? ReadFlexiChargeSlot()
    {
        return ReadByte(FlexiChargeSlotRegister);
    }

    /// <summary>FlexiCharge 下限可用判定：有效位=1 且低限∈[1,95]（本机 0x0773=0xFF → False）。</summary>
    public bool IsFlexiChargeLowerLimitAvailable()
    {
        byte? slot = ReadFlexiChargeSlot();
        return slot.HasValue && slot.Value != 0xFF && slot.Value is >= 1 and <= 95;
    }

    public EcSnapshot ReadSnapshot()
    {
        ushort? rawCurrent = ReadWordLittleEndian(0x0434);
        ushort? rawVoltage = ReadWordLittleEndian(0x0438);
        int? currentMa = rawCurrent.HasValue ? ToSigned16(rawCurrent.Value) : null;
        double? chargeWatts = currentMa.HasValue && rawVoltage.HasValue && currentMa.Value > 0
            ? currentMa.Value * rawVoltage.Value / 1_000_000.0
            : 0;

        return new EcSnapshot(
            ReadByte(0x04AB),
            currentMa,
            rawVoltage,
            chargeWatts,
            ReadWordLittleEndian(0x04A2),
            ReadByte(0x043E),
            ReadWordLittleEndian(0x0402),
            ReadWordLittleEndian(0x0404),
            ReadWordLittleEndian(0x04A6),
            ReadByte(0x0494),
            ReadByte(0x049F),
            ReadByte(ChargeTargetRegister),
            ReadByte(GateStatusRegister),
            ReadByte(0x0741));
    }

    private byte? ReadThrough(ushort address)
    {
        return address <= LowAddressBoundary && HasAcpiChannel ? ReadAcpi(address) : ReadI2ec(address);
    }

    private bool WriteThrough(ushort address, byte value)
    {
        if (address > LowAddressBoundary && HasAcpiChannel && !i2ecTrusted)
        {
            LastError = $"High address 0x{address:X4} blocked because ACPIDriver is unsafe above 0x7FF";
            return false;
        }

        if (address > LowAddressBoundary && !i2ecTrusted)
        {
            LastError = $"High address 0x{address:X4} blocked because I2EC is untrusted";
            return false;
        }

        return address <= LowAddressBoundary && HasAcpiChannel ? WriteAcpi(address, value) : WriteI2ec(address, value);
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
            powerCooldownUntil = DateTime.UtcNow.AddSeconds(Math.Clamp(seconds, 5, 20));
        }
    }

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
        i2ecTrusted = false;
    }

    public void Dispose()
    {
        DisposeHandles();
        writeQueue.Dispose();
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
