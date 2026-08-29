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

    private static readonly HashSet<string> BenignProcessNames = new(StringComparer.OrdinalIgnoreCase)
    {
        // Common security/utility products whose names happen to contain
        // “guard” or “battery” but do not own this laptop's EC.
        "Adguard",
        "AdguardSvc",
        "BatteryBar",
    };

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
