import sys, time, struct, ctypes
sys.path.insert(0, r'D:\Desktop\Patch\Patch\PD')
import pd_ucsi_tool as base
from uniwill_ec import EcChannel

# ============================================================
# PPS 快速探针 (F1 研究) - 基于 Linux 内核 ucsi.h 权威位域定义
# ============================================================
# GET_PDOS CTL 位域:
#   bit23      = PARTNER_PDO (1=对端, 0=本机)
#   bit24-31   = PDO_OFFSET
#   bit32-39   = NUM_PDOS
#   bit34      = SRC_PDOS (1=对端Source能力=充电器输出能力)
# ============================================================

ec = EcChannel()          # WMI 邮箱
wr = base.WinRing0()      # 端口触发

def read_block(addr, n):
    out = bytearray()
    for i in range(n):
        v = ec.read_reg(addr + i)
        if v is None:
            return None
        out.append(v)
        time.sleep(0.003)
    return bytes(out)

def write_block(addr, data):
    for i, b in enumerate(data):
        if not ec.write_reg(addr + i, b):
            return False
        time.sleep(0.003)
    return True

def wait_idle(timeout=10.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        cci = read_block(0x0EA4, 4)
        if cci is None:
            time.sleep(0.25); continue
        v = int.from_bytes(cci, 'little')
        busy = (v & (1 << 31)) or (v & (1 << 30)) or (v & (1 << 28))
        if not busy:
            return True
        time.sleep(0.25)
    return False

def ack():
    if not write_block(0x0EA8, bytes([0x04, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00])):
        return False
    try:
        wr.ecmd_trigger(0x93)
    except Exception:
        return False
    time.sleep(0.3)
    return True

def send_cmd(ctl_bytes, timeout=8.0):
    if not wait_idle():
        print("[!] mailbox busy, skip")
        return None
    if not write_block(0x0EA8, ctl_bytes):
        print("[!] CTL write failed")
        return None
    try:
        wr.ecmd_trigger(0x93)
    except Exception as e:
        print(f"[!] trigger failed: {e}")
        return None
    t0 = time.time()
    while time.time() - t0 < timeout:
        cci = read_block(0x0EA4, 4)
        if cci is None:
            time.sleep(0.25); continue
        v = int.from_bytes(cci, 'little')
        if v & (1 << 31) or v & (1 << 30):
            ln = (v >> 8) & 0xFF
            resp = read_block(0x0EB0, ln) if ln else None   # MGI=Message In
            return dict(cci=v, len=ln, error=bool(v & (1<<30)),
                        cmd_complete=bool(v & (1<<31)), data=resp)
        time.sleep(0.25)
    return None

def pdo_decode(v):
    tp = (v >> 30) & 3
    if tp == 0:
        mv = ((v >> 10) & 0x3FF) * 50
        ma = (v & 0x3FF) * 10
        return f"Fixed {mv/1000:.2f}V @{ma/1000:.2f}A"
    elif tp == 1:
        return f"Battery raw=0x{v:08X}"
    elif tp == 2:
        mvmax = ((v >> 17) & 0x3FF) * 50
        mvmin = ((v >> 7) & 0x3FF) * 50
        ma = (v & 0x3FF) * 10
        return f"Variable {mvmin/1000:.2f}-{mvmax/1000:.2f}V @{ma/1000:.2f}A"
    else:
        sub = (v >> 28) & 3
        if sub == 0:
            mvmax = ((v >> 17) & 0x3FF) * 100
            mvmin = ((v >> 8) & 0xFF) * 100
            ma = (v & 0x7F) * 50
            return f"★APDO-PPS {mvmin/1000:.2f}-{mvmax/1000:.2f}V @{ma/1000:.2f}A★"
        return f"APDO(other) raw=0x{v:08X}"

def get_pdos(partner=True, src_pdos=True, offset=0, num=7):
    ctl = bytearray(8)
    ctl[0] = 0x10  # GET_PDOS
    conn = 2       # 活跃连接器
    ctl[2] = conn
    # 位域: bit23=PARTNER, bit24-31=OFFSET, bit32-39=NUM, bit34=SRC
    operand = 0
    if partner: operand |= (1 << 23)
    if src_pdos: operand |= (1 << 34)
    operand |= (offset & 0xFF) << 24
    operand |= (num & 0x7F) << 32
    # operand 从 CTL bit16 之后开始(byte2是conn的bit16..22)
    ctl[3] = (operand >> 24) & 0xFF   # bit24-31
    ctl[4] = (operand >> 32) & 0xFF   # bit32-39
    ctl[5] = (operand >> 40) & 0xFF   # bit40-47
    ctl[6] = 0
    ctl[7] = 0
    return send_cmd(bytes(ctl))

print("=" * 64)
print("PPS QUICK PROBE - F1 research (correct GET_PDOS encoding)")
print("=" * 64)

# ---- 探针1: 对端Source PDO (充电器能力) ----
print("\n[Probe 1] Partner SOURCE PDOs (charger output capability)")
r = get_pdos(partner=True, src_pdos=True)
if r and r.get('cmd_complete') and not r.get('error') and r.get('data'):
    d = r['data']
    print(f"  CCI=0x{r['cci']:08X} len={r['len']} data={d.hex(' ')}")
    # 布局: [0:4]?? + PDOs. 实际MGI布局 = 直接PDO列表或首dword是数量
    n = len(d) // 4
    for i in range(n):
        v = int.from_bytes(d[i*4:i*4+4], 'little')
        print(f"  PDO#{i}: 0x{v:08X} = {pdo_decode(v)}")
        if ((v >> 30) & 3) == 3 and ((v >> 28) & 3) == 0:
            print(f"    ★★★ 充电器声明 PPS 档! ★★★")
elif r and r.get('error'):
    print(f"  ERROR: 0x{r['cci']:08X} (NOT_SUPPORTED)")
else:
    print(f"  no data / fail: {r}")

time.sleep(0.5)
ack()

# ---- 探针2: 本机Source PDO (对照) ----
print("\n[Probe 2] Local SOURCE PDOs (sanity check)")
r = get_pdos(partner=False, src_pdos=True)
if r and r.get('cmd_complete') and not r.get('error') and r.get('data'):
    d = r['data']
    print(f"  data={d.hex(' ')}")
    n = len(d) // 4
    for i in range(n):
        v = int.from_bytes(d[i*4:i*4+4], 'little')
        print(f"  PDO#{i}: 0x{v:08X} = {pdo_decode(v)}")
elif r and r.get('error'):
    print(f"  ERROR: 0x{r['cci']:08X}")
else:
    print(f"  no data / fail: {r}")

time.sleep(0.5)
ack()

# ---- 探针3: 对端Sink PDO ----
print("\n[Probe 3] Partner SINK PDOs (not useful for us, skip if error)")
r = get_pdos(partner=True, src_pdos=False)
if r and r.get('cmd_complete') and not r.get('error') and r.get('data'):
    d = r['data']
    print(f"  data={d.hex(' ')}")
elif r and r.get('error'):
    print(f"  ERROR (expected): 0x{r['cci']:08X}")
else:
    print(f"  no data: {r}")

ack()

# ---- 探针4: 当前合同检查 ----
print("\n[Probe 4] Current contract (GET_CONNECTOR_STATUS)")
r = send_cmd(bytes([0x12, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00]))
if r and r.get('data'):
    d = r['data']
    print(f"  len={r['len']} data={d.hex(' ')}")
    if len(d) >= 10:
        rdo = int.from_bytes(d[6:10], 'little')
        print(f"  RDO=0x{rdo:08X}")
        obj_pos = (rdo >> 28) & 7
        print(f"  → 正在用 PDO#{obj_pos} (fixed or APDO?)")
else:
    print(f"  fail: {r}")

ack()
print("\n[probe complete]")
