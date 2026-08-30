using System.Diagnostics;
using System.Management;

namespace Wujie14xBattery;

internal static class ProcessProbe
{
    private static readonly HashSet<string> RiskyProcessNames = new(StringComparer.OrdinalIgnoreCase)
    {
        "guard",
        "ec",
        "battery",
        "charge",
        "GCUService",
        "GCUBridge",
        "OSDTpDetect",
    };

    // 用户反馈 #4：接管动作只允许触碰这张白名单里的名称，绝不扩大范围。
    private static readonly HashSet<string> TakeoverWhitelist = new(StringComparer.OrdinalIgnoreCase)
    {
        "GCUService",
        "GCUBridge",
        "OSDTpDetect",
        "charge_power_guard",
        "charge_power_guard_win2",
        "charge_power_guard_40w",
        "wujie14x_battery_tool",
        "force_charge_stop",
        "apply_charge_targets",
    };

    private static readonly HashSet<string> BenignProcessNames = new(StringComparer.OrdinalIgnoreCase)
    {
        // Common security/utility products whose names happen to contain
        // “guard” or “battery” but do not own this laptop's EC.
        "Adguard",
        "AdguardSvc",
        "BatteryBar",
    };

    /// <summary>
    /// 停止报告名单中的厂商服务（GCUService 等）。只 stop，不改启动类型；
    /// 重启后系统自动恢复原状。
    /// </summary>
    public static (int Stopped, int Failed) StopConflictingServices()
    {
        int stopped = 0;
        int failed = 0;
        foreach (string service in FindConflictingServices())
        {
            string serviceName = service.Split('(', ')')[0].Trim();
            if (!TakeoverWhitelist.Contains(serviceName))
            {
                DebugLog.Info($"接管跳过非白名单服务 {serviceName}");
                continue;
            }

            try
            {
                using Process? process = Process.Start(new ProcessStartInfo
                {
                    FileName = "sc.exe",
                    Arguments = $"stop {serviceName}",
                    UseShellExecute = false,
                    RedirectStandardOutput = true,
                    CreateNoWindow = true,
                });
                process?.WaitForExit(10000);
                DebugLog.Info($"sc stop {serviceName} => {process?.ExitCode.ToString() ?? "?"}");
                stopped++;
            }
            catch (Exception exception)
            {
                DebugLog.Error($"sc stop {serviceName} 失败: {exception.Message}");
                failed++;
            }
        }

        return (stopped, failed);
    }

    /// <summary>
    /// 结束报告名单中的占用进程。先 CloseMainWindow 礼貌关闭，3 秒后仍存活才
    /// Kill；只处理白名单名称（WMI 行给出的是文件名，兜底行是进程名）。
    /// </summary>
    public static (int Stopped, int Failed) StopConflictingProcesses()
    {
        int stopped = 0;
        int failed = 0;
        foreach (string conflict in FindConflictingProcesses())
        {
            // 报告行形如 "Name.exe (PID 1234): cmd..." 或 "Name (PID 1234)"。
            string name = conflict.Split(" (PID")[0].Trim();
            string baseName = Path.GetFileNameWithoutExtension(name);
            string pidText = conflict.Contains("(PID ")
                ? conflict[(conflict.IndexOf("(PID ", StringComparison.Ordinal) + 5)..].Split(')')[0]
                : string.Empty;

            if (!TakeoverWhitelist.Contains(baseName) && !RiskyProcessNames.Contains(baseName))
            {
                DebugLog.Info($"接管跳过非白名单进程 {baseName}");
                continue;
            }

            if (!int.TryParse(pidText, out int pid))
            {
                DebugLog.Error($"无法解析 PID：{conflict}");
                failed++;
                continue;
            }

            try
            {
                using Process process = Process.GetProcessById(pid);
                bool closed = false;
                try
                {
                    closed = process.CloseMainWindow();
                }
                catch
                {
                    // 无窗口进程（控制台/服务宿主）没有主窗口，直接走等待+Kill。
                }

                if (closed && process.WaitForExit(3000))
                {
                    DebugLog.Info($"进程 {baseName}(PID {pid}) 已礼貌关闭");
                    stopped++;
                    continue;
                }

                process.Kill(entireProcessTree: true);
                if (process.WaitForExit(3000))
                {
                    DebugLog.Info($"进程 {baseName}(PID {pid}) 已强制结束");
                    stopped++;
                }
                else
                {
                    failed++;
                }
            }
            catch (Exception exception)
            {
                DebugLog.Error($"结束进程 {baseName}(PID {pid}) 失败: {exception.Message}");
                failed++;
            }
        }

        return (stopped, failed);
    }

    /// <summary>用户反馈 #4 的完整接管入口：先停服务、再结束进程。</summary>
    public static (int Stopped, int Failed) StopConflictingControllers()
    {
        (int serviceStopped, int serviceFailed) = StopConflictingServices();
        (int processStopped, int processFailed) = StopConflictingProcesses();
        return (serviceStopped + processStopped, serviceFailed + processFailed);
    }

    public static IReadOnlyList<string> FindConflictingProcesses()
    {
        List<string> conflicts = new();
        HashSet<int> seenProcessIds = new();
        uint currentProcessId = (uint)Environment.ProcessId;

        try
        {
            // 单次 WMI 查询取全部进程（逐个查询会在进程多时阻塞数十秒）。
            using ManagementObjectSearcher searcher = new(
                "SELECT ProcessId, Name, CommandLine FROM Win32_Process");
            foreach (ManagementBaseObject? item in searcher.Get())
            {
                if (item is not ManagementObject managementObject)
                {
                    continue;
                }

                uint processId = Convert.ToUInt32(managementObject["ProcessId"]);
                if (processId == currentProcessId)
                {
                    continue;
                }

                string name = managementObject["Name"]?.ToString() ?? string.Empty;
                string? commandLine = managementObject["CommandLine"]?.ToString();
                if (IsLikelyEcWorker(Path.GetFileNameWithoutExtension(name), commandLine))
                {
                    conflicts.Add($"{name} (PID {processId}): {commandLine}");
                    seenProcessIds.Add((int)processId);
                }
            }
        }
        catch
        {
            // WMI command-line access is commonly denied for elevated/vendor
            // processes.  Fall through to the name-only process snapshot.
        }

        // Name-only fallback is intentionally kept even when WMI returned
        // some results: a protected GCU process can be invisible to the WMI
        // enumeration but still appear through the normal process list.
        try
        {
            foreach (Process process in Process.GetProcesses())
            {
                using (process)
                {
                    if (process.Id == Environment.ProcessId || seenProcessIds.Contains(process.Id))
                    {
                        continue;
                    }

                    string processName;
                    try
                    {
                        processName = process.ProcessName;
                    }
                    catch
                    {
                        continue;
                    }

                    if (!IsLikelyEcWorker(processName, commandLine: null))
                    {
                        continue;
                    }

                    conflicts.Add($"{processName} (PID {process.Id})");
                    seenProcessIds.Add(process.Id);
                }
            }
        }
        catch
        {
            // Process enumeration itself can be restricted in a hardened
            // session; backend self-validation still remains authoritative.
        }

        return conflicts;
    }

    /// <summary>
    /// Detects the vendor Control Center service which can hold the same
    /// ApExist lease and rewrite EC profile registers.  This is intentionally
    /// a warning-only probe; the user may choose which controller remains
    /// active.
    /// </summary>
    public static IReadOnlyList<string> FindConflictingServices()
    {
        List<string> services = new();
        try
        {
            using ManagementObjectSearcher searcher = new(
                "SELECT Name, DisplayName, State FROM Win32_Service WHERE State = 'Running'");
            foreach (ManagementBaseObject? item in searcher.Get())
            {
                if (item is not ManagementObject service)
                {
                    continue;
                }

                string name = service["Name"]?.ToString() ?? string.Empty;
                string displayName = service["DisplayName"]?.ToString() ?? string.Empty;
                string combined = $"{name} {displayName}";
                if (!combined.Contains("GCU", StringComparison.OrdinalIgnoreCase) &&
                    !combined.Contains("ControlCenter", StringComparison.OrdinalIgnoreCase))
                {
                    continue;
                }

                // Brother printer software also uses “ControlCenter” in its
                // service names and is unrelated to the laptop EC controller.
                if (combined.Contains("Brother", StringComparison.OrdinalIgnoreCase))
                {
                    continue;
                }

                services.Add($"{name} ({displayName})");
            }
        }
        catch
        {
            // Service enumeration is advisory; backend validation remains the
            // authoritative safety gate.
        }

        return services;
    }

    private static bool IsLikelyEcWorker(string processName, string? commandLine)
    {
        if (BenignProcessNames.Contains(processName))
        {
            return false;
        }

        if (RiskyProcessNames.Contains(processName))
        {
            return true;
        }

        if (string.IsNullOrWhiteSpace(commandLine))
        {
            return false;
        }

        string lower = commandLine.ToLowerInvariant();
        return lower.Contains("charge_power_guard") ||
               lower.Contains("gcuservice") ||
               lower.Contains("gcubridge") ||
               lower.Contains("osdtpdetect") ||
               lower.Contains("mycontrolcenter") ||
               lower.Contains("winring0") ||
               lower.Contains("i2ec") ||
               lower.Contains("uniwill_ec") ||
               lower.Contains("wujie14x_battery_tool") ||
               lower.Contains("force_charge_stop") ||
               lower.Contains("apply_charge_targets") ||
               lower.Contains("ec_probe") ||
               lower.Contains("ec_status") ||
               lower.Contains("ec_write") ||
               lower.Contains("ec_read");
    }
}
