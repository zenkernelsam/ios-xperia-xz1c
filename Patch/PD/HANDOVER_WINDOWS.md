# PD HACK 项目 — Windows 侧接手文档 (HANDOVER_WINDOWS)

> 2026-08-25 晚，由 Linux 实测结论整理。Windows 侧按本文件即可复现「45W 充电功率控制」。

## 0. 一句话结论

唯一可用的软件杠杆 = **充电电压寄存器 0x0522(desired) / 0x0836(queued) 压到电池包电压以下**，
让充电 IC 进入「充电完成」态、充电电流归零（干净停充）；恢复电压即重新充电。
这是「不碰 CPU、只改充电头取电」的唯一可行路径。

## 1. 关键寄存器（ec_reverse 符号表，已在本机验证）

| 地址 | 语义 | 方向 |
|---|---|---|
| 0x0522-0x0523 | charge_voltage_limit（desired 充电电压，LE，mV）| 写 |
| 0x0836-0x0837 | queued_charge_voltage（queued 充电电压，LE，mV）| 写 |
| 0x0832 | charger_command_retry_flags：bit1=电压 pending（触发下发）| 读写 |
| 0x0438-0x0439 | 电池包电压（LE，mV）| 读 |
| 0x050A-0x050B | signed_battery_current（LE，mA，+充电/-放电）| 读 |
| 0x04AB | RSOC（电池电量 %）| 读 |

**停充杠杆操作序列**（先读包电压 Vpack）：
```
target = Vpack - 1000mV            # 一定低于包电压
写 0x0522-23 = target（LE）         # desired
写 0x0836-37 = target（LE）         # queued
写 0x0832 |= 0x02                  # 置电压 pending，触发 SMBus 下发
# 固件老化降额任务 ~1s 会重算 0x0522，所以必须【持续 hold】：
#   每隔 ~200-500ms 检查 desired/queued 是否被改回 16600，是就再写 target
# 恢复 = 写 0x0522-23 = 16600、0x0836-37 = 16600、0x0832 |= 0x02
```

## 2. Windows 三条 EC 访问路径对比

| 路径 | 接口 | 地址范围 | 能否写 0x0836 |
|---|---|---|---|
| WMI/ACPI | `AcpiTest_MULong.GetSetULong`（uniwill_ec.py）| 0x0000-0x07FF | ❌ 写不到 |
| **ACPIDriver** | `\\.\ACPIDriver`，IOCTL_EC_READ=2621482120 / WRITE=2621482124，入参 `struct.pack("<II", addr, val)` | **大概率全 16 位（待验证）** | ✅ 首选 |
| WinRing0 / inpout | I/O 端口读写 0x681-683（I2EC），等价 Linux `/dev/port` | 全 16 位 | ✅ 兜底 |

- **第一步必做**：probe ACPIDriver 能否读写 0x0800+（见 `charge_power_guard_win.py --probe`）。
- 若 ACPIDriver 不支持 0x0800+，则用 WinRing0/inpout 的 I/O 端口访问，把 Linux 的
  `src/ec_reverse/tools/i2ec_rw.py` 原样移植（I2EC 端口 0x681=地址高, 0x682=地址低, 0x683=数据）。

## 3. 守护算法（从 Linux charge_power_guard.py 移植）

充电头输出 = 系统功耗 + 电池充电功率。
- 充电功率 = 电池电流(0x050A-0B) × 电压(0x0438-39) / 1e6（精确）
- 系统功耗 = idle_watts + scale_watts × CPU%（线性估算，用 Type-C 功率计校准）
- 估算总功率 > limit(默认45W) → 压电压停充；< limit-hysteresis → 恢复充电
- 退出时务必恢复 0x0522/0x0836 到正常值（16600mV）

## 4. 已知陷阱（务必避免）

1. **只写 0x0522 会被固件 ~1s 覆盖**：必须同时写 0x0522 和 0x0836，并持续 hold。
2. **0x0834（充电电流）不可用**：写它要么被固件覆盖/振荡（恒流段），要么锁死停充（恒压段）。
3. **0x07B9（充电上限）不可用**：单独写无效，需 0x07C3 触发序列 + 固件 bug。
4. **`ctypes.wintypes.DWORD()` 未导入 bug**：旧脚本 `power_mode_ctl.py` 只 `import ctypes`
   就用了 `ctypes.wintypes.DWORD()`，Windows 下会 AttributeError。用 `ctypes.c_uint32()` 替代。
5. UCSI SET_POWER_LEVEL / GET_PDOS 全部 NOT_SUPPORTED，别重复试。

## 5. 参考文件

- `charge_power_guard.py` — Linux 守护（已实测可用，算法模板）
- `lever_load_test.py` — Linux 受控实验脚本
- `charge_power_guard_win.py` — Windows probe/杠杆/守护（待 Windows 实测）
- `FINDINGS_LINUX.md` 第九节 — 全部实测结论
- `src/ec_reverse/tools/i2ec_rw.py` — I2EC 读写（Linux /dev/port，Windows 用 WinRing0 端口移植）
- `uniwill_ec.py` — WMI 路径（只读监控 + 0x07xx 写）
- `power_mode_ctl.py` — ACPIDriver 路径（有 wintypes bug，参考 IOCTL 值即可）
