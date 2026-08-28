# 机械革命无界14X 实测发现（2026-08-23）

## 机器识别
- MECHREVO WUJIE14XA (无界14X), AMI BIOS N.1.06MRO09
- ODM = **Uniwill**（EC 寄存器布局与 Linux 内核 `uniwill-laptop` 驱动完全匹配）
- Project ID: **0x1A**
- 存在 `ACPI\INOU0000` 虚拟设备 + root/wmi 的 `AcpiTest_MULong` WMI 类

## 已验证的 EC 通道
```
WMI类:   AcpiTest_MULong  (实例 ACPI\PNP0C14\1_0)
方法:    GetSetULong(Data=打包64位) -> Return(低8位有效, 0xFEFEFEFE=失败)
打包:    [0:16]地址 [16:32]数据 [32:48]操作(0x0100读/0x0000写)
权限:    必须管理员
```

## 本机实测数据快照
| 寄存器 | 值 | 解读 |
|---|---|---|
| 0x0494 BAT_ALERT | 0x00 | 无充电异常 |
| 0x07B9 CHARGE_CTRL | 0x00 | 充电阈值未设限(等效100%) |
| 0x07A6 OEM_4 bits5:4 | 10b | 充电策略=**stationary/涓流** |
| 0x07CC bit7 | 1 | USB-C 电源优先级=**performance** |
| 0x0434/35 | -1560mA | 放电中 |
| 0x0438/39 | 15552mV | 4S电池组 |
| 0x043E CPU_TEMP | 67-68°C | 正常 |

## 与"断充"现象的关联假设（待监控数据验证）
1. **充电策略=stationary**: 固件主动压低充电电流，用户感知为"充不进去"
2. **USB-C优先级=performance**: 插电瞬间机器可能限制从适配器取流给电池
3. **BAT_ALERT(0x494)**: 断充发生时此寄存器大概率非零——monitor 模式的核心观察点
4. 充电器侧过热保护仍是最初假设, EC 数据可交叉印证时间点

## 可写寄存器（经内核驱动验证, 谨慎使用）
| 地址 | 功能 | 值域 |
|---|---|---|
| 0x07B9 | 充电阈值% | 1-100 (100=不限), 写前置 AP_OEM bit0 |
| 0x07A6 bits5:4 | 充电策略 | 00=标准 01=均衡 10=涓流 |
| 0x07CC bit7 | USB-C优先级 | 1=性能 0=充电 |
| 0x0741 bit0 | 手动控制开关 | 1=启用 |

## 文件清单（更新）
- `uniwill_ec.py` ✅ 实测通过 — status / monitor / threshold / profile / priority
- `pd_watchdog.py` ✅ 实测通过 — Windows 电源事件层监控
- `pd_battery_query.py` ⚠️ 本机无电池设备接口(CmBatt裁剪), 留作其他机型用
- `ec_probe_admin.ps1` — PowerShell 版只读探测
- `pd_mitm_tool.py` — 外部硬件 MITM 方案的上位机(模拟模式可用)

## 下一步实验建议
1. `python uniwill_ec.py monitor` 挂后台 → 复现断充 → 查 CSV 里 BAT_ALERT 变化时刻
2. 若 alert 触发时 CPU/GPU 温度不高 → 充电器过热实锤；反之查机身热源
3. 尝试 `profile standard` 切回标准充电策略，对比充电电流变化
4. `priority charging` 切换 USB-C 优先级看是否改善"插着电还掉电"
5. 所有写操作前后都应 `status` 记录状态，出问题可回写原值

---

# 补充实验：40W 功率预算（2026-08-23 下午）

## 三档充电策略实测（电池半满以上状态）
| 策略 | 充电功率avg/max | 电流avg/max | 备注 |
|---|---|---|---|
| stationary(涓流) | 14.9W / 17.2W | 966 / 1122 mA | 原始档 |
| standard(标准) | 14.6W / 18.5W | 948 / 1190 mA | 几乎无差异 |
| balanced(均衡) | 14.3W / 19.4W | 926 / 1258 mA | 几乎无差异 |

结论: **高电量下三档都被 EC 自然限流在 ~20W 以内**, 策略差异只在低电量段显现。
=> 90W 头的压力大头不在充电支路, 在 CPU 负载。

## PL1/PL2/PL4 寄存器 (0x0783/84/85)
本机读数全为 0x00 = "跟随 BIOS 默认功耗表"。无官方单位定义,
直接写有风险 => 放弃此路径, 改用 Windows 电源管理。

## Windows 电源管理路线 (pd40_guard.py, 已实测✓)
- `PROCTHROTTLEMAX`(最大处理器状态) AC 设置读写验证通过:
  apply 75% -> 查询确认 75% -> restore 回 100%
- AMD 平台无 PERFBOOSTMODE(boost 显示 None), 频率上限是唯一杠杆
- 实测副作用(良性): 限 CPU 后充电电流反而上升(CPU 让出适配器余量)

## 40W 方案最终形态
```
预算: 90W适配器 × 安全系数 ≈ 70W 可用
  ├─ CPU 封顶(pd40_guard.py apply/run): ~35-45W
  ├─ 充电支路(EC自然限流+stationary):   ~15-20W
  └─ 平台其余(屏幕/内存/外设):          ~8-12W
```
日常用法:
  python pd40_guard.py apply --throttle 75    # 静态限频(开机跑一次)
  python pd40_guard.py run                    # 闭环守护(插电放电自动收紧)
  python pd40_guard.py restore                # 一键还原
