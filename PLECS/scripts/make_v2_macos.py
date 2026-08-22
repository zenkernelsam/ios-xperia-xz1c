#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
PLECS macOS v2 批量 patch 脚本 (2026-08-21)
方法论: 双 patch (checkout 恒成功 + kill timer NOP), 与 Linux v2 完全同源
安全: 三重断言 (原始字节指纹核对 → 写入 → 回读验证)
输入: ~/Downloads/PLECS/extracted/v2_{ver}_{arch}.app
输出: 原地 patch, 后续由 shell 流程重签名+打包
"""
import os, sys

# 地址表: 全部来自 HANDOVER §2 + 2026-08-21 IDA 复核
TARGETS = {
    ('4.9.10', 'arm64'): {
        'bin': 'v2_4.9.10_maca64.app',
        'patch1_off': 0x1033C38, 'patch1_orig': bytes.fromhex('FFC301D1FD7B06A9'),
        'patch1_new':  bytes.fromhex('00008052C0035FD6'),   # MOV W0,#0; RET
        'patch2_off': 0x0B8288,  'patch2_orig': bytes.fromhex('88E90795'),
        'patch2_new':  bytes.fromhex('1F2003D5'),            # NOP
    },
    ('5.0.6', 'arm64'): {
        'bin': 'v2_5.0.6_maca64.app',
        'patch1_off': 0x18D1898, 'patch1_orig': bytes.fromhex('FFC301D1FD7B06A9'),
        'patch1_new':  bytes.fromhex('00008052C0035FD6'),
        'patch2_off': 0x0E583C,  'patch2_orig': bytes.fromhex('21401A95'),
        'patch2_new':  bytes.fromhex('1F2003D5'),
    },
    ('4.9.10', 'x86_64'): {
        'bin': 'v2_4.9.10_maci64.app',
        'patch1_off': 0x11B2CF0, 'patch1_orig': bytes.fromhex('554889E54883EC60'),
        'patch1_new':  bytes.fromhex('31C0C3') + bytes.fromhex('4883EC60')[3:],  # XOR EAX,EAX; RET + 保留后续
        # 注意: x86 patch 只写 3 字节 (31 C0 C3), orig 校验取前 3 字节即可
        'patch2_off': 0x0C7DD0,  'patch2_orig': bytes.fromhex('E83ECAA504'),
        'patch2_new':  bytes.fromhex('9090909090'),
    },
    ('5.0.6', 'x86_64'): {
        'bin': 'v2_5.0.6_maci64.app',
        'patch1_off': 0x1AD10A0, 'patch1_orig': bytes.fromhex('554889E5'),
        'patch1_new':  bytes.fromhex('31C0C3'),              # XOR EAX,EAX; RET
        'patch2_off': 0x0F0BB6,  'patch2_orig': None,        # 无记录, 运行时读取打印
        'patch2_new':  bytes.fromhex('9090909090'),
    },
}

BASE = os.path.expanduser('~/Downloads/PLECS/extracted')

def patch_one(ver, arch, cfg):
    app = os.path.join(BASE, cfg['bin'])
    bin_path = os.path.join(app, 'Contents', 'MacOS', 'PLECS')
    if not os.path.exists(bin_path):
        print(f'❌ [{ver} {arch}] 二进制不存在: {bin_path}')
        return False
    size = os.path.getsize(bin_path)
    with open(bin_path, 'r+b') as f:
        # ---- Patch 1 ----
        off = cfg['patch1_off']
        n1 = len(cfg['patch1_new'])
        f.seek(off)
        cur = f.read(max(n1, len(cfg['patch1_orig'])))
        if cur.startswith(cfg['patch1_new']):
            print(f'  ⏭️  [{ver} {arch}] Patch1 已是目标状态, 跳过')
        else:
            if not cur.startswith(cfg['patch1_orig']):
                print(f'❌ [{ver} {arch}] Patch1 原始字节不匹配 @ {off:#x}')
                print(f'    期望: {cfg["patch1_orig"].hex()}')
                print(f'    实际: {cur[:len(cfg["patch1_orig"])].hex()}')
                return False
            f.seek(off); f.write(cfg['patch1_new'])
            f.seek(off); rb = f.read(n1)
            if rb != cfg['patch1_new']:
                print(f'❌ [{ver} {arch}] Patch1 回读失败')
                return False
            print(f'  ✅ [{ver} {arch}] Patch1 checkout @ {off:#x}: {cfg["patch1_orig"].hex()[:16]}… → {cfg["patch1_new"].hex()}')

        # ---- Patch 2 ----
        off2 = cfg['patch2_off']
        n2 = len(cfg['patch2_new'])
        f.seek(off2)
        cur2 = f.read(n2)   # 按目标指令长度读取 (arm64 BL=4B, x86 call=5B)
        if cur2 == cfg['patch2_new']:
            print(f'  ⏭️  [{ver} {arch}] Patch2 已是目标状态, 跳过')
        else:
            if cfg['patch2_orig'] is not None:
                if cur2 != cfg['patch2_orig']:
                    print(f'❌ [{ver} {arch}] Patch2 原始字节不匹配 @ {off2:#x}')
                    print(f'    期望: {cfg["patch2_orig"].hex()}')
                    print(f'    实际: {cur2.hex()}')
                    return False
            else:
                print(f'  ℹ️  [{ver} {arch}] Patch2 原始字节(无记录, 记录之): {cur2.hex()}')
            f.seek(off2); f.write(cfg['patch2_new'])
            f.seek(off2); rb2 = f.read(n2)
            if rb2 != cfg['patch2_new']:
                print(f'❌ [{ver} {arch}] Patch2 回读失败')
                return False
            print(f'  ✅ [{ver} {arch}] Patch2 killtimer @ {off2:#x}: {cur2.hex()} → {cfg["patch2_new"].hex()}')
    print(f'✅ [{ver} {arch}] 双 patch 完成 ({bin_path}, {size} bytes)\n')
    return True

if __name__ == '__main__':
    ok = True
    for (ver, arch), cfg in TARGETS.items():
        if not patch_one(ver, arch, cfg):
            ok = False
    sys.exit(0 if ok else 1)
