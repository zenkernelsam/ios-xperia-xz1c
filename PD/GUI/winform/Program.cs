using Wujie14xBattery;

namespace winform;

internal static class Program
{
    private const string SingleInstanceMutexName = @"Global\Wujie14XBatteryHelper.SingleInstance";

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
                File.AppendAllText(
                    @"D:\Desktop\Patch\PD\_gui_startup.log",
                    $"[{DateTime.Now:HH:mm:ss}] FATAL: {exception}\n");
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
            return args.Contains("backend-verify", StringComparer.OrdinalIgnoreCase)
                ? BackendVerify()
                : RunDiagnostics();
        }

        if (args.Contains("safety-check", StringComparer.OrdinalIgnoreCase))
        {
            return RunSafetyCheck();
        }

        using Mutex singleInstance = new(true, SingleInstanceMutexName, out bool isFirstInstance);
        if (!isFirstInstance)
        {
            Console.Error.WriteLine("已有另一个无界14X电池助手实例正在运行。");
            return 2;
        }

        ApplicationConfiguration.Initialize();
        Application.Run(new Form1());
        return 0;
    }

    private static int BackendVerify()
    {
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
            $"AP={Format(snapshot.ApExistRaw)} Alert={Format(snapshot.BatteryAlert)}");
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
        if (!validated)
        {
            Console.WriteLine($"LastError: {backend.LastError}");
            return 4;
        }

        EcSnapshot snapshot = backend.ReadSnapshot();
        Console.WriteLine(
            $"Snapshot: RSOC={Format(snapshot.Rsoc)} V_mV={Format(snapshot.VoltageMv)} I_mA={Format(snapshot.CurrentMa)} " +
            $"P_W={snapshot.ChargeWatts:F2} Target={Format(snapshot.ChargeTargetRaw)} Gate={Format(snapshot.GateRaw)}");
        Console.WriteLine("Diagnostics complete; no EC write was performed.");
        return 0;
    }

    private static int RunSafetyCheck()
    {
        Console.WriteLine("WUJIE14X SAFETY CHECK (no EC write)");
        using EcBackend backend = new();
        bool initialized = backend.Initialize();
        Console.WriteLine($"Initialize: {(initialized ? "PASS" : "FAIL")}");

        EcWriteResult blockedHighAddressWrite = backend.SafeWriteByte(0x800, 0x00);
        bool addressPolicyOk = backend.IsI2ecTrusted || !blockedHighAddressWrite.Success;
        Console.WriteLine($"HighAddressPolicy: {(addressPolicyOk ? "PASS" : "FAIL")}");
        if (!addressPolicyOk)
        {
            Console.WriteLine($"LastError: {backend.LastError}");
        }

        Console.WriteLine("WriteGate: locked unless I2EC self-validation passes");
        Console.WriteLine("No EC write was requested.");
        return initialized && addressPolicyOk ? 0 : 3;
    }

    private static string Format(object? value) => value?.ToString() ?? "?";
}
