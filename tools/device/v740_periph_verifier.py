#!/usr/bin/env python3
"""Offline serial log verifier for v740 peripheral kernel & UX Turbo Pack.

Zero external dependencies (Python 3.12 stdlib only).
Supports --mode v740-periph, --mode ux-turbo, --mode both, --mode v741, --mode v741-both,
--mode v742-tsens, --mode v742-all, --mode v743-cpufreq, --mode v743-all,
--mode v744-pwrtele, --mode v744-all (or --v744 shorthand),
--mode v745-pmicrtc, --mode v745-all (or --v745 shorthand),
--mode v746-vreg, --mode v746-all (or --v746 shorthand),
--mode v747-pmicgpio, --mode v747-all (or --v747 shorthand),
--mode v748-vadc, or --mode v748-all (or --v748 shorthand).
Outputs a machine-readable JSON report with PASS/FAIL verdict, measured
sub-metrics, 1-based verbatim evidence line numbers, and regression alerts.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path
from typing import Any

SCHEMA_VERSION = 1
LILAC_SMB2_HARD_ERROR_MASK = 0x73
# PMI8998 SMB2 BATTERY_CHARGER_STATUS_2_REG (0x1007):
#   BIT7 (0x80) = ICL_LIM (benign USB input-current limit),
#   BIT6 (0x40) = SFT_EXPIRE (hardware charge safety timer expiry after idle USB Fastboot),
#   BIT5 (0x20) = BAT_OV, BIT4 (0x10) = TERM_MISSING, BIT1 (0x02) = TOO_HOT, BIT0 (0x01) = TOO_COLD.
LILAC_SMB2_SFT_EXPIRE_BIT = 0x40
LILAC_SMB2_USB_SFT_EXPIRE_ST2 = 0xC0  # ICL_LIM (0x80) | SFT_EXPIRE (0x40)
LILAC_SMB2_FATAL_ERROR_MASK = LILAC_SMB2_HARD_ERROR_MASK & ~LILAC_SMB2_SFT_EXPIRE_BIT  # 0x33
DEFAULT_MAX_LINE_BYTES = 180
QUIET_STUB_MAX_LINE_BYTES = 120
V741_BL_MIN_DUTY = 16
V741_BL_MAX_CEILING = 2048
V742_TSENS_MIN_TEMP_C = -20.0
V742_TSENS_MAX_TEMP_C = 135.0
V742_TSENS0_ZONES = 12
V742_TSENS1_ZONES = 8
V742_TSENS_TOTAL_ZONES = 20
V743_CPUFREQ_MIN_MHZ = 150
V743_CPUFREQ_MAX_MHZ = 2800
V743_CPUFREQ_TOTAL_CLUSTERS = 2
V744_PWRTELE_VBAT_MIN_MV = 2500
V744_PWRTELE_VBAT_MAX_MV = 4600
V744_PWRTELE_IBAT_MIN_MA = -10000
V744_PWRTELE_IBAT_MAX_MA = 10000
V744_PWRTELE_MAX_MASK = 7
V744_PWRTELE_TOTAL_DOMAINS = 3
V745_PMICRTC_MAX_MASK = 3
V745_PMICRTC_TOTAL_DOMAINS = 2
V745_PMICRTC_MAX_DRIFT_S = 120
V745_PMICRTC_DEAD_U32 = 0xFFFFFFFF
V746_VREG_MAX_MASK = 7
V746_VREG_TOTAL_DOMAINS = 3
V746_VREG_IBB_MIN_MV = 1400
V746_VREG_IBB_MAX_MV = 7700
V746_VREG_LAB_MIN_MV = 4600
V746_VREG_LAB_MAX_MV = 6100
V747_PMICGPIO_MAX_MASK = 3
V747_PMICGPIO_TOTAL_DOMAINS = 2
V748_VADC_MAX_MASK = 3
V748_VADC_TOTAL_DOMAINS = 2
V749_TEMPALARM_MAX_MASK = 7
V749_TEMPALARM_TOTAL_DOMAINS = 3
V750_COINCELL_RSET_OHMS = (2100, 1700, 1200, 800)
V750_COINCELL_VSET_MVS = (2500, 3200, 3100, 3000)
DEFAULT_QUIET_TARGETS = (
    "fairplayd.H2",
    "bluetoothd",
    "assetsd",
    "KonaSynthesizer",
    "MacinTalkAUSP",
    "SiriTTSSynthesizerAU",
)

# ---------------------------------------------------------------------------
# Compiled regex contracts (derived verbatim from v740 & UX Turbo patches)
# ---------------------------------------------------------------------------

RE_LOOP_LIVE = re.compile(r"^SWEET LOOP LIVE proto=1 token=([0-9a-f]{16})\b")
RE_LOOP_ACK = re.compile(r"^SWEET LOOP ACK FASTBOOT token=([0-9a-f]{16})\b")

# 0001: Peripheral IOKit services
RE_PERIPH_V740 = re.compile(
    r"SWEET PERIPH V740: dt_hap=(\d+) hap=(\d+) rgb=(\d+) hall=(\d+)"
    r"(?:\s+tsens=(\d+))?(?:\s+cpufreq=(\d+))?(?:\s+pwr=(\d+))?(?:\s+rtc=(\d+))?(?:\s+vreg=(\d+))?(?:\s+pmicgpio=(\d+))?(?:\s+vadc=(\d+))?(?:\s+tempalarm=(\d+))?(?:\s+coincell=(\d+))?(?:\s+revid=(\d+))?(?:\s+bcl=(\d+))?(?:\s+typec=(\d+))?(?:\s+flash=(\d+))?(?:\s+batif=(\d+))?(?:\s+dcin=(\d+))?(?:\s+chgr=(\d+))?(?:\s+rradc=(\d+))?(?:\s+pon=(\d+))?(?:\s+pdphy=(\d+))?(?:\s+wled=(\d+))?(?:\s+lpg=(\d+))?(?:\s+qnovo=(\d+))?(?:\s+misc=(\d+))?(?:\s+pmipon=(\d+))?(?:\s+smbmisc=(\d+))?(?:\s+otg=(\d+))?(?:\s+pm8005gpio=(\d+))?\b"
)
RE_PERIPH_V740B = re.compile(
    r"SWEET PERIPH V740B:(?:\s+pm8005gpio=(\d+))?(?:\s+adctm=(\d+))?(?:\s+lpglut=(\d+))?(?:\s+fgmemif=(\d+))?(?:\s+fgbattsoc=(\d+))?(?:\s+fgbattinfo=(\d+))?(?:\s+pm8005s1=(\d+))?(?:\s+pm8005ta=(\d+))?(?:\s+pmi8998ta=(\d+))?(?:\s+pm8998ta=(\d+))?(?:\s+pm8998s10=(\d+))?(?:\s+pm8998s13=(\d+))?(?:\s+pmi8998ibb=(\d+))?(?:\s+pmi8998lab=(\d+))?(?:\s+pmi8998triled=(\d+))?(?:\s+pmi8998hap=(\d+))?(?:\s+pm8998gpio2=(\d+))?(?:\s+pm8998gpio7=(\d+))?(?:\s+pm8998gpio8=(\d+))?\b"
)
RE_PERIPH_V740C = re.compile(
    r"SWEET PERIPH V740C:(?:\s+pm8998gpio9=(\d+))?\b"
)
RE_HAP_SVC = re.compile(
    r"SWEET HAP SVC: ms=(\d+) vm=0x([0-9a-fA-F]+) rc=(-?\d+) total=(\d+) rl=(\d+)\b"
)
RE_RGB_SVC = re.compile(
    r"SWEET RGB SVC: rgb=(\d+),(\d+),(\d+) rc=(-?\d+) upd=(\d+)\b"
)
RE_DT_HAPTICS_MISS = re.compile(
    r"IOK .*: path IODeviceTree:/product/haptics -> none\b"
)

# 0002: AppleARMBacklight FadePeriod + Tier-A zero-duty off/wake + sinks=3/7
RE_BL_REGISTERED = re.compile(
    r"SWEET BACKLIGHT: AppleARMBacklight registered service=([^\s]+) "
    r"range=(\d+)\.\.(\d+) value=(\d+) ceiling=(\d+) min=(\d+) epoch=(\d+)\b"
)
RE_BL_PREPARE_REFUSED = re.compile(
    r"SWEET BACKLIGHT: prepare refused state=(\d+) fault=(\d+) en=(\d+) "
    r"sinks=(\d+) mod=(\d+) duty0=(\d+) duty1=(\d+)\b"
)
RE_BL_SELFTEST_FAILED = re.compile(
    r"SWEET BACKLIGHT: selftest failed, write path locked\b"
)
RE_BL_SELFTEST_STEP = re.compile(
    r"SWEET BACKLIGHT: selftest (dim|restore) target=(\d+) res=(-?\d+) "
    r"duty0=(\d+) duty1=(\d+) fault=(\d+) enabled=(\d+) sinks=(\d+) "
    r"modulators=(\d+) poison=(\d+)\b"
)
RE_BL_SET_PROPS = re.compile(
    r"SWEET BACKLIGHT: setProperties brightness=(\d+) mapped_duty=(\d+) "
    r"level=(\d+) has_level=(\d+) fade=(\d+) rc=0x([0-9a-fA-F]+) "
    r"duty0=(\d+) duty1=(\d+) fault=(\d+) poison=(\d+)\b"
)
RE_WLED_SAMPLE = re.compile(
    r"SWEET WLED SAMPLE token=([0-9a-f]{16}) id=(\d+) state=(\d+) fault=(\d+) "
    r"enabled=(\d+) sinks=(\d+) modulators=(\d+) duty0=(\d+) duty1=(\d+) "
    r"read_only=1(?:\s+wire_crc=([0-9a-f]{8}))?\b"
)

# 0003: SweetBattery INHIBIT_CHARGE full=1 + 4x read-only SMB2 regs
RE_BATTERY_MAIN = re.compile(
    r"SWEET BATTERY: ([^,]+), (\d+)% (\d+)mV (-?\d+)mA "
    r"current-valid=(\d+) temperature=(-?\d+) temp-valid=(\d+) "
    r"external=(\d+) charging=(\d+) full=(\d+) "
    r"usb=0x([0-9a-fA-F]+) st1=0x([0-9a-fA-F]+) st2=0x([0-9a-fA-F]+) "
    r"rev=(\d+) ibat_raw=0x([0-9a-fA-F]+)\b"
)
RE_BATTERY_SMB2 = re.compile(
    r"SWEET BATTERY SMB2: st3=0x([0-9a-fA-F]{2}) st4=0x([0-9a-fA-F]{2}) "
    r"st7=0x([0-9a-fA-F]{2}) cfg2=0x([0-9a-fA-F]{2})\b"
)

# 0004: sweet_touch_rmi4 fast-boot sweep skip + GPIO125 idle-skip
RE_RMI4_STARTING = re.compile(r"SWEET RMI4: starting in (\d+) s\b")
RE_RMI4_FASTBOOT_SKIP = re.compile(
    r"SWEET RMI4: fast-boot sweep skipped \(sweetrmi4dbg=0\)"
)
RE_RMI4_DEBUG_SWEEP = re.compile(
    r"SWEET RMI4: (?:P0 |LE |PG0 |CAND |PDT 0x[0-9a-fA-F]+:)"
)
RE_RMI4_V740_TELEM = re.compile(
    r"SWEET RMI4: v740 poll_ms=(\d+) idle_skip=(\d+) hb_skip=(\d+)\b"
)
RE_RMI4_FUNC_READY = re.compile(
    r"SWEET RMI4: F(11|12) page=(\d+) max=(\d+)x(\d+) obj=(\d+) bytes=(\d+)\b"
)
RE_RMI4_FATAL = re.compile(
    r"SWEET RMI4: (?:no F\$12/F\$11, stop|MMIO mapping failed|disabled \(sweetrmi4=0\))"
)


# v741 F1: Display Sleep/Wake WLED+FB coordinated sync & 100ms sleep VSync
RE_FB_DISPLAY_POWER = re.compile(r"SWEET FB: display (off|on)\b")
RE_FB_BL_SYNC = re.compile(
    r"SWEET FB BL SYNC: off=(\d+) rc=(-?\d+) duty=(\d+) "
    r"sleeps=(\d+) wakes=(\d+) faults=(\d+)\b"
)
RE_CMDLINE_BLSYNC_OFF = re.compile(r"(?:^|\s)sweetblsync=0(?:\s|$)")

# v741 F2: LilacHallSensorService 250ms read-only GPIO124 live polling & fail-closed
RE_HALL_V741_EVENT = re.compile(
    r"SWEET HALL V741: lid=(\d+) trans=(\d+) poll_ok=(\d+) "
    r"cfg=0x([0-9a-fA-F]{8}) io=0x([0-9a-fA-F]{8})\b"
)
RE_HALL_V741_STOPPED = re.compile(
    r"SWEET HALL V741: stopped bad_cfg=0x([0-9a-fA-F]{8})\b"
)

# v742 F1: LilacThermalService MSM8998 TSENS v2.3.x strictly read-only telemetry
RE_TSENS_V742_OK = re.compile(
    r"SWEET TSENS V742: ok=1 v=(\d+)/(\d+) "
    r"cpu=(-?\d+\.\d+) gpu=(-?\d+\.\d+) max=(-?\d+\.\d+) "
    r"hw=(\d+)\.(\d+)/(\d+)\.(\d+) "
    r"poll=(\d+) inv=(\d+) oob=(\d+)\b"
)
RE_TSENS_V742_BYPASSED = re.compile(
    r"SWEET TSENS V742: bypassed=1 arg=sweettsens=0\b"
)
RE_TSENS_V742_STOPPED = re.compile(
    r"SWEET TSENS V742: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+) "
    r"s0=([0-9a-fA-F]{8}) s1=([0-9a-fA-F]{8})\b"
)
RE_TSENS_V742_ERR = re.compile(
    r"SWEET TSENS V742: ok=0 err=([^\s]+)\b"
)
RE_CMDLINE_TSENS_OFF = re.compile(r"(?:^|\s)sweettsens=0(?:\s|$)")

# v743 F1: LilacCpuFreqService MSM8998 Kryo 280 dual-cluster PLL read-only telemetry
RE_CPUFREQ_V743_OK = re.compile(
    r"SWEET CPUFREQ V743: ok=1 v=(\d+)/(\d+) "
    r"pwr=(na|(\d+)MHz\(L=(\d+),d=(\d+)\)) "
    r"perf=(na|(\d+)MHz\(L=(\d+),d=(\d+)\)) "
    r"lock=(\d+) poll=(\d+) inv=(\d+) oob=(\d+)\b"
)
RE_CPUFREQ_V743_BYPASSED = re.compile(
    r"SWEET CPUFREQ V743: bypassed=1 arg=sweetcpufreq=0\b"
)
RE_CPUFREQ_V743_STOPPED = re.compile(
    r"SWEET CPUFREQ V743: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+) "
    r"pwr_m=0x([0-9a-fA-F]{8}) perf_m=0x([0-9a-fA-F]{8})\b"
)
RE_CPUFREQ_V743_ERR = re.compile(
    r"SWEET CPUFREQ V743: ok=0 err=([^\s]+)\b"
)
RE_CMDLINE_CPUFREQ_OFF = re.compile(r"(?:^|\s)sweetcpufreq=0(?:\s|$)")

# v744 F1: LilacPowerTelemetryService PM8998 PON + PMI8998 SMB2/FG3 read-only SPMI Observer
RE_PWRTELE_V744_OK = re.compile(
    r"SWEET PWRTELE V744: ok=1 m=(\d+) "
    r"pon=(na|0x([0-9a-fA-F]{2})/0x([0-9a-fA-F]{2})/0x([0-9a-fA-F]{2})) "
    r"smb=(na|([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) u=([0-9a-fA-F]{2})) "
    r"fg=(na|(\d+)%/(\d+)mV/(na|(-?\d+)mA)) "
    r"p=(\d+)\b"
)
RE_PWRTELE_V744_BYPASSED = re.compile(
    r"SWEET PWRTELE V744: bypassed=1 arg=sweetpwrtele=0\b"
)
RE_PWRTELE_V744_STOPPED = re.compile(
    r"SWEET PWRTELE V744: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)\b"
)
RE_PWRTELE_V744_ERR = re.compile(
    r"SWEET PWRTELE V744: ok=0 err=([^\s]+)\b"
)
RE_CMDLINE_PWRTELE_OFF = re.compile(r"(?:^|\s)sweetpwrtele=0(?:\s|$)")

# v745 F1: LilacPmicRtcService PM8998 RTC Counter + Alarm + Uptime Drift read-only SPMI Observer
RE_PMICRTC_V745_OK = re.compile(
    r"SWEET PMICRTC V745: ok=1 m=(\d+) "
    r"rtc=(na|(\d+) en=([01]) drift=([+-]?\d+) stale=([01])) "
    r"alm=(na|([01])/([01])/(\d+)) "
    r"p=(\d+)\b"
)
RE_PMICRTC_V745_BYPASSED = re.compile(
    r"SWEET PMICRTC V745: bypassed=1 arg=sweetpmicrtc=0\b"
)
RE_PMICRTC_V745_STOPPED = re.compile(
    r"SWEET PMICRTC V745: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)\b"
)
RE_PMICRTC_V745_ERR = re.compile(
    r"SWEET PMICRTC V745: ok=0 err=([^\s]+)\b"
)
RE_CMDLINE_PMICRTC_OFF = re.compile(r"(?:^|\s)sweetpmicrtc=0(?:\s|$)")

# v746 F1: LilacPmicRegulatorService PMI8998 IBB/LAB + PM8998 S10/S13 + PM8005 S1 read-only SPMI Observer
RE_VREG_V746_OK = re.compile(
    r"SWEET VREG V746: ok=1 m=(\d+) "
    r"ibb=(na|([01])/([01])/(\d+)) "
    r"lab=(na|([01])/([01])/(\d+)) "
    r"s10=(na|([01])/([01])) "
    r"s13=(na|([01])/([01])) "
    r"s1=(na|([01])/([01])) "
    r"p=(\d+)(?:\s+d=(\d+)/(\d+)/(\d+))?\b"
)
RE_VREG_V746_BYPASSED = re.compile(
    r"SWEET VREG V746: bypassed=1 arg=sweetvreg=0\b"
)
RE_VREG_V746_STOPPED = re.compile(
    r"SWEET VREG V746: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+)/(\d+)/(\d+))?\b"
)
RE_VREG_V746_ERR = re.compile(
    r"SWEET VREG V746: ok=0 err=([^\s]+)(?:\s+d=(\d+)/(\d+)/(\d+))?\b"
)
RE_CMDLINE_VREG_OFF = re.compile(r"(?:^|\s)sweetvreg=0(?:\s|$)")

# v747 F1: LilacPmicGpioService PM8998 + PMI8998 GPIO read-only SPMI Observer
RE_PMICGPIO_V747_OK = re.compile(
    r"SWEET PMICGPIO V747: ok=1 m=(\d+) "
    r"g5=(na|([01])/([0-7])/([01])) "
    r"g6=(na|([01])/([0-7])/([01])) "
    r"g20=(na|([01])/([0-7])/([01])) "
    r"g21=(na|([01])/([0-7])/([01])) "
    r"i1=(na|([01])/([0-7])/([01])) "
    r"i5=(na|([01])/([0-7])/([01])) "
    r"p=(\d+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_PMICGPIO_V747_BYPASSED = re.compile(
    r"SWEET PMICGPIO V747: bypassed=1 arg=sweetpmicgpio=0\b"
)
RE_PMICGPIO_V747_STOPPED = re.compile(
    r"SWEET PMICGPIO V747: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_PMICGPIO_V747_ERR = re.compile(
    r"SWEET PMICGPIO V747: ok=0 err=([^\s]+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_CMDLINE_PMICGPIO_OFF = re.compile(r"(?:^|\s)sweetpmicgpio=0(?:\s|$)")

# v748 F1: LilacPmicAdcService PM8998 VADC-HC/ADC-TM + PMI8998 RRADC read-only SPMI Observer
RE_VADC_V748_OK = re.compile(
    r"SWEET VADC V748: ok=1 m=(\d+) "
    r"v31=(na|([01])/([0-9a-fA-F]{2})/([0-9a-fA-F]{4})) "
    r"tm34=(na|([01])/([0-9a-fA-F]{2})/([0-9a-fA-F]{4})) "
    r"rr245=(na|([01])/([0-9a-fA-F]{2})/([0-9a-fA-F]{4})) "
    r"p=(\d+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_VADC_V748_BYPASSED = re.compile(
    r"SWEET VADC V748: bypassed=1 arg=sweetvadc=0\b"
)
RE_VADC_V748_STOPPED = re.compile(
    r"SWEET VADC V748: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_VADC_V748_ERR = re.compile(
    r"SWEET VADC V748: ok=0 err=([^\s]+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_CMDLINE_VADC_OFF = re.compile(r"(?:^|\s)sweetvadc=0(?:\s|$)")

# v749 F1: LilacPmicTempAlarmService PM8998 + PMI8998 + PM8005 Temp-Alarm read-only SPMI Observer
RE_TEMPALARM_V749_OK = re.compile(
    r"SWEET TEMPALARM V749: ok=1 m=(\d+) "
    r"pm=(na|([01])/([0-3])/([01])/(\d+)) "
    r"pmi=(na|([01])/([0-3])/([01])/(\d+)) "
    r"pm8005=(na|([01])/([0-3])/([01])/(\d+)) "
    r"p=(\d+)(?:\s+d=(\d+)/(\d+)/(\d+))?\b"
)
RE_TEMPALARM_V749_BYPASSED = re.compile(
    r"SWEET TEMPALARM V749: bypassed=1 arg=sweettempalarm=0\b"
)
RE_TEMPALARM_V749_STOPPED = re.compile(
    r"SWEET TEMPALARM V749: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+)/(\d+)/(\d+))?\b"
)
RE_TEMPALARM_V749_ERR = re.compile(
    r"SWEET TEMPALARM V749: ok=0 err=([^\s]+)(?:\s+d=(\d+)/(\d+)/(\d+))?\b"
)
RE_CMDLINE_TEMPALARM_OFF = re.compile(r"(?:^|\s)sweettempalarm=0(?:\s|$)")

# v750 F1: LilacPmicCoincellService PM8998 Coincell Charger read-only SPMI Observer
RE_COINCELL_V750_OK = re.compile(
    r"SWEET COINCELL V750: ok=1 en=([01]) rset=(\d+) vset=(\d+) ptype=0x([0-9a-fA-F]+) psub=0x([0-9a-fA-F]+) p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_COINCELL_V750_BYPASSED = re.compile(
    r"SWEET COINCELL V750: bypassed=1 arg=sweetcoincell=0\b"
)
RE_COINCELL_V750_STOPPED = re.compile(
    r"SWEET COINCELL V750: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_COINCELL_V750_ERR = re.compile(
    r"SWEET COINCELL V750: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_COINCELL_OFF = re.compile(r"(?:^|\s)sweetcoincell=0(?:\s|$)")

# v751 F1: LilacPmicRevidService PM8998 + PMI8998 + PM8005 REVID read-only SPMI Observer
RE_REVID_V751_OK = re.compile(
    r"SWEET REVID V751: ok=1 m=(\d+) pm=([^\s]+) pmi=([^\s]+) pm8005=([^\s]+) "
    r"p=(\d+)(?:\s+d=(\d+)/(\d+)/(\d+))?\b"
)
RE_REVID_V751_FIELD = re.compile(
    r"^(\d+)\.(\d+)/(\d+)\.(\d+)/([0-9a-fA-F]{2}):([0-9a-fA-F]{2})$"
)
RE_REVID_V751_BYPASSED = re.compile(
    r"SWEET REVID V751: bypassed=1 arg=sweetrevid=0\b"
)
RE_REVID_V751_STOPPED = re.compile(
    r"SWEET REVID V751: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+)/(\d+)/(\d+))?\b"
)
RE_REVID_V751_ERR = re.compile(
    r"SWEET REVID V751: ok=0 err=([^\s]+)(?:\s+d=(\d+)/(\d+)/(\d+))?\b"
)
RE_CMDLINE_REVID_OFF = re.compile(r"(?:^|\s)sweetrevid=0(?:\s|$)")

# v752 F1: LilacPmicBclService PMI8998 BCL + LMH read-only SPMI Observer
RE_BCL_V752_OK = re.compile(
    r"SWEET BCL V752: ok=1 en=(\d+) ptype=([0-9a-fA-F]{2}) psub=([0-9a-fA-F]{2}) "
    r"sts=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) cfg=([0-9a-fA-F]{2}) "
    r"vbat=([^\s]+) ibat=(-?\d+)ma vmin=([^\s]+) imax=(-?\d+)ma "
    r"lmh=([^\s]+) p=(\d+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_BCL_V752_MV = re.compile(r"^(\d+)mv$")
RE_BCL_V752_LMH = re.compile(r"^([0-9a-fA-F]{2}):([0-9a-fA-F]{2})/([0-9a-fA-F]{2})$")
RE_BCL_V752_BYPASSED = re.compile(
    r"SWEET BCL V752: bypassed=1 arg=sweetbcl=0\b"
)
RE_BCL_V752_STOPPED = re.compile(
    r"SWEET BCL V752: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_BCL_V752_ERR = re.compile(
    r"SWEET BCL V752: ok=0 err=([^\s]+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_CMDLINE_BCL_OFF = re.compile(r"(?:^|\s)sweetbcl=0(?:\s|$)")

# v753 F1: LilacPmicTypecService PMI8998 SMB2 USBIN / Type-C read-only SPMI Observer
RE_TYPEC_V753_OK = re.compile(
    r"SWEET TYPEC V753: ok=1 ptype=([0-9a-fA-F]{2}) psub=([0-9a-fA-F]{2}) "
    r"rt=([0-9a-fA-F]{2}) cc=([^\s]+) mode=([^\s]+) apsd=([^\s]+) "
    r"usbin=([^\s/]+)/([^\s]+) st4=([0-9a-fA-F]{2}) iclo=([0-9a-fA-F]{2}) "
    r"p=(\d+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_TYPEC_V753_MA = re.compile(r"^(\d+)ma$")
TYPEC_V753_CC_VALID = frozenset({"open", "cc1", "cc2"})
TYPEC_V753_MODE_VALID = frozenset({"none", "audio", "attach", "dfp_src", "dfp_dbg", "dfp_aud", "ufp_3a", "ufp_1p5a", "ufp_std", "ufp_snk"})
TYPEC_V753_APSD_VALID = frozenset({"none", "hvdcp3", "hvdcp2", "dcp", "cdp", "sdp", "ocp", "float", "unk"})
TYPEC_V753_USBIN_VALID = frozenset({"ov", "col", "uv", "in_sus", "in", "off"})
RE_TYPEC_V753_BYPASSED = re.compile(
    r"SWEET TYPEC V753: bypassed=1 arg=sweettypec=0\b"
)
RE_TYPEC_V753_STOPPED = re.compile(
    r"SWEET TYPEC V753: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_TYPEC_V753_ERR = re.compile(
    r"SWEET TYPEC V753: ok=0 err=([^\s]+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_CMDLINE_TYPEC_OFF = re.compile(r"(?:^|\s)sweettypec=0(?:\s|$)")

# v754 F1: LilacPmicFlashService PMI8998 Camera Flash LED read-only SPMI Observer
RE_FLASH_V754_OK = re.compile(
    r"SWEET FLASH V754: ok=1 ptype=([0-9a-fA-F]{2}) psub=([0-9a-fA-F]{2}) "
    r"st=([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rt=([0-9a-fA-F]{2}) mod=(\d+) ch=([^\s]+) flt=([^\s]+) state=([^\s]+) "
    r"ires=([0-9a-fA-F]{2}) strb=([0-9a-fA-F]+)/([0-9a-fA-F]+)/([0-9a-fA-F]+) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
FLASH_V754_CH_VALID = frozenset({"off", "ch0", "ch1", "ch01", "ch2", "ch02", "ch12", "ch012"})
FLASH_V754_FLT_VALID = frozenset({"ok", "rt_flt", "st2_flt", "st3_derate"})
FLASH_V754_STATE_VALID = frozenset({"idle", "armed", "active", "ch_only", "fault"})
RE_FLASH_V754_BYPASSED = re.compile(
    r"SWEET FLASH V754: bypassed=1 arg=sweetflash=0\b"
)
RE_FLASH_V754_STOPPED = re.compile(
    r"SWEET FLASH V754: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_FLASH_V754_ERR = re.compile(
    r"SWEET FLASH V754: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_FLASH_OFF = re.compile(r"(?:^|\s)sweetflash=0(?:\s|$)")

# v755 F1: LilacPmicBatifService PMI8998 SMB2 Battery-IF read-only SPMI Observer
RE_BATIF_V755_OK = re.compile(
    r"SWEET BATIF V755: ok=1 ptype=([0-9a-fA-F]{2}) psub=([0-9a-fA-F]{2}) "
    r"rt=([0-9a-fA-F]{2}) pres=([^\s]+) alrt=([^\s]+) state=([^\s]+) "
    r"ship=(\d+) ocp=(\d+)/([0-9a-fA-F]+) lb=(\d+)/([0-9a-fA-F]+) "
    r"fet=(\d+) msrc=([^\s]+) malg=([0-9a-fA-F]+) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
BATIF_V755_PRES_VALID = frozenset({"present", "therm_miss", "term_miss", "both_miss"})
BATIF_V755_ALRT_VALID = frozenset({"ok", "ov", "ocp", "temp", "low", "missing"})
BATIF_V755_STATE_VALID = frozenset({"ok", "low", "fault", "absent", "ship"})
BATIF_V755_MSRC_VALID = frozenset({"none", "id", "thm", "id+thm", "alg", "alg+id", "alg+thm", "all"})
RE_BATIF_V755_BYPASSED = re.compile(
    r"SWEET BATIF V755: bypassed=1 arg=sweetbatif=0\b"
)
RE_BATIF_V755_STOPPED = re.compile(
    r"SWEET BATIF V755: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_BATIF_V755_ERR = re.compile(
    r"SWEET BATIF V755: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_BATIF_OFF = re.compile(r"(?:^|\s)sweetbatif=0(?:\s|$)")

# v756 F1: LilacPmicDcinOtgService PMI8998 SMB2 DCIN (PPID 0x214) + OTG (PPID 0x211) read-only SPMI Observer
RE_DCIN_V756_OK_OTG = re.compile(
    r"SWEET DCIN V756: ok=1 dcin=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rt=([0-9a-fA-F]{2}) in=([0-9a-fA-F]{2})/([^\s]+) "
    r"icl=(\d+)mA aicl=(\d+) "
    r"otg=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"st=([0-9a-fA-F]{2})/([^\s]+) cmd=(\d+) ilim=(\d+)mA "
    r"p=(\d+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_DCIN_V756_OK_NA = re.compile(
    r"SWEET DCIN V756: ok=1 dcin=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rt=([0-9a-fA-F]{2}) in=([0-9a-fA-F]{2})/([^\s]+) "
    r"icl=(\d+)mA aicl=(\d+) otg=na "
    r"p=(\d+)(?:\s+d=(\d+)/(\d+))?\b"
)
DCIN_V756_IN_STATE_VALID = frozenset({
    "none", "in", "5v", "5-9v", "5-12v", "9v", "9-12v", "12v", "low", "uv", "col", "ov",
})
DCIN_V756_OTG_STATE_VALID = frozenset({"off", "en", "on", "oc_dis", "fault"})
RE_DCIN_V756_BYPASSED = re.compile(
    r"SWEET DCIN V756: bypassed=1 arg=sweetdcin=0\b"
)
RE_DCIN_V756_STOPPED = re.compile(
    r"SWEET DCIN V756: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_DCIN_V756_ERR = re.compile(
    r"SWEET DCIN V756: ok=0 err=([^\s]+)(?:\s+d=(\d+)/(\d+))?\b"
)
RE_CMDLINE_DCIN_OFF = re.compile(r"(?:^|\s)sweetdcin=0(?:\s|$)")

# v757 F1: LilacPmicChgrService PMI8998 SMB2 CHGR (PPID 0x210) read-only SPMI Observer
RE_CHGR_V757_OK = re.compile(
    r"SWEET CHGR V757: ok=1 ptype=([0-9a-fA-F]{2}) psub=([0-9a-fA-F]{2}) "
    r"rt=([0-9a-fA-F]{2}) st=([0-9a-fA-F]{2})/([^\s]+) "
    r"temp=([^\s]+) err=([^\s]+) en=(\d+) fcc=(\d+)mA fv=(\d+)mV "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
CHGR_V757_STATE_VALID = frozenset({
    "trickle", "pre", "fast", "fullon", "taper", "term", "inhibit", "disable",
})
CHGR_V757_TEMP_VALID = frozenset({"ok", "hot", "cold", "hot_soft", "cold_soft"})
CHGR_V757_ERR_VALID = frozenset({"none", "bat_ov", "term_miss", "sft_exp", "icl_lim"})
RE_CHGR_V757_BYPASSED = re.compile(
    r"SWEET CHGR V757: bypassed=1 arg=sweetchgr=0\b"
)
RE_CHGR_V757_STOPPED = re.compile(
    r"SWEET CHGR V757: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_CHGR_V757_ERR = re.compile(
    r"SWEET CHGR V757: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_CHGR_OFF = re.compile(r"(?:^|\s)sweetchgr=0(?:\s|$)")

# v758 F1: LilacPmicRradcService PMI8998 RR-ADC (PPID 0x245) read-only SPMI Observer
RE_RRADC_V758_OK = re.compile(
    r"SWEET RRADC V758: ok=1 ptype=([0-9a-fA-F]{2}) psub=([0-9a-fA-F]{2}) "
    r"en=([0-9a-fA-F]{2}) st=([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"uv=(na|\d+mV) ui=(na|\d+mA) die=(na|-?\d+dC) chg=(na|-?\d+dC) "
    r"skin=(na|-?\d+dC) p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_RRADC_V758_BYPASSED = re.compile(
    r"SWEET RRADC V758: bypassed=1 arg=sweetrradc=0\b"
)
RE_RRADC_V758_STOPPED = re.compile(
    r"SWEET RRADC V758: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_RRADC_V758_ERR = re.compile(
    r"SWEET RRADC V758: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_RRADC_OFF = re.compile(r"(?:^|\s)sweetrradc=0(?:\s|$)")

# v759 F1: LilacPmicPonService PM8998 PON (PPID 0x008) read-only SPMI Observer
RE_PON_V759_OK = re.compile(
    r"SWEET PON V759: ok=1 ptype=([0-9a-fA-F]{2}) psub=([0-9a-fA-F]{2}) "
    r"rt=([0-9a-fA-F]{2}) pon=([0-9a-fA-F]{2}) warm=([0-9a-fA-F]{2}) "
    r"poff=([0-9a-fA-F]{2}) flt=([0-9a-fA-F]{4}) off=([0-9a-fA-F]{2}) "
    r"keys=([a-z+]+) p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PON_V759_BYPASSED = re.compile(
    r"SWEET PON V759: bypassed=1 arg=sweetpon=0\b"
)
RE_PON_V759_STOPPED = re.compile(
    r"SWEET PON V759: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PON_V759_ERR = re.compile(
    r"SWEET PON V759: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PON_OFF = re.compile(r"(?:^|\s)sweetpon=0(?:\s|$)")

# v760 F1: LilacPmicPdphyService PMI8998 USB-PD PHY (PPID 0x217) read-only SPMI Observer
RE_PDPHY_V760_OK = re.compile(
    r"SWEET PDPHY V760: ok=1 ptype=([0-9a-fA-F]{2}) psub=([0-9a-fA-F]{2}) "
    r"rt=([0-9a-fA-F]{2}) en=([01]) cfg=([0-9a-fA-F]{2}) "
    r"role=(snk/ufp|snk/dfp|src/ufp|src/dfp) rev=(1\.0|2\.0|3\.0|rsv) "
    r"ff=([0-9a-fA-F]{2}) rx=([0-9a-fA-F]{2})/(\d+) bist=([0-9a-fA-F]{2}) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PDPHY_V760_BYPASSED = re.compile(
    r"SWEET PDPHY V760: bypassed=1 arg=sweetpdphy=0\b"
)
RE_PDPHY_V760_STOPPED = re.compile(
    r"SWEET PDPHY V760: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PDPHY_V760_ERR = re.compile(
    r"SWEET PDPHY V760: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PDPHY_OFF = re.compile(r"(?:^|\s)sweetpdphy=0(?:\s|$)")

# v761 F1: LilacPmicWledService PMI8998 WLED4 (PPID 0x3D8/0x3D9) read-only SPMI Observer
RE_WLED_V761_OK = re.compile(
    r"SWEET WLED V761: ok=1 ctrl=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"sink=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) en=([01]) "
    r"flt=([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) ovp=(\d+) ilim=(\d+) "
    r"fsw=(\d+) cs=([0-9a-fA-F]{2}) b0=(\d+) b1=(\d+) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_WLED_V761_BYPASSED = re.compile(
    r"SWEET WLED V761: bypassed=1 arg=sweetwled=0\b"
)
RE_WLED_V761_STOPPED = re.compile(
    r"SWEET WLED V761: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_WLED_V761_ERR = re.compile(
    r"SWEET WLED V761: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_WLED_OFF = re.compile(r"(?:^|\s)sweetwled=0(?:\s|$)")

# v762 F1: LilacPmicLpgService PMI8998 LPG / PWM ch3/4/5 (PPID 0x3B3..0x3B5) read-only SPMI Observer
RE_LPG_V762_OK = re.compile(
    r"SWEET LPG V762: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"en=(\d+) src=(\d+) "
    r"c3=([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/(\d+) "
    r"c4=([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/(\d+) "
    r"c5=([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/(\d+) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_LPG_V762_BYPASSED = re.compile(
    r"SWEET LPG V762: bypassed=1 arg=sweetlpg=0\b"
)
RE_LPG_V762_STOPPED = re.compile(
    r"SWEET LPG V762: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_LPG_V762_ERR = re.compile(
    r"SWEET LPG V762: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_LPG_OFF = re.compile(r"(?:^|\s)sweetlpg=0(?:\s|$)")

# v763 F1: LilacPmicQnovoService PMI8998 Qnovo Adaptive Pulse Engine (PPID 0x215) read-only SPMI Observer
RE_QNOVO_V763_OK = re.compile(
    r"SWEET QNOVO V763: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) en=(\d+) pt=([0-9a-fA-F]{2}) ptt=(\d+) "
    r"err=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"pe=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_QNOVO_V763_BYPASSED = re.compile(
    r"SWEET QNOVO V763: bypassed=1 arg=sweetqnovo=0\b"
)
RE_QNOVO_V763_STOPPED = re.compile(
    r"SWEET QNOVO V763: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_QNOVO_V763_ERR = re.compile(
    r"SWEET QNOVO V763: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_QNOVO_OFF = re.compile(r"(?:^|\s)sweetqnovo=0(?:\s|$)")

# v764 F1: LilacPmicMiscService PMI8998 MISC Peripheral (PPID 0x209) read-only SPMI Observer
RE_MISC_V764_OK = re.compile(
    r"SWEET MISC V764: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"dig=(\d+)\.(\d+) ana=(\d+)\.(\d+) rt=([0-9a-fA-F]{2}) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_MISC_V764_BYPASSED = re.compile(
    r"SWEET MISC V764: bypassed=1 arg=sweetmisc=0\b"
)
RE_MISC_V764_STOPPED = re.compile(
    r"SWEET MISC V764: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_MISC_V764_ERR = re.compile(
    r"SWEET MISC V764: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_MISC_OFF = re.compile(r"(?:^|\s)sweetmisc=0(?:\s|$)")

# v765 F1: LilacPmicPmiPonService PMI8998 Secondary PON Peripheral (PPID 0x208) read-only SPMI Observer
RE_PMIPON_V765_OK = re.compile(
    r"SWEET PMIPON V765: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"g=(\d+) pon=([0-9a-fA-F]{2}) warm=([0-9a-fA-F]{2}) poff=([0-9a-fA-F]{2}) "
    r"off=([0-9a-fA-F]{2}) flt=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"s3=([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PMIPON_V765_BYPASSED = re.compile(
    r"SWEET PMIPON V765: bypassed=1 arg=sweetpmipon=0\b"
)
RE_PMIPON_V765_STOPPED = re.compile(
    r"SWEET PMIPON V765: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PMIPON_V765_ERR = re.compile(
    r"SWEET PMIPON V765: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PMIPON_OFF = re.compile(r"(?:^|\s)sweetpmipon=0(?:\s|$)")

# v766 F1: LilacPmicSmbMiscService PMI8998 SMB2 Charger MISC (PPID 0x216) read-only SPMI Observer
RE_SMBMISC_V766_OK = re.compile(
    r"SWEET SMBMISC V766: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"tr=([0-9a-fA-F]{2}) icl=([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"aicl=([0-9a-fA-F]{2}) pp=([0-9a-fA-F]{2}) wd=([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_SMBMISC_V766_BYPASSED = re.compile(
    r"SWEET SMBMISC V766: bypassed=1 arg=sweetsmbmisc=0\b"
)
RE_SMBMISC_V766_STOPPED = re.compile(
    r"SWEET SMBMISC V766: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_SMBMISC_V766_ERR = re.compile(
    r"SWEET SMBMISC V766: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_SMBMISC_OFF = re.compile(r"(?:^|\s)sweetsmbmisc=0(?:\s|$)")

# v767 F1: LilacPmicOtgService PMI8998 SMB2 OTG Peripheral (PPID 0x211) read-only SPMI Observer
RE_OTG_V767_OK = re.compile(
    r"SWEET OTG V767: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rid=([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"st=([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_OTG_V767_BYPASSED = re.compile(
    r"SWEET OTG V767: bypassed=1 arg=sweetotg=0\b"
)
RE_OTG_V767_STOPPED = re.compile(
    r"SWEET OTG V767: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_OTG_V767_ERR = re.compile(
    r"SWEET OTG V767: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_OTG_OFF = re.compile(r"(?:^|\s)sweetotg=0(?:\s|$)")

# v768 F1: LilacPmicPm8005GpioService PM8005 GPIO Peripherals (PPIDs 0x4C0 & 0x4C1) read-only SPMI Observer
RE_PM8005GPIO_V768_OK = re.compile(
    r"SWEET PM8005GPIO V768: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"g1=([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"g2=([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8005GPIO_V768_BYPASSED = re.compile(
    r"SWEET PM8005GPIO V768: bypassed=1 arg=sweetpm8005gpio=0\b"
)
RE_PM8005GPIO_V768_STOPPED = re.compile(
    r"SWEET PM8005GPIO V768: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8005GPIO_V768_ERR = re.compile(
    r"SWEET PM8005GPIO V768: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PM8005GPIO_OFF = re.compile(r"(?:^|\s)sweetpm8005gpio=0(?:\s|$)")

# v769 F1: LilacPmicAdcTmService PM8998 ADC_TM HC Peripheral (PPID 0x034) read-only SPMI Observer
RE_ADCTM_V769_OK = re.compile(
    r"SWEET ADCTM V769: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"st=([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"btm=(\d+) "
    r"cfg=([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"en=([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_ADCTM_V769_BYPASSED = re.compile(
    r"SWEET ADCTM V769: bypassed=1 arg=sweetadctm=0\b"
)
RE_ADCTM_V769_STOPPED = re.compile(
    r"SWEET ADCTM V769: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_ADCTM_V769_ERR = re.compile(
    r"SWEET ADCTM V769: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_ADCTM_OFF = re.compile(r"(?:^|\s)sweetadctm=0(?:\s|$)")

# v770 F1: LilacPmicLpgLutService PMI8998 LPG Shared LUT Peripheral (PPID 0x3B0) read-only SPMI Observer
RE_LPGLUT_V770_OK = re.compile(
    r"SWEET LPGLUT V770: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) rt=([0-9a-fA-F]{2}) "
    r"l0=([0-9a-fA-F]{4}) l1=([0-9a-fA-F]{4}) l2=([0-9a-fA-F]{4}) l3=([0-9a-fA-F]{4}) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_LPGLUT_V770_BYPASSED = re.compile(
    r"SWEET LPGLUT V770: bypassed=1 arg=sweetlpglut=0\b"
)
RE_LPGLUT_V770_STOPPED = re.compile(
    r"SWEET LPGLUT V770: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_LPGLUT_V770_ERR = re.compile(
    r"SWEET LPGLUT V770: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_LPGLUT_OFF = re.compile(r"(?:^|\s)sweetlpglut=0(?:\s|$)")

# v771 F1: LilacPmicFgMemifService PMI8998 FG Gen3 MEMIF Peripheral (PPID 0x244) read-only SPMI Observer
RE_FGMEMIF_V771_OK = re.compile(
    r"SWEET FGMEMIF V771: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) rt=([0-9a-fA-F]{2}) arb=([0-9a-fA-F]{2}) "
    r"cfg=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"ima=([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_FGMEMIF_V771_BYPASSED = re.compile(
    r"SWEET FGMEMIF V771: bypassed=1 arg=sweetfgmemif=0\b"
)
RE_FGMEMIF_V771_STOPPED = re.compile(
    r"SWEET FGMEMIF V771: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_FGMEMIF_V771_ERR = re.compile(
    r"SWEET FGMEMIF V771: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_FGMEMIF_OFF = re.compile(r"(?:^|\s)sweetfgmemif=0(?:\s|$)")

# v772 F1: LilacPmicFgBattSocService PMI8998 FG Gen3 Batt SoC Peripheral (PPID 0x240) read-only SPMI Observer
RE_FGBATTSOC_V772_OK = re.compile(
    r"SWEET FGBATTSOC V772: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) rt=([0-9a-fA-F]{2}) "
    r"alg=([0-9a-fA-F]{2})/([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"msoc=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) pct=(\d+) "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_FGBATTSOC_V772_BYPASSED = re.compile(
    r"SWEET FGBATTSOC V772: bypassed=1 arg=sweetfgbattsoc=0\b"
)
RE_FGBATTSOC_V772_STOPPED = re.compile(
    r"SWEET FGBATTSOC V772: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_FGBATTSOC_V772_ERR = re.compile(
    r"SWEET FGBATTSOC V772: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_FGBATTSOC_OFF = re.compile(r"(?:^|\s)sweetfgbattsoc=0(?:\s|$)")

# v773 F1: LilacPmicFgBattInfoService PMI8998 FG Gen3 Batt Info Peripheral (PPID 0x241) read-only SPMI Observer
RE_FGBATTINFO_V773_OK = re.compile(
    r"SWEET FGBATTINFO V773: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"temp=([0-9a-fA-F]{4}) esr=([0-9a-fA-F]{4}) "
    r"vbat=(\d+)mV ibat=(-?\d+)mA "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_FGBATTINFO_V773_BYPASSED = re.compile(
    r"SWEET FGBATTINFO V773: bypassed=1 arg=sweetfgbattinfo=0\b"
)
RE_FGBATTINFO_V773_STOPPED = re.compile(
    r"SWEET FGBATTINFO V773: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_FGBATTINFO_V773_ERR = re.compile(
    r"SWEET FGBATTINFO V773: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_FGBATTINFO_OFF = re.compile(r"(?:^|\s)sweetfgbattinfo=0(?:\s|$)")

# v774 F1: LilacPmicPm8005S1Service PM8005 S1 FTS426 Regulator (PPID 0x514) read-only SPMI Observer
RE_PM8005S1_V774_OK = re.compile(
    r"SWEET PM8005S1 V774: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) en=([01]) vok=([01]) "
    r"mode=([0-9a-fA-F]{2}) vset=(\d+)mV "
    r"p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8005S1_V774_BYPASSED = re.compile(
    r"SWEET PM8005S1 V774: bypassed=1 arg=sweetpm8005s1=0\b"
)
RE_PM8005S1_V774_STOPPED = re.compile(
    r"SWEET PM8005S1 V774: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8005S1_V774_ERR = re.compile(
    r"SWEET PM8005S1 V774: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PM8005S1_OFF = re.compile(r"(?:^|\s)sweetpm8005s1=0(?:\s|$)")

# v775 F1: LilacPmicPm8005TaService PM8005 Temp Alarm (qcom,temp-alarm@2400, PPID 0x424) read-only SPMI Observer
RE_PM8005TA_V775_OK = re.compile(
    r"SWEET PM8005TA V775: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"stg=(\d+) alm=([01]) en=([01]) sd=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"thr=(\d+)C asd=([01]) p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8005TA_V775_BYPASSED = re.compile(
    r"SWEET PM8005TA V775: bypassed=1 arg=sweetpm8005ta=0\b"
)
RE_PM8005TA_V775_STOPPED = re.compile(
    r"SWEET PM8005TA V775: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8005TA_V775_ERR = re.compile(
    r"SWEET PM8005TA V775: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PM8005TA_OFF = re.compile(r"(?:^|\s)sweetpm8005ta=0(?:\s|$)")

# v776 F1: LilacPmicPmi8998TaService PMI8998 Temp Alarm (qcom,temp-alarm@2400, PPID 0x224) read-only SPMI Observer
RE_PMI8998TA_V776_OK = re.compile(
    r"SWEET PMI8998TA V776: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"stg=(\d+) alm=([01]) en=([01]) sd=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"thr=(\d+)C asd=([01]) p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PMI8998TA_V776_BYPASSED = re.compile(
    r"SWEET PMI8998TA V776: bypassed=1 arg=sweetpmi8998ta=0\b"
)
RE_PMI8998TA_V776_STOPPED = re.compile(
    r"SWEET PMI8998TA V776: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PMI8998TA_V776_ERR = re.compile(
    r"SWEET PMI8998TA V776: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PMI8998TA_OFF = re.compile(r"(?:^|\s)sweetpmi8998ta=0(?:\s|$)")

# v777 F1: LilacPmicPm8998TaService PM8998 Temp Alarm (qcom,temp-alarm@2400, PPID 0x024) read-only SPMI Observer
RE_PM8998TA_V777_OK = re.compile(
    r"SWEET PM8998TA V777: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"stg=(\d+) alm=([01]) en=([01]) sd=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"thr=(\d+)C asd=([01]) p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8998TA_V777_BYPASSED = re.compile(
    r"SWEET PM8998TA V777: bypassed=1 arg=sweetpm8998ta=0\b"
)
RE_PM8998TA_V777_STOPPED = re.compile(
    r"SWEET PM8998TA V777: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8998TA_V777_ERR = re.compile(
    r"SWEET PM8998TA V777: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PM8998TA_OFF = re.compile(r"(?:^|\s)sweetpm8998ta=0(?:\s|$)")

# v778 F1: LilacPmicPm8998S10Service PM8998 S10 Always-On Core SMPS Regulator (regulator@2f00, PPID 0x12F) read-only SPMI Observer
RE_PM8998S10_V778_OK = re.compile(
    r"SWEET PM8998S10 V778: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) en=([01]) vok=([01]) "
    r"mode=([0-9a-fA-F]{2}) vset=(\d+)mV p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8998S10_V778_BYPASSED = re.compile(
    r"SWEET PM8998S10 V778: bypassed=1 arg=sweetpm8998s10=0\b"
)
RE_PM8998S10_V778_STOPPED = re.compile(
    r"SWEET PM8998S10 V778: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8998S10_V778_ERR = re.compile(
    r"SWEET PM8998S10 V778: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PM8998S10_OFF = re.compile(r"(?:^|\s)sweetpm8998s10=0(?:\s|$)")

# v779 F1: LilacPmicPm8998S13Service PM8998 S13 Always-On Core SMPS Regulator (regulator@3800, PPID 0x138) read-only SPMI Observer
RE_PM8998S13_V779_OK = re.compile(
    r"SWEET PM8998S13 V779: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) en=([01]) vok=([01]) "
    r"mode=([0-9a-fA-F]{2}) vset=(\d+)mV p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8998S13_V779_BYPASSED = re.compile(
    r"SWEET PM8998S13 V779: bypassed=1 arg=sweetpm8998s13=0\b"
)
RE_PM8998S13_V779_STOPPED = re.compile(
    r"SWEET PM8998S13 V779: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8998S13_V779_ERR = re.compile(
    r"SWEET PM8998S13 V779: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PM8998S13_OFF = re.compile(r"(?:^|\s)sweetpm8998s13=0(?:\s|$)")

# v780 F1: LilacPmicPmi8998IbbService PMI8998 IBB Display Bias Regulator (qcom,ibb@dc00, PPID 0x3DC) read-only SPMI Observer
RE_PMI8998IBB_V780_OK = re.compile(
    r"SWEET PMI8998IBB V780: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) en=([01]) vok=([01]) "
    r"sc=([01]) rdy=([01]) vset=(\d+)mV p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PMI8998IBB_V780_BYPASSED = re.compile(
    r"SWEET PMI8998IBB V780: bypassed=1 arg=sweetpmi8998ibb=0\b"
)
RE_PMI8998IBB_V780_STOPPED = re.compile(
    r"SWEET PMI8998IBB V780: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PMI8998IBB_V780_ERR = re.compile(
    r"SWEET PMI8998IBB V780: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PMI8998IBB_OFF = re.compile(r"(?:^|\s)sweetpmi8998ibb=0(?:\s|$)")

# v781 F1: LilacPmicPmi8998LabService PMI8998 LAB Display Bias Regulator (qcom,lab@de00, PPID 0x3DE) read-only SPMI Observer
RE_PMI8998LAB_V781_OK = re.compile(
    r"SWEET PMI8998LAB V781: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) en=([01]) vok=([01]) "
    r"sc=([01]) rdy=([01]) vset=(\d+)mV p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PMI8998LAB_V781_BYPASSED = re.compile(
    r"SWEET PMI8998LAB V781: bypassed=1 arg=sweetpmi8998lab=0\b"
)
RE_PMI8998LAB_V781_STOPPED = re.compile(
    r"SWEET PMI8998LAB V781: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PMI8998LAB_V781_ERR = re.compile(
    r"SWEET PMI8998LAB V781: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PMI8998LAB_OFF = re.compile(r"(?:^|\s)sweetpmi8998lab=0(?:\s|$)")

# v782 F1: LilacPmicPmi8998TriledService PMI8998 TRI-LED RGB Controller (qcom,leds@d000, PPID 0x3D0) read-only SPMI Observer
RE_PMI8998TRILED_V782_OK = re.compile(
    r"SWEET PMI8998TRILED V782: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) src=([0-9a-fA-F]{2}) en=([0-9a-fA-F]{2}) "
    r"r=([01]) g=([01]) b=([01]) p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PMI8998TRILED_V782_BYPASSED = re.compile(
    r"SWEET PMI8998TRILED V782: bypassed=1 arg=sweetpmi8998triled=0\b"
)
RE_PMI8998TRILED_V782_STOPPED = re.compile(
    r"SWEET PMI8998TRILED V782: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PMI8998TRILED_V782_ERR = re.compile(
    r"SWEET PMI8998TRILED V782: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PMI8998TRILED_OFF = re.compile(r"(?:^|\s)sweetpmi8998triled=0(?:\s|$)")

# v783 F1: LilacPmicPmi8998HapService PMI8998 Haptics LRA/ERM Controller (qcom,haptic@c000, PPID 0x3C0) read-only SPMI Observer
RE_PMI8998HAP_V783_OK = re.compile(
    r"SWEET PMI8998HAP V783: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) en=([0-9a-fA-F]{2}) act=([0-9a-fA-F]{2}) "
    r"vm=([0-9a-fA-F]{2}) il=([0-9a-fA-F]{2}) h_en=([01]) lra=([01]) p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PMI8998HAP_V783_BYPASSED = re.compile(
    r"SWEET PMI8998HAP V783: bypassed=1 arg=sweetpmi8998hap=0\b"
)
RE_PMI8998HAP_V783_STOPPED = re.compile(
    r"SWEET PMI8998HAP V783: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PMI8998HAP_V783_ERR = re.compile(
    r"SWEET PMI8998HAP V783: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PMI8998HAP_OFF = re.compile(r"(?:^|\s)sweetpmi8998hap=0(?:\s|$)")

# v784 F1: LilacPmicPm8998Gpio2Service PM8998 GPIO 2 (qcom,pm8998@0/gpios/gpio@c100, PPID 0x0C1) read-only SPMI Observer
RE_PM8998GPIO2_V784_OK = re.compile(
    r"SWEET PM8998GPIO2 V784: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"mode=([0-9a-fA-F]{2}) vin=([0-9a-fA-F]{2}) pull=([0-9a-fA-F]{2}) en=([0-9a-fA-F]{2}) p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8998GPIO2_V784_BYPASSED = re.compile(
    r"SWEET PM8998GPIO2 V784: bypassed=1 arg=sweetpm8998gpio2=0\b"
)
RE_PM8998GPIO2_V784_STOPPED = re.compile(
    r"SWEET PM8998GPIO2 V784: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8998GPIO2_V784_ERR = re.compile(
    r"SWEET PM8998GPIO2 V784: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PM8998GPIO2_OFF = re.compile(r"(?:^|\s)sweetpm8998gpio2=0(?:\s|$)")

# v785 F1: LilacPmicPm8998Gpio7Service PM8998 GPIO 7 (qcom,pm8998@0/gpios/gpio@c600, PPID 0x0C6) read-only SPMI Observer
RE_PM8998GPIO7_V785_OK = re.compile(
    r"SWEET PM8998GPIO7 V785: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"mode=([0-9a-fA-F]{2}) vin=([0-9a-fA-F]{2}) pull=([0-9a-fA-F]{2}) en=([0-9a-fA-F]{2}) p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8998GPIO7_V785_BYPASSED = re.compile(
    r"SWEET PM8998GPIO7 V785: bypassed=1 arg=sweetpm8998gpio7=0\b"
)
RE_PM8998GPIO7_V785_STOPPED = re.compile(
    r"SWEET PM8998GPIO7 V785: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8998GPIO7_V785_ERR = re.compile(
    r"SWEET PM8998GPIO7 V785: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PM8998GPIO7_OFF = re.compile(r"(?:^|\s)sweetpm8998gpio7=0(?:\s|$)")

# v786 F1: LilacPmicPm8998Gpio8Service PM8998 GPIO 8 (qcom,pm8998@0/gpios/gpio@c700, PPID 0x0C7) read-only SPMI Observer
RE_PM8998GPIO8_V786_OK = re.compile(
    r"SWEET PM8998GPIO8 V786: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"mode=([0-9a-fA-F]{2}) vin=([0-9a-fA-F]{2}) pull=([0-9a-fA-F]{2}) en=([0-9a-fA-F]{2}) p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8998GPIO8_V786_BYPASSED = re.compile(
    r"SWEET PM8998GPIO8 V786: bypassed=1 arg=sweetpm8998gpio8=0\b"
)
RE_PM8998GPIO8_V786_STOPPED = re.compile(
    r"SWEET PM8998GPIO8 V786: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8998GPIO8_V786_ERR = re.compile(
    r"SWEET PM8998GPIO8 V786: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PM8998GPIO8_OFF = re.compile(r"(?:^|\s)sweetpm8998gpio8=0(?:\s|$)")

# v787 F1: LilacPmicPm8998Gpio9Service PM8998 GPIO 9 (qcom,pm8998@0/gpios/gpio@c800, PPID 0x0C8) read-only SPMI Observer
RE_PM8998GPIO9_V787_OK = re.compile(
    r"SWEET PM8998GPIO9 V787: ok=1 id=([0-9a-fA-F]{2})/([0-9a-fA-F]{2}) "
    r"rev=(\d+)\.(\d+) sts=([0-9a-fA-F]{2}) rt=([0-9a-fA-F]{2}) "
    r"mode=([0-9a-fA-F]{2}) vin=([0-9a-fA-F]{2}) pull=([0-9a-fA-F]{2}) en=([0-9a-fA-F]{2}) p=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8998GPIO9_V787_BYPASSED = re.compile(
    r"SWEET PM8998GPIO9 V787: bypassed=1 arg=sweetpm8998gpio9=0\b"
)
RE_PM8998GPIO9_V787_STOPPED = re.compile(
    r"SWEET PM8998GPIO9 V787: stopped=1 streak=(\d+) inv=(\d+) oob=(\d+)(?:\s+d=(\d+))?\b"
)
RE_PM8998GPIO9_V787_ERR = re.compile(
    r"SWEET PM8998GPIO9 V787: ok=0 err=([^\s]+)(?:\s+d=(\d+))?\b"
)
RE_CMDLINE_PM8998GPIO9_OFF = re.compile(r"(?:^|\s)sweetpm8998gpio9=0(?:\s|$)")

# Serial completeness & line-length gate
RE_VERMEER_STATUS = re.compile(
    r"VERMEER DEBUG: K70DBG004 events=(\d+) tx=(\d+) rx=(\d+) log=(\d+) dropped=(\d+)"
)
SCOPED_LINE_PREFIXES = (
    "SWEET PERIPH V740:",
    "SWEET PERIPH V740B:",
    "SWEET HAP SVC:",
    "SWEET RGB SVC:",
    "SWEET BACKLIGHT:",
    "SWEET WLED SAMPLE ",
    "SWEET BATTERY SMB2:",
    "SWEET RMI4:",
    "SWEET FB:",
    "SWEET FB BL SYNC:",
    "SWEET HALL V741:",
    "SWEET TSENS V742:",
    "SWEET CPUFREQ V743:",
    "SWEET PWRTELE V744:",
    "SWEET PMICRTC V745:",
    "SWEET VREG V746:",
    "SWEET PMICGPIO V747:",
    "SWEET VADC V748:",
    "SWEET TEMPALARM V749:",
    "SWEET COINCELL V750:",
    "SWEET REVID V751:",
    "SWEET BCL V752:",
    "SWEET TYPEC V753:",
    "SWEET FLASH V754:",
    "SWEET BATIF V755:",
    "SWEET DCIN V756:",
    "SWEET CHGR V757:",
    "SWEET RRADC V758:",
    "SWEET PON V759:",
    "SWEET PDPHY V760:",
    "SWEET WLED V761:",
    "SWEET LPG V762:",
    "SWEET QNOVO V763:",
    "SWEET MISC V764:",
    "SWEET PMIPON V765:",
    "SWEET SMBMISC V766:",
    "SWEET OTG V767:",
    "SWEET PM8005GPIO V768:",
    "SWEET ADCTM V769:",
    "SWEET LPGLUT V770:",
    "SWEET FGMEMIF V771:",
    "SWEET FGBATTSOC V772:",
    "SWEET FGBATTINFO V773:",
    "SWEET PM8005S1 V774:",
    "SWEET PM8005TA V775:",
    "SWEET PMI8998TA V776:",
    "SWEET PM8998TA V777:",
    "SWEET PM8998S10 V778:",
    "SWEET PM8998S13 V779:",
    "SWEET PMI8998IBB V780:",
    "SWEET PMI8998LAB V781:",
    "SWEET PMI8998TRILED V782:",
    "SWEET PMI8998HAP V783:",
    "SWEET PM8998GPIO2 V784:",
    "SWEET PM8998GPIO7 V785:",
    "SWEET PM8998GPIO8 V786:",
    "SWEET PM8998GPIO9 V787:",
    "SWEET QUIET STUB ",
    "SWEET GEOSAFEAREA ",
    "SWEET GEO:",
    "SWEET GLAYOUT ",
    "VERMEER DEBUG: K70DBG004 ",
)
# Legacy v739 SweetBattery.cpp L163 emits 180-192 B with usb/st1/st2/rev/ibat_raw.
LEGACY_BATTERY_MAX_LINE_BYTES = 200
# Cumulative SWEET PERIPH V740 registration summary grows with each observer (31 flags in v768 hits XNU IOLog 255 B cap and glues with 140 B SWEET BACKLIGHT = 395 B on GPU boots).
PERIPH_SUMMARY_MAX_LINE_BYTES = 416

# UX Turbo Pack contracts
RE_FB_CADENCE = re.compile(r"SWEET FB: present cadence (\d+) Hz\b")
RE_CMDLINE_FB_HZ10 = re.compile(r"(?:^|\s)sweetfb_hz=10(?:\s|$)")
RE_CMDLINE_RMI4_DELAY = re.compile(r"(?:^|\s)sweetrmi4delay=(\d+)(?:\s|$)")
RE_QUIET_STUB = re.compile(
    r"SWEET QUIET STUB proc=([A-Za-z0-9._-]+) pid=(\d+) action=([A-Za-z0-9._-]+)\b"
)
RE_REPORTCRASH_EXEC = re.compile(r"\bexec ReportCrash\b")
RE_REPORTCRASH_AKS = re.compile(r"SWEET AKS: ReportCrash\b")
RE_GEOSAFEAREA_MODE = re.compile(
    r"SWEET GEOSAFEAREA MODE enabled=(\d+) window_hook=(\d+) corner_hook=(\d+)\b"
)
RE_GEO_SAFE_AREA = re.compile(
    r"SWEET GEO: window=(\d+) safe_area="
    r"(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?) "
    r"ABI=UIEdgeInsets64\b"
)
RE_GLAYOUT_BEGIN = re.compile(r"SWEET GLAYOUT BEGIN (.+)$")
RE_GLAYOUT_GRID = re.compile(r"SWEET GLAYOUT GRID (.+)$")
RE_GLAYOUT_END = re.compile(r"SWEET GLAYOUT END (.+)$")
RE_IOK_PREFIX = re.compile(r"^\s*IOK\b")


def _ev(line_no: int, text: str) -> dict[str, Any]:
    return {"line": line_no, "text": text}


def _scoped_line_bytes(text: str, raw_line: bytes, tag: str) -> int:
    """Measure byte length of `tag` substring when a concurrent `IOK ...` log
    concatenates onto the same serial line before `SWEET <TAG> V74x:`."""
    idx = text.find(tag)
    if idx > 0 and RE_IOK_PREFIX.match(text):
        return len(text[idx:].encode("utf-8"))
    return len(raw_line)


def _parse_kv(payload: str) -> dict[str, str]:
    out: dict[str, str] = {}
    for tok in payload.split():
        if "=" in tok:
            k, v = tok.split("=", 1)
            out[k] = v
    return out


def _extract_lines(raw_bytes: bytes) -> list[tuple[int, str, bytes]]:
    """Split raw serial bytes into (1-based line_no, decoded_str, raw_line_bytes)."""
    out: list[tuple[int, str, bytes]] = []
    for idx, raw_line in enumerate(raw_bytes.splitlines(), start=1):
        stripped_bytes = raw_line.rstrip(b"\r")
        text = stripped_bytes.decode("utf-8", errors="replace")
        out.append((idx, text, stripped_bytes))
    return out


def _detect_window(
    lines: list[tuple[int, str, bytes]],
    expected_token: str | None,
) -> dict[str, Any]:
    live_matches: list[tuple[int, str]] = []
    ack_matches: list[tuple[int, str]] = []
    for line_no, text, _ in lines:
        m_live = RE_LOOP_LIVE.match(text)
        if m_live:
            live_matches.append((line_no, m_live.group(1)))
        m_ack = RE_LOOP_ACK.match(text)
        if m_ack:
            ack_matches.append((line_no, m_ack.group(1)))

    token = expected_token
    if token is None and len(live_matches) == 1:
        token = live_matches[0][1]

    live_line: int | None = None
    ack_line: int | None = None
    window_errors: list[str] = []

    if token is not None:
        tok_lives = [ln for ln, tk in live_matches if tk == token]
        tok_acks = [ln for ln, tk in ack_matches if tk == token]
        if len(tok_lives) == 1:
            live_line = tok_lives[0]
        elif expected_token is not None:
            window_errors.append(
                f"expected exactly 1 LIVE marker for token {token}, found {len(tok_lives)}"
            )
        if len(tok_acks) == 1:
            ack_line = tok_acks[0]
        elif len(tok_acks) > 1:
            window_errors.append(
                f"repeated ACK markers ({len(tok_acks)}) for token {token}"
            )
        if live_line is not None and ack_line is not None and live_line >= ack_line:
            window_errors.append(
                f"out-of-order LIVE/ACK markers (live={live_line} >= ack={ack_line})"
            )

    mode = "live_to_ack" if (live_line is not None and ack_line is not None and live_line < ack_line) else "full_log"
    return {
        "mode": mode,
        "token": token,
        "live_line": live_line,
        "ack_line": ack_line,
        "errors": window_errors,
    }


def _slice_boot_to_ack(
    lines: list[tuple[int, str, bytes]],
    window: dict[str, Any],
) -> list[tuple[int, str, bytes]]:
    """Early boot + LIVE through ACK (excludes post-ACK shutdown chatter)."""
    ack_line = window.get("ack_line")
    if ack_line is not None:
        return [item for item in lines if item[0] <= ack_line]
    return lines


def _slice_live_to_ack(
    lines: list[tuple[int, str, bytes]],
    window: dict[str, Any],
) -> list[tuple[int, str, bytes]]:
    """Strictly LIVE..ACK when both markers are present; otherwise full log."""
    if window.get("mode") == "live_to_ack":
        lo = window["live_line"]
        hi = window["ack_line"]
        return [item for item in lines if lo <= item[0] <= hi]
    return lines


# ---------------------------------------------------------------------------
# Mode 1: v740-periph checks
# ---------------------------------------------------------------------------

def check_periph_iokit_services(
    boot_lines: list[tuple[int, str, bytes]],
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    v740_reg: dict[str, int] | None = None
    v740b_reg: dict[str, int] = {}
    hap_probes: list[dict[str, Any]] = []
    rgb_probes: list[dict[str, Any]] = []
    dt_haptics_misses: list[int] = []

    for line_no, text, _ in boot_lines:
        m = RE_PERIPH_V740.search(text)
        if m:
            v740_reg = {
                "dt_hap": int(m.group(1)),
                "hap": int(m.group(2)),
                "rgb": int(m.group(3)),
                "hall": int(m.group(4)),
            }
            if m.group(5) is not None:
                v740_reg["tsens"] = int(m.group(5))
            evidence.append(_ev(line_no, text))
            continue
        m_b = RE_PERIPH_V740B.search(text)
        if m_b:
            if m_b.group(1) is not None:
                v740b_reg["pm8005gpio"] = int(m_b.group(1))
            if m_b.group(2) is not None:
                v740b_reg["adctm"] = int(m_b.group(2))
            if m_b.group(3) is not None:
                v740b_reg["lpglut"] = int(m_b.group(3))
            if m_b.group(4) is not None:
                v740b_reg["fgmemif"] = int(m_b.group(4))
            if m_b.group(5) is not None:
                v740b_reg["fgbattsoc"] = int(m_b.group(5))
            if m_b.group(6) is not None:
                v740b_reg["fgbattinfo"] = int(m_b.group(6))
            if m_b.group(7) is not None:
                v740b_reg["pm8005s1"] = int(m_b.group(7))
            if m_b.group(8) is not None:
                v740b_reg["pm8005ta"] = int(m_b.group(8))
            if m_b.group(9) is not None:
                v740b_reg["pmi8998ta"] = int(m_b.group(9))
            if m_b.group(10) is not None:
                v740b_reg["pm8998ta"] = int(m_b.group(10))
            if m_b.group(11) is not None:
                v740b_reg["pm8998s10"] = int(m_b.group(11))
            if m_b.group(12) is not None:
                v740b_reg["pm8998s13"] = int(m_b.group(12))
            if m_b.group(13) is not None:
                v740b_reg["pmi8998ibb"] = int(m_b.group(13))
            if m_b.group(14) is not None:
                v740b_reg["pmi8998lab"] = int(m_b.group(14))
            if m_b.group(15) is not None:
                v740b_reg["pmi8998triled"] = int(m_b.group(15))
            if m_b.group(16) is not None:
                v740b_reg["pmi8998hap"] = int(m_b.group(16))
            if m_b.group(17) is not None:
                v740b_reg["pm8998gpio2"] = int(m_b.group(17))
            if m_b.group(18) is not None:
                v740b_reg["pm8998gpio7"] = int(m_b.group(18))
            if m_b.group(19) is not None:
                v740b_reg["pm8998gpio8"] = int(m_b.group(19))
            evidence.append(_ev(line_no, text))
            continue
        m_c = RE_PERIPH_V740C.search(text)
        if m_c:
            if m_c.group(1) is not None:
                v740b_reg["pm8998gpio9"] = int(m_c.group(1))
            evidence.append(_ev(line_no, text))
            continue
        m_hap = RE_HAP_SVC.search(text)
        if m_hap:
            rec = {
                "line": line_no,
                "ms": int(m_hap.group(1)),
                "vm": int(m_hap.group(2), 16),
                "rc": int(m_hap.group(3)),
                "total": int(m_hap.group(4)),
                "rl": int(m_hap.group(5)),
            }
            hap_probes.append(rec)
            evidence.append(_ev(line_no, text))
            continue
        m_rgb = RE_RGB_SVC.search(text)
        if m_rgb:
            rec = {
                "line": line_no,
                "r": int(m_rgb.group(1)),
                "g": int(m_rgb.group(2)),
                "b": int(m_rgb.group(3)),
                "rc": int(m_rgb.group(4)),
                "upd": int(m_rgb.group(5)),
            }
            rgb_probes.append(rec)
            evidence.append(_ev(line_no, text))
            continue
        if RE_DT_HAPTICS_MISS.search(text):
            dt_haptics_misses.append(line_no)
            evidence.append(_ev(line_no, text))

    if v740_reg is None:
        regressions.append("missing 'SWEET PERIPH V740:' IOKit registration line")
    else:
        if v740b_reg:
            v740_reg.update(v740b_reg)
        for key in ("dt_hap", "hap", "rgb", "hall"):
            if v740_reg[key] != 1:
                regressions.append(f"v740 peripheral registration failed: {key}={v740_reg[key]}")

    if dt_haptics_misses:
        regressions.append(
            f"IODeviceTree:/product/haptics lookup returned none at lines {dt_haptics_misses}"
        )
    for p in hap_probes:
        if p["rc"] < 0 and p["rc"] != -3:  # -3 is expected rate-limit guardrail
            regressions.append(f"LilacHapticsService probe fault rc={p['rc']} at line {p['line']}")
    for p in rgb_probes:
        if p["rc"] < 0 and p["rc"] != -2:  # -2 is expected rate-limit guardrail
            regressions.append(f"LilacRgbLedService probe fault rc={p['rc']} at line {p['line']}")

    return {
        "name": "periph_iokit_services",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "registration": v740_reg,
            "haptics_probe_count": len(hap_probes),
            "rgb_probe_count": len(rgb_probes),
            "dt_haptics_miss_count": len(dt_haptics_misses),
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_backlight_v740(
    boot_lines: list[tuple[int, str, bytes]],
    require_off_wake: bool = False,
    require_fade: bool = False,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    registered: dict[str, Any] | None = None
    observed_sinks: list[int] = []
    selftest_steps: list[dict[str, Any]] = []
    wled_samples: list[dict[str, Any]] = []
    set_props: list[dict[str, Any]] = []

    saw_zero_duty_off = False
    off_to_wake_count = 0
    fade_count = 0
    in_off_state = False

    for line_no, text, _ in boot_lines:
        m_reg = RE_BL_REGISTERED.search(text)
        if m_reg:
            registered = {
                "service": m_reg.group(1),
                "range_min": int(m_reg.group(2)),
                "range_max": int(m_reg.group(3)),
                "value": int(m_reg.group(4)),
                "ceiling": int(m_reg.group(5)),
                "min_duty": int(m_reg.group(6)),
                "epoch": int(m_reg.group(7)),
            }
            evidence.append(_ev(line_no, text))
            continue

        m_ref = RE_BL_PREPARE_REFUSED.search(text)
        if m_ref:
            regressions.append(
                f"AppleARMBacklight prepare refused (sinks={m_ref.group(4)} mod={m_ref.group(5)} "
                f"fault={m_ref.group(2)}) at line {line_no}"
            )
            evidence.append(_ev(line_no, text))
            continue

        if RE_BL_SELFTEST_FAILED.search(text):
            regressions.append(f"AppleARMBacklight selftest failed at line {line_no}")
            evidence.append(_ev(line_no, text))
            continue

        m_st = RE_BL_SELFTEST_STEP.search(text)
        if m_st:
            step = {
                "line": line_no,
                "kind": m_st.group(1),
                "target": int(m_st.group(2)),
                "res": int(m_st.group(3)),
                "duty0": int(m_st.group(4)),
                "duty1": int(m_st.group(5)),
                "fault": int(m_st.group(6)),
                "enabled": int(m_st.group(7)),
                "sinks": int(m_st.group(8)),
                "modulators": int(m_st.group(9)),
                "poison": int(m_st.group(10)),
            }
            selftest_steps.append(step)
            observed_sinks.append(step["sinks"])
            evidence.append(_ev(line_no, text))
            if step["sinks"] not in (3, 7):
                regressions.append(
                    f"backlight selftest {step['kind']} invalid sinks={step['sinks']} (expected 3 or 7) at line {line_no}"
                )
            if step["modulators"] != 3 or step["fault"] != 0 or step["enabled"] != 1 or step["poison"] != 0:
                regressions.append(
                    f"backlight selftest {step['kind']} unhealthy hw state at line {line_no}"
                )
            if step["duty0"] != step["duty1"]:
                regressions.append(
                    f"backlight selftest {step['kind']} duty mismatch {step['duty0']}!={step['duty1']} at line {line_no}"
                )
            continue

        m_wled = RE_WLED_SAMPLE.search(text)
        if m_wled:
            sample = {
                "line": line_no,
                "state": int(m_wled.group(3)),
                "fault": int(m_wled.group(4)),
                "enabled": int(m_wled.group(5)),
                "sinks": int(m_wled.group(6)),
                "modulators": int(m_wled.group(7)),
                "duty0": int(m_wled.group(8)),
                "duty1": int(m_wled.group(9)),
            }
            wled_samples.append(sample)
            observed_sinks.append(sample["sinks"])
            evidence.append(_ev(line_no, text))
            if sample["sinks"] not in (3, 7):
                regressions.append(
                    f"WLED sample invalid sinks={sample['sinks']} (expected 3 or 7) at line {line_no}"
                )
            if sample["fault"] != 0 or sample["enabled"] != 1 or sample["modulators"] != 3:
                regressions.append(
                    f"WLED sample unhealthy state fault={sample['fault']} en={sample['enabled']} "
                    f"mod={sample['modulators']} at line {line_no}"
                )
            if sample["duty0"] != sample["duty1"]:
                regressions.append(
                    f"WLED sample duty mismatch {sample['duty0']}!={sample['duty1']} at line {line_no}"
                )
            continue

        m_sp = RE_BL_SET_PROPS.search(text)
        if m_sp:
            rec = {
                "line": line_no,
                "brightness": int(m_sp.group(1)),
                "mapped_duty": int(m_sp.group(2)),
                "level": int(m_sp.group(3)),
                "has_level": int(m_sp.group(4)),
                "fade_q16": int(m_sp.group(5)),
                "rc": int(m_sp.group(6), 16),
                "duty0": int(m_sp.group(7)),
                "duty1": int(m_sp.group(8)),
                "fault": int(m_sp.group(9)),
                "poison": int(m_sp.group(10)),
            }
            set_props.append(rec)
            evidence.append(_ev(line_no, text))
            if rec["rc"] != 0 or rec["fault"] != 0 or rec["poison"] != 0:
                regressions.append(
                    f"AppleARMBacklight setProperties error rc=0x{rec['rc']:x} "
                    f"fault={rec['fault']} poison={rec['poison']} at line {line_no}"
                )
            elif rec["duty0"] != rec["duty1"]:
                regressions.append(
                    f"AppleARMBacklight setProperties duty mismatch {rec['duty0']}!={rec['duty1']} at line {line_no}"
                )
            else:
                if rec["fade_q16"] > 0:
                    fade_count += 1
                if rec["brightness"] == 0 and rec["mapped_duty"] == 0 and rec["duty0"] == 0:
                    saw_zero_duty_off = True
                    in_off_state = True
                elif rec["brightness"] > 0 and rec["duty0"] > 0 and in_off_state:
                    off_to_wake_count += 1
                    in_off_state = False

    if registered is None:
        regressions.append("missing 'SWEET BACKLIGHT: AppleARMBacklight registered' line")
    if not observed_sinks:
        regressions.append("missing WLED/selftest sinks telemetry to verify sinks=7/3 contract")
    if require_off_wake and (not saw_zero_duty_off or off_to_wake_count < 1):
        regressions.append(
            f"Tier-A zero-duty off/wake cycle incomplete (off={saw_zero_duty_off}, wakes={off_to_wake_count})"
        )
    if require_fade and fade_count < 1:
        regressions.append("missing bounded FadePeriod (fade>0) setProperties observation")

    return {
        "name": "backlight_v740",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "registered": registered is not None,
            "range_max": registered["range_max"] if registered else None,
            "ceiling": registered["ceiling"] if registered else None,
            "observed_sinks": sorted(set(observed_sinks)),
            "sinks7_accepted": 7 in observed_sinks and registered is not None,
            "sinks_accepted": bool(observed_sinks) and all(s in (3, 7) for s in observed_sinks) and registered is not None,
            "selftest_steps": len(selftest_steps),
            "wled_samples": len(wled_samples),
            "set_properties_count": len(set_props),
            "fade_transitions": fade_count,
            "zero_duty_off_observed": saw_zero_duty_off,
            "off_to_wake_transitions": off_to_wake_count,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_sweet_battery_v740(
    boot_lines: list[tuple[int, str, bytes]],
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    measured_samples: list[dict[str, Any]] = []
    smb2_samples: list[dict[str, Any]] = []
    inhibit_full_verified = False

    for line_no, text, _ in boot_lines:
        m_bat = RE_BATTERY_MAIN.search(text)
        if m_bat:
            source = m_bat.group(1)
            rec = {
                "line": line_no,
                "source": source,
                "percent": int(m_bat.group(2)),
                "mv": int(m_bat.group(3)),
                "ma": int(m_bat.group(4)),
                "current_valid": int(m_bat.group(5)),
                "temperature": int(m_bat.group(6)),
                "temp_valid": int(m_bat.group(7)),
                "external": int(m_bat.group(8)),
                "charging": int(m_bat.group(9)),
                "full": int(m_bat.group(10)),
                "usb": int(m_bat.group(11), 16),
                "st1": int(m_bat.group(12), 16),
                "st2": int(m_bat.group(13), 16),
                "rev": int(m_bat.group(14)),
                "ibat_raw": int(m_bat.group(15), 16),
            }
            if "PMI8998 FG3" in source:
                measured_samples.append(rec)
                evidence.append(_ev(line_no, text))
                st_bits = rec["st1"] & 0x7
                hard_err = (rec["st2"] & LILAC_SMB2_HARD_ERROR_MASK) != 0
                # v740 lilac_charge_full_v2 contract:
                # external && !hard_err && (st==5 || (st==6 && percent>=99)) => full==1
                expected_full = (
                    rec["external"] == 1
                    and not hard_err
                    and (st_bits == 5 or (st_bits == 6 and rec["percent"] >= 99))
                )
                if st_bits == 6 and rec["external"] == 1 and not hard_err and rec["percent"] >= 99:
                    if rec["full"] == 1:
                        inhibit_full_verified = True
                    else:
                        regressions.append(
                            f"SweetBattery INHIBIT_CHARGE regression: st1=0x{rec['st1']:02x} "
                            f"percent={rec['percent']}% external=1 st2=0x{rec['st2']:02x} "
                            f"reported full=0 (expected full=1) at line {line_no}"
                        )
                elif expected_full and rec["full"] != 1:
                    regressions.append(
                        f"SweetBattery full flag mismatch: st1=0x{rec['st1']:02x} "
                        f"percent={rec['percent']}% expected full=1 got full={rec['full']} at line {line_no}"
                    )
                elif not expected_full and rec["full"] == 1:
                    regressions.append(
                        f"SweetBattery false full=1: st1=0x{rec['st1']:02x} "
                        f"st2=0x{rec['st2']:02x} percent={rec['percent']}% at line {line_no}"
                    )
            continue

        m_smb2 = RE_BATTERY_SMB2.search(text)
        if m_smb2:
            rec = {
                "line": line_no,
                "st3": f"0x{m_smb2.group(1).lower()}",
                "st4": f"0x{m_smb2.group(2).lower()}",
                "st7": f"0x{m_smb2.group(3).lower()}",
                "cfg2": f"0x{m_smb2.group(4).lower()}",
            }
            smb2_samples.append(rec)
            evidence.append(_ev(line_no, text))

    if not measured_samples:
        regressions.append("missing measured 'SWEET BATTERY: PMI8998 FG3 / measured MSOC' line")
    if not smb2_samples:
        regressions.append("missing 'SWEET BATTERY SMB2: st3=... st4=... st7=... cfg2=...' 4-register line")

    latest_bat = measured_samples[-1] if measured_samples else None
    latest_smb2 = smb2_samples[-1] if smb2_samples else None

    return {
        "name": "sweet_battery_v740",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "measured_count": len(measured_samples),
            "smb2_diag_count": len(smb2_samples),
            "inhibit_charge_full1_verified": inhibit_full_verified,
            "latest_percent": latest_bat["percent"] if latest_bat else None,
            "latest_st1": f"0x{latest_bat['st1']:02x}" if latest_bat else None,
            "latest_st2": f"0x{latest_bat['st2']:02x}" if latest_bat else None,
            "latest_full": latest_bat["full"] if latest_bat else None,
            "latest_smb2": (
                {k: latest_smb2[k] for k in ("st3", "st4", "st7", "cfg2")}
                if latest_smb2
                else None
            ),
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_touch_rmi4_v740(
    boot_lines: list[tuple[int, str, bytes]],
    allow_idle_skip_off: bool = False,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    fastboot_skipped = False
    debug_sweep_lines: list[int] = []
    v740_telem: dict[str, int] | None = None
    func_ready: dict[str, Any] | None = None

    for line_no, text, _ in boot_lines:
        if RE_RMI4_FASTBOOT_SKIP.search(text):
            fastboot_skipped = True
            evidence.append(_ev(line_no, text))
            continue
        if RE_RMI4_DEBUG_SWEEP.search(text):
            debug_sweep_lines.append(line_no)
            if len(debug_sweep_lines) <= 5:
                evidence.append(_ev(line_no, text))
            continue
        m_tel = RE_RMI4_V740_TELEM.search(text)
        if m_tel:
            v740_telem = {
                "poll_ms": int(m_tel.group(1)),
                "idle_skip": int(m_tel.group(2)),
                "hb_skip": int(m_tel.group(3)),
            }
            evidence.append(_ev(line_no, text))
            continue
        m_fn = RE_RMI4_FUNC_READY.search(text)
        if m_fn:
            func_ready = {
                "function": f"F{m_fn.group(1)}",
                "page": int(m_fn.group(2)),
                "max": f"{m_fn.group(3)}x{m_fn.group(4)}",
                "obj": int(m_fn.group(5)),
                "bytes": int(m_fn.group(6)),
            }
            evidence.append(_ev(line_no, text))
            continue
        if RE_RMI4_FATAL.search(text):
            regressions.append(f"RMI4 fatal error at line {line_no}: {text}")
            evidence.append(_ev(line_no, text))

    if not fastboot_skipped:
        regressions.append("missing 'SWEET RMI4: fast-boot sweep skipped (sweetrmi4dbg=0)'")
    if debug_sweep_lines:
        regressions.append(
            f"1,042x RMI4 debug sweep NOT skipped: found {len(debug_sweep_lines)} debug sweep lines "
            f"(first at line {debug_sweep_lines[0]})"
        )
    if v740_telem is None:
        regressions.append("missing 'SWEET RMI4: v740 poll_ms=... idle_skip=... hb_skip=...' telemetry")
    else:
        if not (5 <= v740_telem["poll_ms"] <= 20):
            regressions.append(f"RMI4 poll_ms={v740_telem['poll_ms']} out of bounded range [5, 20]")
        if not allow_idle_skip_off and v740_telem["idle_skip"] != 1:
            regressions.append(f"RMI4 GPIO125 idle_skip={v740_telem['idle_skip']} (expected 1)")
        if not (1 <= v740_telem["hb_skip"] <= 64):
            regressions.append(f"RMI4 hb_skip={v740_telem['hb_skip']} out of bounded range [1, 64]")
    if func_ready is None:
        regressions.append("missing 'SWEET RMI4: F12/F11 page=...' touch controller ready line")

    est_hz: float | None = None
    if v740_telem is not None:
        # Active touch period ~= poll_ms + 1.8 ms (I2C transfer + 3x200us delay)
        est_hz = round(1000.0 / (v740_telem["poll_ms"] + 1.8), 1)

    return {
        "name": "touch_rmi4_v740",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "fast_boot_sweep_skipped": fastboot_skipped,
            "debug_sweep_line_count": len(debug_sweep_lines),
            "poll_ms": v740_telem["poll_ms"] if v740_telem else None,
            "idle_skip": v740_telem["idle_skip"] if v740_telem else None,
            "hb_skip": v740_telem["hb_skip"] if v740_telem else None,
            "estimated_active_hz": est_hz,
            "controller_ready": func_ready is not None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }



# ---------------------------------------------------------------------------
# Mode 3: v741 checks (F1 Display Sleep/Wake WLED sync + F2 Hall live poll)
# ---------------------------------------------------------------------------

def check_display_bl_sync_v741(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    require_cycle: bool = False,
    allow_bypass: bool = False,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    blsync_bypassed = False
    display_off_lines: list[int] = []
    display_on_lines: list[int] = []
    sync_events: list[dict[str, Any]] = []
    sleep_sync_ok = 0
    wake_sync_ok = 0
    uncertain_events = 0
    max_sleeps = 0
    max_wakes = 0
    max_faults = 0
    prev_sleeps = 0
    prev_wakes = 0

    for line_no, text, _ in boot_lines:
        if RE_CMDLINE_BLSYNC_OFF.search(text):
            blsync_bypassed = True
            evidence.append(_ev(line_no, text))
            if not allow_bypass:
                regressions.append(
                    f"v741 F1 display-WLED sync bypassed via 'sweetblsync=0' at line {line_no}"
                )

        m_disp = RE_FB_DISPLAY_POWER.search(text)
        if m_disp:
            if m_disp.group(1) == "off":
                display_off_lines.append(line_no)
            else:
                display_on_lines.append(line_no)
            evidence.append(_ev(line_no, text))
            continue

        m_sync = RE_FB_BL_SYNC.search(text)
        if m_sync:
            rec = {
                "line": line_no,
                "off": int(m_sync.group(1)),
                "rc": int(m_sync.group(2)),
                "duty": int(m_sync.group(3)),
                "sleeps": int(m_sync.group(4)),
                "wakes": int(m_sync.group(5)),
                "faults": int(m_sync.group(6)),
            }
            sync_events.append(rec)
            evidence.append(_ev(line_no, text))

            if rec["sleeps"] > max_sleeps:
                max_sleeps = rec["sleeps"]
            if rec["wakes"] > max_wakes:
                max_wakes = rec["wakes"]
            if rec["faults"] > max_faults:
                max_faults = rec["faults"]

            if rec["off"] not in (0, 1):
                regressions.append(f"SWEET FB BL SYNC invalid off={rec['off']} at line {line_no}")
                continue

            if rec["rc"] != 0:
                if rec["rc"] == -3:
                    uncertain_events += 1
                regressions.append(
                    f"SWEET FB BL SYNC error rc={rec['rc']} faults={rec['faults']} at line {line_no}"
                )
                continue

            if rec["faults"] != 0:
                regressions.append(
                    f"SWEET FB BL SYNC nonzero faults={rec['faults']} at line {line_no}"
                )

            if rec["sleeps"] < prev_sleeps or rec["wakes"] < prev_wakes:
                regressions.append(
                    f"SWEET FB BL SYNC non-monotonic counters sleeps={rec['sleeps']} "
                    f"wakes={rec['wakes']} at line {line_no}"
                )

            if rec["off"] == 1:
                if rec["duty"] != 0:
                    regressions.append(
                        f"SWEET FB BL SYNC sleep expected Tier-A duty=0, got duty={rec['duty']} at line {line_no}"
                    )
                elif rec["sleeps"] < 1:
                    regressions.append(
                        f"SWEET FB BL SYNC sleep commit expected sleeps>=1, got {rec['sleeps']} at line {line_no}"
                    )
                else:
                    sleep_sync_ok += 1
            else:
                if not (V741_BL_MIN_DUTY <= rec["duty"] <= V741_BL_MAX_CEILING):
                    regressions.append(
                        f"SWEET FB BL SYNC wake duty={rec['duty']} out of "
                        f"[{V741_BL_MIN_DUTY}, {V741_BL_MAX_CEILING}] at line {line_no}"
                    )
                elif rec["wakes"] < 1:
                    regressions.append(
                        f"SWEET FB BL SYNC wake commit expected wakes>=1, got {rec['wakes']} at line {line_no}"
                    )
                else:
                    wake_sync_ok += 1

            prev_sleeps = max(prev_sleeps, rec["sleeps"])
            prev_wakes = max(prev_wakes, rec["wakes"])

    cycle_verified = sleep_sync_ok >= 1 and wake_sync_ok >= 1
    if require_cycle:
        if not display_off_lines or not display_on_lines:
            regressions.append(
                f"v741 F1 require_cycle missing display power transitions "
                f"(off={len(display_off_lines)}, on={len(display_on_lines)})"
            )
        if not cycle_verified:
            regressions.append(
                f"v741 F1 sleep/wake WLED sync cycle incomplete "
                f"(sleep_ok={sleep_sync_ok}, wake_ok={wake_sync_ok})"
            )

    return {
        "name": "display_bl_sync_v741",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "blsync_bypassed": blsync_bypassed,
            "display_off_events": len(display_off_lines),
            "display_on_events": len(display_on_lines),
            "sync_events": len(sync_events),
            "sleep_sync_ok": sleep_sync_ok,
            "wake_sync_ok": wake_sync_ok,
            "max_sleeps": max_sleeps,
            "max_wakes": max_wakes,
            "max_faults": max_faults,
            "uncertain_events": uncertain_events,
            "sleep_wake_cycle_verified": cycle_verified,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_revid_v751(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    min_valid_domains: int = 1,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    revid_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0
    max_domains_seen = 0
    domains_seen_union = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(14) is not None:
            rv_val = int(m_reg.group(14))
            revid_registered = rv_val == 1
            evidence.append(_ev(line_no, text))
            if rv_val != 1:
                regressions.append(
                    f"v751 F1 REVID registration failed: revid={rv_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_REVID_OFF.search(text) and "SWEET REVID V751:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET REVID V751:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET REVID V751:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET REVID V751 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_REVID_V751_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_REVID_V751_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v751 F1 REVID fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_REVID_V751_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v751 F1 REVID error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_REVID_V751_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET REVID V751 line at line {line_no}")
            continue

        mask = int(m_ok.group(1))
        pm_str = m_ok.group(2)
        pmi_str = m_ok.group(3)
        pm8005_str = m_ok.group(4)
        poll = int(m_ok.group(5))

        rec = {
            "line": line_no,
            "mask": mask,
            "pm": pm_str,
            "pmi": pmi_str,
            "pm8005": pm8005_str,
            "poll": poll,
        }
        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

        if mask < 1 or mask > 7:
            inv_total += 1
            regressions.append(f"SWEET REVID V751 invalid mask={mask} at line {line_no}")
        else:
            domains_seen_union |= mask
            dom_cnt = bin(mask).count("1")
            max_domains_seen = max(max_domains_seen, dom_cnt)
            if dom_cnt < min_valid_domains:
                regressions.append(
                    f"SWEET REVID V751 domain count {dom_cnt} < min {min_valid_domains} at line {line_no}"
                )
            for bit, name, val_s in ((1, "pm", pm_str), (2, "pmi", pmi_str), (4, "pm8005", pm8005_str)):
                if mask & bit:
                    mf = RE_REVID_V751_FIELD.match(val_s)
                    if not mf:
                        inv_total += 1
                        regressions.append(
                            f"SWEET REVID V751 malformed {name}={val_s} at line {line_no}"
                        )
                    else:
                        ptype = int(mf.group(5), 16)
                        psub = int(mf.group(6), 16)
                        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
                            inv_total += 1
                            regressions.append(
                                f"SWEET REVID V751 invalid {name} ptype=0x{ptype:02x} psub=0x{psub:02x} at line {line_no}"
                            )
                elif val_s != "na":
                    inv_total += 1
                    regressions.append(
                        f"SWEET REVID V751 unexpected {name}={val_s} when mask={mask} at line {line_no}"
                    )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET REVID V751 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetrevid=0 set in boot-args but missing "
                "'SWEET REVID V751: bypassed=1 arg=sweetrevid=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v751 F1 REVID bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetrevid=0 active"
            )
        if not allow_bypass:
            regressions.append("v751 F1 REVID bypassed via 'sweetrevid=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET REVID V751: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "revid_v751",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "revid_registered": revid_registered,
            "revid_bypassed": bypassed,
            "cmdline_sweetrevid_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "max_domains_seen": max_domains_seen,
            "domains_seen_mask": domains_seen_union,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_bcl_v752(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    bcl_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0
    lmh_seen_count = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(15) is not None:
            bcl_val = int(m_reg.group(15))
            bcl_registered = bcl_val == 1
            evidence.append(_ev(line_no, text))
            if bcl_val != 1:
                regressions.append(
                    f"v752 F1 BCL registration failed: bcl={bcl_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_BCL_OFF.search(text) and "SWEET BCL V752:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET BCL V752:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET BCL V752:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET BCL V752 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_BCL_V752_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_BCL_V752_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v752 F1 BCL fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_BCL_V752_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v752 F1 BCL error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_BCL_V752_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET BCL V752 line at line {line_no}")
            continue

        en_val = int(m_ok.group(1))
        ptype = int(m_ok.group(2), 16)
        psub = int(m_ok.group(3), 16)
        sts1 = m_ok.group(4)
        rt_sts = m_ok.group(5)
        cfg_hex = m_ok.group(6)
        vbat_str = m_ok.group(7)
        ibat_ma = int(m_ok.group(8))
        vmin_str = m_ok.group(9)
        imax_ma = int(m_ok.group(10))
        lmh_str = m_ok.group(11)
        poll = int(m_ok.group(12))

        vbat_mv: int | None = None
        if vbat_str != "na":
            mv = RE_BCL_V752_MV.match(vbat_str)
            if not mv:
                inv_total += 1
                regressions.append(f"SWEET BCL V752 malformed vbat={vbat_str} at line {line_no}")
            else:
                vbat_mv = int(mv.group(1))
                if vbat_mv < 1000 or vbat_mv > 6000:
                    oob_total += 1
                    regressions.append(f"SWEET BCL V752 oob vbat={vbat_mv}mv at line {line_no}")

        vmin_mv: int | None = None
        if vmin_str != "na":
            mv = RE_BCL_V752_MV.match(vmin_str)
            if not mv:
                inv_total += 1
                regressions.append(f"SWEET BCL V752 malformed vmin={vmin_str} at line {line_no}")
            else:
                vmin_mv = int(mv.group(1))
                if vmin_mv < 1000 or vmin_mv > 6000:
                    oob_total += 1
                    regressions.append(f"SWEET BCL V752 oob vmin={vmin_mv}mv at line {line_no}")

        if en_val not in (0, 1):
            inv_total += 1
            regressions.append(f"SWEET BCL V752 invalid en={en_val} at line {line_no}")
        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET BCL V752 invalid ptype=0x{ptype:02x} psub=0x{psub:02x} at line {line_no}"
            )
        if lmh_str != "na":
            ml = RE_BCL_V752_LMH.match(lmh_str)
            if not ml:
                inv_total += 1
                regressions.append(f"SWEET BCL V752 malformed lmh={lmh_str} at line {line_no}")
            else:
                lmh_pt = int(ml.group(1), 16)
                lmh_ps = int(ml.group(2), 16)
                if lmh_pt in (0x00, 0xFF) or lmh_ps in (0x00, 0xFF):
                    inv_total += 1
                    regressions.append(
                        f"SWEET BCL V752 invalid lmh ptype=0x{lmh_pt:02x} psub=0x{lmh_ps:02x} at line {line_no}"
                    )
                else:
                    lmh_seen_count += 1

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET BCL V752 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)

        rec = {
            "line": line_no,
            "en": en_val,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "sts": f"{sts1}/{rt_sts}",
            "cfg": cfg_hex,
            "vbat": vbat_str,
            "vbat_mv": vbat_mv,
            "ibat_ma": ibat_ma,
            "vmin": vmin_str,
            "vmin_mv": vmin_mv,
            "imax_ma": imax_ma,
            "lmh": lmh_str,
            "poll": poll,
        }
        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetbcl=0 set in boot-args but missing "
                "'SWEET BCL V752: bypassed=1 arg=sweetbcl=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v752 F1 BCL bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetbcl=0 active"
            )
        if not allow_bypass:
            regressions.append("v752 F1 BCL bypassed via 'sweetbcl=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET BCL V752: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "bcl_v752",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "bcl_registered": bcl_registered,
            "bcl_bypassed": bypassed,
            "cmdline_sweetbcl_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "lmh_seen_count": lmh_seen_count,
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_typec_v753(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    typec_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0
    misc_seen_count = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(16) is not None:
            typec_val = int(m_reg.group(16))
            typec_registered = typec_val == 1
            evidence.append(_ev(line_no, text))
            if typec_val != 1:
                regressions.append(
                    f"v753 F1 TYPEC registration failed: typec={typec_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_TYPEC_OFF.search(text) and "SWEET TYPEC V753:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET TYPEC V753:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET TYPEC V753:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET TYPEC V753 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_TYPEC_V753_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_TYPEC_V753_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v753 F1 TYPEC fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_TYPEC_V753_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v753 F1 TYPEC error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_TYPEC_V753_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET TYPEC V753 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rt_hex = m_ok.group(3)
        cc_str = m_ok.group(4)
        mode_str = m_ok.group(5)
        apsd_str = m_ok.group(6)
        usbin_state = m_ok.group(7)
        icl_str = m_ok.group(8)
        st4_hex = m_ok.group(9)
        iclo_hex = m_ok.group(10)
        poll = int(m_ok.group(11))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET TYPEC V753 invalid ptype=0x{ptype:02x} psub=0x{psub:02x} at line {line_no}"
            )
        if cc_str not in TYPEC_V753_CC_VALID:
            inv_total += 1
            regressions.append(f"SWEET TYPEC V753 invalid cc={cc_str} at line {line_no}")
        if mode_str not in TYPEC_V753_MODE_VALID:
            inv_total += 1
            regressions.append(f"SWEET TYPEC V753 invalid mode={mode_str} at line {line_no}")
        if apsd_str not in TYPEC_V753_APSD_VALID:
            inv_total += 1
            regressions.append(f"SWEET TYPEC V753 invalid apsd={apsd_str} at line {line_no}")
        if usbin_state not in TYPEC_V753_USBIN_VALID:
            inv_total += 1
            regressions.append(f"SWEET TYPEC V753 invalid usbin_state={usbin_state} at line {line_no}")

        icl_ma: int | None = None
        if icl_str != "na":
            mm = RE_TYPEC_V753_MA.match(icl_str)
            if not mm:
                inv_total += 1
                regressions.append(f"SWEET TYPEC V753 malformed icl={icl_str} at line {line_no}")
            else:
                icl_ma = int(mm.group(1))
                if icl_ma > 6500:
                    oob_total += 1
                    regressions.append(f"SWEET TYPEC V753 oob icl={icl_ma}ma at line {line_no}")
                else:
                    misc_seen_count += 1

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET TYPEC V753 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)

        rec = {
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rt": rt_hex,
            "cc": cc_str,
            "mode": mode_str,
            "apsd": apsd_str,
            "usbin": f"{usbin_state}/{icl_str}",
            "usbin_state": usbin_state,
            "icl_ma": icl_ma,
            "st4": st4_hex,
            "iclo": iclo_hex,
            "poll": poll,
        }
        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweettypec=0 set in boot-args but missing "
                "'SWEET TYPEC V753: bypassed=1 arg=sweettypec=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v753 F1 TYPEC bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweettypec=0 active"
            )
        if not allow_bypass:
            regressions.append("v753 F1 TYPEC bypassed via 'sweettypec=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET TYPEC V753: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "typec_v753",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "typec_registered": typec_registered,
            "typec_bypassed": bypassed,
            "cmdline_sweettypec_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "misc_seen_count": misc_seen_count,
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_flash_v754(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    flash_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(17) is not None:
            flash_val = int(m_reg.group(17))
            flash_registered = flash_val == 1
            evidence.append(_ev(line_no, text))
            if flash_val != 1:
                regressions.append(
                    f"v754 F1 FLASH registration failed: flash={flash_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_FLASH_OFF.search(text) and "SWEET FLASH V754:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET FLASH V754:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET FLASH V754:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET FLASH V754 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_FLASH_V754_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_FLASH_V754_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v754 F1 FLASH fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_FLASH_V754_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v754 F1 FLASH error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_FLASH_V754_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET FLASH V754 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        st1_hex = m_ok.group(3)
        st2_hex = m_ok.group(4)
        st3_hex = m_ok.group(5)
        rt_hex = m_ok.group(6)
        mod_val = int(m_ok.group(7))
        ch_str = m_ok.group(8)
        flt_str = m_ok.group(9)
        state_str = m_ok.group(10)
        ires_hex = m_ok.group(11)
        strb0 = int(m_ok.group(12), 16)
        strb1 = int(m_ok.group(13), 16)
        strb2 = int(m_ok.group(14), 16)
        poll = int(m_ok.group(15))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET FLASH V754 invalid ptype=0x{ptype:02x} psub=0x{psub:02x} at line {line_no}"
            )
        if mod_val not in (0, 1):
            inv_total += 1
            regressions.append(f"SWEET FLASH V754 invalid mod={mod_val} at line {line_no}")
        if ch_str not in FLASH_V754_CH_VALID:
            inv_total += 1
            regressions.append(f"SWEET FLASH V754 invalid ch={ch_str} at line {line_no}")
        if flt_str not in FLASH_V754_FLT_VALID:
            inv_total += 1
            regressions.append(f"SWEET FLASH V754 invalid flt={flt_str} at line {line_no}")
        if state_str not in FLASH_V754_STATE_VALID:
            inv_total += 1
            regressions.append(f"SWEET FLASH V754 invalid state={state_str} at line {line_no}")
        if strb0 > 0xF or strb1 > 0xF or strb2 > 0xF:
            oob_total += 1
            regressions.append(
                f"SWEET FLASH V754 oob strb={strb0:x}/{strb1:x}/{strb2:x} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET FLASH V754 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)

        rec = {
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "st": f"{st1_hex}/{st2_hex}/{st3_hex}",
            "rt": rt_hex,
            "mod": mod_val,
            "ch": ch_str,
            "flt": flt_str,
            "state": state_str,
            "ires": ires_hex,
            "strb": f"{strb0:x}/{strb1:x}/{strb2:x}",
            "poll": poll,
        }
        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetflash=0 set in boot-args but missing "
                "'SWEET FLASH V754: bypassed=1 arg=sweetflash=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v754 F1 FLASH bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetflash=0 active"
            )
        if not allow_bypass:
            regressions.append("v754 F1 FLASH bypassed via 'sweetflash=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET FLASH V754: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "flash_v754",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "flash_registered": flash_registered,
            "flash_bypassed": bypassed,
            "cmdline_sweetflash_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_batif_v755(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    batif_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(18) is not None:
            batif_val = int(m_reg.group(18))
            batif_registered = batif_val == 1
            evidence.append(_ev(line_no, text))
            if batif_val != 1:
                regressions.append(
                    f"v755 F1 BATIF registration failed: batif={batif_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_BATIF_OFF.search(text) and "SWEET BATIF V755:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET BATIF V755:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET BATIF V755:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET BATIF V755 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_BATIF_V755_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_BATIF_V755_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v755 F1 BATIF fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_BATIF_V755_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v755 F1 BATIF error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_BATIF_V755_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET BATIF V755 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rt_hex = m_ok.group(3)
        pres_str = m_ok.group(4)
        alrt_str = m_ok.group(5)
        state_str = m_ok.group(6)
        ship_val = int(m_ok.group(7))
        ocp_en = int(m_ok.group(8))
        ocp_thr = int(m_ok.group(9), 16)
        lb_en = int(m_ok.group(10))
        lb_thr = int(m_ok.group(11), 16)
        fet_val = int(m_ok.group(12))
        msrc_str = m_ok.group(13)
        malg_val = int(m_ok.group(14), 16)
        poll = int(m_ok.group(15))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET BATIF V755 invalid ptype=0x{ptype:02x} psub=0x{psub:02x} at line {line_no}"
            )
        if pres_str not in BATIF_V755_PRES_VALID:
            inv_total += 1
            regressions.append(f"SWEET BATIF V755 invalid pres={pres_str} at line {line_no}")
        if alrt_str not in BATIF_V755_ALRT_VALID:
            inv_total += 1
            regressions.append(f"SWEET BATIF V755 invalid alrt={alrt_str} at line {line_no}")
        if state_str not in BATIF_V755_STATE_VALID:
            inv_total += 1
            regressions.append(f"SWEET BATIF V755 invalid state={state_str} at line {line_no}")
        if ship_val not in (0, 1):
            inv_total += 1
            regressions.append(f"SWEET BATIF V755 invalid ship={ship_val} at line {line_no}")
        if ocp_en not in (0, 1) or ocp_thr > 0x7:
            oob_total += 1
            regressions.append(f"SWEET BATIF V755 oob ocp={ocp_en}/{ocp_thr:x} at line {line_no}")
        if lb_en not in (0, 1) or lb_thr > 0xF:
            oob_total += 1
            regressions.append(f"SWEET BATIF V755 oob lb={lb_en}/{lb_thr:x} at line {line_no}")
        if fet_val not in (0, 1):
            inv_total += 1
            regressions.append(f"SWEET BATIF V755 invalid fet={fet_val} at line {line_no}")
        if msrc_str not in BATIF_V755_MSRC_VALID:
            inv_total += 1
            regressions.append(f"SWEET BATIF V755 invalid msrc={msrc_str} at line {line_no}")
        if malg_val > 0x7:
            oob_total += 1
            regressions.append(f"SWEET BATIF V755 oob malg={malg_val:x} at line {line_no}")

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET BATIF V755 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)

        rec = {
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rt": rt_hex,
            "pres": pres_str,
            "alrt": alrt_str,
            "state": state_str,
            "ship": ship_val,
            "ocp": f"{ocp_en}/{ocp_thr:x}",
            "lb": f"{lb_en}/{lb_thr:x}",
            "fet": fet_val,
            "msrc": msrc_str,
            "malg": f"{malg_val:x}",
            "poll": poll,
        }
        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetbatif=0 set in boot-args but missing "
                "'SWEET BATIF V755: bypassed=1 arg=sweetbatif=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v755 F1 BATIF bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetbatif=0 active"
            )
        if not allow_bypass:
            regressions.append("v755 F1 BATIF bypassed via 'sweetbatif=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET BATIF V755: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "batif_v755",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "batif_registered": batif_registered,
            "batif_bypassed": bypassed,
            "cmdline_sweetbatif_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_dcin_v756(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    dcin_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(19) is not None:
            dcin_val = int(m_reg.group(19))
            dcin_registered = dcin_val == 1
            evidence.append(_ev(line_no, text))
            if dcin_val != 1:
                regressions.append(
                    f"v756 F1 DCIN registration failed: dcin={dcin_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_DCIN_OFF.search(text) and "SWEET DCIN V756:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET DCIN V756:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET DCIN V756:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET DCIN V756 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_DCIN_V756_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_DCIN_V756_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v756 F1 DCIN fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_DCIN_V756_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v756 F1 DCIN error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_otg = RE_DCIN_V756_OK_OTG.search(text)
        m_na = RE_DCIN_V756_OK_NA.search(text) if not m_otg else None
        if not m_otg and not m_na:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET DCIN V756 line at line {line_no}")
            continue

        m_ok = m_otg or m_na
        assert m_ok is not None
        dcin_ptype = int(m_ok.group(1), 16)
        dcin_psub = int(m_ok.group(2), 16)
        dcin_rt = m_ok.group(3)
        dcin_in_hex = m_ok.group(4)
        dcin_in_str = m_ok.group(5)
        icl_ma = int(m_ok.group(6))
        aicl_val = int(m_ok.group(7))

        if dcin_ptype in (0x00, 0xFF) or dcin_psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET DCIN V756 invalid dcin={dcin_ptype:02x}/{dcin_psub:02x} at line {line_no}"
            )
        if dcin_in_str not in DCIN_V756_IN_STATE_VALID:
            inv_total += 1
            regressions.append(f"SWEET DCIN V756 invalid in state={dcin_in_str} at line {line_no}")
        if icl_ma > 6000:
            oob_total += 1
            regressions.append(f"SWEET DCIN V756 oob icl={icl_ma}mA at line {line_no}")
        if aicl_val not in (0, 1):
            inv_total += 1
            regressions.append(f"SWEET DCIN V756 invalid aicl={aicl_val} at line {line_no}")

        if m_otg:
            otg_ptype = int(m_otg.group(8), 16)
            otg_psub = int(m_otg.group(9), 16)
            otg_rt = m_otg.group(10)
            otg_st_hex = m_otg.group(11)
            otg_st_str = m_otg.group(12)
            otg_cmd = int(m_otg.group(13))
            otg_ilim = int(m_otg.group(14))
            poll = int(m_otg.group(15))
            if otg_ptype in (0x00, 0xFF) or otg_psub in (0x00, 0xFF):
                inv_total += 1
                regressions.append(
                    f"SWEET DCIN V756 invalid otg={otg_ptype:02x}/{otg_psub:02x} at line {line_no}"
                )
            if otg_st_str not in DCIN_V756_OTG_STATE_VALID:
                inv_total += 1
                regressions.append(f"SWEET DCIN V756 invalid otg st={otg_st_str} at line {line_no}")
            if otg_cmd not in (0, 1):
                inv_total += 1
                regressions.append(f"SWEET DCIN V756 invalid otg cmd={otg_cmd} at line {line_no}")
            if otg_ilim < 250 or otg_ilim > 2000:
                oob_total += 1
                regressions.append(f"SWEET DCIN V756 oob otg ilim={otg_ilim}mA at line {line_no}")
            rec = {
                "line": line_no,
                "dcin": f"{dcin_ptype:02x}/{dcin_psub:02x}",
                "dcin_rt": dcin_rt,
                "in": f"{dcin_in_hex}/{dcin_in_str}",
                "icl_ma": icl_ma,
                "aicl": aicl_val,
                "otg_valid": True,
                "otg": f"{otg_ptype:02x}/{otg_psub:02x}",
                "otg_rt": otg_rt,
                "otg_st": f"{otg_st_hex}/{otg_st_str}",
                "cmd": otg_cmd,
                "ilim_ma": otg_ilim,
                "poll": poll,
            }
        else:
            assert m_na is not None
            poll = int(m_na.group(8))
            rec = {
                "line": line_no,
                "dcin": f"{dcin_ptype:02x}/{dcin_psub:02x}",
                "dcin_rt": dcin_rt,
                "in": f"{dcin_in_hex}/{dcin_in_str}",
                "icl_ma": icl_ma,
                "aicl": aicl_val,
                "otg_valid": False,
                "otg": "na",
                "poll": poll,
            }

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET DCIN V756 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetdcin=0 set in boot-args but missing "
                "'SWEET DCIN V756: bypassed=1 arg=sweetdcin=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v756 F1 DCIN bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetdcin=0 active"
            )
        if not allow_bypass:
            regressions.append("v756 F1 DCIN bypassed via 'sweetdcin=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET DCIN V756: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "dcin_v756",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "dcin_registered": dcin_registered,
            "dcin_bypassed": bypassed,
            "cmdline_sweetdcin_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_chgr_v757(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    chgr_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(20) is not None:
            chgr_val = int(m_reg.group(20))
            chgr_registered = chgr_val == 1
            evidence.append(_ev(line_no, text))
            if chgr_val != 1:
                regressions.append(
                    f"v757 F1 CHGR registration failed: chgr={chgr_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_CHGR_OFF.search(text) and "SWEET CHGR V757:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET CHGR V757:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET CHGR V757:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET CHGR V757 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_CHGR_V757_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_CHGR_V757_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v757 F1 CHGR fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_CHGR_V757_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v757 F1 CHGR error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_CHGR_V757_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET CHGR V757 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rt = m_ok.group(3)
        st_hex = m_ok.group(4)
        st_str = m_ok.group(5)
        temp_str = m_ok.group(6)
        err_str = m_ok.group(7)
        en_val = int(m_ok.group(8))
        fcc_ma = int(m_ok.group(9))
        fv_mv = int(m_ok.group(10))
        poll = int(m_ok.group(11))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET CHGR V757 invalid ptype/psub={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if st_str not in CHGR_V757_STATE_VALID:
            inv_total += 1
            regressions.append(f"SWEET CHGR V757 invalid st={st_str} at line {line_no}")
        if temp_str not in CHGR_V757_TEMP_VALID:
            inv_total += 1
            regressions.append(f"SWEET CHGR V757 invalid temp={temp_str} at line {line_no}")
        if err_str not in CHGR_V757_ERR_VALID:
            inv_total += 1
            regressions.append(f"SWEET CHGR V757 invalid err={err_str} at line {line_no}")
        if en_val not in (0, 1):
            inv_total += 1
            regressions.append(f"SWEET CHGR V757 invalid en={en_val} at line {line_no}")
        if fcc_ma > 4500:
            oob_total += 1
            regressions.append(f"SWEET CHGR V757 oob fcc={fcc_ma}mA at line {line_no}")
        if fv_mv < 3487 or fv_mv > 4920:
            oob_total += 1
            regressions.append(f"SWEET CHGR V757 oob fv={fv_mv}mV at line {line_no}")
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET CHGR V757 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rt": rt,
            "st": f"{st_hex}/{st_str}",
            "temp": temp_str,
            "err": err_str,
            "en": en_val,
            "fcc_ma": fcc_ma,
            "fv_mv": fv_mv,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetchgr=0 set in boot-args but missing "
                "'SWEET CHGR V757: bypassed=1 arg=sweetchgr=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v757 F1 CHGR bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetchgr=0 active"
            )
        if not allow_bypass:
            regressions.append("v757 F1 CHGR bypassed via 'sweetchgr=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET CHGR V757: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "chgr_v757",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "chgr_registered": chgr_registered,
            "chgr_bypassed": bypassed,
            "cmdline_sweetchgr_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_rradc_v758(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    rradc_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(21) is not None:
            rradc_val = int(m_reg.group(21))
            rradc_registered = rradc_val == 1
            evidence.append(_ev(line_no, text))
            if rradc_val != 1:
                regressions.append(
                    f"v758 F1 RRADC registration failed: rradc={rradc_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_RRADC_OFF.search(text) and "SWEET RRADC V758:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET RRADC V758:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET RRADC V758:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET RRADC V758 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_RRADC_V758_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_RRADC_V758_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v758 F1 RRADC fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_RRADC_V758_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v758 F1 RRADC error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_RRADC_V758_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET RRADC V758 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        en_hex = m_ok.group(3)
        st_hex = m_ok.group(4)
        rt_hex = m_ok.group(5)
        uv_str = m_ok.group(6)
        ui_str = m_ok.group(7)
        die_str = m_ok.group(8)
        chg_str = m_ok.group(9)
        skin_str = m_ok.group(10)
        poll = int(m_ok.group(11))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET RRADC V758 invalid ptype/psub={ptype:02x}/{psub:02x} at line {line_no}"
            )

        uv_mv: int | None = None
        if uv_str != "na":
            uv_mv = int(uv_str[:-2])
            if uv_mv > 20000:
                oob_total += 1
                regressions.append(f"SWEET RRADC V758 oob uv={uv_str} at line {line_no}")

        ui_ma: int | None = None
        if ui_str != "na":
            ui_ma = int(ui_str[:-2])
            if ui_ma > 5000:
                oob_total += 1
                regressions.append(f"SWEET RRADC V758 oob ui={ui_str} at line {line_no}")

        die_dc: int | None = None
        if die_str != "na":
            die_dc = int(die_str[:-2])
            if die_dc < -500 or die_dc > 1600:
                oob_total += 1
                regressions.append(f"SWEET RRADC V758 oob die={die_str} at line {line_no}")

        chg_dc: int | None = None
        if chg_str != "na":
            chg_dc = int(chg_str[:-2])
            if chg_dc < -500 or chg_dc > 1600:
                oob_total += 1
                regressions.append(f"SWEET RRADC V758 oob chg={chg_str} at line {line_no}")

        skin_dc: int | None = None
        if skin_str != "na":
            skin_dc = int(skin_str[:-2])
            if skin_dc < -500 or skin_dc > 1600:
                oob_total += 1
                regressions.append(f"SWEET RRADC V758 oob skin={skin_str} at line {line_no}")

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET RRADC V758 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "en": en_hex,
            "st": st_hex,
            "rt": rt_hex,
            "uv_mv": uv_mv,
            "ui_ma": ui_ma,
            "die_dc": die_dc,
            "chg_dc": chg_dc,
            "skin_dc": skin_dc,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetrradc=0 set in boot-args but missing "
                "'SWEET RRADC V758: bypassed=1 arg=sweetrradc=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v758 F1 RRADC bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetrradc=0 active"
            )
        if not allow_bypass:
            regressions.append("v758 F1 RRADC bypassed via 'sweetrradc=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET RRADC V758: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "rradc_v758",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "rradc_registered": rradc_registered,
            "rradc_bypassed": bypassed,
            "cmdline_sweetrradc_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


PON_V759_VALID_KEY_TOKENS = frozenset({"pwr", "vol", "cbl", "rbk", "cbk"})


def check_pon_v759(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pon_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(22) is not None:
            pon_val = int(m_reg.group(22))
            pon_registered = pon_val == 1
            evidence.append(_ev(line_no, text))
            if pon_val != 1:
                regressions.append(
                    f"v759 F1 PON registration failed: pon={pon_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PON_OFF.search(text) and "SWEET PON V759:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PON V759:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PON V759:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PON V759 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PON_V759_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PON_V759_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v759 F1 PON fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PON_V759_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v759 F1 PON error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PON_V759_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PON V759 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rt_hex = m_ok.group(3)
        pon_hex = m_ok.group(4)
        warm_hex = m_ok.group(5)
        poff_hex = m_ok.group(6)
        flt_hex = m_ok.group(7)
        off_hex = m_ok.group(8)
        keys_str = m_ok.group(9)
        poll = int(m_ok.group(10))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET PON V759 invalid ptype/psub={ptype:02x}/{psub:02x} at line {line_no}"
            )

        if keys_str != "none":
            parts = keys_str.split("+")
            if any(p not in PON_V759_VALID_KEY_TOKENS for p in parts) or len(parts) != len(set(parts)):
                inv_total += 1
                regressions.append(
                    f"SWEET PON V759 invalid keys={keys_str} at line {line_no}"
                )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PON V759 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rt": rt_hex,
            "pon": pon_hex,
            "warm": warm_hex,
            "poff": poff_hex,
            "flt": flt_hex,
            "off": off_hex,
            "keys": keys_str,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpon=0 set in boot-args but missing "
                "'SWEET PON V759: bypassed=1 arg=sweetpon=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v759 F1 PON bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpon=0 active"
            )
        if not allow_bypass:
            regressions.append("v759 F1 PON bypassed via 'sweetpon=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PON V759: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pon_v759",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pon_registered": pon_registered,
            "pon_bypassed": bypassed,
            "cmdline_sweetpon_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_pdphy_v760(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pdphy_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(23) is not None:
            pdphy_val = int(m_reg.group(23))
            pdphy_registered = pdphy_val == 1
            evidence.append(_ev(line_no, text))
            if pdphy_val != 1:
                regressions.append(
                    f"v760 F1 PDPHY registration failed: pdphy={pdphy_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PDPHY_OFF.search(text) and "SWEET PDPHY V760:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PDPHY V760:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PDPHY V760:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PDPHY V760 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PDPHY_V760_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PDPHY_V760_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v760 F1 PDPHY fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PDPHY_V760_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v760 F1 PDPHY error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PDPHY_V760_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PDPHY V760 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rt_hex = m_ok.group(3)
        en_val = int(m_ok.group(4))
        cfg_hex = m_ok.group(5)
        role_str = m_ok.group(6)
        rev_str = m_ok.group(7)
        ff_hex = m_ok.group(8)
        rx_frame = int(m_ok.group(9), 16)
        rx_size = int(m_ok.group(10))
        bist_hex = m_ok.group(11)
        poll = int(m_ok.group(12))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET PDPHY V760 invalid ptype/psub={ptype:02x}/{psub:02x} at line {line_no}"
            )

        if rx_frame > 7 or rx_size > 255:
            oob_total += 1
            regressions.append(
                f"SWEET PDPHY V760 out-of-bounds rx={rx_frame:02x}/{rx_size} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PDPHY V760 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rt": rt_hex,
            "en": en_val,
            "cfg": cfg_hex,
            "role": role_str,
            "rev": rev_str,
            "ff": ff_hex,
            "rx_frame": f"{rx_frame:02x}",
            "rx_size": rx_size,
            "bist": bist_hex,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpdphy=0 set in boot-args but missing "
                "'SWEET PDPHY V760: bypassed=1 arg=sweetpdphy=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v760 F1 PDPHY bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpdphy=0 active"
            )
        if not allow_bypass:
            regressions.append("v760 F1 PDPHY bypassed via 'sweetpdphy=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PDPHY V760: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pdphy_v760",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pdphy_registered": pdphy_registered,
            "pdphy_bypassed": bypassed,
            "cmdline_sweetpdphy_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }



def check_wled_v761(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    wled_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(24) is not None:
            wled_val = int(m_reg.group(24))
            wled_registered = wled_val == 1
            evidence.append(_ev(line_no, text))
            if wled_val != 1:
                regressions.append(
                    f"v761 F1 WLED registration failed: wled={wled_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_WLED_OFF.search(text) and "SWEET WLED V761:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET WLED V761:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET WLED V761:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET WLED V761 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_WLED_V761_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_WLED_V761_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v761 F1 WLED fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_WLED_V761_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v761 F1 WLED error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_WLED_V761_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET WLED V761 line at line {line_no}")
            continue

        ctrl_ptype = int(m_ok.group(1), 16)
        ctrl_psub = int(m_ok.group(2), 16)
        sink_ptype = int(m_ok.group(3), 16)
        sink_psub = int(m_ok.group(4), 16)
        en_val = int(m_ok.group(5))
        flt_hex = m_ok.group(6)
        rt_hex = m_ok.group(7)
        ovp_sel = int(m_ok.group(8))
        ilim_sel = int(m_ok.group(9))
        fsw_sel = int(m_ok.group(10))
        cs_hex = m_ok.group(11)
        b0 = int(m_ok.group(12))
        b1 = int(m_ok.group(13))
        poll = int(m_ok.group(14))

        if (
            ctrl_ptype in (0x00, 0xFF)
            or ctrl_psub in (0x00, 0xFF)
            or sink_ptype in (0x00, 0xFF)
            or sink_psub in (0x00, 0xFF)
        ):
            inv_total += 1
            regressions.append(
                f"SWEET WLED V761 invalid ptype/psub ctrl={ctrl_ptype:02x}/{ctrl_psub:02x} "
                f"sink={sink_ptype:02x}/{sink_psub:02x} at line {line_no}"
            )

        if ovp_sel > 3 or ilim_sel > 7 or fsw_sel > 15 or b0 > 4095 or b1 > 4095:
            oob_total += 1
            regressions.append(
                f"SWEET WLED V761 out-of-bounds ovp={ovp_sel} ilim={ilim_sel} "
                f"fsw={fsw_sel} b0={b0} b1={b1} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET WLED V761 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ctrl_ptype": f"{ctrl_ptype:02x}",
            "ctrl_psub": f"{ctrl_psub:02x}",
            "sink_ptype": f"{sink_ptype:02x}",
            "sink_psub": f"{sink_psub:02x}",
            "en": en_val,
            "flt": flt_hex,
            "rt": rt_hex,
            "ovp": ovp_sel,
            "ilim": ilim_sel,
            "fsw": fsw_sel,
            "cs": cs_hex,
            "b0": b0,
            "b1": b1,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetwled=0 set in boot-args but missing "
                "'SWEET WLED V761: bypassed=1 arg=sweetwled=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v761 F1 WLED bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetwled=0 active"
            )
        if not allow_bypass:
            regressions.append("v761 F1 WLED bypassed via 'sweetwled=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET WLED V761: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "wled_v761",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "wled_registered": wled_registered,
            "wled_bypassed": bypassed,
            "cmdline_sweetwled_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }

def check_lpg_v762(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    lpg_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(25) is not None:
            lpg_val = int(m_reg.group(25))
            lpg_registered = lpg_val == 1
            evidence.append(_ev(line_no, text))
            if lpg_val != 1:
                regressions.append(
                    f"v762 F1 LPG registration failed: lpg={lpg_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_LPG_OFF.search(text) and "SWEET LPG V762:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET LPG V762:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET LPG V762:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET LPG V762 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_LPG_V762_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_LPG_V762_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v762 F1 LPG fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_LPG_V762_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v762 F1 LPG error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_LPG_V762_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET LPG V762 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        en_mask = int(m_ok.group(3))
        src_mask = int(m_ok.group(4))
        c3_pwm = int(m_ok.group(8))
        c4_pwm = int(m_ok.group(12))
        c5_pwm = int(m_ok.group(16))
        poll = int(m_ok.group(17))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET LPG V762 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )

        if en_mask > 7 or src_mask > 7 or c3_pwm > 511 or c4_pwm > 511 or c5_pwm > 511:
            oob_total += 1
            regressions.append(
                f"SWEET LPG V762 out-of-bounds en={en_mask} src={src_mask} "
                f"pwm={c3_pwm}/{c4_pwm}/{c5_pwm} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET LPG V762 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "en": en_mask,
            "src": src_mask,
            "c3_pwm": c3_pwm,
            "c4_pwm": c4_pwm,
            "c5_pwm": c5_pwm,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetlpg=0 set in boot-args but missing "
                "'SWEET LPG V762: bypassed=1 arg=sweetlpg=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v762 F1 LPG bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetlpg=0 active"
            )
        if not allow_bypass:
            regressions.append("v762 F1 LPG bypassed via 'sweetlpg=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET LPG V762: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "lpg_v762",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "lpg_registered": lpg_registered,
            "lpg_bypassed": bypassed,
            "cmdline_sweetlpg_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_pm8005s1_v774(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pm8005s1_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(7) is not None:
            pm8005s1_val = int(m_reg_b.group(7))
            pm8005s1_registered = pm8005s1_val == 1
            evidence.append(_ev(line_no, text))
            if pm8005s1_val != 1:
                regressions.append(
                    f"v774 F1 PM8005S1 registration failed: pm8005s1={pm8005s1_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PM8005S1_OFF.search(text) and "SWEET PM8005S1 V774:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PM8005S1 V774:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PM8005S1 V774:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PM8005S1 V774 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PM8005S1_V774_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PM8005S1_V774_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v774 F1 PM8005S1 fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PM8005S1_V774_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v774 F1 PM8005S1 error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PM8005S1_V774_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PM8005S1 V774 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        en = int(m_ok.group(6))
        vok = int(m_ok.group(7))
        mode = m_ok.group(8).lower()
        vset_mv = int(m_ok.group(9))
        poll = int(m_ok.group(10))

        if ptype != 0x1C or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET PM8005S1 V774 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and mode == "ff":
            inv_total += 1
            regressions.append(
                f"SWEET PM8005S1 V774 bus-stuck-high sts/mode=ff at line {line_no}"
            )
        if rev_maj > 255 or rev_min > 255:
            oob_total += 1
            regressions.append(
                f"SWEET PM8005S1 V774 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if vset_mv != 0 and (vset_mv < 516 or vset_mv > 1088):
            oob_total += 1
            regressions.append(
                f"SWEET PM8005S1 V774 out-of-range vset={vset_mv}mV at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PM8005S1 V774 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "en": en,
            "vok": vok,
            "mode": mode,
            "vset_mv": vset_mv,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpm8005s1=0 set in boot-args but missing "
                "'SWEET PM8005S1 V774: bypassed=1 arg=sweetpm8005s1=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v774 F1 PM8005S1 bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpm8005s1=0 active"
            )
        if not allow_bypass:
            regressions.append("v774 F1 PM8005S1 bypassed via 'sweetpm8005s1=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PM8005S1 V774: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pm8005s1_v774",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pm8005s1_registered": pm8005s1_registered,
            "pm8005s1_bypassed": bypassed,
            "cmdline_sweetpm8005s1_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_pm8005ta_v775(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pm8005ta_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(8) is not None:
            pm8005ta_val = int(m_reg_b.group(8))
            pm8005ta_registered = pm8005ta_val == 1
            evidence.append(_ev(line_no, text))
            if pm8005ta_val != 1:
                regressions.append(
                    f"v775 F1 PM8005TA registration failed: pm8005ta={pm8005ta_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PM8005TA_OFF.search(text) and "SWEET PM8005TA V775:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PM8005TA V775:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PM8005TA V775:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PM8005TA V775 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PM8005TA_V775_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PM8005TA_V775_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v775 F1 PM8005TA fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PM8005TA_V775_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v775 F1 PM8005TA error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PM8005TA_V775_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PM8005TA V775 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        rt = m_ok.group(6).lower()
        stg = int(m_ok.group(7))
        alm = int(m_ok.group(8))
        en = int(m_ok.group(9))
        sd1 = m_ok.group(10).lower()
        sd2 = m_ok.group(11).lower()
        thr_c = int(m_ok.group(12))
        asd = int(m_ok.group(13))
        poll = int(m_ok.group(14))

        if ptype != 0x09 or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET PM8005TA V775 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and rt == "ff" and sd1 == "ff":
            inv_total += 1
            regressions.append(
                f"SWEET PM8005TA V775 bus-stuck-high sts/rt/sd1=ff at line {line_no}"
            )
        if rev_maj > 255 or rev_min > 255:
            oob_total += 1
            regressions.append(
                f"SWEET PM8005TA V775 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if stg > 3:
            oob_total += 1
            regressions.append(
                f"SWEET PM8005TA V775 out-of-range stg={stg} at line {line_no}"
            )
        if thr_c not in (105, 115, 125, 135):
            oob_total += 1
            regressions.append(
                f"SWEET PM8005TA V775 out-of-range thr={thr_c}C at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PM8005TA V775 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "rt": rt,
            "stg": stg,
            "alm": alm,
            "en": en,
            "sd1": sd1,
            "sd2": sd2,
            "thr_c": thr_c,
            "asd": asd,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpm8005ta=0 set in boot-args but missing "
                "'SWEET PM8005TA V775: bypassed=1 arg=sweetpm8005ta=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v775 F1 PM8005TA bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpm8005ta=0 active"
            )
        if not allow_bypass:
            regressions.append("v775 F1 PM8005TA bypassed via 'sweetpm8005ta=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PM8005TA V775: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pm8005ta_v775",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pm8005ta_registered": pm8005ta_registered,
            "pm8005ta_bypassed": bypassed,
            "cmdline_sweetpm8005ta_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "regressions": regressions,
        "evidence": evidence,
    }


def check_pmi8998ta_v776(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pmi8998ta_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(9) is not None:
            pmi8998ta_val = int(m_reg_b.group(9))
            pmi8998ta_registered = pmi8998ta_val == 1
            evidence.append(_ev(line_no, text))
            if pmi8998ta_val != 1:
                regressions.append(
                    f"v776 F1 PMI8998TA registration failed: pmi8998ta={pmi8998ta_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PMI8998TA_OFF.search(text) and "SWEET PMI8998TA V776:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PMI8998TA V776:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PMI8998TA V776:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PMI8998TA V776 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PMI8998TA_V776_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PMI8998TA_V776_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v776 F1 PMI8998TA fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PMI8998TA_V776_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v776 F1 PMI8998TA error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PMI8998TA_V776_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PMI8998TA V776 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        rt = m_ok.group(6).lower()
        stg = int(m_ok.group(7))
        alm = int(m_ok.group(8))
        en = int(m_ok.group(9))
        sd1 = m_ok.group(10).lower()
        sd2 = m_ok.group(11).lower()
        thr_c = int(m_ok.group(12))
        asd = int(m_ok.group(13))
        poll = int(m_ok.group(14))

        if ptype != 0x09 or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET PMI8998TA V776 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and rt == "ff" and sd1 == "ff":
            inv_total += 1
            regressions.append(
                f"SWEET PMI8998TA V776 bus-stuck-high sts/rt/sd1=ff at line {line_no}"
            )
        if rev_maj > 255 or rev_min > 255:
            oob_total += 1
            regressions.append(
                f"SWEET PMI8998TA V776 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if stg > 3:
            oob_total += 1
            regressions.append(
                f"SWEET PMI8998TA V776 out-of-range stg={stg} at line {line_no}"
            )
        if thr_c not in (105, 115, 125, 135):
            oob_total += 1
            regressions.append(
                f"SWEET PMI8998TA V776 out-of-range thr={thr_c}C at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PMI8998TA V776 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "rt": rt,
            "stg": stg,
            "alm": alm,
            "en": en,
            "sd1": sd1,
            "sd2": sd2,
            "thr_c": thr_c,
            "asd": asd,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpmi8998ta=0 set in boot-args but missing "
                "'SWEET PMI8998TA V776: bypassed=1 arg=sweetpmi8998ta=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v776 F1 PMI8998TA bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpmi8998ta=0 active"
            )
        if not allow_bypass:
            regressions.append("v776 F1 PMI8998TA bypassed via 'sweetpmi8998ta=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PMI8998TA V776: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pmi8998ta_v776",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pmi8998ta_registered": pmi8998ta_registered,
            "pmi8998ta_bypassed": bypassed,
            "cmdline_sweetpmi8998ta_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "regressions": regressions,
        "evidence": evidence,
    }


def check_pm8998ta_v777(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pm8998ta_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(10) is not None:
            pm8998ta_val = int(m_reg_b.group(10))
            pm8998ta_registered = pm8998ta_val == 1
            evidence.append(_ev(line_no, text))
            if pm8998ta_val != 1:
                regressions.append(
                    f"v777 F1 PM8998TA registration failed: pm8998ta={pm8998ta_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PM8998TA_OFF.search(text) and "SWEET PM8998TA V777:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PM8998TA V777:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PM8998TA V777:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PM8998TA V777 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PM8998TA_V777_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PM8998TA_V777_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v777 F1 PM8998TA fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PM8998TA_V777_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v777 F1 PM8998TA error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PM8998TA_V777_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PM8998TA V777 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        rt = m_ok.group(6).lower()
        stg = int(m_ok.group(7))
        alm = int(m_ok.group(8))
        en = int(m_ok.group(9))
        sd1 = m_ok.group(10).lower()
        sd2 = m_ok.group(11).lower()
        thr_c = int(m_ok.group(12))
        asd = int(m_ok.group(13))
        poll = int(m_ok.group(14))

        if ptype != 0x09 or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET PM8998TA V777 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and rt == "ff" and sd1 == "ff":
            inv_total += 1
            regressions.append(
                f"SWEET PM8998TA V777 bus-stuck-high sts/rt/sd1=ff at line {line_no}"
            )
        if rev_maj > 255 or rev_min > 255:
            oob_total += 1
            regressions.append(
                f"SWEET PM8998TA V777 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if stg > 3:
            oob_total += 1
            regressions.append(
                f"SWEET PM8998TA V777 out-of-range stg={stg} at line {line_no}"
            )
        if thr_c not in (105, 115, 125, 135):
            oob_total += 1
            regressions.append(
                f"SWEET PM8998TA V777 out-of-range thr={thr_c}C at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PM8998TA V777 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "rt": rt,
            "stg": stg,
            "alm": alm,
            "en": en,
            "sd1": sd1,
            "sd2": sd2,
            "thr_c": thr_c,
            "asd": asd,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpm8998ta=0 set in boot-args but missing "
                "'SWEET PM8998TA V777: bypassed=1 arg=sweetpm8998ta=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v777 F1 PM8998TA bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpm8998ta=0 active"
            )
        if not allow_bypass:
            regressions.append("v777 F1 PM8998TA bypassed via 'sweetpm8998ta=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PM8998TA V777: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pm8998ta_v777",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pm8998ta_registered": pm8998ta_registered,
            "pm8998ta_bypassed": bypassed,
            "cmdline_sweetpm8998ta_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "regressions": regressions,
        "evidence": evidence,
    }


def check_pm8998s10_v778(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pm8998s10_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(11) is not None:
            pm8998s10_val = int(m_reg_b.group(11))
            pm8998s10_registered = pm8998s10_val == 1
            evidence.append(_ev(line_no, text))
            if pm8998s10_val != 1:
                regressions.append(
                    f"v778 F1 PM8998S10 registration failed: pm8998s10={pm8998s10_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PM8998S10_OFF.search(text) and "SWEET PM8998S10 V778:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PM8998S10 V778:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PM8998S10 V778:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PM8998S10 V778 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PM8998S10_V778_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PM8998S10_V778_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v778 F1 PM8998S10 fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PM8998S10_V778_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v778 F1 PM8998S10 error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PM8998S10_V778_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PM8998S10 V778 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        en = int(m_ok.group(6))
        vok = int(m_ok.group(7))
        mode = m_ok.group(8).lower()
        vset_mv = int(m_ok.group(9))
        poll = int(m_ok.group(10))

        if ptype not in (0x1C, 0x03) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET PM8998S10 V778 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and mode == "ff":
            inv_total += 1
            regressions.append(
                f"SWEET PM8998S10 V778 bus-stuck-high sts/mode=ff at line {line_no}"
            )
        if rev_maj > 255 or rev_min > 255:
            oob_total += 1
            regressions.append(
                f"SWEET PM8998S10 V778 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if vset_mv != 0 and (vset_mv < 500 or vset_mv > 1200):
            oob_total += 1
            regressions.append(
                f"SWEET PM8998S10 V778 out-of-range vset={vset_mv}mV at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PM8998S10 V778 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "en": en,
            "vok": vok,
            "mode": mode,
            "vset_mv": vset_mv,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpm8998s10=0 set in boot-args but missing "
                "'SWEET PM8998S10 V778: bypassed=1 arg=sweetpm8998s10=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v778 F1 PM8998S10 bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpm8998s10=0 active"
            )
        if not allow_bypass:
            regressions.append("v778 F1 PM8998S10 bypassed via 'sweetpm8998s10=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PM8998S10 V778: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pm8998s10_v778",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pm8998s10_registered": pm8998s10_registered,
            "pm8998s10_bypassed": bypassed,
            "cmdline_sweetpm8998s10_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "regressions": regressions,
        "evidence": evidence,
    }


def check_pm8998s13_v779(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pm8998s13_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(12) is not None:
            pm8998s13_val = int(m_reg_b.group(12))
            pm8998s13_registered = pm8998s13_val == 1
            evidence.append(_ev(line_no, text))
            if pm8998s13_val != 1:
                regressions.append(
                    f"v779 F1 PM8998S13 registration failed: pm8998s13={pm8998s13_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PM8998S13_OFF.search(text) and "SWEET PM8998S13 V779:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PM8998S13 V779:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PM8998S13 V779:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PM8998S13 V779 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PM8998S13_V779_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PM8998S13_V779_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v779 F1 PM8998S13 fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PM8998S13_V779_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v779 F1 PM8998S13 error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PM8998S13_V779_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PM8998S13 V779 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        en = int(m_ok.group(6))
        vok = int(m_ok.group(7))
        mode = m_ok.group(8).lower()
        vset_mv = int(m_ok.group(9))
        poll = int(m_ok.group(10))

        if ptype not in (0x1C, 0x03) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET PM8998S13 V779 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and mode == "ff":
            inv_total += 1
            regressions.append(
                f"SWEET PM8998S13 V779 bus-stuck-high sts/mode=ff at line {line_no}"
            )
        if rev_maj > 255 or rev_min > 255:
            oob_total += 1
            regressions.append(
                f"SWEET PM8998S13 V779 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if vset_mv != 0 and (vset_mv < 500 or vset_mv > 1300):
            oob_total += 1
            regressions.append(
                f"SWEET PM8998S13 V779 out-of-range vset={vset_mv}mV at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PM8998S13 V779 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "en": en,
            "vok": vok,
            "mode": mode,
            "vset_mv": vset_mv,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpm8998s13=0 set in boot-args but missing "
                "'SWEET PM8998S13 V779: bypassed=1 arg=sweetpm8998s13=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v779 F1 PM8998S13 bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpm8998s13=0 active"
            )
        if not allow_bypass:
            regressions.append("v779 F1 PM8998S13 bypassed via 'sweetpm8998s13=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PM8998S13 V779: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pm8998s13_v779",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pm8998s13_registered": pm8998s13_registered,
            "pm8998s13_bypassed": bypassed,
            "cmdline_sweetpm8998s13_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "regressions": regressions,
        "evidence": evidence,
    }


def check_pmi8998ibb_v780(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pmi8998ibb_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(13) is not None:
            pmi8998ibb_val = int(m_reg_b.group(13))
            pmi8998ibb_registered = pmi8998ibb_val == 1
            evidence.append(_ev(line_no, text))
            if pmi8998ibb_val != 1:
                regressions.append(
                    f"v780 F1 PMI8998IBB registration failed: pmi8998ibb={pmi8998ibb_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PMI8998IBB_OFF.search(text) and "SWEET PMI8998IBB V780:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PMI8998IBB V780:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PMI8998IBB V780:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PMI8998IBB V780 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PMI8998IBB_V780_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PMI8998IBB_V780_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v780 F1 PMI8998IBB fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PMI8998IBB_V780_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v780 F1 PMI8998IBB error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PMI8998IBB_V780_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PMI8998IBB V780 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        en = int(m_ok.group(6))
        vok = int(m_ok.group(7))
        sc = int(m_ok.group(8))
        rdy = int(m_ok.group(9))
        vset_mv = int(m_ok.group(10))
        poll = int(m_ok.group(11))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET PMI8998IBB V780 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and en == 1 and vok == 1 and sc == 1 and rdy == 1:
            inv_total += 1
            regressions.append(
                f"SWEET PMI8998IBB V780 bus-stuck-high sts=ff at line {line_no}"
            )
        if sc != 0:
            oob_total += 1
            regressions.append(
                f"SWEET PMI8998IBB V780 short-circuit fault sc={sc} at line {line_no}"
            )
        if rev_maj > 255 or rev_min > 255:
            oob_total += 1
            regressions.append(
                f"SWEET PMI8998IBB V780 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if vset_mv < V746_VREG_IBB_MIN_MV or vset_mv > V746_VREG_IBB_MAX_MV:
            oob_total += 1
            regressions.append(
                f"SWEET PMI8998IBB V780 out-of-range vset={vset_mv}mV at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PMI8998IBB V780 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "en": en,
            "vok": vok,
            "sc": sc,
            "rdy": rdy,
            "vset_mv": vset_mv,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpmi8998ibb=0 set in boot-args but missing "
                "'SWEET PMI8998IBB V780: bypassed=1 arg=sweetpmi8998ibb=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v780 F1 PMI8998IBB bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpmi8998ibb=0 active"
            )
        if not allow_bypass:
            regressions.append("v780 F1 PMI8998IBB bypassed via 'sweetpmi8998ibb=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PMI8998IBB V780: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pmi8998ibb_v780",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pmi8998ibb_registered": pmi8998ibb_registered,
            "pmi8998ibb_bypassed": bypassed,
            "cmdline_sweetpmi8998ibb_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "regressions": regressions,
        "evidence": evidence,
    }


def check_pmi8998lab_v781(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pmi8998lab_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(14) is not None:
            pmi8998lab_val = int(m_reg_b.group(14))
            pmi8998lab_registered = pmi8998lab_val == 1
            evidence.append(_ev(line_no, text))
            if pmi8998lab_val != 1:
                regressions.append(
                    f"v781 F1 PMI8998LAB registration failed: pmi8998lab={pmi8998lab_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PMI8998LAB_OFF.search(text) and "SWEET PMI8998LAB V781:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PMI8998LAB V781:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PMI8998LAB V781:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PMI8998LAB V781 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PMI8998LAB_V781_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PMI8998LAB_V781_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v781 F1 PMI8998LAB fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PMI8998LAB_V781_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v781 F1 PMI8998LAB error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PMI8998LAB_V781_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PMI8998LAB V781 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        en = int(m_ok.group(6))
        vok = int(m_ok.group(7))
        sc = int(m_ok.group(8))
        rdy = int(m_ok.group(9))
        vset_mv = int(m_ok.group(10))
        poll = int(m_ok.group(11))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET PMI8998LAB V781 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and en == 1 and vok == 1 and sc == 1 and rdy == 1:
            inv_total += 1
            regressions.append(
                f"SWEET PMI8998LAB V781 bus-stuck-high sts=ff at line {line_no}"
            )
        if sc != 0:
            oob_total += 1
            regressions.append(
                f"SWEET PMI8998LAB V781 short-circuit fault sc={sc} at line {line_no}"
            )
        if rev_maj > 255 or rev_min > 255:
            oob_total += 1
            regressions.append(
                f"SWEET PMI8998LAB V781 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if vset_mv < V746_VREG_LAB_MIN_MV or vset_mv > V746_VREG_LAB_MAX_MV:
            oob_total += 1
            regressions.append(
                f"SWEET PMI8998LAB V781 out-of-range vset={vset_mv}mV at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PMI8998LAB V781 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "en": en,
            "vok": vok,
            "sc": sc,
            "rdy": rdy,
            "vset_mv": vset_mv,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpmi8998lab=0 set in boot-args but missing "
                "'SWEET PMI8998LAB V781: bypassed=1 arg=sweetpmi8998lab=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v781 F1 PMI8998LAB bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpmi8998lab=0 active"
            )
        if not allow_bypass:
            regressions.append("v781 F1 PMI8998LAB bypassed via 'sweetpmi8998lab=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PMI8998LAB V781: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pmi8998lab_v781",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pmi8998lab_registered": pmi8998lab_registered,
            "pmi8998lab_bypassed": bypassed,
            "cmdline_sweetpmi8998lab_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "regressions": regressions,
        "evidence": evidence,
    }



def check_pm8998gpio9_v787(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pm8998gpio9_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_c = RE_PERIPH_V740C.search(text)
        if m_reg_c and m_reg_c.group(1) is not None:
            val = int(m_reg_c.group(1))
            pm8998gpio9_registered = val == 1
            evidence.append(_ev(line_no, text))
            if val != 1:
                regressions.append(
                    f"v787 F1 PM8998GPIO9 registration failed: pm8998gpio9={val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PM8998GPIO9_OFF.search(text) and "SWEET PM8998GPIO9 V787:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PM8998GPIO9 V787:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PM8998GPIO9 V787:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PM8998GPIO9 V787 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PM8998GPIO9_V787_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PM8998GPIO9_V787_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v787 F1 PM8998GPIO9 fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PM8998GPIO9_V787_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v787 F1 PM8998GPIO9 error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PM8998GPIO9_V787_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PM8998GPIO9 V787 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        rt = m_ok.group(6).lower()
        mode = m_ok.group(7).lower()
        vin = m_ok.group(8).lower()
        pull = m_ok.group(9).lower()
        en = m_ok.group(10).lower()
        poll = int(m_ok.group(11))

        if ptype in (0x00, 0xFF) or psub == 0xFF:
            inv_total += 1
            regressions.append(
                f"SWEET PM8998GPIO9 V787 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and rt == "ff" and mode == "ff" and vin == "ff" and pull == "ff" and en == "ff":
            inv_total += 1
            regressions.append(
                f"SWEET PM8998GPIO9 V787 bus-stuck-high sts=ff rt=ff mode=ff vin=ff pull=ff en=ff at line {line_no}"
            )
        if rev_maj > 15 or rev_min > 15:
            oob_total += 1
            regressions.append(
                f"SWEET PM8998GPIO9 V787 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PM8998GPIO9 V787 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "rt": rt,
            "mode": mode,
            "vin": vin,
            "pull": pull,
            "en": en,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpm8998gpio9=0 set in boot-args but missing "
                "'SWEET PM8998GPIO9 V787: bypassed=1 arg=sweetpm8998gpio9=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v787 F1 PM8998GPIO9 bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpm8998gpio9=0 active"
            )
        if not allow_bypass:
            regressions.append("v787 F1 PM8998GPIO9 bypassed via 'sweetpm8998gpio9=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PM8998GPIO9 V787: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pm8998gpio9_v787",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pm8998gpio9_registered": pm8998gpio9_registered,
            "pm8998gpio9_bypassed": bypassed,
            "cmdline_sweetpm8998gpio9_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "regressions": regressions,
        "evidence": evidence,
    }


def check_pm8998gpio8_v786(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pm8998gpio8_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(19) is not None:
            val = int(m_reg_b.group(19))
            pm8998gpio8_registered = val == 1
            evidence.append(_ev(line_no, text))
            if val != 1:
                regressions.append(
                    f"v786 F1 PM8998GPIO8 registration failed: pm8998gpio8={val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PM8998GPIO8_OFF.search(text) and "SWEET PM8998GPIO8 V786:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PM8998GPIO8 V786:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PM8998GPIO8 V786:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PM8998GPIO8 V786 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PM8998GPIO8_V786_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PM8998GPIO8_V786_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v786 F1 PM8998GPIO8 fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PM8998GPIO8_V786_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v786 F1 PM8998GPIO8 error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PM8998GPIO8_V786_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PM8998GPIO8 V786 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        rt = m_ok.group(6).lower()
        mode = m_ok.group(7).lower()
        vin = m_ok.group(8).lower()
        pull = m_ok.group(9).lower()
        en = m_ok.group(10).lower()
        poll = int(m_ok.group(11))

        if ptype in (0x00, 0xFF) or psub == 0xFF:
            inv_total += 1
            regressions.append(
                f"SWEET PM8998GPIO8 V786 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and rt == "ff" and mode == "ff" and vin == "ff" and pull == "ff" and en == "ff":
            inv_total += 1
            regressions.append(
                f"SWEET PM8998GPIO8 V786 bus-stuck-high sts=ff rt=ff mode=ff vin=ff pull=ff en=ff at line {line_no}"
            )
        if rev_maj > 15 or rev_min > 15:
            oob_total += 1
            regressions.append(
                f"SWEET PM8998GPIO8 V786 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PM8998GPIO8 V786 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "rt": rt,
            "mode": mode,
            "vin": vin,
            "pull": pull,
            "en": en,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpm8998gpio8=0 set in boot-args but missing "
                "'SWEET PM8998GPIO8 V786: bypassed=1 arg=sweetpm8998gpio8=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v786 F1 PM8998GPIO8 bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpm8998gpio8=0 active"
            )
        if not allow_bypass:
            regressions.append("v786 F1 PM8998GPIO8 bypassed via 'sweetpm8998gpio8=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PM8998GPIO8 V786: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pm8998gpio8_v786",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pm8998gpio8_registered": pm8998gpio8_registered,
            "pm8998gpio8_bypassed": bypassed,
            "cmdline_sweetpm8998gpio8_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "regressions": regressions,
        "evidence": evidence,
    }


def check_pm8998gpio7_v785(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pm8998gpio7_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(18) is not None:
            val = int(m_reg_b.group(18))
            pm8998gpio7_registered = val == 1
            evidence.append(_ev(line_no, text))
            if val != 1:
                regressions.append(
                    f"v785 F1 PM8998GPIO7 registration failed: pm8998gpio7={val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PM8998GPIO7_OFF.search(text) and "SWEET PM8998GPIO7 V785:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PM8998GPIO7 V785:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PM8998GPIO7 V785:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PM8998GPIO7 V785 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PM8998GPIO7_V785_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PM8998GPIO7_V785_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v785 F1 PM8998GPIO7 fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PM8998GPIO7_V785_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v785 F1 PM8998GPIO7 error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PM8998GPIO7_V785_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PM8998GPIO7 V785 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        rt = m_ok.group(6).lower()
        mode = m_ok.group(7).lower()
        vin = m_ok.group(8).lower()
        pull = m_ok.group(9).lower()
        en = m_ok.group(10).lower()
        poll = int(m_ok.group(11))

        if ptype in (0x00, 0xFF) or psub == 0xFF:
            inv_total += 1
            regressions.append(
                f"SWEET PM8998GPIO7 V785 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and rt == "ff" and mode == "ff" and vin == "ff" and pull == "ff" and en == "ff":
            inv_total += 1
            regressions.append(
                f"SWEET PM8998GPIO7 V785 bus-stuck-high sts=ff rt=ff mode=ff vin=ff pull=ff en=ff at line {line_no}"
            )
        if rev_maj > 15 or rev_min > 15:
            oob_total += 1
            regressions.append(
                f"SWEET PM8998GPIO7 V785 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PM8998GPIO7 V785 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "rt": rt,
            "mode": mode,
            "vin": vin,
            "pull": pull,
            "en": en,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpm8998gpio7=0 set in boot-args but missing "
                "'SWEET PM8998GPIO7 V785: bypassed=1 arg=sweetpm8998gpio7=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v785 F1 PM8998GPIO7 bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpm8998gpio7=0 active"
            )
        if not allow_bypass:
            regressions.append("v785 F1 PM8998GPIO7 bypassed via 'sweetpm8998gpio7=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PM8998GPIO7 V785: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pm8998gpio7_v785",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pm8998gpio7_registered": pm8998gpio7_registered,
            "pm8998gpio7_bypassed": bypassed,
            "cmdline_sweetpm8998gpio7_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "regressions": regressions,
        "evidence": evidence,
    }


def check_pm8998gpio2_v784(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pm8998gpio2_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(17) is not None:
            val = int(m_reg_b.group(17))
            pm8998gpio2_registered = val == 1
            evidence.append(_ev(line_no, text))
            if val != 1:
                regressions.append(
                    f"v784 F1 PM8998GPIO2 registration failed: pm8998gpio2={val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PM8998GPIO2_OFF.search(text) and "SWEET PM8998GPIO2 V784:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PM8998GPIO2 V784:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PM8998GPIO2 V784:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PM8998GPIO2 V784 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PM8998GPIO2_V784_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PM8998GPIO2_V784_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v784 F1 PM8998GPIO2 fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PM8998GPIO2_V784_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v784 F1 PM8998GPIO2 error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PM8998GPIO2_V784_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PM8998GPIO2 V784 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        rt = m_ok.group(6).lower()
        mode = m_ok.group(7).lower()
        vin = m_ok.group(8).lower()
        pull = m_ok.group(9).lower()
        en = m_ok.group(10).lower()
        poll = int(m_ok.group(11))

        if ptype in (0x00, 0xFF) or psub == 0xFF:
            inv_total += 1
            regressions.append(
                f"SWEET PM8998GPIO2 V784 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and rt == "ff" and mode == "ff" and vin == "ff" and pull == "ff" and en == "ff":
            inv_total += 1
            regressions.append(
                f"SWEET PM8998GPIO2 V784 bus-stuck-high sts=ff rt=ff mode=ff vin=ff pull=ff en=ff at line {line_no}"
            )
        if rev_maj > 15 or rev_min > 15:
            oob_total += 1
            regressions.append(
                f"SWEET PM8998GPIO2 V784 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PM8998GPIO2 V784 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "rt": rt,
            "mode": mode,
            "vin": vin,
            "pull": pull,
            "en": en,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpm8998gpio2=0 set in boot-args but missing "
                "'SWEET PM8998GPIO2 V784: bypassed=1 arg=sweetpm8998gpio2=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v784 F1 PM8998GPIO2 bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpm8998gpio2=0 active"
            )
        if not allow_bypass:
            regressions.append("v784 F1 PM8998GPIO2 bypassed via 'sweetpm8998gpio2=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PM8998GPIO2 V784: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pm8998gpio2_v784",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pm8998gpio2_registered": pm8998gpio2_registered,
            "pm8998gpio2_bypassed": bypassed,
            "cmdline_sweetpm8998gpio2_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "regressions": regressions,
        "evidence": evidence,
    }


def check_pmi8998hap_v783(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pmi8998hap_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(16) is not None:
            pmi8998hap_val = int(m_reg_b.group(16))
            pmi8998hap_registered = pmi8998hap_val == 1
            evidence.append(_ev(line_no, text))
            if pmi8998hap_val != 1:
                regressions.append(
                    f"v783 F1 PMI8998HAP registration failed: pmi8998hap={pmi8998hap_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PMI8998HAP_OFF.search(text) and "SWEET PMI8998HAP V783:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PMI8998HAP V783:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PMI8998HAP V783:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PMI8998HAP V783 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PMI8998HAP_V783_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PMI8998HAP_V783_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v783 F1 PMI8998HAP fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PMI8998HAP_V783_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v783 F1 PMI8998HAP error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PMI8998HAP_V783_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PMI8998HAP V783 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        en = m_ok.group(6).lower()
        act = m_ok.group(7).lower()
        vm = m_ok.group(8).lower()
        il = m_ok.group(9).lower()
        h_en = int(m_ok.group(10))
        lra = int(m_ok.group(11))
        poll = int(m_ok.group(12))

        if ptype in (0x00, 0xFF) or psub == 0xFF:
            inv_total += 1
            regressions.append(
                f"SWEET PMI8998HAP V783 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and en == "ff" and act == "ff" and vm == "ff" and il == "ff":
            inv_total += 1
            regressions.append(
                f"SWEET PMI8998HAP V783 bus-stuck-high sts=ff en=ff act=ff vm=ff il=ff at line {line_no}"
            )
        if rev_maj > 15 or rev_min > 15:
            oob_total += 1
            regressions.append(
                f"SWEET PMI8998HAP V783 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PMI8998HAP V783 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "en": en,
            "act": act,
            "vm": vm,
            "il": il,
            "h_en": h_en,
            "lra": lra,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpmi8998hap=0 set in boot-args but missing "
                "'SWEET PMI8998HAP V783: bypassed=1 arg=sweetpmi8998hap=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v783 F1 PMI8998HAP bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpmi8998hap=0 active"
            )
        if not allow_bypass:
            regressions.append("v783 F1 PMI8998HAP bypassed via 'sweetpmi8998hap=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PMI8998HAP V783: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pmi8998hap_v783",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pmi8998hap_registered": pmi8998hap_registered,
            "pmi8998hap_bypassed": bypassed,
            "cmdline_sweetpmi8998hap_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "regressions": regressions,
        "evidence": evidence,
    }

def check_pmi8998triled_v782(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pmi8998triled_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(15) is not None:
            pmi8998triled_val = int(m_reg_b.group(15))
            pmi8998triled_registered = pmi8998triled_val == 1
            evidence.append(_ev(line_no, text))
            if pmi8998triled_val != 1:
                regressions.append(
                    f"v782 F1 PMI8998TRILED registration failed: pmi8998triled={pmi8998triled_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PMI8998TRILED_OFF.search(text) and "SWEET PMI8998TRILED V782:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PMI8998TRILED V782:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PMI8998TRILED V782:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PMI8998TRILED V782 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PMI8998TRILED_V782_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PMI8998TRILED_V782_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v782 F1 PMI8998TRILED fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PMI8998TRILED_V782_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v782 F1 PMI8998TRILED error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PMI8998TRILED_V782_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PMI8998TRILED V782 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        src = m_ok.group(6).lower()
        en = m_ok.group(7).lower()
        red_en = int(m_ok.group(8))
        grn_en = int(m_ok.group(9))
        blu_en = int(m_ok.group(10))
        poll = int(m_ok.group(11))

        if ptype in (0x00, 0xFF) or psub == 0xFF:
            inv_total += 1
            regressions.append(
                f"SWEET PMI8998TRILED V782 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and src == "ff" and en == "ff":
            inv_total += 1
            regressions.append(
                f"SWEET PMI8998TRILED V782 bus-stuck-high sts=ff src=ff en=ff at line {line_no}"
            )
        if rev_maj > 15 or rev_min > 15:
            oob_total += 1
            regressions.append(
                f"SWEET PMI8998TRILED V782 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PMI8998TRILED V782 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "src": src,
            "en": en,
            "r": red_en,
            "g": grn_en,
            "b": blu_en,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpmi8998triled=0 set in boot-args but missing "
                "'SWEET PMI8998TRILED V782: bypassed=1 arg=sweetpmi8998triled=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v782 F1 PMI8998TRILED bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpmi8998triled=0 active"
            )
        if not allow_bypass:
            regressions.append("v782 F1 PMI8998TRILED bypassed via 'sweetpmi8998triled=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PMI8998TRILED V782: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pmi8998triled_v782",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pmi8998triled_registered": pmi8998triled_registered,
            "pmi8998triled_bypassed": bypassed,
            "cmdline_sweetpmi8998triled_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "regressions": regressions,
        "evidence": evidence,
    }

def check_fgbattinfo_v773(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    fgbattinfo_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(6) is not None:
            fgbattinfo_val = int(m_reg_b.group(6))
            fgbattinfo_registered = fgbattinfo_val == 1
            evidence.append(_ev(line_no, text))
            if fgbattinfo_val != 1:
                regressions.append(
                    f"v773 F1 FGBATTINFO registration failed: fgbattinfo={fgbattinfo_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_FGBATTINFO_OFF.search(text) and "SWEET FGBATTINFO V773:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET FGBATTINFO V773:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET FGBATTINFO V773:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET FGBATTINFO V773 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_FGBATTINFO_V773_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_FGBATTINFO_V773_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v773 F1 FGBATTINFO fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_FGBATTINFO_V773_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v773 F1 FGBATTINFO error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_FGBATTINFO_V773_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET FGBATTINFO V773 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        sts = m_ok.group(5).lower()
        rt = m_ok.group(6).lower()
        temp_hex = m_ok.group(7).lower()
        esr_hex = m_ok.group(8).lower()
        vbat_mv = int(m_ok.group(9))
        ibat_ma = int(m_ok.group(10))
        poll = int(m_ok.group(11))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET FGBATTINFO V773 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if sts == "ff" and rt == "ff" and temp_hex == "ffff" and esr_hex == "ffff":
            inv_total += 1
            regressions.append(
                f"SWEET FGBATTINFO V773 bus-stuck-high sts/rt/temp/esr=ff at line {line_no}"
            )
        if rev_maj > 255 or rev_min > 255:
            oob_total += 1
            regressions.append(
                f"SWEET FGBATTINFO V773 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if vbat_mv < 2500 or vbat_mv > 4600:
            oob_total += 1
            regressions.append(
                f"SWEET FGBATTINFO V773 out-of-range vbat={vbat_mv}mV at line {line_no}"
            )
        if ibat_ma < -10000 or ibat_ma > 10000:
            oob_total += 1
            regressions.append(
                f"SWEET FGBATTINFO V773 out-of-range ibat={ibat_ma}mA at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET FGBATTINFO V773 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "sts": sts,
            "rt": rt,
            "temp_raw": temp_hex,
            "esr_raw": esr_hex,
            "vbat_mv": vbat_mv,
            "ibat_ma": ibat_ma,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetfgbattinfo=0 set in boot-args but missing "
                "'SWEET FGBATTINFO V773: bypassed=1 arg=sweetfgbattinfo=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v773 F1 FGBATTINFO bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetfgbattinfo=0 active"
            )
        if not allow_bypass:
            regressions.append("v773 F1 FGBATTINFO bypassed via 'sweetfgbattinfo=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET FGBATTINFO V773: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "fgbattinfo_v773",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "fgbattinfo_registered": fgbattinfo_registered,
            "fgbattinfo_bypassed": bypassed,
            "cmdline_sweetfgbattinfo_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_fgbattsoc_v772(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    fgbattsoc_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(5) is not None:
            fgbattsoc_val = int(m_reg_b.group(5))
            fgbattsoc_registered = fgbattsoc_val == 1
            evidence.append(_ev(line_no, text))
            if fgbattsoc_val != 1:
                regressions.append(
                    f"v772 F1 FGBATTSOC registration failed: fgbattsoc={fgbattsoc_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_FGBATTSOC_OFF.search(text) and "SWEET FGBATTSOC V772:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET FGBATTSOC V772:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET FGBATTSOC V772:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET FGBATTSOC V772 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_FGBATTSOC_V772_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_FGBATTSOC_V772_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v772 F1 FGBATTSOC fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_FGBATTSOC_V772_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v772 F1 FGBATTSOC error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_FGBATTSOC_V772_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET FGBATTSOC V772 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        rt = m_ok.group(5).lower()
        alg_sts = m_ok.group(6).lower()
        alg_aux = m_ok.group(7).lower()
        sleep_sts = m_ok.group(8).lower()
        msoc = m_ok.group(9).lower()
        msoc_cp = m_ok.group(10).lower()
        pct = int(m_ok.group(11))
        poll = int(m_ok.group(12))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET FGBATTSOC V772 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if (
            rt == "ff"
            and alg_sts == "ff"
            and alg_aux == "ff"
            and sleep_sts == "ff"
            and msoc == "ff"
            and msoc_cp == "ff"
        ):
            inv_total += 1
            regressions.append(
                f"SWEET FGBATTSOC V772 bus-stuck-high rt/alg/msoc=ff at line {line_no}"
            )
        if rev_maj > 255 or rev_min > 255:
            oob_total += 1
            regressions.append(
                f"SWEET FGBATTSOC V772 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )
        if pct > 100:
            oob_total += 1
            regressions.append(
                f"SWEET FGBATTSOC V772 out-of-range pct={pct} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET FGBATTSOC V772 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "rt": rt,
            "alg_sts": alg_sts,
            "alg_aux": alg_aux,
            "sleep_sts": sleep_sts,
            "msoc": msoc,
            "msoc_cp": msoc_cp,
            "pct": pct,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetfgbattsoc=0 set in boot-args but missing "
                "'SWEET FGBATTSOC V772: bypassed=1 arg=sweetfgbattsoc=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v772 F1 FGBATTSOC bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetfgbattsoc=0 active"
            )
        if not allow_bypass:
            regressions.append("v772 F1 FGBATTSOC bypassed via 'sweetfgbattsoc=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET FGBATTSOC V772: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "fgbattsoc_v772",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "fgbattsoc_registered": fgbattsoc_registered,
            "fgbattsoc_bypassed": bypassed,
            "cmdline_sweetfgbattsoc_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_fgmemif_v771(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    fgmemif_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(4) is not None:
            fgmemif_val = int(m_reg_b.group(4))
            fgmemif_registered = fgmemif_val == 1
            evidence.append(_ev(line_no, text))
            if fgmemif_val != 1:
                regressions.append(
                    f"v771 F1 FGMEMIF registration failed: fgmemif={fgmemif_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_FGMEMIF_OFF.search(text) and "SWEET FGMEMIF V771:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET FGMEMIF V771:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET FGMEMIF V771:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET FGMEMIF V771 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_FGMEMIF_V771_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_FGMEMIF_V771_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v771 F1 FGMEMIF fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_FGMEMIF_V771_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v771 F1 FGMEMIF error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_FGMEMIF_V771_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET FGMEMIF V771 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        rt = m_ok.group(5).lower()
        arb = m_ok.group(6).lower()
        intf_cfg = m_ok.group(7).lower()
        ima_cfg = m_ok.group(8).lower()
        ima_opr = m_ok.group(9).lower()
        ima_exp = m_ok.group(10).lower()
        ima_hw = m_ok.group(11).lower()
        ima_err = m_ok.group(12).lower()
        poll = int(m_ok.group(13))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET FGMEMIF V771 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if (
            rt == "ff"
            and arb == "ff"
            and intf_cfg == "ff"
            and ima_cfg == "ff"
            and ima_opr == "ff"
            and ima_exp == "ff"
            and ima_hw == "ff"
            and ima_err == "ff"
        ):
            inv_total += 1
            regressions.append(
                f"SWEET FGMEMIF V771 bus-stuck-high rt/arb/cfg/ima=ff at line {line_no}"
            )
        if rev_maj > 255 or rev_min > 255:
            oob_total += 1
            regressions.append(
                f"SWEET FGMEMIF V771 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET FGMEMIF V771 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "rt": rt,
            "arb": arb,
            "intf_cfg": intf_cfg,
            "ima_cfg": ima_cfg,
            "ima_opr": ima_opr,
            "ima_exp": ima_exp,
            "ima_hw": ima_hw,
            "ima_err": ima_err,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetfgmemif=0 set in boot-args but missing "
                "'SWEET FGMEMIF V771: bypassed=1 arg=sweetfgmemif=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v771 F1 FGMEMIF bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetfgmemif=0 active"
            )
        if not allow_bypass:
            regressions.append("v771 F1 FGMEMIF bypassed via 'sweetfgmemif=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET FGMEMIF V771: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "fgmemif_v771",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "fgmemif_registered": fgmemif_registered,
            "fgmemif_bypassed": bypassed,
            "cmdline_sweetfgmemif_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_lpglut_v770(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    lpglut_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(3) is not None:
            lpglut_val = int(m_reg_b.group(3))
            lpglut_registered = lpglut_val == 1
            evidence.append(_ev(line_no, text))
            if lpglut_val != 1:
                regressions.append(
                    f"v770 F1 LPGLUT registration failed: lpglut={lpglut_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_LPGLUT_OFF.search(text) and "SWEET LPGLUT V770:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET LPGLUT V770:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET LPGLUT V770:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET LPGLUT V770 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_LPGLUT_V770_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_LPGLUT_V770_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v770 F1 LPGLUT fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_LPGLUT_V770_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v770 F1 LPGLUT error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_LPGLUT_V770_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET LPGLUT V770 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        rt = m_ok.group(5).lower()
        l0 = m_ok.group(6).lower()
        l1 = m_ok.group(7).lower()
        l2 = m_ok.group(8).lower()
        l3 = m_ok.group(9).lower()
        poll = int(m_ok.group(10))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET LPGLUT V770 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if rt == "ff" and l0 == "ffff" and l1 == "ffff" and l2 == "ffff" and l3 == "ffff":
            inv_total += 1
            regressions.append(
                f"SWEET LPGLUT V770 bus-stuck-high rt=ff l0..l3=ffff at line {line_no}"
            )
        if rev_maj > 255 or rev_min > 255:
            oob_total += 1
            regressions.append(
                f"SWEET LPGLUT V770 out-of-range rev={rev_maj}.{rev_min} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET LPGLUT V770 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "rt": rt,
            "l0": l0,
            "l1": l1,
            "l2": l2,
            "l3": l3,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetlpglut=0 set in boot-args but missing "
                "'SWEET LPGLUT V770: bypassed=1 arg=sweetlpglut=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v770 F1 LPGLUT bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetlpglut=0 active"
            )
        if not allow_bypass:
            regressions.append("v770 F1 LPGLUT bypassed via 'sweetlpglut=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET LPGLUT V770: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "lpglut_v770",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "lpglut_registered": lpglut_registered,
            "lpglut_bypassed": bypassed,
            "cmdline_sweetlpglut_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_adctm_v769(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    adctm_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(2) is not None:
            adctm_val = int(m_reg_b.group(2))
            adctm_registered = adctm_val == 1
            evidence.append(_ev(line_no, text))
            if adctm_val != 1:
                regressions.append(
                    f"v769 F1 ADCTM registration failed: adctm={adctm_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_ADCTM_OFF.search(text) and "SWEET ADCTM V769:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET ADCTM V769:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET ADCTM V769:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET ADCTM V769 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_ADCTM_V769_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_ADCTM_V769_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v769 F1 ADCTM fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_ADCTM_V769_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v769 F1 ADCTM error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_ADCTM_V769_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET ADCTM V769 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        st = "/".join(m_ok.group(i).lower() for i in range(3, 6))
        btm = int(m_ok.group(6))
        cfg = "/".join(m_ok.group(i).lower() for i in range(7, 11))
        en = m_ok.group(11).lower()
        rt = m_ok.group(12).lower()
        poll = int(m_ok.group(13))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET ADCTM V769 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )
        if btm > 255:
            oob_total += 1
            regressions.append(f"SWEET ADCTM V769 out-of-range btm={btm} at line {line_no}")

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET ADCTM V769 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "st": st,
            "btm": btm,
            "cfg": cfg,
            "en": en,
            "rt": rt,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetadctm=0 set in boot-args but missing "
                "'SWEET ADCTM V769: bypassed=1 arg=sweetadctm=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v769 F1 ADCTM bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetadctm=0 active"
            )
        if not allow_bypass:
            regressions.append("v769 F1 ADCTM bypassed via 'sweetadctm=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET ADCTM V769: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "adctm_v769",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "adctm_registered": adctm_registered,
            "adctm_bypassed": bypassed,
            "cmdline_sweetadctm_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_pm8005gpio_v768(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pm8005gpio_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(31) is not None:
            pg5_val = int(m_reg.group(31))
            pm8005gpio_registered = pg5_val == 1
            evidence.append(_ev(line_no, text))
            if pg5_val != 1:
                regressions.append(
                    f"v768 F1 PM8005GPIO registration failed: pm8005gpio={pg5_val} at line {line_no}"
                )
            continue

        m_reg_b = RE_PERIPH_V740B.search(text)
        if m_reg_b and m_reg_b.group(1) is not None:
            pg5_val = int(m_reg_b.group(1))
            pm8005gpio_registered = pg5_val == 1
            evidence.append(_ev(line_no, text))
            if pg5_val != 1:
                regressions.append(
                    f"v768 F1 PM8005GPIO registration failed: pm8005gpio={pg5_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PM8005GPIO_OFF.search(text) and "SWEET PM8005GPIO V768:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PM8005GPIO V768:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PM8005GPIO V768:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PM8005GPIO V768 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PM8005GPIO_V768_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PM8005GPIO_V768_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v768 F1 PM8005GPIO fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PM8005GPIO_V768_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v768 F1 PM8005GPIO error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PM8005GPIO_V768_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PM8005GPIO V768 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        g1 = "/".join(m_ok.group(i).lower() for i in range(3, 9))
        g2 = "/".join(m_ok.group(i).lower() for i in range(9, 15))
        poll = int(m_ok.group(15))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET PM8005GPIO V768 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PM8005GPIO V768 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "g1": g1,
            "g2": g2,
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpm8005gpio=0 set in boot-args but missing "
                "'SWEET PM8005GPIO V768: bypassed=1 arg=sweetpm8005gpio=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v768 F1 PM8005GPIO bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpm8005gpio=0 active"
            )
        if not allow_bypass:
            regressions.append("v768 F1 PM8005GPIO bypassed via 'sweetpm8005gpio=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PM8005GPIO V768: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pm8005gpio_v768",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pm8005gpio_registered": pm8005gpio_registered,
            "pm8005gpio_bypassed": bypassed,
            "cmdline_sweetpm8005gpio_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_otg_v767(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    otg_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(30) is not None:
            otg_val = int(m_reg.group(30))
            otg_registered = otg_val == 1
            evidence.append(_ev(line_no, text))
            if otg_val != 1:
                regressions.append(
                    f"v767 F1 OTG registration failed: otg={otg_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_OTG_OFF.search(text) and "SWEET OTG V767:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET OTG V767:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET OTG V767:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET OTG V767 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_OTG_V767_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_OTG_V767_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v767 F1 OTG fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_OTG_V767_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v767 F1 OTG error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_OTG_V767_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET OTG V767 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rid_hi = int(m_ok.group(3), 16)
        rid_mid = int(m_ok.group(4), 16)
        rid_lo = int(m_ok.group(5), 16)
        otg_sts = int(m_ok.group(6), 16)
        rt_sts = int(m_ok.group(7), 16)
        poll = int(m_ok.group(8))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET OTG V767 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET OTG V767 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rid": f"{rid_hi:02x}/{rid_mid:02x}/{rid_lo:02x}",
            "st": f"{otg_sts:02x}",
            "rt": f"{rt_sts:02x}",
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetotg=0 set in boot-args but missing "
                "'SWEET OTG V767: bypassed=1 arg=sweetotg=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v767 F1 OTG bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetotg=0 active"
            )
        if not allow_bypass:
            regressions.append("v767 F1 OTG bypassed via 'sweetotg=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET OTG V767: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "otg_v767",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "otg_registered": otg_registered,
            "otg_bypassed": bypassed,
            "cmdline_sweetotg_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_smbmisc_v766(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    smbmisc_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(29) is not None:
            smbmisc_val = int(m_reg.group(29))
            smbmisc_registered = smbmisc_val == 1
            evidence.append(_ev(line_no, text))
            if smbmisc_val != 1:
                regressions.append(
                    f"v766 F1 SMBMISC registration failed: smbmisc={smbmisc_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_SMBMISC_OFF.search(text) and "SWEET SMBMISC V766:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET SMBMISC V766:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET SMBMISC V766:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET SMBMISC V766 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_SMBMISC_V766_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_SMBMISC_V766_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v766 F1 SMBMISC fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_SMBMISC_V766_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v766 F1 SMBMISC error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_SMBMISC_V766_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET SMBMISC V766 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        tr_sts = int(m_ok.group(3), 16)
        icl_sts = int(m_ok.group(4), 16)
        icl_5v = int(m_ok.group(5), 16)
        icl_9v = int(m_ok.group(6), 16)
        aicl_sts = int(m_ok.group(7), 16)
        pp_sts = int(m_ok.group(8), 16)
        wd_sts = int(m_ok.group(9), 16)
        rt_sts = int(m_ok.group(10), 16)
        poll = int(m_ok.group(11))

        if ptype not in (0x02, 0x26) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET SMBMISC V766 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET SMBMISC V766 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "tr": f"{tr_sts:02x}",
            "icl": f"{icl_sts:02x}/{icl_5v:02x}/{icl_9v:02x}",
            "aicl": f"{aicl_sts:02x}",
            "pp": f"{pp_sts:02x}",
            "wd": f"{wd_sts:02x}",
            "rt": f"{rt_sts:02x}",
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetsmbmisc=0 set in boot-args but missing "
                "'SWEET SMBMISC V766: bypassed=1 arg=sweetsmbmisc=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v766 F1 SMBMISC bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetsmbmisc=0 active"
            )
        if not allow_bypass:
            regressions.append("v766 F1 SMBMISC bypassed via 'sweetsmbmisc=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET SMBMISC V766: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "smbmisc_v766",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "smbmisc_registered": smbmisc_registered,
            "smbmisc_bypassed": bypassed,
            "cmdline_sweetsmbmisc_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_pmipon_v765(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    pmipon_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(28) is not None:
            pmipon_val = int(m_reg.group(28))
            pmipon_registered = pmipon_val == 1
            evidence.append(_ev(line_no, text))
            if pmipon_val != 1:
                regressions.append(
                    f"v765 F1 PMIPON registration failed: pmipon={pmipon_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PMIPON_OFF.search(text) and "SWEET PMIPON V765:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PMIPON V765:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PMIPON V765:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PMIPON V765 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PMIPON_V765_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PMIPON_V765_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v765 F1 PMIPON fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PMIPON_V765_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v765 F1 PMIPON error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PMIPON_V765_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PMIPON V765 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        gen = int(m_ok.group(3))
        pon_r = int(m_ok.group(4), 16)
        warm_r = int(m_ok.group(5), 16)
        poff_r = int(m_ok.group(6), 16)
        off_r = int(m_ok.group(7), 16)
        flt1 = int(m_ok.group(8), 16)
        flt2 = int(m_ok.group(9), 16)
        s3_r = int(m_ok.group(10), 16)
        rt_sts = int(m_ok.group(11), 16)
        poll = int(m_ok.group(12))

        if ptype != 0x01 or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET PMIPON V765 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )

        if gen not in (1, 2):
            oob_total += 1
            regressions.append(
                f"SWEET PMIPON V765 out-of-bounds gen={gen} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PMIPON V765 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "gen": gen,
            "pon": f"{pon_r:02x}",
            "warm": f"{warm_r:02x}",
            "poff": f"{poff_r:02x}",
            "off": f"{off_r:02x}",
            "flt": f"{flt1:02x}/{flt2:02x}",
            "s3": f"{s3_r:02x}",
            "rt": f"{rt_sts:02x}",
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpmipon=0 set in boot-args but missing "
                "'SWEET PMIPON V765: bypassed=1 arg=sweetpmipon=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v765 F1 PMIPON bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpmipon=0 active"
            )
        if not allow_bypass:
            regressions.append("v765 F1 PMIPON bypassed via 'sweetpmipon=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PMIPON V765: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pmipon_v765",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pmipon_registered": pmipon_registered,
            "pmipon_bypassed": bypassed,
            "cmdline_sweetpmipon_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_misc_v764(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    misc_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(27) is not None:
            misc_val = int(m_reg.group(27))
            misc_registered = misc_val == 1
            evidence.append(_ev(line_no, text))
            if misc_val != 1:
                regressions.append(
                    f"v764 F1 MISC registration failed: misc={misc_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_MISC_OFF.search(text) and "SWEET MISC V764:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET MISC V764:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET MISC V764:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET MISC V764 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_MISC_V764_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_MISC_V764_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v764 F1 MISC fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_MISC_V764_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v764 F1 MISC error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_MISC_V764_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET MISC V764 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        dig_maj = int(m_ok.group(3))
        dig_min = int(m_ok.group(4))
        ana_maj = int(m_ok.group(5))
        ana_min = int(m_ok.group(6))
        rt_sts = int(m_ok.group(7), 16)
        poll = int(m_ok.group(8))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET MISC V764 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )

        if dig_maj > 255 or dig_min > 255 or ana_maj > 255 or ana_min > 255:
            oob_total += 1
            regressions.append(
                f"SWEET MISC V764 out-of-bounds dig={dig_maj}.{dig_min} ana={ana_maj}.{ana_min} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET MISC V764 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "dig": f"{dig_maj}.{dig_min}",
            "ana": f"{ana_maj}.{ana_min}",
            "rt": f"{rt_sts:02x}",
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetmisc=0 set in boot-args but missing "
                "'SWEET MISC V764: bypassed=1 arg=sweetmisc=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v764 F1 MISC bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetmisc=0 active"
            )
        if not allow_bypass:
            regressions.append("v764 F1 MISC bypassed via 'sweetmisc=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET MISC V764: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "misc_v764",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "misc_registered": misc_registered,
            "misc_bypassed": bypassed,
            "cmdline_sweetmisc_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "fail_closed_count": fail_closed_count,
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_qnovo_v763(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    qnovo_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(26) is not None:
            qnovo_val = int(m_reg.group(26))
            qnovo_registered = qnovo_val == 1
            evidence.append(_ev(line_no, text))
            if qnovo_val != 1:
                regressions.append(
                    f"v763 F1 QNOVO registration failed: qnovo={qnovo_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_QNOVO_OFF.search(text) and "SWEET QNOVO V763:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET QNOVO V763:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET QNOVO V763:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET QNOVO V763 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_QNOVO_V763_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_QNOVO_V763_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v763 F1 QNOVO fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_QNOVO_V763_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v763 F1 QNOVO error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_QNOVO_V763_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET QNOVO V763 line at line {line_no}")
            continue

        ptype = int(m_ok.group(1), 16)
        psub = int(m_ok.group(2), 16)
        rev_maj = int(m_ok.group(3))
        rev_min = int(m_ok.group(4))
        en_val = int(m_ok.group(5))
        pt_sts = int(m_ok.group(6), 16)
        ptt_val = int(m_ok.group(7))
        err1 = int(m_ok.group(8), 16)
        err2 = int(m_ok.group(9), 16)
        rt_sts = int(m_ok.group(10), 16)
        pe1 = int(m_ok.group(11), 16)
        pe2 = int(m_ok.group(12), 16)
        poll = int(m_ok.group(13))

        if ptype in (0x00, 0xFF) or psub in (0x00, 0xFF):
            inv_total += 1
            regressions.append(
                f"SWEET QNOVO V763 invalid ptype/psub id={ptype:02x}/{psub:02x} at line {line_no}"
            )

        if rev_maj > 255 or rev_min > 255 or en_val > 1 or ptt_val > 255:
            oob_total += 1
            regressions.append(
                f"SWEET QNOVO V763 out-of-bounds rev={rev_maj}.{rev_min} en={en_val} "
                f"ptt={ptt_val} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET QNOVO V763 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)
        ok_samples.append({
            "line": line_no,
            "ptype": f"{ptype:02x}",
            "psub": f"{psub:02x}",
            "rev": f"{rev_maj}.{rev_min}",
            "en": en_val,
            "pt": f"{pt_sts:02x}",
            "ptt": ptt_val,
            "err": f"{err1:02x}/{err2:02x}",
            "rt": f"{rt_sts:02x}",
            "pe": f"{pe1:02x}/{pe2:02x}",
            "poll": poll,
        })
        evidence.append(_ev(line_no, text))

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetqnovo=0 set in boot-args but missing "
                "'SWEET QNOVO V763: bypassed=1 arg=sweetqnovo=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v763 F1 QNOVO bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetqnovo=0 active"
            )
        if not allow_bypass:
            regressions.append("v763 F1 QNOVO bypassed via 'sweetqnovo=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET QNOVO V763: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "qnovo_v763",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "qnovo_registered": qnovo_registered,
            "qnovo_bypassed": bypassed,
            "cmdline_sweetqnovo_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_hall_live_poll_v741(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    require_transition: bool = False,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    hall_registered = False
    transitions: list[dict[str, Any]] = []
    stopped_cfgs: list[str] = []
    prev_trans = 0
    prev_poll_ok = 0

    for line_no, text, _ in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg:
            if int(m_reg.group(4)) == 1:
                hall_registered = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_HALL_V741_STOPPED.search(text)
        if m_stop:
            bad_cfg = f"0x{m_stop.group(1).lower()}"
            stopped_cfgs.append(bad_cfg)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v741 F2 Hall GPIO124 fail-closed stopped bad_cfg={bad_cfg} at line {line_no}"
            )
            continue

        m_ev = RE_HALL_V741_EVENT.search(text)
        if m_ev:
            lid = int(m_ev.group(1))
            trans = int(m_ev.group(2))
            poll_ok = int(m_ev.group(3))
            cfg_val = int(m_ev.group(4), 16)
            io_val = int(m_ev.group(5), 16)
            rec = {
                "line": line_no,
                "lid": lid,
                "trans": trans,
                "poll_ok": poll_ok,
                "cfg": f"0x{cfg_val:08x}",
                "io": f"0x{io_val:08x}",
            }
            transitions.append(rec)
            evidence.append(_ev(line_no, text))

            if lid not in (0, 1):
                regressions.append(f"SWEET HALL V741 invalid lid={lid} at line {line_no}")
                continue

            func_sel = (cfg_val >> 2) & 0xF
            oe_bit = (cfg_val >> 9) & 0x1
            if func_sel != 0 or oe_bit != 0:
                regressions.append(
                    f"SWEET HALL V741 invalid GPIO124 mux cfg=0x{cfg_val:08x} "
                    f"(func={func_sel} oe={oe_bit}) at line {line_no}"
                )

            expected_lid = 1 if (io_val & 0x1) == 0 else 0  # active-low
            if lid != expected_lid:
                regressions.append(
                    f"SWEET HALL V741 active-low polarity mismatch lid={lid} vs io=0x{io_val:08x} "
                    f"at line {line_no}"
                )

            if trans <= prev_trans:
                regressions.append(
                    f"SWEET HALL V741 non-increasing trans={trans} (prev={prev_trans}) at line {line_no}"
                )
            if poll_ok < 2 or poll_ok < prev_poll_ok:
                regressions.append(
                    f"SWEET HALL V741 invalid poll_ok={poll_ok} (prev={prev_poll_ok}, min=2) at line {line_no}"
                )
            prev_trans = max(prev_trans, trans)
            prev_poll_ok = max(prev_poll_ok, poll_ok)

    if not hall_registered:
        regressions.append("missing 'SWEET PERIPH V740: ... hall=1' registration for v741 Hall service")
    if require_transition and not transitions:
        regressions.append("v741 F2 require_transition enabled but no 'SWEET HALL V741: lid=...' event observed")

    latest = transitions[-1] if transitions else None
    return {
        "name": "hall_live_poll_v741",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "hall_registered": hall_registered,
            "transition_events": len(transitions),
            "stopped_events": len(stopped_cfgs),
            "bad_cfg_values": stopped_cfgs,
            "latest_lid_closed": bool(latest["lid"]) if latest else None,
            "max_transitions": prev_trans,
            "max_poll_ok": prev_poll_ok,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


# ---------------------------------------------------------------------------
# Mode 11: v749 F1 PM8998 + PMI8998 + PM8005 Temp-Alarm read-only SPMI Observer
# ---------------------------------------------------------------------------

def check_tempalarm_v749(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    min_valid_domains: int = 1,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    """Verify v749 F1 PM8998/PMI8998/PM8005 Temp-Alarm read-only SPMI Observer telemetry."""
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    tempalarm_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(12) is not None:
            ta_val = int(m_reg.group(12))
            tempalarm_registered = ta_val == 1
            evidence.append(_ev(line_no, text))
            if ta_val != 1:
                regressions.append(
                    f"v749 F1 TEMPALARM registration failed: tempalarm={ta_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_TEMPALARM_OFF.search(text) and "SWEET TEMPALARM V749:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET TEMPALARM V749:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET TEMPALARM V749:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET TEMPALARM V749 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_TEMPALARM_V749_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_TEMPALARM_V749_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v749 F1 TEMPALARM fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_TEMPALARM_V749_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v749 F1 TEMPALARM error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_TEMPALARM_V749_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET TEMPALARM V749 line at line {line_no}")
            continue

        mask = int(m_ok.group(1))
        pm_raw = m_ok.group(2)
        pmi_raw = m_ok.group(7)
        pm8005_raw = m_ok.group(12)
        poll = int(m_ok.group(17))

        pm_valid = pm_raw != "na"
        pmi_valid = pmi_raw != "na"
        pm8005_valid = pm8005_raw != "na"

        expected_mask = (1 if pm_valid else 0) | (2 if pmi_valid else 0) | (4 if pm8005_valid else 0)
        valid_domains = (1 if pm_valid else 0) + (1 if pmi_valid else 0) + (1 if pm8005_valid else 0)

        rec = {
            "line": line_no,
            "mask": mask,
            "valid_domains": valid_domains,
            "pm_valid": pm_valid,
            "pmi_valid": pmi_valid,
            "pm8005_valid": pm8005_valid,
            "poll": poll,
        }
        if pm_valid:
            rec.update(pm_en=int(m_ok.group(3)), pm_stage=int(m_ok.group(4)), pm_alarm=int(m_ok.group(5)), pm_thresh_c=int(m_ok.group(6)))
        if pmi_valid:
            rec.update(pmi_en=int(m_ok.group(8)), pmi_stage=int(m_ok.group(9)), pmi_alarm=int(m_ok.group(10)), pmi_thresh_c=int(m_ok.group(11)))
        if pm8005_valid:
            rec.update(pm8005_en=int(m_ok.group(13)), pm8005_stage=int(m_ok.group(14)), pm8005_alarm=int(m_ok.group(15)), pm8005_thresh_c=int(m_ok.group(16)))

        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

        if mask < 1 or mask > V749_TEMPALARM_MAX_MASK or mask != expected_mask:
            inv_total += 1
            regressions.append(
                f"SWEET TEMPALARM V749 invalid/mismatched mask={mask} (expected {expected_mask}) at line {line_no}"
            )
        elif valid_domains < min_valid_domains:
            regressions.append(
                f"SWEET TEMPALARM V749 valid_domains={valid_domains} below min_valid_domains={min_valid_domains} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET TEMPALARM V749 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweettempalarm=0 set in boot-args but missing "
                "'SWEET TEMPALARM V749: bypassed=1 arg=sweettempalarm=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v749 F1 TEMPALARM bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweettempalarm=0 active"
            )
        if not allow_bypass:
            regressions.append("v749 F1 TEMPALARM bypassed via 'sweettempalarm=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET TEMPALARM V749: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "tempalarm_v749",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "tempalarm_registered": tempalarm_registered,
            "tempalarm_bypassed": bypassed,
            "cmdline_sweettempalarm_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "total_domains": V749_TEMPALARM_TOTAL_DOMAINS,
            "min_valid_domains_observed": min((r["valid_domains"] for r in ok_samples), default=None),
            "max_valid_domains_observed": max((r["valid_domains"] for r in ok_samples), default=None),
            "pm_samples": sum(1 for r in ok_samples if r["pm_valid"]),
            "pmi_samples": sum(1 for r in ok_samples if r["pmi_valid"]),
            "pm8005_samples": sum(1 for r in ok_samples if r["pm8005_valid"]),
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_coincell_v750(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    coincell_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(13) is not None:
            cc_val = int(m_reg.group(13))
            coincell_registered = cc_val == 1
            evidence.append(_ev(line_no, text))
            if cc_val != 1:
                regressions.append(
                    f"v750 F1 COINCELL registration failed: coincell={cc_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_COINCELL_OFF.search(text) and "SWEET COINCELL V750:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET COINCELL V750:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET COINCELL V750:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET COINCELL V750 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_COINCELL_V750_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_COINCELL_V750_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v750 F1 COINCELL fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_COINCELL_V750_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v750 F1 COINCELL error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_COINCELL_V750_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET COINCELL V750 line at line {line_no}")
            continue

        en = int(m_ok.group(1))
        rset = int(m_ok.group(2))
        vset = int(m_ok.group(3))
        ptype = int(m_ok.group(4), 16)
        psub = int(m_ok.group(5), 16)
        poll = int(m_ok.group(6))

        rec = {
            "line": line_no,
            "en": en,
            "rset": rset,
            "vset": vset,
            "ptype": f"0x{ptype:02x}",
            "psub": f"0x{psub:02x}",
            "poll": poll,
        }
        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

        if rset not in V750_COINCELL_RSET_OHMS:
            inv_total += 1
            regressions.append(f"SWEET COINCELL V750 invalid rset={rset} at line {line_no}")
        if vset not in V750_COINCELL_VSET_MVS:
            inv_total += 1
            regressions.append(f"SWEET COINCELL V750 invalid vset={vset} at line {line_no}")
        if ptype == 0 or ptype == 0xFF or psub == 0 or psub == 0xFF:
            inv_total += 1
            regressions.append(
                f"SWEET COINCELL V750 invalid ptype=0x{ptype:02x} psub=0x{psub:02x} at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET COINCELL V750 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetcoincell=0 set in boot-args but missing "
                "'SWEET COINCELL V750: bypassed=1 arg=sweetcoincell=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v750 F1 COINCELL bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetcoincell=0 active"
            )
        if not allow_bypass:
            regressions.append("v750 F1 COINCELL bypassed via 'sweetcoincell=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET COINCELL V750: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "coincell_v750",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "coincell_registered": coincell_registered,
            "coincell_bypassed": bypassed,
            "cmdline_sweetcoincell_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


# ---------------------------------------------------------------------------
# Mode 10: v748 F1 PM8998 VADC-HC/ADC-TM + PMI8998 RRADC read-only SPMI Observer
# ---------------------------------------------------------------------------

def check_vadc_v748(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    min_valid_domains: int = 1,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    """Verify v748 F1 PMIC VADC/ADC-TM/RRADC read-only SPMI Observer telemetry."""
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    vadc_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(11) is not None:
            vadc_val = int(m_reg.group(11))
            vadc_registered = vadc_val == 1
            evidence.append(_ev(line_no, text))
            if vadc_val != 1:
                regressions.append(
                    f"v748 F1 VADC registration failed: vadc={vadc_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_VADC_OFF.search(text) and "SWEET VADC V748:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET VADC V748:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET VADC V748:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET VADC V748 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_VADC_V748_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_VADC_V748_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v748 F1 VADC fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_VADC_V748_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v748 F1 VADC error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_VADC_V748_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET VADC V748 line at line {line_no}")
            continue

        mask = int(m_ok.group(1))
        v31_raw = m_ok.group(2)
        tm34_raw = m_ok.group(6)
        rr245_raw = m_ok.group(10)
        poll = int(m_ok.group(14))

        v31_valid = v31_raw != "na"
        tm34_valid = tm34_raw != "na"
        rr245_valid = rr245_raw != "na"

        dom_pm_vadc = v31_valid and tm34_valid
        dom_pmi_rradc = rr245_valid
        expected_mask = (1 if dom_pm_vadc else 0) | (2 if dom_pmi_rradc else 0)
        valid_domains = (1 if dom_pm_vadc else 0) + (1 if dom_pmi_rradc else 0)

        rec = {
            "line": line_no,
            "mask": mask,
            "valid_domains": valid_domains,
            "v31_valid": v31_valid,
            "tm34_valid": tm34_valid,
            "rr245_valid": rr245_valid,
            "poll": poll,
        }
        if v31_valid:
            rec.update(v31_en=int(m_ok.group(3)), v31_st1=m_ok.group(4).lower(), v31_raw16=m_ok.group(5).lower())
        if tm34_valid:
            rec.update(tm34_en=int(m_ok.group(7)), tm34_st1=m_ok.group(8).lower(), tm34_raw16=m_ok.group(9).lower())
        if rr245_valid:
            rec.update(rr245_en=int(m_ok.group(11)), rr245_st1=m_ok.group(12).lower(), rr245_raw16=m_ok.group(13).lower())

        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

        if mask < 1 or mask > V748_VADC_MAX_MASK or mask != expected_mask:
            inv_total += 1
            regressions.append(
                f"SWEET VADC V748 invalid/mismatched mask={mask} (expected {expected_mask}) at line {line_no}"
            )
        elif valid_domains < min_valid_domains:
            regressions.append(
                f"SWEET VADC V748 valid_domains={valid_domains} below min_valid_domains={min_valid_domains} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET VADC V748 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetvadc=0 set in boot-args but missing "
                "'SWEET VADC V748: bypassed=1 arg=sweetvadc=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v748 F1 VADC bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetvadc=0 active"
            )
        if not allow_bypass:
            regressions.append("v748 F1 VADC bypassed via 'sweetvadc=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET VADC V748: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "vadc_v748",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "vadc_registered": vadc_registered,
            "vadc_bypassed": bypassed,
            "cmdline_sweetvadc_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "total_domains": V748_VADC_TOTAL_DOMAINS,
            "min_valid_domains_observed": min((r["valid_domains"] for r in ok_samples), default=None),
            "max_valid_domains_observed": max((r["valid_domains"] for r in ok_samples), default=None),
            "v31_samples": sum(1 for r in ok_samples if r["v31_valid"]),
            "tm34_samples": sum(1 for r in ok_samples if r["tm34_valid"]),
            "rr245_samples": sum(1 for r in ok_samples if r["rr245_valid"]),
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


# ---------------------------------------------------------------------------
# Mode 6: v744 F1 PM8998 PON + PMI8998 SMB2/FG3 read-only SPMI Observer telemetry
# ---------------------------------------------------------------------------

def check_pwrtele_v744(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    min_valid_domains: int = 1,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    """Verify v744 F1 PM8998 PON + PMI8998 SMB2/FG3 read-only SPMI Observer telemetry."""
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    warnings: list[str] = []

    pwr_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0
    smb2_sft_exp_warnings = 0

    chgr_sft_exp_corroborated = False
    chgr_thermal_or_fatal = False
    for _, text, _ in boot_lines:
        if "SWEET CHGR V757:" not in text:
            continue
        m_chgr = RE_CHGR_V757_OK.search(text)
        if not m_chgr:
            continue
        c_temp = m_chgr.group(6)
        c_err = m_chgr.group(7)
        if c_temp in ("hot", "cold") or c_err in ("bat_ov", "term_miss"):
            chgr_thermal_or_fatal = True
        elif c_err == "sft_exp" and c_temp == "ok":
            chgr_sft_exp_corroborated = True

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(7) is not None:
            pwr_val = int(m_reg.group(7))
            pwr_registered = pwr_val == 1
            evidence.append(_ev(line_no, text))
            if pwr_val != 1:
                regressions.append(
                    f"v744 F1 PWRTELE registration failed: pwr={pwr_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PWRTELE_OFF.search(text) and "SWEET PWRTELE V744:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PWRTELE V744:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PWRTELE V744:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PWRTELE V744 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PWRTELE_V744_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PWRTELE_V744_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v744 F1 PWRTELE fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PWRTELE_V744_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v744 F1 PWRTELE error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PWRTELE_V744_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PWRTELE V744 line at line {line_no}")
            continue

        mask = int(m_ok.group(1))
        pon_raw = m_ok.group(2)
        smb_raw = m_ok.group(6)
        fg_raw = m_ok.group(14)
        poll = int(m_ok.group(19))

        pon_valid = pon_raw != "na"
        smb_valid = smb_raw != "na"
        fg_valid = fg_raw != "na"
        expected_mask = (1 if pon_valid else 0) | (2 if smb_valid else 0) | (4 if fg_valid else 0)
        valid_domains = (1 if pon_valid else 0) + (1 if smb_valid else 0) + (1 if fg_valid else 0)

        rec: dict[str, Any] = {
            "line": line_no,
            "mask": mask,
            "valid_domains": valid_domains,
            "pon_valid": pon_valid,
            "smb_valid": smb_valid,
            "fg_valid": fg_valid,
            "poll": poll,
        }

        if pon_valid:
            pon_r1 = int(m_ok.group(3), 16)
            warm_r1 = int(m_ok.group(4), 16)
            pon_route = int(m_ok.group(5), 16)
            rec.update(pon_reason1=pon_r1, warm_reset1=warm_r1, pon_route=pon_route)
            if pon_r1 == 0xFF and warm_r1 == 0xFF and pon_route == 0xFF:
                oob_total += 1
                regressions.append(f"SWEET PWRTELE V744 dead-bus PON 0xff/0xff/0xff at line {line_no}")

        if smb_valid:
            st1 = int(m_ok.group(7), 16)
            st2 = int(m_ok.group(8), 16)
            st3 = int(m_ok.group(9), 16)
            st4 = int(m_ok.group(10), 16)
            st7 = int(m_ok.group(11), 16)
            cfg2 = int(m_ok.group(12), 16)
            usbin = int(m_ok.group(13), 16)
            rec.update(smb2_st1=st1, smb2_st2=st2, smb2_st3=st3, smb2_st4=st4,
                       smb2_st7=st7, smb2_cfg2=cfg2, usbin_rt=usbin)
            if st2 & LILAC_SMB2_HARD_ERROR_MASK:
                fatal_bits = st2 & LILAC_SMB2_FATAL_ERROR_MASK
                is_benign_sft_exp = (
                    fatal_bits == 0
                    and not chgr_thermal_or_fatal
                    and (
                        st2 == LILAC_SMB2_USB_SFT_EXPIRE_ST2
                        or (
                            (st2 & LILAC_SMB2_HARD_ERROR_MASK) == LILAC_SMB2_SFT_EXPIRE_BIT
                            and chgr_sft_exp_corroborated
                        )
                    )
                )
                if is_benign_sft_exp:
                    smb2_sft_exp_warnings += 1
                    corr = (
                        "corroborated by CHGR V757 err=sft_exp temp=ok"
                        if chgr_sft_exp_corroborated
                        else "standard overnight USB charge-safety-timer expiry mask"
                    )
                    warnings.append(
                        f"SWEET PWRTELE V744 SMB2 non-fatal SFT_EXPIRE st2=0x{st2:02x} ({corr}) at line {line_no}"
                    )
                else:
                    regressions.append(
                        f"SWEET PWRTELE V744 SMB2 hard error st2=0x{st2:02x} at line {line_no}"
                    )

        if fg_valid:
            soc = int(m_ok.group(15))
            vbat = int(m_ok.group(16))
            ibat = int(m_ok.group(18)) if m_ok.group(18) is not None else None
            rec.update(soc_pct=soc, vbat_mv=vbat, ibat_ma=ibat)
            if soc > 100:
                oob_total += 1
                regressions.append(f"SWEET PWRTELE V744 FG3 soc={soc}% > 100 at line {line_no}")
            if vbat < V744_PWRTELE_VBAT_MIN_MV or vbat > V744_PWRTELE_VBAT_MAX_MV:
                oob_total += 1
                regressions.append(
                    f"SWEET PWRTELE V744 FG3 vbat={vbat}mV outside [{V744_PWRTELE_VBAT_MIN_MV}, {V744_PWRTELE_VBAT_MAX_MV}] at line {line_no}"
                )
            if ibat is not None and (ibat < V744_PWRTELE_IBAT_MIN_MA or ibat > V744_PWRTELE_IBAT_MAX_MA):
                oob_total += 1
                regressions.append(
                    f"SWEET PWRTELE V744 FG3 ibat={ibat}mA outside [{V744_PWRTELE_IBAT_MIN_MA}, {V744_PWRTELE_IBAT_MAX_MA}] at line {line_no}"
                )

        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

        if mask < 1 or mask > V744_PWRTELE_MAX_MASK or mask != expected_mask:
            inv_total += 1
            regressions.append(
                f"SWEET PWRTELE V744 invalid/mismatched mask={mask} (expected {expected_mask}) at line {line_no}"
            )
        elif valid_domains < min_valid_domains:
            regressions.append(
                f"SWEET PWRTELE V744 valid_domains={valid_domains} below min_valid_domains={min_valid_domains} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PWRTELE V744 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpwrtele=0 set in boot-args but missing "
                "'SWEET PWRTELE V744: bypassed=1 arg=sweetpwrtele=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v744 F1 PWRTELE bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpwrtele=0 active"
            )
        if not allow_bypass:
            regressions.append("v744 F1 PWRTELE bypassed via 'sweetpwrtele=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PWRTELE V744: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    vbat_vals = [r["vbat_mv"] for r in ok_samples if "vbat_mv" in r]
    return {
        "name": "pwrtele_v744",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pwr_registered": pwr_registered,
            "pwrtele_bypassed": bypassed,
            "cmdline_sweetpwrtele_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "total_domains": V744_PWRTELE_TOTAL_DOMAINS,
            "min_valid_domains_observed": min((r["valid_domains"] for r in ok_samples), default=None),
            "max_valid_domains_observed": max((r["valid_domains"] for r in ok_samples), default=None),
            "pon_samples": sum(1 for r in ok_samples if r["pon_valid"]),
            "smb_samples": sum(1 for r in ok_samples if r["smb_valid"]),
            "fg_samples": sum(1 for r in ok_samples if r["fg_valid"]),
            "vbat_min_mv": min(vbat_vals) if vbat_vals else None,
            "vbat_max_mv": max(vbat_vals) if vbat_vals else None,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "smb2_sft_exp_warnings": smb2_sft_exp_warnings,
            "smb2_sft_exp_corroborated": chgr_sft_exp_corroborated,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "warnings": warnings,
        "regressions": regressions,
    }


# ---------------------------------------------------------------------------
# Mode 7: v745 F1 PM8998 RTC Counter + Alarm + Uptime Drift read-only SPMI Observer
# ---------------------------------------------------------------------------

def check_pmicrtc_v745(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    min_valid_domains: int = 1,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    """Verify v745 F1 PM8998 RTC Counter + Alarm + Uptime Drift read-only SPMI Observer telemetry."""
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    rtc_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    prev_rtc_sec: int | None = None
    inv_total = 0
    oob_total = 0
    stalled_samples = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(8) is not None:
            rtc_val = int(m_reg.group(8))
            rtc_registered = rtc_val == 1
            evidence.append(_ev(line_no, text))
            if rtc_val != 1:
                regressions.append(
                    f"v745 F1 PMICRTC registration failed: rtc={rtc_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PMICRTC_OFF.search(text) and "SWEET PMICRTC V745:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PMICRTC V745:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PMICRTC V745:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PMICRTC V745 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PMICRTC_V745_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PMICRTC_V745_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v745 F1 PMICRTC fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PMICRTC_V745_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v745 F1 PMICRTC error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PMICRTC_V745_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PMICRTC V745 line at line {line_no}")
            continue

        mask = int(m_ok.group(1))
        rtc_raw = m_ok.group(2)
        alm_raw = m_ok.group(7)
        poll = int(m_ok.group(11))

        rtc_valid = rtc_raw != "na"
        alm_valid = alm_raw != "na"
        expected_mask = (1 if rtc_valid else 0) | (2 if alm_valid else 0)
        valid_domains = (1 if rtc_valid else 0) + (1 if alm_valid else 0)

        rec: dict[str, Any] = {
            "line": line_no,
            "mask": mask,
            "valid_domains": valid_domains,
            "rtc_valid": rtc_valid,
            "alm_valid": alm_valid,
            "poll": poll,
        }

        if rtc_valid:
            rtc_sec = int(m_ok.group(3))
            rtc_en = int(m_ok.group(4))
            drift_s = int(m_ok.group(5))
            stale = int(m_ok.group(6))
            rec.update(rtc_sec=rtc_sec, rtc_en=rtc_en, drift_s=drift_s, stale=stale)
            if rtc_sec >= V745_PMICRTC_DEAD_U32:
                oob_total += 1
                regressions.append(
                    f"SWEET PMICRTC V745 dead-bus rtc={rtc_sec} (0xffffffff) at line {line_no}"
                )
            if prev_rtc_sec is not None and rtc_sec < prev_rtc_sec:
                oob_total += 1
                regressions.append(
                    f"SWEET PMICRTC V745 backwards rtc jump {rtc_sec} < {prev_rtc_sec} at line {line_no}"
                )
            prev_rtc_sec = rtc_sec
            if abs(drift_s) > V745_PMICRTC_MAX_DRIFT_S:
                oob_total += 1
                regressions.append(
                    f"SWEET PMICRTC V745 |drift|={abs(drift_s)}s > {V745_PMICRTC_MAX_DRIFT_S}s at line {line_no}"
                )
            if stale != 0:
                stalled_samples += 1
                regressions.append(f"SWEET PMICRTC V745 rtc stalled (stale=1) at line {line_no}")

        if alm_valid:
            alm_en = int(m_ok.group(8))
            alm_fired = int(m_ok.group(9))
            alm_sec = int(m_ok.group(10))
            rec.update(alm_en=alm_en, alm_fired=alm_fired, alm_sec=alm_sec)
            if alm_sec >= V745_PMICRTC_DEAD_U32:
                oob_total += 1
                regressions.append(
                    f"SWEET PMICRTC V745 dead-bus alm={alm_sec} (0xffffffff) at line {line_no}"
                )

        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

        if mask < 1 or mask > V745_PMICRTC_MAX_MASK or mask != expected_mask:
            inv_total += 1
            regressions.append(
                f"SWEET PMICRTC V745 invalid/mismatched mask={mask} (expected {expected_mask}) at line {line_no}"
            )
        elif valid_domains < min_valid_domains:
            regressions.append(
                f"SWEET PMICRTC V745 valid_domains={valid_domains} below min_valid_domains={min_valid_domains} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PMICRTC V745 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpmicrtc=0 set in boot-args but missing "
                "'SWEET PMICRTC V745: bypassed=1 arg=sweetpmicrtc=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v745 F1 PMICRTC bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpmicrtc=0 active"
            )
        if not allow_bypass:
            regressions.append("v745 F1 PMICRTC bypassed via 'sweetpmicrtc=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PMICRTC V745: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    rtc_secs = [r["rtc_sec"] for r in ok_samples if "rtc_sec" in r]
    drifts = [r["drift_s"] for r in ok_samples if "drift_s" in r]
    return {
        "name": "pmicrtc_v745",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "rtc_registered": rtc_registered,
            "pmicrtc_bypassed": bypassed,
            "cmdline_sweetpmicrtc_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "total_domains": V745_PMICRTC_TOTAL_DOMAINS,
            "min_valid_domains_observed": min((r["valid_domains"] for r in ok_samples), default=None),
            "max_valid_domains_observed": max((r["valid_domains"] for r in ok_samples), default=None),
            "rtc_samples": sum(1 for r in ok_samples if r["rtc_valid"]),
            "alm_samples": sum(1 for r in ok_samples if r["alm_valid"]),
            "rtc_min_sec": min(rtc_secs) if rtc_secs else None,
            "rtc_max_sec": max(rtc_secs) if rtc_secs else None,
            "drift_min_s": min(drifts) if drifts else None,
            "drift_max_s": max(drifts) if drifts else None,
            "stalled_samples": stalled_samples,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


# ---------------------------------------------------------------------------
# Mode 8: v746 F1 PMI8998 IBB/LAB + PM8998 S10/S13 + PM8005 S1 read-only SPMI Observer
# ---------------------------------------------------------------------------

def check_vreg_v746(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    min_valid_domains: int = 1,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    """Verify v746 F1 PMIC Regulator Status read-only SPMI Observer telemetry."""
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    vreg_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(9) is not None:
            vreg_val = int(m_reg.group(9))
            vreg_registered = vreg_val == 1
            evidence.append(_ev(line_no, text))
            if vreg_val != 1:
                regressions.append(
                    f"v746 F1 VREG registration failed: vreg={vreg_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_VREG_OFF.search(text) and "SWEET VREG V746:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET VREG V746:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET VREG V746:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET VREG V746 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_VREG_V746_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_VREG_V746_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v746 F1 VREG fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_VREG_V746_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v746 F1 VREG error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_VREG_V746_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET VREG V746 line at line {line_no}")
            continue

        mask = int(m_ok.group(1))
        ibb_raw = m_ok.group(2)
        lab_raw = m_ok.group(6)
        s10_raw = m_ok.group(10)
        s13_raw = m_ok.group(13)
        s1_raw = m_ok.group(16)
        poll = int(m_ok.group(19))

        ibb_valid = ibb_raw != "na"
        lab_valid = lab_raw != "na"
        s10_valid = s10_raw != "na"
        s13_valid = s13_raw != "na"
        s1_valid = s1_raw != "na"

        dom_labibb = ibb_valid or lab_valid
        dom_pm8998_smps = s10_valid or s13_valid
        dom_pm8005_smps = s1_valid
        expected_mask = (1 if dom_labibb else 0) | (2 if dom_pm8998_smps else 0) | (4 if dom_pm8005_smps else 0)
        valid_domains = (1 if dom_labibb else 0) + (1 if dom_pm8998_smps else 0) + (1 if dom_pm8005_smps else 0)

        rec = {
            "line": line_no,
            "mask": mask,
            "valid_domains": valid_domains,
            "ibb_valid": ibb_valid,
            "lab_valid": lab_valid,
            "s10_valid": s10_valid,
            "s13_valid": s13_valid,
            "s1_valid": s1_valid,
            "poll": poll,
        }

        if ibb_valid:
            ibb_en = int(m_ok.group(3))
            ibb_ok = int(m_ok.group(4))
            ibb_mv = int(m_ok.group(5))
            rec.update(ibb_en=ibb_en, ibb_ok=ibb_ok, ibb_mv=ibb_mv)
            if ibb_mv < V746_VREG_IBB_MIN_MV or ibb_mv > V746_VREG_IBB_MAX_MV:
                oob_total += 1
                regressions.append(
                    f"SWEET VREG V746 ibb_mv={ibb_mv} out of [{V746_VREG_IBB_MIN_MV}, {V746_VREG_IBB_MAX_MV}] at line {line_no}"
                )

        if lab_valid:
            lab_en = int(m_ok.group(7))
            lab_ok = int(m_ok.group(8))
            lab_mv = int(m_ok.group(9))
            rec.update(lab_en=lab_en, lab_ok=lab_ok, lab_mv=lab_mv)
            if lab_mv < V746_VREG_LAB_MIN_MV or lab_mv > V746_VREG_LAB_MAX_MV:
                oob_total += 1
                regressions.append(
                    f"SWEET VREG V746 lab_mv={lab_mv} out of [{V746_VREG_LAB_MIN_MV}, {V746_VREG_LAB_MAX_MV}] at line {line_no}"
                )

        if s10_valid:
            rec.update(s10_en=int(m_ok.group(11)), s10_ok=int(m_ok.group(12)))
        if s13_valid:
            rec.update(s13_en=int(m_ok.group(14)), s13_ok=int(m_ok.group(15)))
        if s1_valid:
            rec.update(s1_en=int(m_ok.group(17)), s1_ok=int(m_ok.group(18)))

        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

        if mask < 1 or mask > V746_VREG_MAX_MASK or mask != expected_mask:
            inv_total += 1
            regressions.append(
                f"SWEET VREG V746 invalid/mismatched mask={mask} (expected {expected_mask}) at line {line_no}"
            )
        elif valid_domains < min_valid_domains:
            regressions.append(
                f"SWEET VREG V746 valid_domains={valid_domains} below min_valid_domains={min_valid_domains} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET VREG V746 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetvreg=0 set in boot-args but missing "
                "'SWEET VREG V746: bypassed=1 arg=sweetvreg=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v746 F1 VREG bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetvreg=0 active"
            )
        if not allow_bypass:
            regressions.append("v746 F1 VREG bypassed via 'sweetvreg=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET VREG V746: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    ibb_mvs = [r["ibb_mv"] for r in ok_samples if "ibb_mv" in r]
    lab_mvs = [r["lab_mv"] for r in ok_samples if "lab_mv" in r]
    return {
        "name": "vreg_v746",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "vreg_registered": vreg_registered,
            "vreg_bypassed": bypassed,
            "cmdline_sweetvreg_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "total_domains": V746_VREG_TOTAL_DOMAINS,
            "min_valid_domains_observed": min((r["valid_domains"] for r in ok_samples), default=None),
            "max_valid_domains_observed": max((r["valid_domains"] for r in ok_samples), default=None),
            "ibb_samples": sum(1 for r in ok_samples if r["ibb_valid"]),
            "lab_samples": sum(1 for r in ok_samples if r["lab_valid"]),
            "s10_samples": sum(1 for r in ok_samples if r["s10_valid"]),
            "s13_samples": sum(1 for r in ok_samples if r["s13_valid"]),
            "s1_samples": sum(1 for r in ok_samples if r["s1_valid"]),
            "ibb_min_mv": min(ibb_mvs) if ibb_mvs else None,
            "ibb_max_mv": max(ibb_mvs) if ibb_mvs else None,
            "lab_min_mv": min(lab_mvs) if lab_mvs else None,
            "lab_max_mv": max(lab_mvs) if lab_mvs else None,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


# ---------------------------------------------------------------------------
# Mode 9: v747 F1 PM8998 + PMI8998 GPIO read-only SPMI Observer
# ---------------------------------------------------------------------------

def check_pmicgpio_v747(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    min_valid_domains: int = 1,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    """Verify v747 F1 PMIC GPIO Status read-only SPMI Observer telemetry."""
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    pmicgpio_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0
    inv_total = 0
    oob_total = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(10) is not None:
            pg_val = int(m_reg.group(10))
            pmicgpio_registered = pg_val == 1
            evidence.append(_ev(line_no, text))
            if pg_val != 1:
                regressions.append(
                    f"v747 F1 PMICGPIO registration failed: pmicgpio={pg_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_PMICGPIO_OFF.search(text) and "SWEET PMICGPIO V747:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET PMICGPIO V747:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET PMICGPIO V747:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET PMICGPIO V747 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_PMICGPIO_V747_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_PMICGPIO_V747_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
            }
            inv_total = max(inv_total, rec["inv"])
            oob_total = max(oob_total, rec["oob"])
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v747 F1 PMICGPIO fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} at line {line_no}"
            )
            continue

        m_err = RE_PMICGPIO_V747_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v747 F1 PMICGPIO error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_PMICGPIO_V747_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET PMICGPIO V747 line at line {line_no}")
            continue

        mask = int(m_ok.group(1))
        g5_raw = m_ok.group(2)
        g6_raw = m_ok.group(6)
        g20_raw = m_ok.group(10)
        g21_raw = m_ok.group(14)
        i1_raw = m_ok.group(18)
        i5_raw = m_ok.group(22)
        poll = int(m_ok.group(26))

        g5_valid = g5_raw != "na"
        g6_valid = g6_raw != "na"
        g20_valid = g20_raw != "na"
        g21_valid = g21_raw != "na"
        i1_valid = i1_raw != "na"
        i5_valid = i5_raw != "na"

        dom_pm8998 = g5_valid and g6_valid and g20_valid and g21_valid
        dom_pmi8998 = i1_valid and i5_valid
        expected_mask = (1 if dom_pm8998 else 0) | (2 if dom_pmi8998 else 0)
        valid_domains = (1 if dom_pm8998 else 0) + (1 if dom_pmi8998 else 0)

        rec = {
            "line": line_no,
            "mask": mask,
            "valid_domains": valid_domains,
            "g5_valid": g5_valid,
            "g6_valid": g6_valid,
            "g20_valid": g20_valid,
            "g21_valid": g21_valid,
            "i1_valid": i1_valid,
            "i5_valid": i5_valid,
            "poll": poll,
        }
        if g5_valid:
            rec.update(g5_en=int(m_ok.group(3)), g5_mode=int(m_ok.group(4)), g5_lvl=int(m_ok.group(5)))
        if g6_valid:
            rec.update(g6_en=int(m_ok.group(7)), g6_mode=int(m_ok.group(8)), g6_lvl=int(m_ok.group(9)))
        if g20_valid:
            rec.update(g20_en=int(m_ok.group(11)), g20_mode=int(m_ok.group(12)), g20_lvl=int(m_ok.group(13)))
        if g21_valid:
            rec.update(g21_en=int(m_ok.group(15)), g21_mode=int(m_ok.group(16)), g21_lvl=int(m_ok.group(17)))
        if i1_valid:
            rec.update(i1_en=int(m_ok.group(19)), i1_mode=int(m_ok.group(20)), i1_lvl=int(m_ok.group(21)))
        if i5_valid:
            rec.update(i5_en=int(m_ok.group(23)), i5_mode=int(m_ok.group(24)), i5_lvl=int(m_ok.group(25)))

        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

        if mask < 1 or mask > V747_PMICGPIO_MAX_MASK or mask != expected_mask:
            inv_total += 1
            regressions.append(
                f"SWEET PMICGPIO V747 invalid/mismatched mask={mask} (expected {expected_mask}) at line {line_no}"
            )
        elif valid_domains < min_valid_domains:
            regressions.append(
                f"SWEET PMICGPIO V747 valid_domains={valid_domains} below min_valid_domains={min_valid_domains} at line {line_no}"
            )

        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET PMICGPIO V747 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetpmicgpio=0 set in boot-args but missing "
                "'SWEET PMICGPIO V747: bypassed=1 arg=sweetpmicgpio=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v747 F1 PMICGPIO bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"SPMI poll line(s) while sweetpmicgpio=0 active"
            )
        if not allow_bypass:
            regressions.append("v747 F1 PMICGPIO bypassed via 'sweetpmicgpio=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET PMICGPIO V747: ok=1 ...' read-only SPMI Observer telemetry line"
            )

    return {
        "name": "pmicgpio_v747",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "pmicgpio_registered": pmicgpio_registered,
            "pmicgpio_bypassed": bypassed,
            "cmdline_sweetpmicgpio_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "inv": inv_total,
            "oob": oob_total,
            "total_domains": V747_PMICGPIO_TOTAL_DOMAINS,
            "min_valid_domains_observed": min((r["valid_domains"] for r in ok_samples), default=None),
            "max_valid_domains_observed": max((r["valid_domains"] for r in ok_samples), default=None),
            "g5_samples": sum(1 for r in ok_samples if r["g5_valid"]),
            "g6_samples": sum(1 for r in ok_samples if r["g6_valid"]),
            "g20_samples": sum(1 for r in ok_samples if r["g20_valid"]),
            "g21_samples": sum(1 for r in ok_samples if r["g21_valid"]),
            "i1_samples": sum(1 for r in ok_samples if r["i1_valid"]),
            "i5_samples": sum(1 for r in ok_samples if r["i5_valid"]),
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


# ---------------------------------------------------------------------------
# Mode 4: v742 F1 TSENS read-only on-chip thermal telemetry checks
# ---------------------------------------------------------------------------

def check_tsens_v742(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    min_valid_zones: int = 1,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    tsens_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    tsens0_ready = False
    tsens1_ready = False
    all_temps_in_window = True
    observed_temps: list[float] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(5) is not None:
            tsens_val = int(m_reg.group(5))
            tsens_registered = tsens_val == 1
            evidence.append(_ev(line_no, text))
            if tsens_val != 1:
                regressions.append(
                    f"v742 F1 TSENS registration failed: tsens={tsens_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_TSENS_OFF.search(text) and "SWEET TSENS V742:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET TSENS V742:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET TSENS V742:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET TSENS V742 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_TSENS_V742_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_TSENS_V742_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
                "s0": f"0x{m_stop.group(4).lower()}",
                "s1": f"0x{m_stop.group(5).lower()}",
            }
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v742 F1 TSENS fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} s0={rec['s0']} s1={rec['s1']} at line {line_no}"
            )
            continue

        m_err = RE_TSENS_V742_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v742 F1 TSENS error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_TSENS_V742_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET TSENS V742 line at line {line_no}")
            continue

        valid = int(m_ok.group(1))
        total = int(m_ok.group(2))
        cpu_c = float(m_ok.group(3))
        gpu_c = float(m_ok.group(4))
        soc_max_c = float(m_ok.group(5))
        s0_maj = int(m_ok.group(6))
        s0_min = int(m_ok.group(7))
        s1_maj = int(m_ok.group(8))
        s1_min = int(m_ok.group(9))
        poll = int(m_ok.group(10))
        inv = int(m_ok.group(11))
        oob = int(m_ok.group(12))

        rec = {
            "line": line_no,
            "valid": valid,
            "total": total,
            "cpu_c": cpu_c,
            "gpu_c": gpu_c,
            "soc_max_c": soc_max_c,
            "hw_s0": f"{s0_maj}.{s0_min}",
            "hw_s1": f"{s1_maj}.{s1_min}",
            "poll": poll,
            "inv": inv,
            "oob": oob,
        }
        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

        if total != V742_TSENS_TOTAL_ZONES:
            regressions.append(
                f"SWEET TSENS V742 unexpected total zones={total} "
                f"(expected {V742_TSENS_TOTAL_ZONES}) at line {line_no}"
            )
        if valid < 1 or valid > total:
            regressions.append(
                f"SWEET TSENS V742 invalid valid_zones={valid}/{total} at line {line_no}"
            )
        elif valid < min_valid_zones:
            regressions.append(
                f"SWEET TSENS V742 valid_zones={valid} below min_valid_zones={min_valid_zones} "
                f"at line {line_no}"
            )

        s0_ok = 2 <= s0_maj < 15
        s1_ok = 2 <= s1_maj < 15
        if s0_ok:
            tsens0_ready = True
        if s1_ok:
            tsens1_ready = True
        if not s0_ok and not s1_ok:
            regressions.append(
                f"SWEET TSENS V742 invalid controller hw versions "
                f"TSENS0={s0_maj}.{s0_min} TSENS1={s1_maj}.{s1_min} at line {line_no}"
            )

        for label, temp_c in (("cpu", cpu_c), ("gpu", gpu_c), ("max", soc_max_c)):
            observed_temps.append(temp_c)
            if temp_c < V742_TSENS_MIN_TEMP_C or temp_c > V742_TSENS_MAX_TEMP_C:
                all_temps_in_window = False
                regressions.append(
                    f"SWEET TSENS V742 {label}={temp_c:.1f}C outside safety window "
                    f"[{V742_TSENS_MIN_TEMP_C:.1f}C, +{V742_TSENS_MAX_TEMP_C:.1f}C] at line {line_no}"
                )
        if soc_max_c + 0.05 < cpu_c or soc_max_c + 0.05 < gpu_c:
            regressions.append(
                f"SWEET TSENS V742 max={soc_max_c:.1f}C inconsistent with "
                f"cpu={cpu_c:.1f}C gpu={gpu_c:.1f}C at line {line_no}"
            )
        if oob != 0:
            regressions.append(
                f"SWEET TSENS V742 nonzero oob={oob} at line {line_no}"
            )
        if poll < 1 or poll < prev_poll:
            regressions.append(
                f"SWEET TSENS V742 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweettsens=0 set in boot-args but missing "
                "'SWEET TSENS V742: bypassed=1 arg=sweettsens=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v742 F1 TSENS bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"MMIO poll line(s) while sweettsens=0 active"
            )
        if not allow_bypass:
            regressions.append("v742 F1 TSENS bypassed via 'sweettsens=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET TSENS V742: ok=1 ...' read-only thermal telemetry line"
            )

    return {
        "name": "tsens_v742",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "tsens_registered": tsens_registered,
            "tsens_bypassed": bypassed,
            "cmdline_sweettsens_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "tsens0_ready": tsens0_ready,
            "tsens1_ready": tsens1_ready,
            "tsens0_max_zones": V742_TSENS0_ZONES,
            "tsens1_max_zones": V742_TSENS1_ZONES,
            "total_zones": V742_TSENS_TOTAL_ZONES,
            "min_valid_zones_observed": min((r["valid"] for r in ok_samples), default=None),
            "max_valid_zones_observed": max((r["valid"] for r in ok_samples), default=None),
            "cpu_max_c": max((r["cpu_c"] for r in ok_samples), default=None),
            "gpu_max_c": max((r["gpu_c"] for r in ok_samples), default=None),
            "soc_max_c": max((r["soc_max_c"] for r in ok_samples), default=None),
            "min_temp_c_observed": min(observed_temps) if observed_temps else None,
            "max_temp_c_observed": max(observed_temps) if observed_temps else None,
            "all_temps_in_window": all_temps_in_window,
            "max_poll": prev_poll,
            "max_invalid_samples": max((r["inv"] for r in ok_samples), default=0),
            "max_oob_samples": max((r["oob"] for r in ok_samples), default=0),
            "max_line_bytes": max_line_seen,
            "over_limit_lines": over_limit_lines,
        },
        "evidence": evidence,
        "regressions": regressions,
    }

# ---------------------------------------------------------------------------
# Shared check: Serial completeness (dropped=0) & line-length gate (<= 180 B)
# ---------------------------------------------------------------------------

def check_serial_integrity(
    boot_lines: list[tuple[int, str, bytes]],
    live_lines: list[tuple[int, str, bytes]],
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    status_records: list[dict[str, Any]] = []
    for line_no, text, _ in live_lines:
        m = RE_VERMEER_STATUS.search(text)
        if m:
            rec = {
                "line": line_no,
                "events": int(m.group(1)),
                "tx": int(m.group(2)),
                "rx": int(m.group(3)),
                "log": int(m.group(4)),
                "dropped": int(m.group(5)),
            }
            status_records.append(rec)
            evidence.append(_ev(line_no, text))
            if rec["dropped"] != 0:
                regressions.append(
                    f"serial ring buffer dropped={rec['dropped']} (>0) at line {line_no}"
                )

    if not status_records:
        regressions.append("missing 'VERMEER DEBUG: K70DBG004 ... dropped=0' serial status line")

    scoped_checked = 0
    scoped_max_bytes = 0
    legacy_battery_max_bytes = 0
    over_limit: list[dict[str, Any]] = []
    for line_no, text, raw_line in boot_lines:
        scoped_nbytes: int | None = None
        is_periph_summary = False
        if text.startswith(SCOPED_LINE_PREFIXES):
            scoped_nbytes = len(raw_line)
            is_periph_summary = text.startswith(("SWEET PERIPH V740:", "SWEET PERIPH V740B:"))
        elif RE_IOK_PREFIX.match(text):
            indices = [text.find(p) for p in SCOPED_LINE_PREFIXES if p in text]
            if indices:
                idx = min(indices)
                scoped_nbytes = len(text[idx:].encode("utf-8"))
                is_periph_summary = text[idx:].startswith(("SWEET PERIPH V740:", "SWEET PERIPH V740B:"))
        if scoped_nbytes is not None:
            scoped_checked += 1
            nbytes = scoped_nbytes
            eff_limit = (
                max(max_line_bytes, PERIPH_SUMMARY_MAX_LINE_BYTES)
                if is_periph_summary
                else max_line_bytes
            )
            if nbytes > scoped_max_bytes:
                scoped_max_bytes = nbytes
            if nbytes > eff_limit:
                over_limit.append({"line": line_no, "bytes": nbytes, "text": text})
                if len(over_limit) <= 5:
                    evidence.append(_ev(line_no, text))
        elif text.startswith("SWEET BATTERY:"):
            nbytes = len(raw_line)
            if nbytes > legacy_battery_max_bytes:
                legacy_battery_max_bytes = nbytes
            if nbytes > max(max_line_bytes, LEGACY_BATTERY_MAX_LINE_BYTES):
                over_limit.append({"line": line_no, "bytes": nbytes, "text": text})
                if len(over_limit) <= 5:
                    evidence.append(_ev(line_no, text))

    if over_limit:
        regressions.append(
            f"{len(over_limit)} kernel/observer log line(s) exceed {max_line_bytes} B "
            f"(max={scoped_max_bytes} B, first at line {over_limit[0]['line']})"
        )

    max_dropped = max((r["dropped"] for r in status_records), default=None)
    return {
        "name": "serial_integrity",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "vermeer_status_count": len(status_records),
            "max_dropped": max_dropped,
            "dropped_zero": bool(status_records) and max_dropped == 0,
            "scoped_lines_checked": scoped_checked,
            "scoped_max_line_bytes": scoped_max_bytes,
            "legacy_battery_max_bytes": legacy_battery_max_bytes,
            "max_line_bytes_limit": max_line_bytes,
            "over_limit_count": len(over_limit),
        },
        "evidence": evidence,
        "regressions": regressions,
    }


# ---------------------------------------------------------------------------
# Mode 2: ux-turbo checks
# ---------------------------------------------------------------------------

def check_fb_refresh_30hz(
    boot_lines: list[tuple[int, str, bytes]],
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    cadences: list[int] = []
    fb_hz10_lines: list[int] = []

    for line_no, text, _ in boot_lines:
        m = RE_FB_CADENCE.search(text)
        if m:
            hz = int(m.group(1))
            cadences.append(hz)
            evidence.append(_ev(line_no, text))
            if hz != 30:
                regressions.append(
                    f"SweetFramebuffer refresh cadence={hz} Hz (expected 30 Hz) at line {line_no}"
                )
        if RE_CMDLINE_FB_HZ10.search(text):
            fb_hz10_lines.append(line_no)
            evidence.append(_ev(line_no, text))
            regressions.append(f"throttling boot-arg 'sweetfb_hz=10' detected at line {line_no}")

    if not cadences:
        regressions.append("missing 'SWEET FB: present cadence <N> Hz' line")

    return {
        "name": "fb_refresh_30hz",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "observed_hz": sorted(set(cadences)),
            "target_30hz_confirmed": bool(cadences) and all(h == 30 for h in cadences),
            "sweetfb_hz10_present": bool(fb_hz10_lines),
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_touch_fast_delay(
    boot_lines: list[tuple[int, str, bytes]],
    max_delay_s: int = 15,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []
    delays: list[int] = []
    cmdline_delays: list[int] = []

    for line_no, text, _ in boot_lines:
        m = RE_RMI4_STARTING.search(text)
        if m:
            sec = int(m.group(1))
            delays.append(sec)
            evidence.append(_ev(line_no, text))
            if sec < 1 or sec > max_delay_s:
                regressions.append(
                    f"touch cold-start delay={sec} s exceeds <= {max_delay_s} s target at line {line_no}"
                )
        m_cmd = RE_CMDLINE_RMI4_DELAY.search(text)
        if m_cmd:
            csec = int(m_cmd.group(1))
            cmdline_delays.append(csec)
            if csec < 1 or csec > max_delay_s:
                evidence.append(_ev(line_no, text))
                regressions.append(
                    f"cmdline sweetrmi4delay={csec} exceeds <= {max_delay_s} s at line {line_no}"
                )

    if not delays:
        regressions.append("missing 'SWEET RMI4: starting in <N> s' line")

    return {
        "name": "touch_fast_delay",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "observed_delay_s": sorted(set(delays)),
            "cmdline_delay_s": sorted(set(cmdline_delays)),
            "max_allowed_delay_s": max_delay_s,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def count_reportcrash_in_lines(
    lines: list[tuple[int, str, bytes]],
) -> tuple[int, int, list[dict[str, Any]]]:
    exec_count = 0
    aks_count = 0
    sample_ev: list[dict[str, Any]] = []
    for line_no, text, _ in lines:
        if RE_REPORTCRASH_EXEC.search(text):
            exec_count += 1
            if len(sample_ev) < 5:
                sample_ev.append(_ev(line_no, text))
        elif RE_REPORTCRASH_AKS.search(text):
            aks_count += 1
    return exec_count, aks_count, sample_ev


def check_quiet_stub_and_reportcrash(
    live_lines: list[tuple[int, str, bytes]],
    quiet_targets: tuple[str, ...],
    baseline_exec: int,
    baseline_aks: int,
    max_exec: int,
    max_aks: int,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    target_set = set(quiet_targets)
    hits: list[dict[str, Any]] = []
    hit_procs: set[str] = set()
    non_target_hits: list[str] = []
    bad_actions: list[int] = []

    for line_no, text, raw_line in live_lines:
        if "SWEET QUIET STUB " in text:
            m = RE_QUIET_STUB.search(text)
            evidence.append(_ev(line_no, text))
            if not m:
                regressions.append(f"malformed SWEET QUIET STUB line at line {line_no}")
                continue
            proc, pid_s, action = m.group(1), m.group(2), m.group(3)
            pid = int(pid_s)
            stub_bytes = len(text[m.start():].encode("utf-8"))
            if stub_bytes > QUIET_STUB_MAX_LINE_BYTES:
                regressions.append(
                    f"SWEET QUIET STUB line exceeds {QUIET_STUB_MAX_LINE_BYTES} B ({stub_bytes} B) at line {line_no}"
                )
            if action != "pause":
                bad_actions.append(line_no)
                regressions.append(
                    f"SWEET QUIET STUB unexpected action={action} (expected pause) at line {line_no}"
                )
            if pid <= 0:
                regressions.append(f"SWEET QUIET STUB invalid pid={pid} at line {line_no}")
            hits.append({"line": line_no, "proc": proc, "pid": pid, "action": action})
            if proc in target_set:
                hit_procs.add(proc)
            else:
                non_target_hits.append(proc)

    rc_exec, rc_aks, rc_ev = count_reportcrash_in_lines(live_lines)
    evidence.extend(rc_ev)

    if not hit_procs:
        regressions.append(
            "no target noisy process silenced by 'SWEET QUIET STUB proc=<name> pid=<pid> action=pause'"
        )
    if rc_exec > max_exec:
        regressions.append(
            f"ReportCrash exec count={rc_exec} exceeds threshold <= {max_exec} (baseline={baseline_exec})"
        )
    if rc_aks > max_aks:
        regressions.append(
            f"ReportCrash AKS storm count={rc_aks} exceeds threshold <= {max_aks} (baseline={baseline_aks})"
        )

    exec_reduction_pct = (
        round((baseline_exec - rc_exec) * 100.0 / baseline_exec, 1)
        if baseline_exec > 0
        else None
    )
    aks_reduction_pct = (
        round((baseline_aks - rc_aks) * 100.0 / baseline_aks, 1)
        if baseline_aks > 0
        else None
    )

    return {
        "name": "quiet_stub_and_reportcrash",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "quiet_stub_total_hits": len(hits),
            "silenced_target_procs": sorted(hit_procs),
            "non_target_hits": sorted(set(non_target_hits)),
            "reportcrash_exec_count": rc_exec,
            "reportcrash_aks_count": rc_aks,
            "baseline_reportcrash_exec": baseline_exec,
            "baseline_reportcrash_aks": baseline_aks,
            "reportcrash_exec_reduction_pct": exec_reduction_pct,
            "reportcrash_aks_reduction_pct": aks_reduction_pct,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


def check_geo_safearea_and_glayout(
    boot_lines: list[tuple[int, str, bytes]],
    live_lines: list[tuple[int, str, bytes]],
    expect_safearea: str = "auto",
    expected_bottom: float = 0.0,
    require_glayout: bool = False,
) -> dict[str, Any]:
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    cmdline_safearea = any("GEO_SAFEAREA=1" in text for _, text, _ in boot_lines)
    safearea_mode: dict[str, int] | None = None
    geo_windows: list[dict[str, Any]] = []
    glayout_begin: dict[str, str] | None = None
    glayout_grids: list[dict[str, Any]] = []
    glayout_end: dict[str, str] | None = None

    for line_no, text, _ in live_lines:
        m_mode = RE_GEOSAFEAREA_MODE.search(text)
        if m_mode:
            safearea_mode = {
                "enabled": int(m_mode.group(1)),
                "window_hook": int(m_mode.group(2)),
                "corner_hook": int(m_mode.group(3)),
            }
            evidence.append(_ev(line_no, text))
            continue
        m_geo = RE_GEO_SAFE_AREA.search(text)
        if m_geo:
            win = {
                "line": line_no,
                "window": int(m_geo.group(1)),
                "insets": [
                    float(m_geo.group(2)),
                    float(m_geo.group(3)),
                    float(m_geo.group(4)),
                    float(m_geo.group(5)),
                ],
            }
            geo_windows.append(win)
            evidence.append(_ev(line_no, text))
            continue
        m_gb = RE_GLAYOUT_BEGIN.search(text)
        if m_gb:
            glayout_begin = _parse_kv(m_gb.group(1))
            evidence.append(_ev(line_no, text))
            continue
        m_gg = RE_GLAYOUT_GRID.search(text)
        if m_gg:
            kv = _parse_kv(m_gg.group(1))
            glayout_grids.append({"line": line_no, **kv})
            evidence.append(_ev(line_no, text))
            continue
        m_ge = RE_GLAYOUT_END.search(text)
        if m_ge:
            glayout_end = _parse_kv(m_ge.group(1))
            evidence.append(_ev(line_no, text))
            continue

    safearea_active = (
        expect_safearea == "on"
        or (
            expect_safearea == "auto"
            and (cmdline_safearea or safearea_mode is not None)
        )
    )

    narrowed_ok = False
    if safearea_active:
        if safearea_mode is None:
            regressions.append("GEO_SAFEAREA=1 active but missing 'SWEET GEOSAFEAREA MODE enabled=1 ...'")
        else:
            if safearea_mode["enabled"] != 1 or safearea_mode["window_hook"] != 1:
                regressions.append(
                    f"GEO_SAFEAREA mode unhealthy: enabled={safearea_mode['enabled']} "
                    f"window_hook={safearea_mode['window_hook']} corner_hook={safearea_mode['corner_hook']}"
                )
        if not geo_windows:
            regressions.append("GEO_SAFEAREA=1 active but missing 'SWEET GEO: window=... safe_area=...'")
        else:
            for w in geo_windows:
                top, left, bottom, right = w["insets"]
                if (
                    abs(top - 20.0) < 0.01
                    and abs(left - 0.0) < 0.01
                    and abs(bottom - expected_bottom) < 0.01
                    and abs(right - 0.0) < 0.01
                ):
                    narrowed_ok = True
                elif top > 20.01 or bottom > expected_bottom + 0.01:
                    regressions.append(
                        f"safe_area not narrowed at line {w['line']}: "
                        f"{top:g},{left:g},{bottom:g},{right:g} (expected 20,0,{expected_bottom:g},0)"
                    )
            if not narrowed_ok and not any("safe_area not narrowed" in r for r in regressions):
                regressions.append(
                    f"no window matched expected narrowed safe_area 20,0,{expected_bottom:g},0"
                )
    elif expect_safearea == "off" and safearea_mode is not None and safearea_mode["enabled"] == 1:
        regressions.append("GEO_SAFEAREA unexpectedly enabled when --expect-safearea=off")

    # GLAYOUT rev=4 rows=5 check
    glayout_present = glayout_begin is not None or bool(glayout_grids) or glayout_end is not None
    must_check_glayout = require_glayout or safearea_active or glayout_present
    rows5_ok = False
    if must_check_glayout:
        if glayout_begin is None or glayout_begin.get("rev") != "4":
            regressions.append("missing or non-rev4 'SWEET GLAYOUT BEGIN rev=4'")
        if glayout_end is None or glayout_end.get("rev") != "4":
            regressions.append("missing or non-rev4 'SWEET GLAYOUT END rev=4'")
        else:
            for key in ("refused", "truncated", "write_failures"):
                val = glayout_end.get(key)
                if val is not None and val != "0":
                    regressions.append(f"GLAYOUT END regression: {key}={val} (expected 0)")
        if not glayout_grids:
            regressions.append("missing 'SWEET GLAYOUT GRID' record to confirm rows=5")
        else:
            for g in glayout_grids:
                if g.get("rows") == "5" and g.get("valid") == "1":
                    rows5_ok = True
            if not rows5_ok:
                found_rows = [g.get("rows") for g in glayout_grids]
                regressions.append(f"GLAYOUT GRID rows=5 valid=1 not found (observed rows={found_rows})")

    status = "PASS" if not regressions else "FAIL"
    if not safearea_active and not must_check_glayout and not regressions:
        status = "SKIP"

    return {
        "name": "geo_safearea_and_glayout",
        "status": status,
        "metrics": {
            "safearea_active": safearea_active,
            "safearea_mode": safearea_mode,
            "safearea_narrowed_20_0_0_0": narrowed_ok,
            "observed_windows": [w["insets"] for w in geo_windows],
            "glayout_rev": int(glayout_begin["rev"]) if glayout_begin and glayout_begin.get("rev", "").isdigit() else None,
            "glayout_rows5_valid": rows5_ok,
        },
        "evidence": evidence,
        "regressions": regressions,
    }




# ---------------------------------------------------------------------------
# Mode 5: v743 F1 Kryo 280 dual-cluster PLL read-only CPU frequency telemetry
# ---------------------------------------------------------------------------

def check_cpufreq_v743(
    boot_lines: list[tuple[int, str, bytes]],
    *,
    allow_bypass: bool = False,
    min_valid_clusters: int = 1,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
) -> dict[str, Any]:
    """Verify v743 F1 MSM8998 Kryo 280 Silver/Gold PLL read-only telemetry lines."""
    evidence: list[dict[str, Any]] = []
    regressions: list[str] = []

    cpufreq_registered: bool | None = None
    cmdline_bypass = False
    log_bypass = False
    ok_samples: list[dict[str, Any]] = []
    stopped_events: list[dict[str, Any]] = []
    err_events: list[dict[str, Any]] = []
    max_line_seen = 0
    over_limit_lines = 0
    prev_poll = 0

    for line_no, text, raw_line in boot_lines:
        m_reg = RE_PERIPH_V740.search(text)
        if m_reg and m_reg.group(6) is not None:
            cf_val = int(m_reg.group(6))
            cpufreq_registered = cf_val == 1
            evidence.append(_ev(line_no, text))
            if cf_val != 1:
                regressions.append(
                    f"v743 F1 CPUFREQ registration failed: cpufreq={cf_val} at line {line_no}"
                )
            continue

        if RE_CMDLINE_CPUFREQ_OFF.search(text) and "SWEET CPUFREQ V743:" not in text:
            cmdline_bypass = True
            evidence.append(_ev(line_no, text))

        if "SWEET CPUFREQ V743:" not in text:
            continue

        nbytes = _scoped_line_bytes(text, raw_line, "SWEET CPUFREQ V743:")
        if nbytes > max_line_seen:
            max_line_seen = nbytes
        if nbytes > max_line_bytes:
            over_limit_lines += 1
            regressions.append(
                f"SWEET CPUFREQ V743 line exceeds {max_line_bytes} B ({nbytes} B) at line {line_no}"
            )

        if RE_CPUFREQ_V743_BYPASSED.search(text):
            log_bypass = True
            evidence.append(_ev(line_no, text))
            continue

        m_stop = RE_CPUFREQ_V743_STOPPED.search(text)
        if m_stop:
            rec = {
                "line": line_no,
                "streak": int(m_stop.group(1)),
                "inv": int(m_stop.group(2)),
                "oob": int(m_stop.group(3)),
                "pwr_m": f"0x{m_stop.group(4).lower()}",
                "perf_m": f"0x{m_stop.group(5).lower()}",
            }
            stopped_events.append(rec)
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v743 F1 CPUFREQ fail-closed stopped streak={rec['streak']} "
                f"inv={rec['inv']} oob={rec['oob']} pwr_m={rec['pwr_m']} perf_m={rec['perf_m']} at line {line_no}"
            )
            continue

        m_err = RE_CPUFREQ_V743_ERR.search(text)
        if m_err:
            err_events.append({"line": line_no, "err": m_err.group(1)})
            evidence.append(_ev(line_no, text))
            regressions.append(
                f"v743 F1 CPUFREQ error ok=0 err={m_err.group(1)} at line {line_no}"
            )
            continue

        m_ok = RE_CPUFREQ_V743_OK.search(text)
        if not m_ok:
            evidence.append(_ev(line_no, text))
            regressions.append(f"malformed SWEET CPUFREQ V743 line at line {line_no}")
            continue

        valid = int(m_ok.group(1))
        total = int(m_ok.group(2))
        pwr_mhz = int(m_ok.group(4)) if m_ok.group(4) is not None else None
        pwr_l = int(m_ok.group(5)) if m_ok.group(5) is not None else None
        pwr_d = int(m_ok.group(6)) if m_ok.group(6) is not None else None
        perf_mhz = int(m_ok.group(8)) if m_ok.group(8) is not None else None
        perf_l = int(m_ok.group(9)) if m_ok.group(9) is not None else None
        perf_d = int(m_ok.group(10)) if m_ok.group(10) is not None else None
        lock_mask = int(m_ok.group(11))
        poll = int(m_ok.group(12))
        inv = int(m_ok.group(13))
        oob = int(m_ok.group(14))

        rec = {
            "line": line_no,
            "valid": valid,
            "total": total,
            "pwr_mhz": pwr_mhz,
            "pwr_l": pwr_l,
            "pwr_d": pwr_d,
            "perf_mhz": perf_mhz,
            "perf_l": perf_l,
            "perf_d": perf_d,
            "lock_mask": lock_mask,
            "poll": poll,
            "inv": inv,
            "oob": oob,
        }
        ok_samples.append(rec)
        evidence.append(_ev(line_no, text))

        if total != V743_CPUFREQ_TOTAL_CLUSTERS:
            regressions.append(
                f"SWEET CPUFREQ V743 unexpected total clusters={total} "
                f"(expected {V743_CPUFREQ_TOTAL_CLUSTERS}) at line {line_no}"
            )
        if valid < 1 or valid > total:
            regressions.append(
                f"SWEET CPUFREQ V743 invalid valid_clusters={valid}/{total} at line {line_no}"
            )
        elif valid < min_valid_clusters:
            regressions.append(
                f"SWEET CPUFREQ V743 valid_clusters={valid} below min_valid_clusters={min_valid_clusters} "
                f"at line {line_no}"
            )

        for label, mhz, div in (("pwr", pwr_mhz, pwr_d), ("perf", perf_mhz, perf_d)):
            if mhz is not None:
                if mhz < V743_CPUFREQ_MIN_MHZ or mhz > V743_CPUFREQ_MAX_MHZ:
                    regressions.append(
                        f"SWEET CPUFREQ V743 {label}={mhz}MHz outside safety window "
                        f"[{V743_CPUFREQ_MIN_MHZ}, {V743_CPUFREQ_MAX_MHZ}] MHz at line {line_no}"
                    )
                if div not in (1, 2, 4):
                    regressions.append(
                        f"SWEET CPUFREQ V743 {label} invalid post_div={div} at line {line_no}"
                    )
        if oob != 0:
            regressions.append(
                f"SWEET CPUFREQ V743 nonzero oob={oob} at line {line_no}"
            )
        if poll < 1 or poll <= prev_poll:
            regressions.append(
                f"SWEET CPUFREQ V743 non-monotonic poll={poll} (prev={prev_poll}) at line {line_no}"
            )
        prev_poll = max(prev_poll, poll)

    fail_closed_count = len(stopped_events) + len(err_events)
    bypassed = cmdline_bypass or log_bypass
    if bypassed:
        if cmdline_bypass and not log_bypass:
            regressions.append(
                "sweetcpufreq=0 set in boot-args but missing "
                "'SWEET CPUFREQ V743: bypassed=1 arg=sweetcpufreq=0' confirmation"
            )
        if ok_samples:
            regressions.append(
                f"v743 F1 CPUFREQ bypass violated: observed {len(ok_samples)} 'ok=1' "
                f"MMIO poll line(s) while sweetcpufreq=0 active"
            )
        if not allow_bypass:
            regressions.append("v743 F1 CPUFREQ bypassed via 'sweetcpufreq=0'")
    else:
        if not ok_samples and fail_closed_count == 0:
            regressions.append(
                "missing 'SWEET CPUFREQ V743: ok=1 ...' read-only CPU frequency telemetry line"
            )

    pwr_vals = [r["pwr_mhz"] for r in ok_samples if r["pwr_mhz"] is not None]
    perf_vals = [r["perf_mhz"] for r in ok_samples if r["perf_mhz"] is not None]

    return {
        "name": "cpufreq_v743",
        "status": "PASS" if not regressions else "FAIL",
        "metrics": {
            "cpufreq_registered": cpufreq_registered,
            "cpufreq_bypassed": bypassed,
            "cmdline_sweetcpufreq_zero": cmdline_bypass,
            "log_bypassed_confirmed": log_bypass,
            "sample_count": len(ok_samples),
            "fail_closed": fail_closed_count,
            "total_clusters": V743_CPUFREQ_TOTAL_CLUSTERS,
            "min_valid_clusters_observed": min((r["valid"] for r in ok_samples), default=None),
            "max_valid_clusters_observed": max((r["valid"] for r in ok_samples), default=None),
            "pwr_min_mhz": min(pwr_vals) if pwr_vals else None,
            "pwr_max_mhz": max(pwr_vals) if pwr_vals else None,
            "perf_min_mhz": min(perf_vals) if perf_vals else None,
            "perf_max_mhz": max(perf_vals) if perf_vals else None,
            "max_poll": prev_poll,
            "max_line_bytes_seen": max_line_seen,
            "over_limit_lines": over_limit_lines,
            "last_sample": ok_samples[-1] if ok_samples else None,
        },
        "evidence": evidence,
        "regressions": regressions,
    }


# ---------------------------------------------------------------------------
# Orchestrator
# ---------------------------------------------------------------------------

def verify_log_bytes(
    raw_bytes: bytes,
    *,
    log_label: str = "<memory>",
    modes: tuple[str, ...] = ("v740-periph", "ux-turbo"),
    token: str | None = None,
    max_line_bytes: int = DEFAULT_MAX_LINE_BYTES,
    max_touch_delay_s: int = 15,
    require_backlight_off_wake: bool = False,
    require_backlight_fade: bool = False,
    allow_idle_skip_off: bool = False,
    expect_safearea: str = "auto",
    safearea_bottom: float = 0.0,
    require_glayout: bool = False,
    quiet_targets: tuple[str, ...] = DEFAULT_QUIET_TARGETS,
    baseline_reportcrash_exec: int = 10,
    baseline_reportcrash_aks: int = 126,
    max_reportcrash_exec: int = 5,
    max_reportcrash_aks: int = 50,
    require_v741_sleep_wake: bool = False,
    allow_v741_blsync_bypass: bool = False,
    require_v741_hall_event: bool = False,
    allow_v742_tsens_bypass: bool = False,
    min_v742_tsens_zones: int = 1,
    allow_v743_cpufreq_bypass: bool = False,
    min_v743_cpufreq_clusters: int = 1,
    allow_v744_pwrtele_bypass: bool = False,
    min_v744_pwrtele_domains: int = 1,
    allow_v745_pmicrtc_bypass: bool = False,
    min_v745_pmicrtc_domains: int = 1,
    allow_v746_vreg_bypass: bool = False,
    min_v746_vreg_domains: int = 1,
    allow_v747_pmicgpio_bypass: bool = False,
    min_v747_pmicgpio_domains: int = 1,
    allow_v748_vadc_bypass: bool = False,
    min_v748_vadc_domains: int = 1,
    allow_v749_tempalarm_bypass: bool = False,
    min_v749_tempalarm_domains: int = 1,
    allow_v750_coincell_bypass: bool = False,
    allow_v751_revid_bypass: bool = False,
    min_v751_revid_domains: int = 1,
    allow_v752_bcl_bypass: bool = False,
    allow_v753_typec_bypass: bool = False,
    allow_v754_flash_bypass: bool = False,
    allow_v755_batif_bypass: bool = False,
    allow_v756_dcin_bypass: bool = False,
    allow_v757_chgr_bypass: bool = False,
    allow_v758_rradc_bypass: bool = False,
    allow_v759_pon_bypass: bool = False,
    allow_v760_pdphy_bypass: bool = False,
    allow_v761_wled_bypass: bool = False,
    allow_v762_lpg_bypass: bool = False,
    allow_v763_qnovo_bypass: bool = False,
    allow_v764_misc_bypass: bool = False,
    allow_v765_pmipon_bypass: bool = False,
    allow_v766_smbmisc_bypass: bool = False,
    allow_v767_otg_bypass: bool = False,
    allow_v768_pm8005gpio_bypass: bool = False,
    allow_v769_adctm_bypass: bool = False,
    allow_v770_lpglut_bypass: bool = False,
    allow_v771_fgmemif_bypass: bool = False,
    allow_v772_fgbattsoc_bypass: bool = False,
    allow_v773_fgbattinfo_bypass: bool = False,
    allow_v774_pm8005s1_bypass: bool = False,
    allow_v775_pm8005ta_bypass: bool = False,
    allow_v776_pmi8998ta_bypass: bool = False,
    allow_v777_pm8998ta_bypass: bool = False,
    allow_v778_pm8998s10_bypass: bool = False,
    allow_v779_pm8998s13_bypass: bool = False,
    allow_v780_pmi8998ibb_bypass: bool = False,
    allow_v781_pmi8998lab_bypass: bool = False,
    allow_v782_pmi8998triled_bypass: bool = False,
    allow_v783_pmi8998hap_bypass: bool = False,
    allow_v784_pm8998gpio2_bypass: bool = False,
    allow_v785_pm8998gpio7_bypass: bool = False,
    allow_v786_pm8998gpio8_bypass: bool = False,
    allow_v787_pm8998gpio9_bypass: bool = False,
) -> dict[str, Any]:
    lines = _extract_lines(raw_bytes)
    window = _detect_window(lines, token)
    boot_lines = _slice_boot_to_ack(lines, window)
    live_lines = _slice_live_to_ack(lines, window)

    checks: dict[str, dict[str, Any]] = {}
    if "v740-periph" in modes:
        checks["periph_iokit_services"] = check_periph_iokit_services(boot_lines)
        checks["backlight_v740"] = check_backlight_v740(
            boot_lines,
            require_off_wake=require_backlight_off_wake,
            require_fade=require_backlight_fade,
        )
        checks["sweet_battery_v740"] = check_sweet_battery_v740(boot_lines)
        checks["touch_rmi4_v740"] = check_touch_rmi4_v740(
            boot_lines,
            allow_idle_skip_off=allow_idle_skip_off,
        )

    if "ux-turbo" in modes:
        checks["fb_refresh_30hz"] = check_fb_refresh_30hz(boot_lines)
        checks["touch_fast_delay"] = check_touch_fast_delay(
            boot_lines,
            max_delay_s=max_touch_delay_s,
        )
        checks["quiet_stub_and_reportcrash"] = check_quiet_stub_and_reportcrash(
            live_lines,
            quiet_targets=quiet_targets,
            baseline_exec=baseline_reportcrash_exec,
            baseline_aks=baseline_reportcrash_aks,
            max_exec=max_reportcrash_exec,
            max_aks=max_reportcrash_aks,
        )
        checks["geo_safearea_and_glayout"] = check_geo_safearea_and_glayout(
            boot_lines,
            live_lines,
            expect_safearea=expect_safearea,
            expected_bottom=safearea_bottom,
            require_glayout=require_glayout,
        )

    if "v741" in modes:
        checks["display_bl_sync_v741"] = check_display_bl_sync_v741(
            boot_lines,
            require_cycle=require_v741_sleep_wake,
            allow_bypass=allow_v741_blsync_bypass,
        )
        checks["hall_live_poll_v741"] = check_hall_live_poll_v741(
            boot_lines,
            require_transition=require_v741_hall_event,
        )

    if "v742-tsens" in modes:
        checks["tsens_v742"] = check_tsens_v742(
            boot_lines,
            allow_bypass=allow_v742_tsens_bypass,
            min_valid_zones=min_v742_tsens_zones,
            max_line_bytes=max_line_bytes,
        )

    if "v743-cpufreq" in modes:
        checks["cpufreq_v743"] = check_cpufreq_v743(
            boot_lines,
            allow_bypass=allow_v743_cpufreq_bypass,
            min_valid_clusters=min_v743_cpufreq_clusters,
            max_line_bytes=max_line_bytes,
        )

    if "v744-pwrtele" in modes:
        checks["pwrtele_v744"] = check_pwrtele_v744(
            boot_lines,
            allow_bypass=allow_v744_pwrtele_bypass,
            min_valid_domains=min_v744_pwrtele_domains,
            max_line_bytes=max_line_bytes,
        )

    if "v745-pmicrtc" in modes:
        checks["pmicrtc_v745"] = check_pmicrtc_v745(
            boot_lines,
            allow_bypass=allow_v745_pmicrtc_bypass,
            min_valid_domains=min_v745_pmicrtc_domains,
            max_line_bytes=max_line_bytes,
        )

    if "v746-vreg" in modes:
        checks["vreg_v746"] = check_vreg_v746(
            boot_lines,
            allow_bypass=allow_v746_vreg_bypass,
            min_valid_domains=min_v746_vreg_domains,
            max_line_bytes=max_line_bytes,
        )

    if "v747-pmicgpio" in modes:
        checks["pmicgpio_v747"] = check_pmicgpio_v747(
            boot_lines,
            allow_bypass=allow_v747_pmicgpio_bypass,
            min_valid_domains=min_v747_pmicgpio_domains,
            max_line_bytes=max_line_bytes,
        )

    if "v748-vadc" in modes:
        checks["vadc_v748"] = check_vadc_v748(
            boot_lines,
            allow_bypass=allow_v748_vadc_bypass,
            min_valid_domains=min_v748_vadc_domains,
            max_line_bytes=max_line_bytes,
        )

    if "v749-tempalarm" in modes:
        checks["tempalarm_v749"] = check_tempalarm_v749(
            boot_lines,
            allow_bypass=allow_v749_tempalarm_bypass,
            min_valid_domains=min_v749_tempalarm_domains,
            max_line_bytes=max_line_bytes,
        )

    if "v750-coincell" in modes:
        checks["coincell_v750"] = check_coincell_v750(
            boot_lines,
            allow_bypass=allow_v750_coincell_bypass,
            max_line_bytes=max_line_bytes,
        )

    if "v751-revid" in modes:
        checks["revid_v751"] = check_revid_v751(
            boot_lines,
            allow_bypass=allow_v751_revid_bypass,
            min_valid_domains=min_v751_revid_domains,
            max_line_bytes=max_line_bytes,
        )

    if "v752-bcl" in modes:
        checks["bcl_v752"] = check_bcl_v752(
            boot_lines,
            allow_bypass=allow_v752_bcl_bypass,
            max_line_bytes=max_line_bytes,
        )

    if "v753-typec" in modes:
        checks["typec_v753"] = check_typec_v753(
            boot_lines,
            allow_bypass=allow_v753_typec_bypass,
            max_line_bytes=max_line_bytes,
        )

    if "v754-flash" in modes:
        checks["flash_v754"] = check_flash_v754(
            boot_lines,
            allow_bypass=allow_v754_flash_bypass,
            max_line_bytes=max_line_bytes,
        )

    if "v755-batif" in modes:
        checks["batif_v755"] = check_batif_v755(
            boot_lines,
            allow_bypass=allow_v755_batif_bypass,
            max_line_bytes=max_line_bytes,
        )

    if "v756-dcin" in modes:
        checks["dcin_v756"] = check_dcin_v756(
            boot_lines,
            allow_bypass=allow_v756_dcin_bypass,
            max_line_bytes=max_line_bytes,
        )

    if "v757-chgr" in modes:
        checks["chgr_v757"] = check_chgr_v757(
            boot_lines,
            allow_bypass=allow_v757_chgr_bypass,
            max_line_bytes=max_line_bytes,
        )

    if "v758-rradc" in modes:
        checks["rradc_v758"] = check_rradc_v758(
            boot_lines,
            allow_bypass=allow_v758_rradc_bypass,
            max_line_bytes=max_line_bytes,
        )

    if "v759-pon" in modes:
        checks["pon_v759"] = check_pon_v759(
            boot_lines,
            allow_bypass=allow_v759_pon_bypass,
            max_line_bytes=max_line_bytes,
        )

    if "v760-pdphy" in modes:
        checks["pdphy_v760"] = check_pdphy_v760(
            boot_lines,
            allow_bypass=allow_v760_pdphy_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v761-wled" in modes:
        checks["wled_v761"] = check_wled_v761(
            boot_lines,
            allow_bypass=allow_v761_wled_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v762-lpg" in modes:
        checks["lpg_v762"] = check_lpg_v762(
            boot_lines,
            allow_bypass=allow_v762_lpg_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v763-qnovo" in modes:
        checks["qnovo_v763"] = check_qnovo_v763(
            boot_lines,
            allow_bypass=allow_v763_qnovo_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v764-misc" in modes:
        checks["misc_v764"] = check_misc_v764(
            boot_lines,
            allow_bypass=allow_v764_misc_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v765-pmipon" in modes:
        checks["pmipon_v765"] = check_pmipon_v765(
            boot_lines,
            allow_bypass=allow_v765_pmipon_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v766-smbmisc" in modes:
        checks["smbmisc_v766"] = check_smbmisc_v766(
            boot_lines,
            allow_bypass=allow_v766_smbmisc_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v767-otg" in modes:
        checks["otg_v767"] = check_otg_v767(
            boot_lines,
            allow_bypass=allow_v767_otg_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v768-pm8005gpio" in modes:
        checks["pm8005gpio_v768"] = check_pm8005gpio_v768(
            boot_lines,
            allow_bypass=allow_v768_pm8005gpio_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v769-adctm" in modes:
        checks["adctm_v769"] = check_adctm_v769(
            boot_lines,
            allow_bypass=allow_v769_adctm_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v770-lpglut" in modes:
        checks["lpglut_v770"] = check_lpglut_v770(
            boot_lines,
            allow_bypass=allow_v770_lpglut_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v771-fgmemif" in modes:
        checks["fgmemif_v771"] = check_fgmemif_v771(
            boot_lines,
            allow_bypass=allow_v771_fgmemif_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v772-fgbattsoc" in modes:
        checks["fgbattsoc_v772"] = check_fgbattsoc_v772(
            boot_lines,
            allow_bypass=allow_v772_fgbattsoc_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v773-fgbattinfo" in modes:
        checks["fgbattinfo_v773"] = check_fgbattinfo_v773(
            boot_lines,
            allow_bypass=allow_v773_fgbattinfo_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v774-pm8005s1" in modes:
        checks["pm8005s1_v774"] = check_pm8005s1_v774(
            boot_lines,
            allow_bypass=allow_v774_pm8005s1_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v775-pm8005ta" in modes:
        checks["pm8005ta_v775"] = check_pm8005ta_v775(
            boot_lines,
            allow_bypass=allow_v775_pm8005ta_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v776-pmi8998ta" in modes:
        checks["pmi8998ta_v776"] = check_pmi8998ta_v776(
            boot_lines,
            allow_bypass=allow_v776_pmi8998ta_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v777-pm8998ta" in modes:
        checks["pm8998ta_v777"] = check_pm8998ta_v777(
            boot_lines,
            allow_bypass=allow_v777_pm8998ta_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v778-pm8998s10" in modes:
        checks["pm8998s10_v778"] = check_pm8998s10_v778(
            boot_lines,
            allow_bypass=allow_v778_pm8998s10_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v779-pm8998s13" in modes:
        checks["pm8998s13_v779"] = check_pm8998s13_v779(
            boot_lines,
            allow_bypass=allow_v779_pm8998s13_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v780-pmi8998ibb" in modes:
        checks["pmi8998ibb_v780"] = check_pmi8998ibb_v780(
            boot_lines,
            allow_bypass=allow_v780_pmi8998ibb_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v781-pmi8998lab" in modes:
        checks["pmi8998lab_v781"] = check_pmi8998lab_v781(
            boot_lines,
            allow_bypass=allow_v781_pmi8998lab_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v782-pmi8998triled" in modes:
        checks["pmi8998triled_v782"] = check_pmi8998triled_v782(
            boot_lines,
            allow_bypass=allow_v782_pmi8998triled_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v783-pmi8998hap" in modes:
        checks["pmi8998hap_v783"] = check_pmi8998hap_v783(
            boot_lines,
            allow_bypass=allow_v783_pmi8998hap_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v784-pm8998gpio2" in modes:
        checks["pm8998gpio2_v784"] = check_pm8998gpio2_v784(
            boot_lines,
            allow_bypass=allow_v784_pm8998gpio2_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v785-pm8998gpio7" in modes:
        checks["pm8998gpio7_v785"] = check_pm8998gpio7_v785(
            boot_lines,
            allow_bypass=allow_v785_pm8998gpio7_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v786-pm8998gpio8" in modes:
        checks["pm8998gpio8_v786"] = check_pm8998gpio8_v786(
            boot_lines,
            allow_bypass=allow_v786_pm8998gpio8_bypass,
            max_line_bytes=max_line_bytes,
        )
    if "v787-pm8998gpio9" in modes:
        checks["pm8998gpio9_v787"] = check_pm8998gpio9_v787(
            boot_lines,
            allow_bypass=allow_v787_pm8998gpio9_bypass,
            max_line_bytes=max_line_bytes,
        )

    checks["serial_integrity"] = check_serial_integrity(
        boot_lines,
        live_lines,
        max_line_bytes=max_line_bytes,
    )

    regressions: list[str] = list(window["errors"])
    for chk in checks.values():
        for msg in chk["regressions"]:
            regressions.append(f"[{chk['name']}] {msg}")

    passed = sum(1 for c in checks.values() if c["status"] == "PASS")
    failed = sum(1 for c in checks.values() if c["status"] == "FAIL")
    skipped = sum(1 for c in checks.values() if c["status"] == "SKIP")
    verdict = "PASS" if (failed == 0 and not window["errors"]) else "FAIL"

    return {
        "verifier": "v740_periph_verifier.py",
        "schema_version": SCHEMA_VERSION,
        "verdict": verdict,
        "modes": list(modes),
        "log_path": log_label,
        "log_sha256": hashlib.sha256(raw_bytes).hexdigest(),
        "log_bytes": len(raw_bytes),
        "total_lines": len(lines),
        "window": {
            "mode": window["mode"],
            "token": window["token"],
            "live_line": window["live_line"],
            "ack_line": window["ack_line"],
        },
        "summary": {
            "passed": passed,
            "failed": failed,
            "skipped": skipped,
            "total": len(checks),
        },
        "checks": checks,
        "regressions": regressions,
        "device_operations": 0,
    }


def _resolve_log_and_token(
    log_path: Path | None,
    run_dir: Path | None,
    explicit_token: str | None,
) -> tuple[Path, str | None]:
    if log_path is not None:
        return log_path.resolve(), explicit_token
    assert run_dir is not None
    root = run_dir.resolve()
    resolved_log = root / "cycle-01" / "serial.raw.log"
    tok = explicit_token
    results_json = root / "results.json"
    if tok is None and results_json.is_file():
        try:
            rows = json.loads(results_json.read_text(encoding="utf-8"))
            if isinstance(rows, list) and len(rows) == 1:
                cand = rows[0].get("artifact", {}).get("token")
                if isinstance(cand, str) and re.fullmatch(r"[0-9a-f]{16}", cand):
                    tok = cand
        except (OSError, ValueError):
            pass
    return resolved_log, tok


def build_arg_parser() -> argparse.ArgumentParser:
    p = argparse.ArgumentParser(
        description="Offline automated verifier for v740 peripheral kernel & UX Turbo Pack serial logs."
    )
    src = p.add_mutually_exclusive_group(required=True)
    src.add_argument("--log", type=Path, help="Path to serial.raw.log")
    src.add_argument("--run-dir", type=Path, help="Trial directory containing cycle-01/serial.raw.log")
    p.add_argument(
        "--mode",
        choices=("v740-periph", "ux-turbo", "both", "v741", "v741-both", "v742-tsens", "v742-all", "v743-cpufreq", "v743-all", "v744-pwrtele", "v744-all", "v745-pmicrtc", "v745-all", "v746-vreg", "v746-all", "v747-pmicgpio", "v747-all", "v748-vadc", "v748-all", "v749-tempalarm", "v749-all", "v750-coincell", "v750-all", "v751-revid", "v751-all", "v752-bcl", "v752-all", "v753-typec", "v753-all", "v754-flash", "v754-all", "v755-batif", "v755-all", "v756-dcin", "v756-all", "v757-chgr", "v757-all", "v758-rradc", "v758-all", "v759-pon", "v759-all", "v760-pdphy", "v760-all", "v761-wled", "v761-all", "v762-lpg", "v762-all", "v763-qnovo", "v763-all", "v764-misc", "v764-all", "v765-pmipon", "v765-all", "v766-smbmisc", "v766-all", "v767-otg", "v767-all", "v768-pm8005gpio", "v768-all", "v769-adctm", "v769-all", "v770-lpglut", "v770-all", "v771-fgmemif", "v771-all", "v772-fgbattsoc", "v772-all", "v773-fgbattinfo", "v773-all", "v774-pm8005s1", "v774-all", "v775-pm8005ta", "v775-all", "v776-pmi8998ta", "v776-all", "v777-pm8998ta", "v777-all", "v778-pm8998s10", "v778-all", "v779-pm8998s13", "v779-all", "v780-pmi8998ibb", "v780-all", "v781-pmi8998lab", "v781-all", "v782-pmi8998triled", "v782-all", "v783-pmi8998hap", "v783-all", "v784-pm8998gpio2", "v784-all", "v785-pm8998gpio7", "v785-all", "v786-pm8998gpio8", "v786-all", "v787-pm8998gpio9", "v787-all"),
        default="both",
        help="Verification mode (default: both)",
    )
    p.add_argument(
        "--v744",
        action="store_true",
        help="Shorthand to include v744 F1 PM8998 PON + PMI8998 SMB2/FG3 telemetry check (upgrades default mode to v744-all)",
    )
    p.add_argument(
        "--v745",
        action="store_true",
        help="Shorthand to include v745 F1 PM8998 RTC + Alarm + Uptime Drift telemetry check (upgrades default mode to v745-all)",
    )
    p.add_argument(
        "--v746",
        action="store_true",
        help="Shorthand to include v746 F1 PMI8998 IBB/LAB + PM8998 S10/S13 + PM8005 S1 telemetry check (upgrades default mode to v746-all)",
    )
    p.add_argument(
        "--v747",
        action="store_true",
        help="Shorthand to include v747 F1 PM8998/PMI8998 GPIO telemetry check (upgrades default mode to v747-all)",
    )
    p.add_argument(
        "--v748",
        action="store_true",
        help="Shorthand to include v748 F1 PM8998 VADC/ADC-TM + PMI8998 RRADC telemetry check (upgrades default mode to v748-all)",
    )
    p.add_argument(
        "--v749",
        action="store_true",
        help="Shorthand to include v749 F1 PM8998/PMI8998/PM8005 Temp-Alarm telemetry check (upgrades default mode to v749-all)",
    )
    p.add_argument(
        "--v750",
        action="store_true",
        help="Shorthand to include v750 F1 PM8998 Coincell telemetry check (upgrades default mode to v750-all)",
    )
    p.add_argument(
        "--v751",
        action="store_true",
        help="Shorthand to include v751 F1 PM8998/PMI8998/PM8005 REVID telemetry check (upgrades default mode to v751-all)",
    )
    p.add_argument(
        "--v752",
        action="store_true",
        help="Shorthand to include v752 F1 PMI8998 BCL + LMH telemetry check (upgrades default mode to v752-all)",
    )
    p.add_argument(
        "--v753",
        action="store_true",
        help="Shorthand to include v753 F1 PMI8998 SMB2 USBIN / Type-C telemetry check (upgrades default mode to v753-all)",
    )
    p.add_argument(
        "--v754",
        action="store_true",
        help="Shorthand to include v754 F1 PMI8998 Camera Flash LED telemetry check (upgrades default mode to v754-all)",
    )
    p.add_argument(
        "--v755",
        action="store_true",
        help="Shorthand to include v755 F1 PMI8998 SMB2 Battery-IF telemetry check (upgrades default mode to v755-all)",
    )
    p.add_argument(
        "--v756",
        action="store_true",
        help="Shorthand to include v756 F1 PMI8998 SMB2 DCIN+OTG telemetry check (upgrades default mode to v756-all)",
    )
    p.add_argument(
        "--v757",
        action="store_true",
        help="Shorthand to include v757 F1 PMI8998 SMB2 CHGR telemetry check (upgrades default mode to v757-all)",
    )
    p.add_argument(
        "--v758",
        action="store_true",
        help="Shorthand to include v758 F1 PMI8998 RR-ADC telemetry check (upgrades default mode to v758-all)",
    )
    p.add_argument(
        "--v759",
        action="store_true",
        help="Shorthand to include v759 F1 PM8998 PON telemetry check (upgrades default mode to v759-all)",
    )
    p.add_argument(
        "--v760",
        action="store_true",
        help="Shorthand to include v760 F1 PMI8998 USB-PD PHY telemetry check (upgrades default mode to v760-all)",
    )
    p.add_argument(
        "--v761",
        action="store_true",
        help="Shorthand to include v761 F1 PMI8998 WLED4 telemetry check (upgrades default mode to v761-all)",
    )
    p.add_argument(
        "--v762",
        action="store_true",
        help="Shorthand to include v762 F1 PMI8998 LPG/PWM telemetry check (upgrades default mode to v762-all)",
    )
    p.add_argument(
        "--v763",
        action="store_true",
        help="Shorthand to include v763 F1 PMI8998 Qnovo pulse engine telemetry check (upgrades default mode to v763-all)",
    )
    p.add_argument(
        "--v764",
        action="store_true",
        help="Shorthand to include v764 F1 PMI8998 MISC peripheral telemetry check (upgrades default mode to v764-all)",
    )
    p.add_argument(
        "--v765",
        action="store_true",
        help="Shorthand to include v765 F1 PMI8998 Secondary PON peripheral telemetry check (upgrades default mode to v765-all)",
    )
    p.add_argument(
        "--v766",
        action="store_true",
        help="Shorthand to include v766 F1 PMI8998 SMB2 Charger MISC peripheral telemetry check (upgrades default mode to v766-all)",
    )
    p.add_argument(
        "--v767",
        action="store_true",
        help="Shorthand to include v767 F1 PMI8998 SMB2 OTG peripheral telemetry check (upgrades default mode to v767-all)",
    )
    p.add_argument(
        "--v768",
        action="store_true",
        help="Shorthand to include v768 F1 PM8005 GPIO peripheral telemetry check (upgrades default mode to v768-all)",
    )
    p.add_argument(
        "--v769",
        action="store_true",
        help="Shorthand to include v769 F1 PM8998 ADC_TM HC peripheral telemetry check (upgrades default mode to v769-all)",
    )
    p.add_argument(
        "--v770",
        action="store_true",
        help="Shorthand to include v770 F1 PMI8998 LPG Shared LUT peripheral telemetry check (upgrades default mode to v770-all)",
    )
    p.add_argument(
        "--v771",
        action="store_true",
        help="Shorthand to include v771 F1 PMI8998 FG Gen3 MEMIF peripheral telemetry check (upgrades default mode to v771-all)",
    )
    p.add_argument(
        "--v772",
        action="store_true",
        help="Shorthand to include v772 F1 PMI8998 FG Gen3 Batt SoC peripheral telemetry check (upgrades default mode to v772-all)",
    )
    p.add_argument(
        "--v773",
        action="store_true",
        help="Shorthand to include v773 F1 PMI8998 FG Gen3 Batt Info peripheral telemetry check (upgrades default mode to v773-all)",
    )
    p.add_argument("--token", help="Optional 16-hex boot token to strictly bind LIVE..ACK")
    p.add_argument("--output", type=Path, help="Write full JSON report to this path")
    p.add_argument("--max-line-bytes", type=int, default=DEFAULT_MAX_LINE_BYTES)
    p.add_argument("--max-touch-delay", type=int, default=15)
    p.add_argument("--require-backlight-off-wake", action="store_true")
    p.add_argument("--require-backlight-fade", action="store_true")
    p.add_argument("--allow-idle-skip-off", action="store_true")
    p.add_argument("--expect-safearea", choices=("auto", "on", "off"), default="auto")
    p.add_argument("--safearea-bottom", type=float, default=0.0)
    p.add_argument("--require-glayout", action="store_true")
    p.add_argument(
        "--quiet-targets",
        default=",".join(DEFAULT_QUIET_TARGETS),
        help="Comma-separated target noisy process names for SWEET QUIET STUB",
    )
    p.add_argument("--baseline-log", type=Path, help="Optional historical baseline log for ReportCrash counts")
    p.add_argument("--baseline-reportcrash-exec", type=int, default=10)
    p.add_argument("--baseline-reportcrash-aks", type=int, default=126)
    p.add_argument("--max-reportcrash-exec", type=int, default=5)
    p.add_argument("--max-reportcrash-aks", type=int, default=50)
    p.add_argument("--require-v741-sleep-wake", action="store_true")
    p.add_argument("--allow-v741-blsync-bypass", action="store_true")
    p.add_argument("--require-v741-hall-event", action="store_true")
    p.add_argument("--allow-v742-tsens-bypass", action="store_true")
    p.add_argument("--min-v742-tsens-zones", type=int, default=1)
    p.add_argument("--allow-v743-cpufreq-bypass", action="store_true")
    p.add_argument("--min-v743-cpufreq-clusters", type=int, default=1)
    p.add_argument("--allow-v744-pwrtele-bypass", action="store_true")
    p.add_argument("--min-v744-pwrtele-domains", type=int, default=1)
    p.add_argument("--allow-v745-pmicrtc-bypass", action="store_true")
    p.add_argument("--min-v745-pmicrtc-domains", type=int, default=1)
    p.add_argument("--allow-v746-vreg-bypass", action="store_true")
    p.add_argument("--min-v746-vreg-domains", type=int, default=1)
    p.add_argument("--allow-v747-pmicgpio-bypass", action="store_true")
    p.add_argument("--min-v747-pmicgpio-domains", type=int, default=1)
    p.add_argument("--allow-v748-vadc-bypass", action="store_true")
    p.add_argument("--min-v748-vadc-domains", type=int, default=1)
    p.add_argument("--allow-v749-tempalarm-bypass", action="store_true")
    p.add_argument("--min-v749-tempalarm-domains", type=int, default=1)
    p.add_argument("--allow-v750-coincell-bypass", action="store_true")
    p.add_argument("--allow-v751-revid-bypass", action="store_true")
    p.add_argument("--min-v751-revid-domains", type=int, default=1)
    p.add_argument("--allow-v752-bcl-bypass", action="store_true")
    p.add_argument("--allow-v753-typec-bypass", action="store_true")
    p.add_argument("--allow-v754-flash-bypass", action="store_true")
    p.add_argument("--allow-v755-batif-bypass", action="store_true")
    p.add_argument("--allow-v756-dcin-bypass", action="store_true")
    p.add_argument("--allow-v757-chgr-bypass", action="store_true")
    p.add_argument("--allow-v758-rradc-bypass", action="store_true")
    p.add_argument("--allow-v759-pon-bypass", action="store_true")
    p.add_argument("--allow-v760-pdphy-bypass", action="store_true")
    p.add_argument("--allow-v761-wled-bypass", action="store_true")
    p.add_argument("--allow-v762-lpg-bypass", action="store_true")
    p.add_argument("--allow-v763-qnovo-bypass", action="store_true")
    p.add_argument("--allow-v764-misc-bypass", action="store_true")
    p.add_argument("--allow-v765-pmipon-bypass", action="store_true")
    p.add_argument("--allow-v766-smbmisc-bypass", action="store_true")
    p.add_argument("--allow-v767-otg-bypass", action="store_true")
    p.add_argument("--allow-v768-pm8005gpio-bypass", action="store_true")
    p.add_argument("--allow-v769-adctm-bypass", action="store_true")
    p.add_argument("--allow-v770-lpglut-bypass", action="store_true")
    p.add_argument("--allow-v771-fgmemif-bypass", action="store_true")
    p.add_argument("--allow-v772-fgbattsoc-bypass", action="store_true")
    p.add_argument("--allow-v773-fgbattinfo-bypass", action="store_true")
    p.add_argument("--v774", action="store_true", help="Enable v774 PM8005 S1 regulator@1400 (PPID 0x514) check + v773..v740")
    p.add_argument("--allow-v774-pm8005s1-bypass", action="store_true")
    p.add_argument("--v775", action="store_true", help="Enable v775 PM8005 temp-alarm@2400 (PPID 0x424) check + v774..v740")
    p.add_argument("--allow-v775-pm8005ta-bypass", action="store_true")
    p.add_argument("--v776", action="store_true", help="Enable v776 PMI8998 temp-alarm@2400 (PPID 0x224) check + v775..v740")
    p.add_argument("--allow-v776-pmi8998ta-bypass", action="store_true")
    p.add_argument("--v777", action="store_true", help="Enable v777 PM8998 temp-alarm@2400 (PPID 0x024) check + v776..v740")
    p.add_argument("--allow-v777-pm8998ta-bypass", action="store_true")
    p.add_argument("--v778", action="store_true", help="Enable v778 PM8998 S10 regulator@2f00 (PPID 0x12F) check + v777..v740")
    p.add_argument("--allow-v778-pm8998s10-bypass", action="store_true")
    p.add_argument("--v779", action="store_true", help="Enable v779 PM8998 S13 regulator@3800 (PPID 0x138) check + v778..v740")
    p.add_argument("--allow-v779-pm8998s13-bypass", action="store_true")
    p.add_argument("--v780", action="store_true", help="Enable v780 PMI8998 IBB qcom,ibb@dc00 (PPID 0x3DC) check + v779..v740")
    p.add_argument("--allow-v780-pmi8998ibb-bypass", action="store_true")
    p.add_argument("--v781", action="store_true", help="Enable v781 PMI8998 LAB qcom,lab@de00 (PPID 0x3DE) check + v780..v740")
    p.add_argument("--allow-v781-pmi8998lab-bypass", action="store_true")
    p.add_argument("--v782", action="store_true", help="Enable v782 PMI8998 TRI-LED qcom,leds@d000 (PPID 0x3D0) check + v781..v740")
    p.add_argument("--allow-v782-pmi8998triled-bypass", action="store_true")
    p.add_argument("--v783", action="store_true", help="Enable v783 PMI8998 Haptics qcom,haptic@c000 (PPID 0x3C0) check + v782..v740")
    p.add_argument("--allow-v783-pmi8998hap-bypass", action="store_true")
    p.add_argument("--v784", action="store_true", help="Enable v784 PM8998 GPIO 2 gpio@c100 (PPID 0x0C1) check + v783..v740")
    p.add_argument("--allow-v784-pm8998gpio2-bypass", action="store_true")
    p.add_argument("--v785", action="store_true", help="Enable v785 PM8998 GPIO 7 gpio@c600 (PPID 0x0C6) check + v784..v740")
    p.add_argument("--allow-v785-pm8998gpio7-bypass", action="store_true")
    p.add_argument("--v786", action="store_true", help="Enable v786 PM8998 GPIO 8 gpio@c700 (PPID 0x0C7) check + v785..v740")
    p.add_argument("--allow-v786-pm8998gpio8-bypass", action="store_true")
    p.add_argument("--v787", action="store_true", help="Enable v787 PM8998 GPIO 9 gpio@c800 (PPID 0x0C8) check + v786..v740")
    p.add_argument("--allow-v787-pm8998gpio9-bypass", action="store_true")
    return p


def main(argv: list[str] | None = None) -> int:
    args = build_arg_parser().parse_args(argv)
    log_path, token = _resolve_log_and_token(args.log, args.run_dir, args.token)
    if not log_path.is_file():
        print(json.dumps({"verdict": "FAIL", "error": f"log not found: {log_path}"}), file=sys.stderr)
        return 2

    baseline_exec = args.baseline_reportcrash_exec
    baseline_aks = args.baseline_reportcrash_aks
    if args.baseline_log is not None:
        b_raw = args.baseline_log.read_bytes()
        b_lines = _extract_lines(b_raw)
        b_win = _detect_window(b_lines, None)
        b_live = _slice_live_to_ack(b_lines, b_win)
        baseline_exec, baseline_aks, _ = count_reportcrash_in_lines(b_live)

    if args.mode == "both":
        modes = ("v740-periph", "ux-turbo")
    elif args.mode == "v741":
        modes = ("v740-periph", "v741")
    elif args.mode == "v741-both":
        modes = ("v740-periph", "ux-turbo", "v741")
    elif args.mode == "v742-tsens":
        modes = ("v742-tsens",)
    elif args.mode == "v742-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens")
    elif args.mode == "v743-cpufreq":
        modes = ("v743-cpufreq",)
    elif args.mode == "v743-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq")
    elif args.mode == "v744-pwrtele":
        modes = ("v744-pwrtele",)
    elif args.mode == "v744-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele")
    elif args.mode == "v745-pmicrtc":
        modes = ("v745-pmicrtc",)
    elif args.mode == "v745-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc")
    elif args.mode == "v746-vreg":
        modes = ("v746-vreg",)
    elif args.mode == "v746-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg")
    elif args.mode == "v747-pmicgpio":
        modes = ("v747-pmicgpio",)
    elif args.mode == "v747-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio")
    elif args.mode == "v748-vadc":
        modes = ("v748-vadc",)
    elif args.mode == "v748-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc")
    elif args.mode == "v749-tempalarm":
        modes = ("v749-tempalarm",)
    elif args.mode == "v749-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm")
    elif args.mode == "v750-coincell":
        modes = ("v750-coincell",)
    elif args.mode == "v750-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell")
    elif args.mode == "v751-revid":
        modes = ("v751-revid",)
    elif args.mode == "v751-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid")
    elif args.mode == "v752-bcl":
        modes = ("v752-bcl",)
    elif args.mode == "v752-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl")
    elif args.mode == "v753-typec":
        modes = ("v753-typec",)
    elif args.mode == "v753-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec")
    elif args.mode == "v754-flash":
        modes = ("v754-flash",)
    elif args.mode == "v754-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash")
    elif args.mode == "v755-batif":
        modes = ("v755-batif",)
    elif args.mode == "v755-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif")
    elif args.mode == "v756-dcin":
        modes = ("v756-dcin",)
    elif args.mode == "v756-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin")
    elif args.mode == "v757-chgr":
        modes = ("v757-chgr",)
    elif args.mode == "v757-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr")
    elif args.mode == "v758-rradc":
        modes = ("v758-rradc",)
    elif args.mode == "v758-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc")
    elif args.mode == "v759-pon":
        modes = ("v759-pon",)
    elif args.mode == "v759-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon")
    elif args.mode == "v760-pdphy":
        modes = ("v760-pdphy",)
    elif args.mode == "v760-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy")
    elif args.mode == "v761-wled":
        modes = ("v761-wled",)
    elif args.mode == "v761-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled")
    elif args.mode == "v762-lpg":
        modes = ("v762-lpg",)
    elif args.mode == "v762-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg")
    elif args.mode == "v763-qnovo":
        modes = ("v763-qnovo",)
    elif args.mode == "v763-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo")
    elif args.mode == "v764-misc":
        modes = ("v764-misc",)
    elif args.mode == "v764-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc")
    elif args.mode == "v765-pmipon":
        modes = ("v765-pmipon",)
    elif args.mode == "v765-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon")
    elif args.mode == "v766-smbmisc":
        modes = ("v766-smbmisc",)
    elif args.mode == "v766-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc")
    elif args.mode == "v767-otg":
        modes = ("v767-otg",)
    elif args.mode == "v767-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg")
    elif args.mode == "v768-pm8005gpio":
        modes = ("v768-pm8005gpio",)
    elif args.mode == "v768-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio")
    elif args.mode == "v769-adctm":
        modes = ("v769-adctm",)
    elif args.mode == "v769-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm")
    elif args.mode == "v770-lpglut":
        modes = ("v770-lpglut",)
    elif args.mode == "v770-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut")
    elif args.mode == "v771-fgmemif":
        modes = ("v771-fgmemif",)
    elif args.mode == "v771-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif")
    elif args.mode == "v772-fgbattsoc":
        modes = ("v772-fgbattsoc",)
    elif args.mode == "v772-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc")
    elif args.mode == "v773-fgbattinfo":
        modes = ("v773-fgbattinfo",)
    elif args.mode == "v773-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo")
    elif args.mode == "v774-pm8005s1":
        modes = ("v774-pm8005s1",)
    elif args.mode == "v774-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1")
    elif args.mode == "v775-pm8005ta":
        modes = ("v775-pm8005ta",)
    elif args.mode == "v775-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta")
    elif args.mode == "v776-pmi8998ta":
        modes = ("v776-pmi8998ta",)
    elif args.mode == "v776-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta")
    elif args.mode == "v777-pm8998ta":
        modes = ("v777-pm8998ta",)
    elif args.mode == "v777-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta")
    elif args.mode == "v778-pm8998s10":
        modes = ("v778-pm8998s10",)
    elif args.mode == "v778-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10")
    elif args.mode == "v779-pm8998s13":
        modes = ("v779-pm8998s13",)
    elif args.mode == "v779-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13")
    elif args.mode == "v780-pmi8998ibb":
        modes = ("v780-pmi8998ibb",)
    elif args.mode == "v780-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb")
    elif args.mode == "v781-pmi8998lab":
        modes = ("v781-pmi8998lab",)
    elif args.mode == "v781-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb", "v781-pmi8998lab")
    elif args.mode == "v782-pmi8998triled":
        modes = ("v782-pmi8998triled",)
    elif args.mode == "v782-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb", "v781-pmi8998lab", "v782-pmi8998triled")
    elif args.mode == "v783-pmi8998hap":
        modes = ("v783-pmi8998hap",)
    elif args.mode == "v783-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb", "v781-pmi8998lab", "v782-pmi8998triled", "v783-pmi8998hap")
    elif args.mode == "v784-pm8998gpio2":
        modes = ("v784-pm8998gpio2",)
    elif args.mode == "v784-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb", "v781-pmi8998lab", "v782-pmi8998triled", "v783-pmi8998hap", "v784-pm8998gpio2")
    elif args.mode == "v785-pm8998gpio7":
        modes = ("v785-pm8998gpio7",)
    elif args.mode == "v785-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb", "v781-pmi8998lab", "v782-pmi8998triled", "v783-pmi8998hap", "v784-pm8998gpio2", "v785-pm8998gpio7")
    elif args.mode == "v786-pm8998gpio8":
        modes = ("v786-pm8998gpio8",)
    elif args.mode == "v786-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb", "v781-pmi8998lab", "v782-pmi8998triled", "v783-pmi8998hap", "v784-pm8998gpio2", "v785-pm8998gpio7", "v786-pm8998gpio8")
    elif args.mode == "v787-pm8998gpio9":
        modes = ("v787-pm8998gpio9",)
    elif args.mode == "v787-all":
        modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb", "v781-pmi8998lab", "v782-pmi8998triled", "v783-pmi8998hap", "v784-pm8998gpio2", "v785-pm8998gpio7", "v786-pm8998gpio8", "v787-pm8998gpio9")
    else:
        modes = (args.mode,)
    if args.v744:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele")
        elif "v744-pwrtele" not in modes:
            modes = tuple(list(modes) + ["v744-pwrtele"])
    if args.v745:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc")
        elif "v745-pmicrtc" not in modes:
            modes = tuple(list(modes) + ["v745-pmicrtc"])
    if args.v746:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg")
        elif "v746-vreg" not in modes:
            modes = tuple(list(modes) + ["v746-vreg"])
    if args.v747:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio")
        elif "v747-pmicgpio" not in modes:
            modes = tuple(list(modes) + ["v747-pmicgpio"])
    if args.v748:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc")
        elif "v748-vadc" not in modes:
            modes = tuple(list(modes) + ["v748-vadc"])
    if args.v749:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm")
        elif "v749-tempalarm" not in modes:
            modes = tuple(list(modes) + ["v749-tempalarm"])
    if args.v750:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell")
        elif "v750-coincell" not in modes:
            modes = tuple(list(modes) + ["v750-coincell"])
    if args.v751:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid")
        elif "v751-revid" not in modes:
            modes = tuple(list(modes) + ["v751-revid"])
    if args.v752:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl")
        elif "v752-bcl" not in modes:
            modes = tuple(list(modes) + ["v752-bcl"])
    if args.v753:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec")
        elif "v753-typec" not in modes:
            modes = tuple(list(modes) + ["v753-typec"])
    if args.v754:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash")
        elif "v754-flash" not in modes:
            modes = tuple(list(modes) + ["v754-flash"])
    if args.v755:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif")
        elif "v755-batif" not in modes:
            modes = tuple(list(modes) + ["v755-batif"])
    if args.v756:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin")
        elif "v756-dcin" not in modes:
            modes = tuple(list(modes) + ["v756-dcin"])
    if args.v757:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr")
        elif "v757-chgr" not in modes:
            modes = tuple(list(modes) + ["v757-chgr"])
    if args.v758:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc")
        elif "v758-rradc" not in modes:
            modes = tuple(list(modes) + ["v758-rradc"])
    if args.v759:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon")
        elif "v759-pon" not in modes:
            modes = tuple(list(modes) + ["v759-pon"])
    if args.v760:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy")
        elif "v760-pdphy" not in modes:
            modes = tuple(list(modes) + ["v760-pdphy"])
    if args.v761:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled")
        elif "v761-wled" not in modes:
            modes = tuple(list(modes) + ["v761-wled"])
    if args.v762:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg")
        elif "v762-lpg" not in modes:
            modes = tuple(list(modes) + ["v762-lpg"])
    if args.v763:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo")
        elif "v763-qnovo" not in modes:
            modes = tuple(list(modes) + ["v763-qnovo"])
    if args.v764:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc")
        elif "v764-misc" not in modes:
            modes = tuple(list(modes) + ["v764-misc"])
    if args.v765:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon")
        elif "v765-pmipon" not in modes:
            modes = tuple(list(modes) + ["v765-pmipon"])
    if args.v766:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc")
        elif "v766-smbmisc" not in modes:
            modes = tuple(list(modes) + ["v766-smbmisc"])
    if args.v767:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg")
        elif "v767-otg" not in modes:
            modes = tuple(list(modes) + ["v767-otg"])
    if args.v768:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio")
        elif "v768-pm8005gpio" not in modes:
            modes = tuple(list(modes) + ["v768-pm8005gpio"])
    if args.v769:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm")
        elif "v769-adctm" not in modes:
            modes = tuple(list(modes) + ["v769-adctm"])
    if args.v770:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut")
        elif "v770-lpglut" not in modes:
            modes = tuple(list(modes) + ["v770-lpglut"])
    if args.v771:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif")
        elif "v771-fgmemif" not in modes:
            modes = tuple(list(modes) + ["v771-fgmemif"])
    if args.v772:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc")
        elif "v772-fgbattsoc" not in modes:
            modes = tuple(list(modes) + ["v772-fgbattsoc"])
    if args.v773:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo")
        elif "v773-fgbattinfo" not in modes:
            modes = tuple(list(modes) + ["v773-fgbattinfo"])
    if args.v774:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1")
        elif "v774-pm8005s1" not in modes:
            modes = tuple(list(modes) + ["v774-pm8005s1"])
    quiet_targets = tuple(t.strip() for t in args.quiet_targets.split(",") if t.strip())
    raw_bytes = log_path.read_bytes()
    if args.v775:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta")
        elif "v775-pm8005ta" not in modes:
            modes = tuple(list(modes) + ["v775-pm8005ta"])
    if args.v776:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta")
        elif "v776-pmi8998ta" not in modes:
            modes = tuple(list(modes) + ["v776-pmi8998ta"])
    if args.v777:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta")
        elif "v777-pm8998ta" not in modes:
            modes = tuple(list(modes) + ["v777-pm8998ta"])
    if args.v778:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10")
        elif "v778-pm8998s10" not in modes:
            modes = tuple(list(modes) + ["v778-pm8998s10"])
    if args.v779:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13")
        elif "v779-pm8998s13" not in modes:
            modes = tuple(list(modes) + ["v779-pm8998s13"])
    if args.v780:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb")
        elif "v780-pmi8998ibb" not in modes:
            modes = tuple(list(modes) + ["v780-pmi8998ibb"])
    if args.v781:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb", "v781-pmi8998lab")
        elif "v781-pmi8998lab" not in modes:
            modes = tuple(list(modes) + ["v781-pmi8998lab"])
    if args.v782:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb", "v781-pmi8998lab", "v782-pmi8998triled")
        elif "v782-pmi8998triled" not in modes:
            modes = tuple(list(modes) + ["v782-pmi8998triled"])
    if args.v783:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb", "v781-pmi8998lab", "v782-pmi8998triled", "v783-pmi8998hap")
        elif "v783-pmi8998hap" not in modes:
            modes = tuple(list(modes) + ["v783-pmi8998hap"])
    if args.v784:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb", "v781-pmi8998lab", "v782-pmi8998triled", "v783-pmi8998hap", "v784-pm8998gpio2")
        elif "v784-pm8998gpio2" not in modes:
            modes = tuple(list(modes) + ["v784-pm8998gpio2"])
    if args.v785:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb", "v781-pmi8998lab", "v782-pmi8998triled", "v783-pmi8998hap", "v784-pm8998gpio2", "v785-pm8998gpio7")
        elif "v785-pm8998gpio7" not in modes:
            modes = tuple(list(modes) + ["v785-pm8998gpio7"])
    if args.v786:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb", "v781-pmi8998lab", "v782-pmi8998triled", "v783-pmi8998hap", "v784-pm8998gpio2", "v785-pm8998gpio7", "v786-pm8998gpio8")
        elif "v786-pm8998gpio8" not in modes:
            modes = tuple(list(modes) + ["v786-pm8998gpio8"])
    if args.v787:
        if args.mode == "both":
            modes = ("v740-periph", "ux-turbo", "v741", "v742-tsens", "v743-cpufreq", "v744-pwrtele", "v745-pmicrtc", "v746-vreg", "v747-pmicgpio", "v748-vadc", "v749-tempalarm", "v750-coincell", "v751-revid", "v752-bcl", "v753-typec", "v754-flash", "v755-batif", "v756-dcin", "v757-chgr", "v758-rradc", "v759-pon", "v760-pdphy", "v761-wled", "v762-lpg", "v763-qnovo", "v764-misc", "v765-pmipon", "v766-smbmisc", "v767-otg", "v768-pm8005gpio", "v769-adctm", "v770-lpglut", "v771-fgmemif", "v772-fgbattsoc", "v773-fgbattinfo", "v774-pm8005s1", "v775-pm8005ta", "v776-pmi8998ta", "v777-pm8998ta", "v778-pm8998s10", "v779-pm8998s13", "v780-pmi8998ibb", "v781-pmi8998lab", "v782-pmi8998triled", "v783-pmi8998hap", "v784-pm8998gpio2", "v785-pm8998gpio7", "v786-pm8998gpio8", "v787-pm8998gpio9")
        elif "v787-pm8998gpio9" not in modes:
            modes = tuple(list(modes) + ["v787-pm8998gpio9"])
    quiet_targets = tuple(t.strip() for t in args.quiet_targets.split(",") if t.strip())
    raw_bytes = log_path.read_bytes()

    report = verify_log_bytes(
        raw_bytes,
        log_label=str(log_path),
        modes=modes,
        token=token,
        max_line_bytes=args.max_line_bytes,
        max_touch_delay_s=args.max_touch_delay,
        require_backlight_off_wake=args.require_backlight_off_wake,
        require_backlight_fade=args.require_backlight_fade,
        allow_idle_skip_off=args.allow_idle_skip_off,
        expect_safearea=args.expect_safearea,
        safearea_bottom=args.safearea_bottom,
        require_glayout=args.require_glayout,
        quiet_targets=quiet_targets,
        baseline_reportcrash_exec=baseline_exec,
        baseline_reportcrash_aks=baseline_aks,
        max_reportcrash_exec=args.max_reportcrash_exec,
        max_reportcrash_aks=args.max_reportcrash_aks,
        require_v741_sleep_wake=args.require_v741_sleep_wake,
        allow_v741_blsync_bypass=args.allow_v741_blsync_bypass,
        require_v741_hall_event=args.require_v741_hall_event,
        allow_v742_tsens_bypass=args.allow_v742_tsens_bypass,
        min_v742_tsens_zones=args.min_v742_tsens_zones,
        allow_v743_cpufreq_bypass=args.allow_v743_cpufreq_bypass,
        min_v743_cpufreq_clusters=args.min_v743_cpufreq_clusters,
        allow_v744_pwrtele_bypass=args.allow_v744_pwrtele_bypass,
        min_v744_pwrtele_domains=args.min_v744_pwrtele_domains,
        allow_v745_pmicrtc_bypass=args.allow_v745_pmicrtc_bypass,
        min_v745_pmicrtc_domains=args.min_v745_pmicrtc_domains,
        allow_v746_vreg_bypass=args.allow_v746_vreg_bypass,
        min_v746_vreg_domains=args.min_v746_vreg_domains,
        allow_v747_pmicgpio_bypass=args.allow_v747_pmicgpio_bypass,
        min_v747_pmicgpio_domains=args.min_v747_pmicgpio_domains,
        allow_v748_vadc_bypass=args.allow_v748_vadc_bypass,
        min_v748_vadc_domains=args.min_v748_vadc_domains,
        allow_v749_tempalarm_bypass=args.allow_v749_tempalarm_bypass,
        min_v749_tempalarm_domains=args.min_v749_tempalarm_domains,
        allow_v750_coincell_bypass=args.allow_v750_coincell_bypass,
        allow_v751_revid_bypass=args.allow_v751_revid_bypass,
        min_v751_revid_domains=args.min_v751_revid_domains,
        allow_v752_bcl_bypass=args.allow_v752_bcl_bypass,
        allow_v753_typec_bypass=args.allow_v753_typec_bypass,
        allow_v754_flash_bypass=args.allow_v754_flash_bypass,
        allow_v755_batif_bypass=args.allow_v755_batif_bypass,
        allow_v756_dcin_bypass=args.allow_v756_dcin_bypass,
        allow_v757_chgr_bypass=args.allow_v757_chgr_bypass,
        allow_v758_rradc_bypass=args.allow_v758_rradc_bypass,
        allow_v759_pon_bypass=args.allow_v759_pon_bypass,
        allow_v760_pdphy_bypass=args.allow_v760_pdphy_bypass,
        allow_v761_wled_bypass=args.allow_v761_wled_bypass,
        allow_v762_lpg_bypass=args.allow_v762_lpg_bypass,
        allow_v763_qnovo_bypass=args.allow_v763_qnovo_bypass,
        allow_v764_misc_bypass=args.allow_v764_misc_bypass,
        allow_v765_pmipon_bypass=args.allow_v765_pmipon_bypass,
        allow_v766_smbmisc_bypass=args.allow_v766_smbmisc_bypass,
        allow_v767_otg_bypass=args.allow_v767_otg_bypass,
        allow_v768_pm8005gpio_bypass=args.allow_v768_pm8005gpio_bypass,
        allow_v769_adctm_bypass=args.allow_v769_adctm_bypass,
        allow_v770_lpglut_bypass=args.allow_v770_lpglut_bypass,
        allow_v771_fgmemif_bypass=args.allow_v771_fgmemif_bypass,
        allow_v772_fgbattsoc_bypass=args.allow_v772_fgbattsoc_bypass,
        allow_v773_fgbattinfo_bypass=args.allow_v773_fgbattinfo_bypass,
        allow_v774_pm8005s1_bypass=args.allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=args.allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=args.allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=args.allow_v777_pm8998ta_bypass,
        allow_v778_pm8998s10_bypass=args.allow_v778_pm8998s10_bypass,
        allow_v779_pm8998s13_bypass=args.allow_v779_pm8998s13_bypass,
        allow_v780_pmi8998ibb_bypass=args.allow_v780_pmi8998ibb_bypass,
        allow_v781_pmi8998lab_bypass=args.allow_v781_pmi8998lab_bypass,
        allow_v782_pmi8998triled_bypass=args.allow_v782_pmi8998triled_bypass,
        allow_v783_pmi8998hap_bypass=args.allow_v783_pmi8998hap_bypass,
        allow_v784_pm8998gpio2_bypass=args.allow_v784_pm8998gpio2_bypass,
        allow_v785_pm8998gpio7_bypass=args.allow_v785_pm8998gpio7_bypass,
        allow_v786_pm8998gpio8_bypass=args.allow_v786_pm8998gpio8_bypass,
        allow_v787_pm8998gpio9_bypass=args.allow_v787_pm8998gpio9_bypass,
    )

    encoded = json.dumps(report, ensure_ascii=False, indent=2) + "\n"
    if args.output is not None:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(encoded, encoding="utf-8", newline="\n")
    sys.stdout.write(encoded)
    return 0 if report["verdict"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
