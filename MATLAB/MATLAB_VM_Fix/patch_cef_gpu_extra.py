#!/usr/bin/env python3
"""
增强补丁：针对 R2024a 的 libmwcef_common.dylib / libmwwebwindow_extprocess.dylib
的地址特定补丁（解决 Preferences 滚动慢、多次开关后重叠）。

⚠️ 这些补丁是地址特定的（基于 R2024a 的特定构建），仅适用于当前安装。
   未来版本需重新定位。主 patch_cef_gpu.py（字符串替换）保持通用。

三处补丁：
1. libmwcef_common.dylib 0x689c + 0x68a0 → NOP
   让 populateCommandLineParams 无条件添加 disable-gpu 到 browser 命令行
   （原逻辑：a2[1] 非空时跳过）
2. libmwcef_common.dylib 0x10c5c → NOP
   让 sub_10AC8 无条件添加 disable-gpu 到子进程
   （原逻辑：CommandLine::disableGpu() 为假时跳过，而子进程初始为空恒为假）
3. libmwwebwindow_extprocess.dylib 0x3975c cbz→b
   让 USE_SWIFTSHADER 检查失效，无条件走 SwiftShader 参数组
   （原逻辑：环境变量不存在则跳过，而 VM 上 Info.plist 注入不生效）

幂等：已补丁过的位置再次运行无副作用（检测到 NOP/B 指令则跳过）。
"""
import struct
import sys
import os
import subprocess

NOP = 0xD503201F  # AArch64 nop

# (文件相对路径, 偏移, 期望旧指令掩码, 新指令值, 描述)
# 掩码为 0 表示"不检查旧值，直接写"；否则旧值必须匹配才写（防误伤）
PATCHES = [
    ("libmwcef_common.dylib", 0x689c, 0, NOP, "browser 无条件 disable-gpu (a)"),
    ("libmwcef_common.dylib", 0x68a0, 0, NOP, "browser 无条件 disable-gpu (b)"),
    ("libmwcef_common.dylib", 0x10c5c, 0, NOP, "子进程无条件 disable-gpu"),
    ("libmwwebwindow_extprocess.dylib", 0x3975c, 0, 0x14000025, "无条件 SwiftShader 参数组 (b 0x397f0)"),
]


def is_patched(data, off, expected):
    cur = struct.unpack('<I', data[off:off+4])[0]
    return cur == expected


def patch_one(path, off, mask, new_val, desc):
    with open(path, 'r+b') as f:
        data = bytearray(f.read())
        cur = struct.unpack('<I', data[off:off+4])[0]
        if cur == new_val:
            print(f"  [跳过] {hex(off)} 已是目标值 {hex(new_val)}")
            return False
        if mask != 0 and (cur & mask) != (new_val & mask):
            print(f"  [警告] {hex(off)} 当前 {hex(cur)} 与预期不符，跳过")
            return False
        data[off:off+4] = struct.pack('<I', new_val)
        print(f"  [补丁] {hex(off)}: {hex(cur)} -> {hex(new_val)} ({desc})")
        f.seek(0)
        f.write(data)
        f.truncate()
        return True


def patch_dylib(path, patches):
    if not os.path.exists(path):
        print(f"[错误] 文件不存在: {path}")
        return False
    changed = False
    base = os.path.basename(path)
    for fname, off, mask, new_val, desc in patches:
        if base == fname:
            if patch_one(path, off, mask, new_val, desc):
                changed = True
    if changed:
        r = subprocess.run(['codesign', '--force', '--sign', '-', '--timestamp=none', path],
                           capture_output=True, text=True)
        if r.returncode == 0:
            print("  重新签名完成")
        else:
            print("  签名警告:", r.stderr.strip())
    return changed


if __name__ == '__main__':
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    ok = patch_dylib(sys.argv[1], PATCHES)
    sys.exit(0 if ok else 1)
