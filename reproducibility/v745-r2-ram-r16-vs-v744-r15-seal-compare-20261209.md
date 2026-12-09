# Stage 5 Flight Regression Comparison: `v744+ram-r15-stage6 (r2-seal)` vs `v745-r2+ram-r16-stage6 (r2)`

- **Overall Status**: ✅ **CLEAN_PASS** (critical=0, warnings=0)
- **Baseline**: `v744+ram-r15-stage6 (r2-seal)` (token=`6f785dbea00aa014`, source=`C:\Users\Cisco He\AppData\Local\Temp\live-v744-r2-seal-stage6-multi-app-20261209`)
- **Candidate**: `v745-r2+ram-r16-stage6 (r2)` (token=`8fa71d30c5aa4022`, source=`C:\Users\Cisco He\AppData\Local\Temp\live-v745-r2-f2-stage6-20261209`)

## 1. Core Telemetry Summary

| Dimension | Baseline | Candidate | Status |
| --- | --- | --- | --- |
| Controller Verdict | — (—) | — (—) | ✅ OK |
| Selftest Verdict | PASS | PASS | ✅ OK |
| Return / Fastboot Healthy | ret=true, fb=true, getvar=4 | ret=true, fb=true, getvar=4 | ✅ OK |
| VERMEER Serial dropped | 0 | 0 | ✅ OK |
| M6 RT (FD540) | cg=18 ce=0 cfb=0 rg=48 re=0 rfb=0 c_ok=18/18 r_px=77/77 blit=21/21 fb_sum=0 | cg=18 ce=0 cfb=0 rg=48 re=0 rfb=0 c_ok=18/18 r_px=77/77 blit=21/21 fb_sum=0 | ✅ OK |
| M7 SYS (lines / G / FB) | 2 / g=0 / fb=1 | 2 / g=0 / fb=1 | ✅ OK |
| M7 FB Diagnostics | 1 | 1 | ✅ OK |
| IR3 CACHE (total / acc / sto) | 280 (280/0) | 280 (280/0) | ✅ OK |
| SWEET METAL missing | 0 | 0 | ✅ OK |
| SWEET QUIET STUB hits | 43 | 44 | ✅ OK |
| ReportCrash (total / AKS) | 12 / AKS=0 | 12 / AKS=0 | ✅ OK |
| TSENS 20-zone Thermal | n=38 v=20..20/20 cpu=37.9/43.61/45.6C gpu=36.3/40.04/40.8C peak=45.6C inv=1 oob=0 fc=0 | n=38 v=20..20/20 cpu=37.2/43.51/45.9C gpu=35.6/39.69/41.1C peak=45.9C inv=4 oob=0 fc=0 | ✅ OK |

## 2. Process Liveness & Crash Comparison

| Process | Base Seen | Cand Seen | Base Pre-ACK Crash | Cand Pre-ACK Crash | Cand Post-ACK | Status |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `AegirPoster` | 1 | 0 | 0 | 0 | 0 | ✅ OK |
| `CalendarWidgetEx` | 0 | 0 | 0 | 0 | 0 | ✅ OK |
| `CollectionsPoster` | 2 | 2 | 0 | 0 | 0 | ✅ OK |
| `Files` | 1 | 1 | 0 | 0 | 0 | ✅ OK |
| `Health` | 1 | 1 | 0 | 0 | 0 | ✅ OK |
| `KonaSynthesizer` | 0 | 0 | 0 | 0 | 0 | ✅ OK |
| `MacinTalkAUSP` | 0 | 0 | 0 | 0 | 0 | ✅ OK |
| `MobileCal` | 1 | 1 | 0 | 0 | 0 | ✅ OK |
| `MobileSMS` | 1 | 1 | 0 | 0 | 0 | ✅ OK |
| `MobileTimer` | 1 | 1 | 0 | 0 | 0 | ✅ OK |
| `NewsToday2` | 0 | 0 | 0 | 0 | 0 | ✅ OK |
| `PosterBoard` | 1 | 1 | 0 | 0 | 0 | ✅ OK |
| `Preferences` | 1 | 0 | 0 | 0 | 0 | ✅ OK |
| `SiriTTSSynthesiz` | 0 | 0 | 0 | 0 | 0 | ✅ OK |
| `SpringBoard` | 1870 | 1866 | 0 | 0 | 0 | ✅ OK |
| `backboardd` | 1188 | 913 | 0 | 0 | 1 | ✅ OK |
| `com.apple.mobile` | 0 | 0 | 0 | 0 | 0 | ✅ OK |
| `configd` | 0 | 0 | 0 | 0 | 1 | ✅ OK |
| `driverkitd` | 0 | 0 | 0 | 0 | 0 | ✅ OK |

## 3. UI Selftest Frames & Inter-Frame Visual Diffs

| Visual Check | Baseline | Candidate | Status |
| --- | ---: | ---: | --- |
| `app1_opened_min_nonblack_pct` | — | 5.0 | ✅ OK |
| `app1_opened_nonblack_pct` | — | 92.27 | ✅ OK |
| `app1_opened_vs_app2_opened_diff_pct` | — | 52.58 | ✅ OK |
| `app1_opened_vs_app2_opened_min_diff_pct` | — | 5.0 | ✅ OK |
| `app2_opened_min_nonblack_pct` | — | 5.0 | ✅ OK |
| `app2_opened_nonblack_pct` | — | 98.79 | ✅ OK |
| `home_after_min_nonblack_pct` | — | 5.0 | ✅ OK |
| `home_after_nonblack_pct` | — | 100.0 | ✅ OK |
| `home_before_min_nonblack_pct` | — | 5.0 | ✅ OK |
| `home_before_nonblack_pct` | — | 100.0 | ✅ OK |
| `home_before_vs_app1_opened_diff_pct` | — | 85.18 | ✅ OK |
| `home_before_vs_app1_opened_min_diff_pct` | — | 5.0 | ✅ OK |
| `home_before_vs_app2_opened_diff_pct` | — | 90.77 | ✅ OK |
| `home_before_vs_app2_opened_min_diff_pct` | — | 5.0 | ✅ OK |
| `home_before_vs_home_after_diff_pct` | — | 0.19 | ✅ OK |
| `home_before_vs_home_after_min_similarity_pct` | — | 85.0 | ✅ OK |
| `home_before_vs_home_after_similarity_pct` | — | 99.81 | ✅ OK |

## 4. Candidate `M7 FB` Fallback Diagnostics

| Process | Stage | gcr | VS | FS | Error |
| --- | --- | ---: | --- | --- | --- |
| `SpringBoard` | `R` | 1 | `compSphereVert` | `compositeSphere` | `Contract-7 fallback: framebuffer fetch requires` |

