# cleanup_pd.py - 按用户批准的修订版清单删除文件
# A组: 早期调试垃圾(_前缀)
# B组: 已证伪路线实验脚本(结论已入文档)
# C组: 早期UCSI探索(已被pd_ucsi_tool取代, 保留v5)
# D组: 旧通道/旧方案
import os, glob

PD = r"D:\Desktop\Patch\Patch\PD"

# ============ A组: _前缀调试脚本+输出 ============
A_py = glob.glob(os.path.join(PD, "_*.py"))
A_txt = glob.glob(os.path.join(PD, "_*.txt"))
A_bat = glob.glob(os.path.join(PD, "_*.bat"))
# 例外保留
KEEP_A = {
    "_bat_status.txt",          # 保留? 不, 是调试输出 → 删
}
# 全部删(这些是过程垃圾)

# ============ B组: 已证伪/已完成的实验 ============
B_files = [
    "test_0432_clean.py", "test_0432_diff.py",
    "test_0432_refresh.py", "test_0432_v2.py",
    "test_0802_trigger.py", "test_80w_window.py",
    "test_a9_winapi.py", "test_a10_dual_channel.py",
    "test_adpt_isolation.py", "test_plug_cycle.py",
    "set_target_82.py", "monitor_75.py", "monitor_e2.py",
    "sprint_78_80.py", "long_term_80_guard.py",
    "check_now.py", "check_stable.py", "force_normal_charge.py",
    "e2_result.txt", "sprint_result.txt",
    "test_80w_result.txt", "test_82per_result.txt",
    "acpi_vs_io_result.txt", "verify_result.txt",
    "run_adpt_test.ps1", "run_sprint.ps1",
]

# ============ C组: 早期UCSI探索(保留v5) ============
C_files = [
    "ucsi_sniffer.py", "ucsi_sniffer_v3.py", "ucsi_sniffer_v4.py",
    "ucsi_sniffer_v6.py", "ucsi_sniffer_v7.py",
    "v4_capture.csv", "v5_capture.csv", "v6_capture.csv",
    "v7_capture.csv", "ucsi_log.csv",
    "run_v3_admin.ps1", "run_v4_admin.ps1", "run_v5_admin.ps1",
    "run_v6_admin.ps1", "run_v7_admin.ps1", "run_sniffer_admin.ps1",
    "_v3_console.txt", "_v4_console.txt", "_v4_err.txt",
    "_v4_stream.txt", "_v5_console.txt", "_v5_err.txt",
    "_v5_stream.txt", "_v6_console.txt", "_v6_err.txt",
    "_v6_stream.txt", "_v7_console.txt", "_v7_err.txt",
    "_v7_stream.txt", "_sniffer_console.txt",
]

# ============ D组: 旧通道/旧方案 ============
D_files = [
    "winring0_mem.py", "winring0_mem2.py", "winring0_probe.py",
    "charge_power_guard_win.py", "charge_limit_45w.py",
    "pd40_guard.py", "pd_battery_query.py", "power_mode_ctl.py",
    "reflect_ioctl.ps1", "reflect_lhm.ps1", "reflect_ring0.ps1",
    "find_ioctlval.ps1", "find_ns.ps1", "inspect_res.ps1",
    "quick_start.py",
    "run_mem_admin.ps1", "run_mem2_admin.ps1",
    "run_guard_win_admin.ps1",
]

all_files = A_py + A_txt + A_bat + B_files + C_files + D_files

deleted = 0
errors = 0
for f in all_files:
    path = os.path.join(PD, f) if not os.path.isabs(f) else f
    try:
        if os.path.exists(path):
            os.remove(path)
            deleted += 1
            print(f"  DELETED {os.path.basename(path)}")
    except Exception as e:
        errors += 1
        print(f"  ERROR {f}: {e}")

print(f"\n[done] deleted={deleted} errors={errors}")
