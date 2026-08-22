from pathlib import Path
import struct

# 4.9: light 分支的 fromUtf8(..., 6, "Fusion") 引用的串在哪？
# IDA 反编译显示引用了 aLoopFusion_0（LLVM "Loop Fusion"）——即 4.9 也用了 tail-merge！
# 验证：找 "Loop Fusion" 串，+5 偏移 = "Fusion"
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract_49\plecs\PLECS.bin").read_bytes()
i = data.find(b"Loop Fusion\x00")
print(f"'Loop Fusion' @ file {hex(i)}")
print(f"  +5 slice = {data[i+5:i+11]!r}")

# ELF: .rodata VA 映射——用 IDA 已知锚点换算：WindowsVista VA 0x5A64F30 = file 0x5664F30
# 差值 = 0x400000 (PIE base) + section delta；直接算 delta
delta = 0x5A64F30 - 0x5664F30
loop_fusion_va = i + delta
print(f"delta = {hex(delta)}, 'Loop Fusion' VA = {hex(loop_fusion_va)}")
print(f"Fusion slice VA = {hex(loop_fusion_va + 5)}")

# dark 分支的 QProxyStyle("Fusion") 也应指向同一处（IDA refs 显示 aLoopFusion_0）
# 补丁点位（对照 5.0 模式）：
#   light 分支: fromUtf8(&v8, 12, "WindowsVista") 的 lea -> 改指新 key
#   dark 分支: fromUtf8(&v6, 6, "Fusion") 的 lea -> 改指新 key
# 需要 IDA 拿两处 lea 的精确地址与编码。先记录字符串位：
print("\npatch-string candidates:")
print(f"  WindowsVista VA = {hex(0x5A64F30)} file {hex(0x5664F30)}")
print(f"  Fusion(Via LLVM merge) VA = {hex(loop_fusion_va + 5)}")
