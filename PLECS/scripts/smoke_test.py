# -*- coding: utf-8 -*-
"""
冒烟测试: 验证 idat.exe -A -S 批处理模式下 IDAPython 可用 (IDA 9.0 API)
用法: idat.exe -A -S"smoke_test.py" <target>
输出: verify/smoke_result.json
"""
import json
import sys

import ida_ida
import idaapi
import idc

out = {
    "python_version": sys.version.split()[0],
    "procname": ida_ida.inf_get_procname(),
    "filetype": ida_ida.inf_get_filetype(),
    "min_ea": hex(ida_ida.inf_get_min_ea()),
    "max_ea": hex(ida_ida.inf_get_max_ea()),
    "start_ip": hex(ida_ida.inf_get_start_ip()),
    "image_base": hex(idaapi.get_imagebase()),
}
path = r"C:\Users\Cisco He\Desktop\PLECS\verify\smoke_result.json"
with open(path, "w", encoding="utf-8") as f:
    json.dump(out, f, indent=2, ensure_ascii=False)
print("[SMOKE] OK -> %s" % path)
idc.qexit(0)
