#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
devin_terminal_watch.py
=======================
Devin CLI「免费模型 2 分钟限流」看门狗 —— **绑定你已经在跑的那个终端**（方案 B+）。

原理（已在真机验证可行）
------------------------
Windows 上，一个进程可以 AttachConsole 到「另一个已存在进程」的 console，然后：
  - `ReadConsoleOutputCharacterW`  → 读到那块终端**当前屏幕**的内容（= 你要的“最后三十行”）；
  - `WriteConsoleInputW`           → 往那块终端**注入按键**（= 你要的“发送 Please continue + 回车”）。

所以本脚本不需要抓包 / 装 CA / 走代理 / 装 MCP，纯标准库（ctypes + kernel32）即可：
  每 N 秒把目标 devin 终端的屏幕抓下来 → 若出现限流特征 →
  等到窗口重置（解析“reset in N minutes”，默认 120s+余量）→
  往那个终端注入 “Please continue and non-stop” + 回车 → 冷却一段时间防重复。

Devin 侧完全无感：它就是“收到了一条用户消息”，对话从断点继续，不中断整夜推进。

用法
----
  # 列出当前所有 devin 终端（含各自屏幕末尾几行），确认能看到目标
  python devin_terminal_watch.py --list

  # 干跑一次：只扫描 + 打印判定，不注入
  python devin_terminal_watch.py --once --dry-run

  # 正式看门狗（默认自动发现所有 devin 终端；每 20s 扫一次）
  python devin_terminal_watch.py

  # 只盯指定 pid / 调参数 / 落盘日志
  python devin_terminal_watch.py --pid 27780 --interval 15 --wait 120 \
         --continue-text "Please continue and non-stop" --log-file devin_watch.log

  # 真机注入自测：往目标输入框打一个标记（**不回车**）→ 读回确认 → 退格清除
  python devin_terminal_watch.py --selftest

要点 / 安全
----------
- **只在检测到限流特征时才会注入**，绝不会在正常工作时乱发消息。
- 注入内容默认 `Please continue and non-stop`（可改），末尾自动补回车提交。
- `--selftest` 只打标记、不回车里提交，并会退格清除，用来安全验证“注入通道”。
- 多个 devin 终端时按屏幕内容去重，同一块屏幕只处理一次。
- 纯标准库；Windows 专用（Mac 见 README 里的 iTerm/tmux 等价做法）。
"""

import argparse
import ctypes
import os
import random
import re
import subprocess
import sys
import time
from ctypes import wintypes

# ----------------------------------------------------------------------------
# Win32 常量 / 结构
# ----------------------------------------------------------------------------
k = ctypes.WinDLL("kernel32", use_last_error=True)

GENERIC_READ = 0x80000000
GENERIC_WRITE = 0x40000000
OPEN_EXISTING = 3
INVALID_HANDLE_VALUE = ctypes.c_void_p(-1).value

TH32CS_SNAPPROCESS = 0x00000002
MAX_PATH = 260

KEY_EVENT = 0x0001
VK_RETURN = 0x0D
VK_BACK = 0x08

VERSION = "1.1.0"
DEFAULT_INTERVAL = 20.0
DEFAULT_LINES = 40
DEFAULT_WAIT = 130.0
DEFAULT_MARGIN = 10.0
DEFAULT_COOLDOWN = 180.0
DEFAULT_CONTINUE_TEXT = "Please continue and non-stop"


class COORD(ctypes.Structure):
    _fields_ = [("X", ctypes.c_short), ("Y", ctypes.c_short)]


class SMALL_RECT(ctypes.Structure):
    _fields_ = [("Left", ctypes.c_short), ("Top", ctypes.c_short),
                ("Right", ctypes.c_short), ("Bottom", ctypes.c_short)]


class CONSOLE_SCREEN_BUFFER_INFO(ctypes.Structure):
    _fields_ = [("dwSize", COORD), ("dwCursorPosition", COORD),
                ("wAttributes", wintypes.WORD), ("srWindow", SMALL_RECT),
                ("dwMaximumWindowSize", COORD)]


class KEY_EVENT_RECORD(ctypes.Structure):
    _fields_ = [("bKeyDown", wintypes.BOOL), ("wRepeatCount", wintypes.WORD),
                ("wVirtualKeyCode", wintypes.WORD), ("wVirtualScanCode", wintypes.WORD),
                ("uChar", wintypes.WCHAR), ("dwControlKeyState", wintypes.DWORD)]


class INPUT_RECORD(ctypes.Structure):
    _fields_ = [("EventType", wintypes.WORD), ("Event", KEY_EVENT_RECORD)]


class PROCESSENTRY32(ctypes.Structure):
    _fields_ = [("dwSize", wintypes.DWORD), ("cntUsage", wintypes.DWORD),
                ("th32ProcessID", wintypes.DWORD), ("th32DefaultHeapID", ctypes.c_size_t),
                ("th32ModuleID", wintypes.DWORD), ("cntThreads", wintypes.DWORD),
                ("th32ParentProcessID", wintypes.DWORD), ("pcPriClassBase", ctypes.c_long),
                ("dwFlags", wintypes.DWORD), ("szExeFile", ctypes.c_char * MAX_PATH)]


k.CreateFileW.restype = wintypes.HANDLE
k.CreateFileW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD,
                          ctypes.c_void_p, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p]
k.GetConsoleScreenBufferInfo.argtypes = [wintypes.HANDLE,
                                         ctypes.POINTER(CONSOLE_SCREEN_BUFFER_INFO)]
k.ReadConsoleOutputCharacterW.argtypes = [wintypes.HANDLE, wintypes.LPWSTR, wintypes.DWORD,
                                          COORD, ctypes.POINTER(wintypes.DWORD)]
k.WriteConsoleInputW.argtypes = [wintypes.HANDLE, ctypes.POINTER(INPUT_RECORD),
                                 wintypes.DWORD, ctypes.POINTER(wintypes.DWORD)]
k.CreateToolhelp32Snapshot.restype = wintypes.HANDLE
k.CreateToolhelp32Snapshot.argtypes = [wintypes.DWORD, wintypes.DWORD]
k.Process32First.argtypes = [wintypes.HANDLE, ctypes.POINTER(PROCESSENTRY32)]
k.Process32Next.argtypes = [wintypes.HANDLE, ctypes.POINTER(PROCESSENTRY32)]

# ----------------------------------------------------------------------------
# 限流特征（大小写不敏感）
# ----------------------------------------------------------------------------
RATE_LIMIT_PATTERNS = [re.compile(p, re.I) for p in (
    r"reached free model rate limit",
    r"limit will reset in",
    r"send a message to retry",
    r"upgrade to max for higher limits",
    r"rate[ \-_]*limit",
    r"too many requests",
    r"\b429\b",
)]


def ts():
    return time.strftime("%H:%M:%S")


def setup_encoding():
    for name in ("stdout", "stderr"):
        try:
            getattr(sys, name).reconfigure(encoding="utf-8", errors="replace",
                                           line_buffering=True)
        except Exception:
            pass


class Tee:
    def __init__(self, stream, path):
        self.stream = stream
        self.file = open(path, "a", encoding="utf-8", buffering=1)

    def write(self, data):
        try:
            self.stream.write(data)
        except Exception:
            pass
        try:
            self.file.write(data)
        except Exception:
            pass
        return len(data)

    def flush(self):
        try:
            self.stream.flush()
        except Exception:
            pass
        try:
            self.file.flush()
        except Exception:
            pass

    def fileno(self):
        return self.stream.fileno()


def setup_logging(log_file):
    if log_file:
        os.makedirs(os.path.dirname(os.path.abspath(log_file)), exist_ok=True)
        sys.stdout = Tee(sys.stdout, log_file)
        sys.stderr = Tee(sys.stderr, log_file)
        print(f"[{ts()}] 日志双写至: {os.path.abspath(log_file)}", flush=True)


# ----------------------------------------------------------------------------
# 进程枚举 / 控制台读写
# ----------------------------------------------------------------------------
def find_pids(exe_name):
    """用 Toolhelp32 枚举指定进程名的 pid（纯标准库）。"""
    pids = []
    snap = k.CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)
    if snap == INVALID_HANDLE_VALUE:
        return pids
    entry = PROCESSENTRY32()
    entry.dwSize = ctypes.sizeof(PROCESSENTRY32)
    try:
        ok = k.Process32First(snap, ctypes.byref(entry))
        name = exe_name.lower()
        while ok:
            if entry.szExeFile.decode("mbcs", "replace").lower() == name:
                pids.append(int(entry.th32ProcessID))
            ok = k.Process32Next(snap, ctypes.byref(entry))
    finally:
        k.CloseHandle(snap)
    return pids


def _read_screen_locked(max_lines=None):
    """已 AttachConsole 的前提下，读当前屏幕可见窗口内容。返回 list[str] 或 None。"""
    h = k.CreateFileW("CONOUT$", GENERIC_READ | GENERIC_WRITE, 0x1 | 0x2,
                      None, OPEN_EXISTING, 0, None)
    if h == INVALID_HANDLE_VALUE or h is None:
        return None
    info = CONSOLE_SCREEN_BUFFER_INFO()
    if not k.GetConsoleScreenBufferInfo(h, ctypes.byref(info)):
        return None
    top = max(info.srWindow.Top, 0)
    bottom = info.srWindow.Bottom
    left = max(info.srWindow.Left, 0)
    width = info.srWindow.Right - left + 1
    if width <= 0:
        width = info.dwSize.X
    read = wintypes.DWORD()
    lines = []
    for y in range(top, bottom + 1):
        buf = ctypes.create_unicode_buffer(width + 1)
        if not k.ReadConsoleOutputCharacterW(h, buf, width, COORD(left, y),
                                             ctypes.byref(read)):
            return None
        lines.append(buf[:read.value].rstrip())
    if max_lines:
        lines = lines[-max_lines:]
    return lines


def read_console(pid, max_lines=None):
    """附着到 pid 的 console 读屏（只读）。失败返回 None。"""
    k.FreeConsole()
    if not k.AttachConsole(pid):
        return None
    try:
        return _read_screen_locked(max_lines)
    finally:
        k.FreeConsole()


def _make_key_records(text):
    recs = []
    for ch in text:
        vk = VK_RETURN if ch in ("\r", "\n") else 0
        r = INPUT_RECORD()
        r.EventType = KEY_EVENT
        r.Event.bKeyDown = True
        r.Event.wRepeatCount = 1
        r.Event.wVirtualKeyCode = vk
        r.Event.wVirtualScanCode = 0
        r.Event.uChar = ch
        r.Event.dwControlKeyState = 0
        recs.append(r)
    return (INPUT_RECORD * len(recs))(*recs) if recs else (INPUT_RECORD * 0)()


def inject_text(pid, text):
    """附着到 pid 的 console 并注入文本按键。返回是否成功。"""
    k.FreeConsole()
    if not k.AttachConsole(pid):
        return False, "AttachConsole 失败"
    try:
        h = k.CreateFileW("CONIN$", GENERIC_READ | GENERIC_WRITE, 0x1 | 0x2,
                          None, OPEN_EXISTING, 0, None)
        if h == INVALID_HANDLE_VALUE or h is None:
            return False, "打开 CONIN$ 失败"
        arr = _make_key_records(text)
        written = wintypes.DWORD()
        ok = k.WriteConsoleInputW(h, arr, len(arr), ctypes.byref(written))
        if not ok:
            return False, f"WriteConsoleInputW err={ctypes.get_last_error()}"
        return True, f"已注入 {written.value} 个按键"
    finally:
        k.FreeConsole()


def inject_backspaces(pid, count):
    return inject_text(pid, "\x08" * count)


def send_message(pid, body, enter_delay=0.6):
    """先注入正文，停顿后再**单独**注入一个回车。
    整段（正文+回车）一次性灌进去容易被 TUI 当成“粘贴”，末尾回车只算换行；
    分开且让回车单独到达，才能被当作真正的“回车提交”。"""
    if body:
        ok, msg = inject_text(pid, body)
        if not ok:
            return False, msg
    time.sleep(max(enter_delay, 0.0))
    return inject_text(pid, "\r")


def tail_has_rate_limit(tail_text):
    return any(p.search(tail_text) for p in RATE_LIMIT_PATTERNS)


# 当前“正在跑”的标记（如 “✎ Typing · 5s (esc twice to interrupt)”）。
# 限流提示会留在滚动缓冲区里，但只要看到这个标记就说明已恢复，不能再重复注入。
WORKING_MARKERS = ("esc twice to interrupt",)


def is_working(tail_text):
    t = tail_text.lower()
    return any(m in t for m in WORKING_MARKERS)


def parse_wait(tail_text, base_wait, margin, jitter):
    if base_wait <= 0:          # --wait 0：不等待，命中即注入
        return 0.0
    wait = None
    m = re.search(r"reset in\s+(\d+)\s*(minute|minutes|min|second|seconds|sec|s\b)",
                  tail_text, re.I)
    if m:
        n = int(m.group(1))
        unit = m.group(2).lower()
        wait = (n * 60.0 if unit.startswith("m") else float(n)) + margin
    if wait is None:
        wait = base_wait if base_wait > 0 else 0.0
    return wait + (random.uniform(0, jitter) if wait > 0 else 0)


# ----------------------------------------------------------------------------
# 目标发现
# ----------------------------------------------------------------------------
def find_cli_devin_pids():
    """自动识别『正在运行 Devin CLI 的终端』的 pid：
    - 只保留可执行文件为 CLI 二进制（…\\windsurf\\devin\\bin\\devin.exe）的进程；
      Devin Desktop 是 …\\Programs\\Devin\\Devin.exe，路径不同 → 自动排除。
    - 排除命令行含 `acp` 的进程（Devin Desktop 用的 ACP 代理）。
    优先用 WMI 取“路径 + 命令行”；失败则回退到按进程名枚举（无控制台的会在读屏阶段被跳过）。"""
    ps = (
        "Get-CimInstance Win32_Process -Filter \"Name='devin.exe'\" | "
        "Where-Object { $_.ExecutablePath -like '*\\windsurf\\devin\\bin\\devin.exe' "
        "-and $_.CommandLine -notmatch '(^|\\s)acp(\\s|$)' } | "
        "Select-Object -ExpandProperty ProcessId"
    )
    try:
        out = subprocess.run(
            ["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", ps],
            capture_output=True, text=True, timeout=20,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
        pids = [int(x) for x in (out.stdout or "").split() if x.strip().isdigit()]
        if pids:
            return list(dict.fromkeys(pids))
    except Exception:
        pass
    # 回退：按进程名枚举（Desktop 无控制台，会在读屏阶段被自动跳过）
    return find_pids("devin.exe") or find_pids("devin")


def discover_targets(explicit_pids):
    if explicit_pids:
        return list(dict.fromkeys(explicit_pids))
    return find_cli_devin_pids()


# ----------------------------------------------------------------------------
# 动作：列出
# ----------------------------------------------------------------------------
def do_list(explicit_pids, lines):
    pids = discover_targets(explicit_pids)
    if not pids:
        print("没找到运行 Devin CLI 的终端。")
        return 1
    print(f"发现 {len(pids)} 个 Devin CLI 终端进程：{pids}\n")
    for pid in pids:
        print("=" * 70)
        print(f"PID {pid}")
        screen = read_console(pid, lines)
        if screen is None:
            print("  （附着/读屏失败：可能不是控制台进程或无权限）")
            continue
        nonempty = [l for l in screen if l.strip()]
        print(f"  可见行数={len(screen)} 非空={len(nonempty)}")
        for l in nonempty[-8:]:
            print("  | " + l)
    return 0


# ----------------------------------------------------------------------------
# 动作：自测注入（打标记→读回→退格清除，不回车）
# ----------------------------------------------------------------------------
def do_selftest(explicit_pids, marker="DEVINWATCH_SELFTEST"):
    pids = discover_targets(explicit_pids)
    if not pids:
        print("没找到 devin 进程。")
        return 1
    pid = pids[0]
    print(f"目标 PID: {pid}")
    print(f"1) 注入标记 {marker!r}（**不回车**，只放进输入框）...")
    ok, msg = inject_text(pid, marker)
    print("   ->", ok, msg)
    if not ok:
        return 1
    time.sleep(1.5)
    print("2) 读回屏幕确认标记出现...")
    screen = read_console(pid, 60)
    joined = "\n".join(screen or [])
    present = marker in joined
    print("   标记是否出现在屏幕上:", present)
    if present:
        # 打印包含标记的行，便于肉眼确认
        for l in (screen or []):
            if marker in l:
                print("   | " + l.strip()[:120])
    print("3) 退格清除标记（恢复输入框原状）...")
    ok2, msg2 = inject_backspaces(pid, len(marker))
    print("   ->", ok2, msg2)
    time.sleep(1.0)
    screen2 = read_console(pid, 60)
    still = marker in "\n".join(screen2 or [])
    print("   清除后标记是否还在:", still)
    print("\n自测结论：注入通道", "可用 ✅" if (ok and present) else "可疑 ⚠️")
    return 0


def do_press_enter(explicit_pids):
    """调试：向首个目标终端发送一个**单独的回车**，并回显屏幕末几行。"""
    pids = discover_targets(explicit_pids)
    if not pids:
        print("没找到 devin 进程。")
        return 1
    pid = pids[0]
    print(f"向 PID {pid} 发送单独回车...")
    ok, msg = inject_text(pid, "\r")
    print("  ->", ok, msg)
    time.sleep(1.2)
    print("  屏幕末尾：")
    for l in (read_console(pid, 30) or [])[-8:]:
        print("  | " + l.rstrip()[:120])
    return 0


# ----------------------------------------------------------------------------
# 主看门狗循环
# ----------------------------------------------------------------------------
def sleep_countdown(seconds):
    """等待限流窗口。**只在开始打印一行**，之后静默 sleep ——
    避免高频写 stdout（后台运行时管道可能关闭，逐秒写 \r 易触发 BrokenPipe 静默崩退）。"""
    seconds = max(seconds, 0.0)
    if seconds <= 0:
        return
    print(f"[{ts()}] ⏳ 等待 {seconds:.0f}s（限流窗口）...", flush=True)
    end = time.time() + seconds
    while True:
        remain = end - time.time()
        if remain <= 0:
            return
        time.sleep(min(5.0, remain))


def run_watch(args):
    fixed_pids = list(dict.fromkeys(args.pid)) if args.pid else None
    pids = fixed_pids if fixed_pids else discover_targets(None)
    if fixed_pids is not None and not fixed_pids:
        print("--pid 为空。")
        return 1
    print("=" * 70)
    print(f"Devin 终端看门狗（绑定现有终端）  v{VERSION}")
    print("=" * 70)
    if fixed_pids is None:
        print("目标     : 自动识别 Devin CLI 终端（每轮刷新；已排除 Devin Desktop）")
        if not pids:
            print("           （当前暂未发现，持续等待……）")
    else:
        print(f"目标 PID : {fixed_pids}")
    print(f"轮询间隔 : {args.interval:.0f}s   扫描行数: {args.lines}")
    print(f"限流等待 : 基准 {args.wait:.0f}s（解析到 reset 时间则用之）")
    print(f"续跑文本 : {args.continue_text!r} + 回车")
    print(f"冷却     : {args.cooldown:.0f}s（防重复注入）")
    print(f"模式     : {'干跑(dry-run，不注入)' if args.dry_run else '实弹(命中限流会自动注入)'}")
    print("Ctrl+C 退出\n", flush=True)

    last_inject = {}   # pid -> monotonic time
    seen_screens = {}  # screen-hash -> (pid, time)  同一屏只处理一次

    while True:
        if fixed_pids is None:
            pids = discover_targets(None)   # 每轮重新识别：适应终端重启/新开
        now = time.time()
        for pid in list(pids):
            screen = read_console(pid, args.lines)
            if screen is None:
                continue
            tail = "\n".join(screen)
            if not tail_has_rate_limit(tail):
                continue
            if is_working(tail):
                # 限流提示还在缓冲区里，但当前正在跑 → 已恢复，跳过
                continue
            h = hash(tail)
            # 去重：同一屏内容 60s 内只处理一次（避免同一终端多进程/重复）
            prev = seen_screens.get(h)
            if prev and (now - prev[1]) < 60:
                continue
            seen_screens[h] = (pid, now)
            if now - last_inject.get(pid, 0) < args.cooldown:
                print(f"[{ts()}] PID {pid}: 命中限流，但仍在冷却期，跳过")
                continue

            wait = parse_wait(tail, args.wait, args.margin, args.wait_jitter)
            print(f"[{ts()}] PID {pid}: ⚠️ 命中限流特征 → "
                  f"{'（dry-run 不注入）' if args.dry_run else f'等待 {wait:.0f}s 后注入续跑'}")
            for l in screen:
                if tail_has_rate_limit(l):
                    print("     命中行 | " + l.strip()[:110])

            if args.dry_run:
                continue

            if wait > 0:
                try:
                    sleep_countdown(wait)
                except KeyboardInterrupt:
                    print(f"\n[{ts()}] 已停止。")
                    return 130

            # 等待后再读一次：若限流提示已消失，说明已恢复/已被处理，跳过注入
            recheck = read_console(pid, args.lines)
            if recheck is not None and not tail_has_rate_limit("\n".join(recheck)):
                print(f"[{ts()}] PID {pid}: 等待后限流提示已消失，跳过注入。")
                continue

            ok, msg = send_message(pid, args.continue_text, args.enter_delay)
            if ok:
                last_inject[pid] = time.time()
                print(f"[{ts()}] PID {pid}: ✅ 已注入续跑消息（{msg}）")
            else:
                print(f"[{ts()}] PID {pid}: ⛔ 注入失败：{msg}")

        if args.once:
            return 0
        try:
            time.sleep(max(args.interval, 1.0))
        except KeyboardInterrupt:
            print(f"\n[{ts()}] 已停止。")
            return 130


def main():
    p = argparse.ArgumentParser(
        description="Devin 终端看门狗：绑定已存在的 devin 终端，限流后自动注入续跑消息",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=__doc__,
    )
    p.add_argument("--pid", type=int, action="append", default=None,
                   help="只盯指定 pid（可重复）；默认自动发现所有 devin 进程")
    p.add_argument("--interval", type=float, default=DEFAULT_INTERVAL,
                   help=f"轮询间隔秒（默认 {DEFAULT_INTERVAL:.0f}）")
    p.add_argument("--lines", type=int, default=DEFAULT_LINES,
                   help=f"每次扫描末尾行数（默认 {DEFAULT_LINES}）")
    p.add_argument("--wait", type=float, default=DEFAULT_WAIT,
                   help=f"限流后基础等待秒（默认 {DEFAULT_WAIT:.0f}；0=立即注入）")
    p.add_argument("--wait-jitter", type=float, default=10.0,
                   help="等待抖动上限秒（默认 10）")
    p.add_argument("--margin", type=float, default=DEFAULT_MARGIN,
                   help=f"解析到 reset 时间后额外加的保险秒（默认 {DEFAULT_MARGIN:.0f}）")
    p.add_argument("--continue-text", default=DEFAULT_CONTINUE_TEXT,
                   help=f"命中限流后注入的消息（默认 {DEFAULT_CONTINUE_TEXT!r}）")
    p.add_argument("--enter-delay", type=float, default=0.6,
                   help="正文与回车之间的间隔秒（默认 0.6，分开注入避免被当成粘贴）")
    p.add_argument("--cooldown", type=float, default=DEFAULT_COOLDOWN,
                   help=f"同一终端两次注入的最小间隔秒（默认 {DEFAULT_COOLDOWN:.0f}）")
    p.add_argument("--dry-run", action="store_true",
                   help="只检测 + 打印，不注入")
    p.add_argument("--once", action="store_true",
                   help="只扫描一轮就退出")
    p.add_argument("--list", action="store_true",
                   help="列出发现的 devin 终端及各自屏幕末尾几行，然后退出")
    p.add_argument("--selftest", action="store_true",
                   help="真机注入自测：打标记(不回车)→读回确认→退格清除")
    p.add_argument("--press-enter", action="store_true",
                   help="调试：向首个目标终端发送一个单独回车并回显屏幕")
    p.add_argument("--log-file", default=None, help="日志双写到该文件")
    p.add_argument("--version", action="version", version=f"devin_terminal_watch {VERSION}")
    args = p.parse_args()

    setup_encoding()
    setup_logging(args.log_file)

    if args.list:
        sys.exit(do_list(args.pid, args.lines))
    if args.selftest:
        sys.exit(do_selftest(args.pid))
    if args.press_enter:
        sys.exit(do_press_enter(args.pid))
    sys.exit(run_watch(args))


if __name__ == "__main__":
    main()
