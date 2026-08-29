using System.Diagnostics;
using System.Management;

namespace Wujie14xBattery;

internal static class ProcessProbe
{
    private static readonly HashSet<string> RiskyProcessNames = new(StringComparer.OrdinalIgnoreCase)
    {
        "python",
        "pythonw",
        "guard",
        "ec",
        "battery",
        "charge",
    };

    public static IReadOnlyList<string> FindConflictingProcesses()
    {
        List<string> conflicts = new();
        int currentProcessId = Environment.ProcessId;

        foreach (Process process in Process.GetProcesses())
        {
            if (process.Id == currentProcessId)
            {
                continue;
            }

            try
            {
                string? commandLine = GetCommandLine(process.Id);
                if (IsLikelyEcWorker(process.ProcessName, commandLine))
                {
                    conflicts.Add($"{process.ProcessName} (PID {process.Id}): {commandLine}");
                }
            }
            catch
            {
                // WMI or process metadata can be unavailable for protected processes.
            }
            finally
            {
                process.Dispose();
            }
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
        return lower.Contains("charge_power_guard") || lower.Contains("winring0") || lower.Contains("i2ec");
    }

    private static string? GetCommandLine(int processId)
    {
        using ManagementObjectSearcher searcher = new(
            $"SELECT CommandLine FROM Win32_Process WHERE ProcessId = {processId}");
        foreach (object? item in searcher.Get())
        {
            if (item is ManagementObject managementObject)
            {
                return managementObject["CommandLine"]?.ToString();
            }
        }

        return null;
    }
}
