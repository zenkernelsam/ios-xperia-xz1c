using Wujie14xBattery;

namespace winform;

internal static class Program
{
    private const string SingleInstanceMutexName = @"Global\Wujie14XBatteryHelper.SingleInstance";
    private static readonly string StartupLogPath = Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
        "Wujie14XBatteryHelper",
        "startup.log");

    [STAThread]
    private static int Main(string[] args)
    {
        try
        {
            return MainCore(args);
        }
        catch (Exception exception)
        {
            try
            {
                Directory.CreateDirectory(Path.GetDirectoryName(StartupLogPath)!);
                File.AppendAllText(StartupLogPath, $"[{DateTime.Now:O}] FATAL: {exception}{Environment.NewLine}");
            }
            catch
            {
            }

            throw;
        }
    }

    private static int MainCore(string[] args)
    {
        if (args.Contains("backend-verify", StringComparer.OrdinalIgnoreCase) ||
            args.Contains("diagnostics", StringComparer.OrdinalIgnoreCase))
        {
            Console.OutputEncoding = System.Text.Encoding.UTF8;
            return args.Contains("backend-verify", StringComparer.OrdinalIgnoreCase)
                ? BackendVerify()
                : RunDiagnostics();
        }

        if (args.Contains("safety-check", StringComparer.OrdinalIgnoreCase))
        {
            Console.OutputEncoding = System.Text.Encoding.UTF8;
            return RunSafetyCheck();
        }

        // 用户反馈 #3：--debug 启动时额外弹出一个控制台窗口滚动显示日志，
        // 同时写入 %LOCALAPPDATA%\Wujie14XBatteryHelper\debug.log。
        if (args.Contains("--debug", StringComparer.OrdinalIgnoreCase))
        {
            DebugLog.Enable();
            DebugLog.Info($"启动参数: {string.Join(' ', args)}");
            DebugLog.Info($"权限: {(Environment.IsPrivilegedProcess ? "管理员" : "普通用户")} · OS {Environment.OSVersion.Version}");
        }

        using Mutex singleInstance = new(true, SingleInstanceMutexName, out bool isFirstInstance);
        if (!isFirstInstance)
        {
            Console.Error.WriteLine("已有另一个无界14X电池助手实例正在运行。");
            return 2;
        }

        ApplicationConfiguration.Initialize();
        Application.Run(new Form1());
        DebugLog.Info("主窗口已退出");
        return 0;
    }

    private static int BackendVerify()
    {
        IReadOnlyList<string> conflicts = ProcessProbe.FindConflictingProcesses();
        IReadOnlyList<string> services = ProcessProbe.FindConflictingServices();
        if (conflicts.Count > 0 || services.Count > 0)
        {
            Console.Error.WriteLine("BACKEND VERIFY BLOCKED: conflicting EC/controller processes detected:");
            foreach (string conflict in conflicts)
            {
                Console.Error.WriteLine($"  - {conflict}");
            }

            foreach (string service in services)
            {
                Console.Error.WriteLine($"  service: {service}");
            }

            return 5;
        }

        using EcBackend backend = new();
        if (!backend.Initialize())
        {
            Console.Error.WriteLine($"BACKEND VERIFY FAIL: {backend.LastError}");
            return 3;
        }

        Console.WriteLine($"CHANNELS ACPI={backend.HasAcpiChannel} I2EC={backend.HasI2ecChannel}");
        if (!backend.SelfValidate())
        {
            Console.Error.WriteLine($"BACKEND VERIFY FAIL: {backend.LastError}");
            return 4;
        }

        Console.WriteLine("I2EC SELF-VALIDATION PASS");
        EcSnapshot snapshot = backend.ReadSnapshot();
        Console.WriteLine(
            $"SNAPSHOT RSOC={Format(snapshot.Rsoc)} I_mA={Format(snapshot.CurrentMa)} " +
            $"V_mV={Format(snapshot.VoltageMv)} P_W={snapshot.ChargeWatts:F2} " +
            $"Target={Format(snapshot.ChargeTargetRaw)} Gate={Format(snapshot.GateRaw)} " +
            $"AP={Format(snapshot.ApExistRaw)} PowerSource={Format(snapshot.PowerSourceRaw)} " +
            $"Alert={Format(snapshot.BatteryAlert)}");
        Console.WriteLine("BACKEND VERIFY PASS");
        return 0;
    }

    private static int RunDiagnostics()
    {
        Console.WriteLine("WUJIE14X BATTERY HELPER DIAGNOSTICS (read-only)");
        Console.WriteLine($"OS: {Environment.OSVersion.VersionString}");
        Console.WriteLine($"Elevated: {Environment.IsPrivilegedProcess}");
        Console.WriteLine($"Config: {Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Wujie14XBatteryHelper", "settings.json")}");

        IReadOnlyList<string> conflicts = ProcessProbe.FindConflictingProcesses();
        Console.WriteLine($"ConflictingProcesses: {conflicts.Count}");
        foreach (string conflict in conflicts)
        {
            Console.WriteLine($"  - {conflict}");
        }

        IReadOnlyList<string> services = ProcessProbe.FindConflictingServices();
        Console.WriteLine($"ConflictingServices: {services.Count}");
        foreach (string service in services)
        {
            Console.WriteLine($"  - {service}");
        }

        if (conflicts.Count > 0 || services.Count > 0)
        {
            Console.WriteLine("WARNING: another EC/controller component is running; no control write was attempted.");
            Console.WriteLine("Diagnostics stopped before opening EC device handles.");
            return 5;
        }

        using EcBackend backend = new();
        bool initialized = backend.Initialize();
        Console.WriteLine($"BackendInitialized: {initialized}");
        Console.WriteLine($"Channels: ACPI={(backend.HasAcpiChannel ? "PASS" : "FAIL")} I2EC={(backend.HasI2ecChannel ? "PASS" : "FAIL")}");
        if (!initialized)
        {
            Console.WriteLine($"LastError: {backend.LastError}");
            return 3;
        }

        bool validated = backend.SelfValidate();
        Console.WriteLine($"I2ecSelfValidation: {(validated ? "PASS" : "FAIL")}");
        Console.WriteLine($"I2ecTrusted: {backend.IsI2ecTrusted}");
        Console.WriteLine($"I2ecSpctrlSamples: {string.Join(", ", backend.I2ecSpctrlSamples.Select(sample => Format(sample)))}");
        if (!validated)
        {
            Console.WriteLine($"LastError: {backend.LastError}");
            return 4;
        }

        EcSnapshot snapshot = backend.ReadSnapshot();
        Console.WriteLine(
            $"Snapshot: RSOC={Format(snapshot.Rsoc)} V_mV={Format(snapshot.VoltageMv)} I_mA={Format(snapshot.CurrentMa)} " +
            $"P_W={snapshot.ChargeWatts:F2} Target={Format(snapshot.ChargeTargetRaw)} Gate={Format(snapshot.GateRaw)} " +
            $"PowerSource={Format(snapshot.PowerSourceRaw)}");
        Console.WriteLine("Diagnostics complete; no EC write was performed.");
        return 0;
    }

    private static int RunSafetyCheck()
    {
        Console.WriteLine("WUJIE14X SAFETY CHECK (no EC write)");
        (bool policyCasesPass, string[] policyReport) = RunPolicyChecks();
        foreach (string line in policyReport)
        {
            Console.WriteLine(line);
        }

        IReadOnlyList<string> conflicts = ProcessProbe.FindConflictingProcesses();
        IReadOnlyList<string> services = ProcessProbe.FindConflictingServices();
        if (conflicts.Count > 0 || services.Count > 0)
        {
            Console.WriteLine("ConcurrentController: BLOCKED");
            foreach (string conflict in conflicts)
            {
                Console.WriteLine($"  process: {conflict}");
            }

            foreach (string service in services)
            {
                Console.WriteLine($"  service: {service}");
            }

            Console.WriteLine("No EC device handle was opened.");
            return policyCasesPass ? 5 : 3;
        }

        using EcBackend backend = new();
        bool initialized = backend.Initialize();
        Console.WriteLine($"Initialize: {(initialized ? "PASS" : "FAIL")}");

        bool validated = initialized && backend.SelfValidate();
        Console.WriteLine($"I2ecSelfValidation: {(validated ? "PASS" : "FAIL")}");

        // This diagnostic must remain read-only even when I2EC is healthy.
        // Calling SafeWriteByte here would turn the safety test itself into an
        // EC mutation on a machine with a trusted driver.
        bool canWriteHighAddress = backend.CanWriteAddress(0x800, 0x00, out string policyReason);
        bool addressPolicyOk = validated
            ? canWriteHighAddress
            : !canWriteHighAddress;
        Console.WriteLine($"HighAddressPolicy: {(addressPolicyOk ? "PASS" : "FAIL")}");
        Console.WriteLine(backend.IsI2ecTrusted
            ? "  I2EC trusted; high-address path is available (no write attempted)."
            : $"  High-address write remains locked: {policyReason}");

        Console.WriteLine("WriteGate: locked unless I2EC self-validation passes");
        Console.WriteLine("No EC write was requested.");
        return initialized && addressPolicyOk && policyCasesPass ? 0 : 3;
    }

    private static (bool Pass, string[] Report) RunPolicyChecks()
    {
        (ushort Address, byte Value, string Name)[] blockedCases =
        {
            (EcBackend.PowerSourceRegister, 0x00, "state register 0x0490"),
            (EcBackend.GateStatusRegister, 0x00, "gate status 0x0742"),
            (EcBackend.StatusRegister, 0x00, "status register 0x0768"),
            (EcBackend.SharedTriggerRegister, 0x01, "standalone shared trigger 0x0767 RMW"),
            (EcBackend.UsbCPowerStateRegister, 0x80, "read-only USB-C power state 0x07CC"),
            (EcBackend.TccRegister, 0x80, "bare TCC 0x80"),
            (EcBackend.ChargeTargetRegister, 80, "standalone charge target"),
            (EcBackend.ChargeGateTriggerRegister, 0x04, "standalone gate trigger"),
            (EcBackend.ChargeStrategyRegister, 0x20, "standalone charge strategy RMW"),
            (EcBackend.ApExistFlagRegister, 0x01, "standalone ApExist RMW"),
            (EcBackend.CustomGateRegister, 0x40, "standalone Custom gate RMW"),
            (EcBackend.DesiredVoltageRegister, 0x00, "standalone desired voltage lever"),
            ((ushort)(EcBackend.DesiredVoltageRegister + 1), 0x00, "standalone desired voltage high byte"),
            (EcBackend.QueuedVoltageRegister, 0x00, "standalone queued voltage lever"),
            ((ushort)(EcBackend.QueuedVoltageRegister + 1), 0x00, "standalone queued voltage high byte"),
            (EcBackend.PendingVoltageRegister, 0x02, "standalone pending voltage trigger"),
            (EcBackend.TccRegister, 0x5F, "invalid TCC encoding"),
            (EcBackend.PerformanceModeRegister, 0x01, "invalid performance mode"),
            (EcBackend.PlOverrideBaseRegister, 101, "out-of-range PL override"),
            (EcBackend.StoredLimitRegister, 80, "excluded stored limit"),
            (EcBackend.FirmwareCounterRegister, 6, "excluded firmware counter"),
            (EcBackend.QueuedCurrentRegister, 0, "excluded current lever"),
            (0x07D0, 60, "unsupported FlexiCharge lower limit"),
        };
        bool policyCasesPass = true;
        List<string> report = new();
        using EcBackend policyBackend = new();
        foreach ((ushort address, byte value, string name) in blockedCases)
        {
            bool allowed = policyBackend.IsWritePolicyAllowed(address, value, out string reason);
            policyCasesPass &= !allowed;
            report.Add($"Policy {name}: {(!allowed ? "PASS" : "FAIL")} ({reason})");
        }

        return (policyCasesPass, report.ToArray());
    }

    private static string Format(object? value) => value?.ToString() ?? "?";
}
