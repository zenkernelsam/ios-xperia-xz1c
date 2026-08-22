#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
PLECS Blockset 5.0.6 macOS arm64 — v2 patch 脚本 (2026-08-21)
方法论: checkout 入口恒返回成功 (MOV W0,#0; RET), 三处独立 FlexNet 副本各打一个 patch
安全: 三重断言 (原始字节指纹核对 → 写入 → 回读验证), 幂等支持
输入: ~/Downloads/PLECS/extracted/v2_blockset_5.0.6_maca64/
输出: 原地 patch, 后续由 shell 流程重签名+打包
"""
import os, sys

BASE = os.path.expanduser('~/Downloads/PLECS/extracted/v2_blockset_5.0.6_maca64')

# 16 字节原始指纹 (8B prologue + 后续 8B, 提高唯一性)
ORIG16 = bytes.fromhex('FFC301D1FD7B06A9FD83019108008052')
PATCH8 = bytes.fromhex('00008052C0035FD6')   # MOV W0,#0; RET

TARGETS = [
    ('plecs.mexmaca64',          os.path.join(BASE, 'plecs.mexmaca64'),                          0x397E0AC),
    ('libplecsrsim.dylib',       os.path.join(BASE, 'bin/maca64/libplecsrsim.dylib'),            0x0E7B380),
    ('PLECS.app/.../PLECS',      os.path.join(BASE, 'PLECS.app/Contents/MacOS/PLECS'),           0x117BC30),
]

def patch_one(label, path, off):
    if not os.path.exists(path):
        print(f'❌ [{label}] 文件不存在: {path}')
        return False
    with open(path, 'r+b') as f:
        f.seek(off)
        cur = f.read(16)
        if cur[:8] == PATCH8:
            print(f'  ⏭️  [{label}] 已是目标状态, 跳过 @ {off:#x}')
            return True
        if cur != ORIG16:
            print(f'❌ [{label}] 原始字节不匹配 @ {off:#x}')
            print(f'    期望: {ORIG16.hex()}')
            print(f'    实际: {cur.hex()}')
            return False
        f.seek(off); f.write(PATCH8)
        f.seek(off); rb = f.read(8)
        if rb != PATCH8:
            print(f'❌ [{label}] 回读失败')
            return False
        print(f'  ✅ [{label}] checkout 入口 @ {off:#x}: {ORIG16.hex()[:16]}… → {PATCH8.hex()}')
        return True

if __name__ == '__main__':
    ok = True
    for label, path, off in TARGETS:
        if not patch_one(label, path, off):
            ok = False
    print()
    print('✅ 全部 patch 完成' if ok else '❌ 存在失败项')
    sys.exit(0 if ok else 1)
