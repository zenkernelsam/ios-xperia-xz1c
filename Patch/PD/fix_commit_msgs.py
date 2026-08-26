#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""fix_commit_msgs.py - 修复 GBK 乱码的 commit message"""
import subprocess
import sys
import os

GIT = r"C:\Users\Cisco He\AppData\Local\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
PD = r"D:\Desktop\Patch\Patch\PD"

# 正确消息映射 (old short hash -> new message)
MSG_MAP = {
    "4ad99da": "feat(PD): Windows 45W功率守护+75%充电上限完全打通\n\n重大突破:\n- WinRing0+I2EC是Windows唯一正解: ACPIDriver读写>0x7FF地址是假的\n- charge_power_guard_win2.py: 45W总功率守护(电压杠杆停充/恢复)\n- wujie14x_battery_tool.py: 电池一体化工具(上限/策略/模式/PL/优先级)\n- force_charge_stop.py: 0x07C3触发limit_enabled\n- 实测: 充电电流1224mA->34mA, 总功率45W->21W\n- 充电上限75%: 96%时0mA停充, 55%时~1200mA自动恢复",
    "1f89914": "chore: ignore src external repos",
    "b3f3954": "docs(PD): 75%充电上限完整闭环验证 - Windows显示已接通电源且稳定在75%",
    "253ee0b": "docs(PD): WinRing0唯一可行解调查 - InpOut全生态未签名,Win11 DSE限制",
    "cc7f242": "docs(PD): InpOut裁决 - 作者弃坑无法签名, KB5121003正在封杀, WinRing0是唯一活路",
    "14d120e": "docs(PD): WinRing0 CVE-2020-14979已知风险如实记录 - 个人自用风险极低, 分发需声明",
    "da11e62": "feat(PD): inpoutx64第二后端实测成功 - 系统预装签名版(Red Fox UK), 无CVE包袱, GUI优先检测",
    "ce639ac": "docs(PD): GUI设计蓝图 - 无界14X电池助手完整规划(CustomTkinter技术栈+全部功能继承+人性化设计)",
}

def git(*args, input_bytes=None):
    r = subprocess.run([GIT, *args], cwd=PD, capture_output=True, input=input_bytes)
    if r.returncode != 0:
        sys.stderr.write(r.stderr.decode("utf-8", errors="replace"))
        raise SystemExit(f"git {' '.join(args[:2])} failed")
    return r

def main():
    # 安全检查: 当前分支干净且领先 origin
    st = git("status", "--porcelain").stdout
    if st.strip():
        print("工作区不干净, 先清理:")
        print(st.decode("utf-8", errors="replace"))
        sys.exit(1)

    # 获取 ea7f7f1..HEAD 的提交列表 (最新->最旧)
    log = git("log", "--format=%H", "ea7f7f1..HEAD").stdout.decode().strip().splitlines()
    commits = log[::-1]  # 最旧->最新 (filter-branch 顺序)

    # 备份
    git("tag", "-f", "backup_before_msgfix")

    # 写 msg-filter 脚本: 根据 GIT_COMMIT 输出对应新消息
    filter_script = os.path.join(PD, "_msg_filter.py")
    with open(filter_script, "w", encoding="utf-8") as f:
        f.write('#!/usr/bin/env python3\n')
        f.write('import os, sys\n')
        f.write('MAP = {\n')
        for short, msg in MSG_MAP.items():
            full = [c for c in commits if c.startswith(short)]
            if not full:
                print(f"WARN: {short} not found in range"); continue
            # 用转义 repr 保证精确
            f.write(f'    {full[0]!r}: {msg!r},\n')
        f.write('}\n')
        f.write('h = os.environ.get("GIT_COMMIT", "")\n')
        f.write('msg = MAP.get(h)\n')
        f.write('if msg is None:\n')
        f.write('    # 原样透传\n')
        f.write('    sys.stdout.write(sys.stdin.read())\n')
        f.write('else:\n')
        f.write('    sys.stdout.write(msg)\n')

    # filter-branch 重写
    env = dict(os.environ)
    env["FILTER_BRANCH_SQUELCH_WARNING"] = "1"
    git("filter-branch", "-f", "--msg-filter",
        f"python {filter_script}", "ea7f7f1..HEAD")

    print("done. 验证:")
    v = git("log", "--format=%h %s", "-8")
    print(v.stdout.decode("utf-8", errors="replace"))

if __name__ == "__main__":
    main()
