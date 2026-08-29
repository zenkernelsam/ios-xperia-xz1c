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
    };

    public static IReadOnlyList<string> FindConflictingProcesses()
    {
        List<string> conflicts = new();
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
                }
            }
        }
        catch
        {
            // WMI unavailable: probe degrades gracefully; EC access remains gated by validation.
        }

        return conflicts;
    }

    private static bool IsLikelyEcWorker(string processName, string? commandLine)
    {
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
