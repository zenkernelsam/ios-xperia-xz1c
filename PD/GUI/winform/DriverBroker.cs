using System.ComponentModel;
using System.Diagnostics;
using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;

namespace Wujie14xBattery;

/// <summary>
/// 用户反馈 #2：发布版"自带 WinRing0"——把内嵌的 WinRing0x64.sys 释放到
/// %LOCALAPPDATA%，并用 sc 原语创建/启动内核服务（对应 install_winring0.ps1）。
///
/// 铁律（TRAPS §WinRing0 驱动的生命周期）：重启后服务丢失，必须重新安装；
/// 之前 backend-verify 失败正是因为服务 binPath 指向不存在的旧路径。
/// 本类保证每次都用"本进程刚释放的文件"创建服务，杜绝路径漂移。
/// </summary>
public static class DriverBroker
{
    public const string ServiceName = "WinRing0_1_2_0";
    public const string DevicePath = @"\\.\WinRing0_1_2_0";

    public static string LastError { get; private set; } = string.Empty;

    public static string DriverFilePath => Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
        "Wujie14XBatteryHelper",
        "drivers",
        "WinRing0x64.sys");

    /// <summary>
    /// 从嵌入资源释放 WinRing0x64.sys。资源由 csproj EmbeddedResource 提供；
    /// 资源名自动探测（默认根命名空间可能是 winform 或 Wujie14xBattery）。
    /// </summary>
    public static string? ExtractEmbeddedDriverAsync()
    {
        try
        {
            string path = DriverFilePath;
            Directory.CreateDirectory(Path.GetDirectoryName(path)!);

            System.Reflection.Assembly assembly = typeof(DriverBroker).Assembly;
            string? resourceName = assembly.GetManifestResourceNames()
                .FirstOrDefault(name => name.EndsWith("Drivers.WinRing0x64.sys", StringComparison.OrdinalIgnoreCase));
            if (resourceName is null)
            {
                LastError = "嵌入资源 *.Drivers.WinRing0x64.sys 不存在（请检查 csproj EmbeddedResource）";
                return null;
            }

            using System.IO.Stream? resource = assembly.GetManifestResourceStream(resourceName);
            if (resource is null)
            {
                LastError = $"嵌入资源 {resourceName} 读取失败";
                return null;
            }

            // 已是同一文件则跳过写入（服务运行时 .sys 被占用，覆盖会失败）。
            byte[] embeddedBytes;
            using (MemoryStream memory = new())
            {
                resource.CopyTo(memory);
                embeddedBytes = memory.ToArray();
            }

            if (File.Exists(path))
            {
                byte[] existing = File.ReadAllBytes(path);
                if (existing.Length == embeddedBytes.Length && existing.AsSpan().SequenceEqual(embeddedBytes))
                {
                    return path;
                }
            }

            File.WriteAllBytes(path, embeddedBytes);
            return path;
        }
        catch (Exception exception)
        {
            LastError = exception.Message;
            return null;
        }
    }

    /// <summary>服务未运行时：delete 残留 → create（指向本次释放的路径）→ start。</summary>
    public static bool EnsureServiceRunning(string driverPath)
    {
        try
        {
            using Process query = Process.Start(new ProcessStartInfo
            {
                FileName = "sc.exe",
                Arguments = $"query {ServiceName}",
                UseShellExecute = false,
                RedirectStandardOutput = true,
                RedirectStandardError = true,
                CreateNoWindow = true,
            }) ?? throw new InvalidOperationException("无法启动 sc.exe");

            string queryOutput = query.StandardOutput.ReadToEnd();
            query.WaitForExit(5000);
            bool running = queryOutput.Contains("RUNNING", StringComparison.OrdinalIgnoreCase);

            if (running)
            {
                // 服务已在跑：无需重装（驱动文件相同）。
                return true;
            }

            RunSc($"stop {ServiceName}");
            RunSc($"delete {ServiceName}");
            Thread.Sleep(500);
            // binPath 带空格路径必须整体加引号（与 install_winring0.ps1 一致）。
            RunSc($"create {ServiceName} type= kernel binPath= \"{driverPath}\"");
            Thread.Sleep(500);
            string startOutput = RunSc($"start {ServiceName}");
            Thread.Sleep(500);

            using Process verify = Process.Start(new ProcessStartInfo
            {
                FileName = "sc.exe",
                Arguments = $"query {ServiceName}",
                UseShellExecute = false,
                RedirectStandardOutput = true,
                RedirectStandardError = true,
                CreateNoWindow = true,
            }) ?? throw new InvalidOperationException("无法启动 sc.exe");

            string verifyOutput = verify.StandardOutput.ReadToEnd();
            verify.WaitForExit(5000);
            if (!verifyOutput.Contains("RUNNING", StringComparison.OrdinalIgnoreCase))
            {
                LastError = $"服务启动失败：{startOutput.Trim()}";
                return false;
            }

            return true;
        }
        catch (Exception exception)
        {
            LastError = exception.Message;
            return false;
        }
    }

    private static string RunSc(string arguments)
    {
        using Process process = Process.Start(new ProcessStartInfo
        {
            FileName = "sc.exe",
            Arguments = arguments,
            UseShellExecute = false,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            CreateNoWindow = true,
        }) ?? throw new Win32Exception("无法启动 sc.exe");

        string output = process.StandardOutput.ReadToEnd() + process.StandardError.ReadToEnd();
        process.WaitForExit(10000);
        DebugLog.Info($"sc {arguments} => {output.Trim()}");
        return output;
    }
}

/// <summary>
/// 用户反馈 #3：--debug 模式的轻量日志（控制台 + 文件双写）。
///
/// v2 修复（用户实测"--debug 什么也没打印"）：
///  1. WinExe（/target:winexe）进程启动时 .NET 运行时会把 Console.Out 绑定到
///     TextWriter.Null——AllocConsole() 之后旧的绑定已经指向空流，必须用
///     CreateFileW("CONOUT$") 重新创建 StreamWriter 并 SetOut/SetError 重绑，
///     否则所有 WriteLine 都写进黑洞；
///  2. 文件日志无条件常开（debug.log）：即使控制台分配失败/用户不带 --debug，
///     排障信息也永远可查（Write 路径不再受 ConsoleEnabled 门控）。
/// </summary>
public static class DebugLog
{
    private static readonly object Gate = new();
    private static readonly string LogPath = Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
        "Wujie14XBatteryHelper",
        "debug.log");
    private static bool consoleAllocated;
    private static bool fileEnabled = true;
    private static TextWriter? consoleWriter;

    public static bool ConsoleEnabled { get; private set; }

    public static string LogFile => LogPath;

    /// <summary>分配控制台窗口并打开文件日志（仅 --debug 调用）。</summary>
    public static void Enable()
    {
        lock (Gate)
        {
            // 文件日志无条件先打开（唯一可靠的排障通道）。
            try
            {
                Directory.CreateDirectory(Path.GetDirectoryName(LogPath)!);
                File.AppendAllText(LogPath, $"---- 会话开始 {DateTime.Now:O} ----{Environment.NewLine}");
                fileEnabled = true;
            }
            catch
            {
                fileEnabled = false;
            }

            ConsoleEnabled = true;
            if (!consoleAllocated)
            {
                consoleAllocated = AllocConsole();
                if (consoleAllocated)
                {
                    // 关键：WinExe 的 Console.Out 在进程启动时是 TextWriter.Null，
                    // 必须绑定 CONOUT$ 重建输出流，否则 WriteLine 永远看不到。
                    try
                    {
                        IntPtr stdHandle = CreateFileW(
                            "CONOUT$",
                            GenericWrite,
                            FileShareWrite,
                            IntPtr.Zero,
                            OpenExisting,
                            0,
                            IntPtr.Zero);
                        if (stdHandle != IntPtr.Zero && stdHandle != new IntPtr(-1))
                        {
                            SafeFileHandle handle = new(stdHandle, ownsHandle: true);
                            consoleWriter = new StreamWriter(
                                new FileStream(handle, FileAccess.Write), System.Text.Encoding.UTF8, 256)
                            {
                                AutoFlush = true,
                            };
                            Console.SetOut(consoleWriter);
                            Console.SetError(consoleWriter);
                            try
                            {
                                Console.OutputEncoding = System.Text.Encoding.UTF8;
                            }
                            catch
                            {
                                // chcp 切换失败不影响日志。
                            }
                        }
                        else
                        {
                            fileEnabled = WriteFile($"[debug] CONOUT$ 绑定失败（GetLastError={Marshal.GetLastWin32Error()}），仅文件日志");
                        }
                    }
                    catch (Exception exception)
                    {
                        fileEnabled = WriteFile($"[debug] 控制台重绑异常: {exception.Message}");
                    }
                }
                else
                {
                    WriteFile($"[debug] AllocConsole 失败（GetLastError={Marshal.GetLastWin32Error()}），仅文件日志：{LogPath}");
                }
            }

            WriteLine($"[debug] 无界14X 电池助手调试输出（文件日志: {LogPath}）");
        }
    }

    public static void Info(string message) => Write("INFO", message);

    public static void Error(string message) => Write("ERR ", message);

    private static void Write(string level, string message)
    {
        if (!ConsoleEnabled)
        {
            return;
        }

        WriteLine($"[{DateTime.Now:HH:mm:ss.fff}] [{level}] {message}");
    }

    private static void WriteLine(string line)
    {
        lock (Gate)
        {
            if (consoleWriter is not null)
            {
                try
                {
                    consoleWriter.WriteLine(line);
                }
                catch
                {
                    // 控制台窗口被用户关闭后忽略写入异常。
                }
            }

            if (fileEnabled)
            {
                WriteFile(line);
            }
        }
    }

    private static bool WriteFile(string line)
    {
        try
        {
            File.AppendAllText(LogPath, line + Environment.NewLine);
            return true;
        }
        catch
        {
            return false;
        }
    }

    private const uint GenericWrite = 0x40000000;
    private const uint FileShareWrite = 2;
    private const uint OpenExisting = 3;

    [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode, ExactSpelling = true)]
    private static extern IntPtr CreateFileW(
        string fileName,
        uint desiredAccess,
        uint shareMode,
        IntPtr securityAttributes,
        uint creationDisposition,
        uint flagsAndAttributes,
        IntPtr templateFile);

    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool AllocConsole();
}
