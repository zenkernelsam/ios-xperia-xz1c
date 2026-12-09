# Stage 5 Flight Regression Comparison: `v741+ram-r12-stage4` vs `v742+ram-r13-stage5`

- **Overall Status**: 🔴 **REGRESSION_CRITICAL** (critical=7, warnings=3)
- **Baseline**: `v741+ram-r12-stage4` (token=`f3ded2c19365b62c`, source=`reproducibility\v741-ram-r12-stage4-selftest-actual-observation-20261208.json#flight_a_stage4_app_smoke`)
- **Candidate**: `v742+ram-r13-stage5` (token=`40737684cfd12dbd`, source=`C:\Users\CISCOH~1\AppData\Local\Temp\live-v742-r2-stage5-multi-app-20261209`)

## 🚨 Detected Regressions & Advisories

- 🔴 **[CRITICAL] `verdict.selftest`**: ui_selftest verdict regressed to FAIL (baseline=`PASS` → candidate=`FAIL`)
- 🟠 **[WARNING] `m7_sys.total_fallback`**: System Metal M7 SYS fallbacks increased (0 -> 1) (baseline=`0` → candidate=`1`)
- 🟠 **[WARNING] `m7_fb.count`**: New M7 FB fallback diagnostic records emitted (2) (baseline=`0` → candidate=`2`)
- 🔴 **[CRITICAL] `process.KonaSynthesizer.pre_ack_crashes`**: Process KonaSynthesizer pre-ACK crashes increased (0 -> 9) (baseline=`0` → candidate=`9`)
- 🔴 **[CRITICAL] `process.MacinTalkAUSP.pre_ack_crashes`**: Process MacinTalkAUSP pre-ACK crashes increased (0 -> 9) (baseline=`0` → candidate=`9`)
- 🔴 **[CRITICAL] `process.SiriTTSSynthesiz.pre_ack_crashes`**: Process SiriTTSSynthesiz pre-ACK crashes increased (0 -> 9) (baseline=`0` → candidate=`9`)
- 🔴 **[CRITICAL] `process.com.apple.mobile.pre_ack_crashes`**: Process com.apple.mobile pre-ACK crashes increased (0 -> 4) (baseline=`0` → candidate=`4`)
- 🔴 **[CRITICAL] `process.driverkitd.pre_ack_crashes`**: Process driverkitd pre-ACK crashes increased (0 -> 1) (baseline=`0` → candidate=`1`)
- 🔴 **[CRITICAL] `ui_selftest.visual_checks.home_before_vs_home_after_diff_pct`**: Inter-frame diff 'home_before_vs_home_after_diff_pct' collapsed to 0.56% (< 5.0%) (baseline=`—` → candidate=`0.56`)
- 🟠 **[WARNING] `ir3_cache.log_cap_saturated`**: IR3 CACHE log_count cap (>=128) saturated in: backboardd (baseline=`[]` → candidate=`['backboardd']`)

## 1. Core Telemetry Summary

| Dimension | Baseline | Candidate | Status |
| --- | --- | --- | --- |
| Controller Verdict | PASS (GOALS_STABLE) | — (—) | ✅ OK |
| Selftest Verdict | PASS | FAIL | 🔴 CRITICAL |
| Return / Fastboot Healthy | ret=true, fb=true, getvar=9 | ret=true, fb=true, getvar=4 | ✅ OK |
| VERMEER Serial dropped | 0 | 0 | ✅ OK |
| M6 RT (FD540) | cg=18 ce=0 cfb=0 rg=48 re=0 rfb=0 c_ok=18/18 r_px=77/77 blit=21/21 fb_sum=0 | cg=18 ce=0 cfb=0 rg=48 re=0 rfb=0 c_ok=18/18 r_px=77/77 blit=21/21 fb_sum=0 | ✅ OK |
| M7 SYS (lines / G / FB) | 3 / g=0 / fb=0 | 2 / g=0 / fb=1 | 🟠 WARN |
| M7 FB Diagnostics | 0 | 2 | 🟠 WARN |
| IR3 CACHE (total / acc / sto) | 0 (0/0) | 150 (150/0) | 🟠 WARN |
| SWEET METAL missing | 0 | 0 | ✅ OK |
| SWEET QUIET STUB hits | 34 | 39 | ✅ OK |
| ReportCrash (total / AKS) | 12 / AKS=0 | 16 / AKS=0 | ✅ OK |
| TSENS 20-zone Thermal | — (pre-v742) | n=28 v=20..20/20 cpu=38.5/44.71/46.6C gpu=36.6/40.64/41.7C peak=46.6C inv=0 oob=0 fc=0 | ✅ OK |

## 2. Process Liveness & Crash Comparison

| Process | Base Seen | Cand Seen | Base Pre-ACK Crash | Cand Pre-ACK Crash | Cand Post-ACK | Status |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `AegirPoster` | 0 | 0 | 0 | 0 | 0 | ✅ OK |
| `CollectionsPoster` | 30 | 2 | 0 | 0 | 0 | ✅ OK |
| `Files` | 0 | 1 | 0 | 0 | 0 | ✅ OK |
| `Health` | 0 | 1 | 0 | 0 | 0 | ✅ OK |
| `KonaSynthesizer` | 0 | 0 | 0 | 9 | 0 | 🔴 CRITICAL |
| `MacinTalkAUSP` | 0 | 0 | 0 | 9 | 0 | 🔴 CRITICAL |
| `MobileCal` | 0 | 1 | 0 | 0 | 0 | ✅ OK |
| `MobileSMS` | 0 | 1 | 0 | 0 | 0 | ✅ OK |
| `MobileTimer` | 0 | 1 | 0 | 0 | 0 | ✅ OK |
| `PosterBoard` | 12 | 1 | 0 | 0 | 0 | ✅ OK |
| `Preferences` | 11 | 1 | 0 | 0 | 0 | ✅ OK |
| `SiriTTSSynthesiz` | 0 | 0 | 0 | 9 | 0 | 🔴 CRITICAL |
| `SpringBoard` | 2227 | 1861 | 0 | 0 | 0 | ✅ OK |
| `backboardd` | 1220 | 987 | 0 | 0 | 1 | ✅ OK |
| `com.apple.mobile` | 0 | 0 | 0 | 4 | 0 | 🔴 CRITICAL |
| `configd` | 0 | 0 | 0 | 0 | 1 | ✅ OK |
| `driverkitd` | 0 | 0 | 0 | 1 | 0 | 🔴 CRITICAL |

## 3. UI Selftest Frames & Inter-Frame Visual Diffs

| Frame Label | Baseline nz% | Candidate nz% | Delta nz% | Status |
| --- | ---: | ---: | ---: | --- |
| `home_before` | 99.95% | — | — | ✅ OK |
| `settings_opened` | 98.76% | — | — | ✅ OK |
| `home_after` | 99.95% | — | — | ✅ OK |

| Visual Check | Baseline | Candidate | Status |
| --- | ---: | ---: | --- |
| `app1_opened_min_nonblack_pct` | — | 5.0 | ✅ OK |
| `app1_opened_nonblack_pct` | — | 92.27 | ✅ OK |
| `app1_opened_vs_app2_opened_diff_pct` | — | 57.36 | ✅ OK |
| `app1_opened_vs_app2_opened_min_diff_pct` | — | 5.0 | ✅ OK |
| `app2_opened_min_nonblack_pct` | — | 5.0 | ✅ OK |
| `app2_opened_nonblack_pct` | — | 98.68 | ✅ OK |
| `home_after_min_nonblack_pct` | — | 5.0 | ✅ OK |
| `home_after_nonblack_pct` | — | 99.95 | ✅ OK |
| `home_before_min_nonblack_pct` | — | 5.0 | ✅ OK |
| `home_before_nonblack_pct` | — | 100.0 | ✅ OK |
| `home_before_vs_app1_opened_diff_pct` | — | 85.17 | ✅ OK |
| `home_before_vs_app1_opened_min_diff_pct` | — | 5.0 | ✅ OK |
| `home_before_vs_app2_opened_diff_pct` | — | 90.52 | ✅ OK |
| `home_before_vs_app2_opened_min_diff_pct` | — | 5.0 | ✅ OK |
| `home_before_vs_home_after_diff_pct` | — | 0.56 | 🔴 CRITICAL |
| `home_before_vs_home_after_min_similarity_pct` | — | 85.0 | ✅ OK |
| `home_before_vs_home_after_similarity_pct` | 99.89 | 99.44 | ✅ OK |
| `home_before_vs_settings_opened_diff_pct` | 90.66 | — | ✅ OK |
| `settings_opened_nonblack_pct` | 98.68 | — | ✅ OK |

## 4. Candidate `M7 FB` Fallback Diagnostics

| Process | Stage | gcr | VS | FS | Error |
| --- | --- | ---: | --- | --- | --- |
| `SpringBoard` | `R` | 1 | `compSphereVert` | `compositeSphere` | `Contract-7 fallback: framebuffer fetch requires GLES/su` |
| `SpringBoard` | `R` | 1 | `sphereVert` | `sphereFrag` | `Contract-7 fallback: unsupported color attachment pixel` |

