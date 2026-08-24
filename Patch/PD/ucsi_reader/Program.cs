using System;
using System.Reflection;

class Program
{
    static void Main(string[] args)
    {
        Console.WriteLine("LHM Ring0 physical-memory reader probe");
        // 动态加载 LHM 程序集
        var asm = Assembly.LoadFrom(@"C:\Program Files (x86)\FanControl\LibreHardwareMonitorLib.dll");
        Console.WriteLine("Assembly loaded: " + asm.FullName);
        foreach (var t in asm.GetTypes())
        {
            if (t.Name == "Ring0")
            {
                Console.WriteLine("Found Ring0: " + t.FullName);
                foreach (var m in t.GetMethods(BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Static))
                {
                    Console.WriteLine("  method: " + m.Name + " -> " + m.ReturnType.Name);
                }
            }
        }
        // 也列出 Kernel32 的 IOControlCode 常量
        foreach (var t in asm.GetTypes())
        {
            if (t.Name.Contains("IOControlCode") || t.Name.Contains("Kernel32"))
            {
                Console.WriteLine("== type " + t.FullName);
                foreach (var f in t.GetFields(BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Static))
                {
                    try { Console.WriteLine("  field: " + f.Name + " = " + f.GetValue(null)); } catch { }
                }
            }
        }
    }
}
