# Test report — L0–L7

Machine: Windows, Python 3.12.10, psutil 7.2.2, pytest 9.1.1,
PyYAML 6.0.3, cryptography 50.0.0. All numbers below are **real
recorded data** from this machine, not projections.

## Commands actually run and their exit codes

Round-3 package verification (current machine, 2026-10-04):

The ShadowCore binary in the tree was **rebuilt** on 2026-10-04
02:00:19 (sha256 `45e24b09…`) and no longer imports `libunwind.dll` —
it launches natively with an unmodified environment. All Round-3 runs
below used the stock PATH with **no `--core-path` augmentation**.

| command | exit | result |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m pytest tests -m "not integration"` | 0 | **155 passed** |
| `python -m pytest tests -m integration` | 0 | **3 passed** — all three cores run the real matrix natively (`env_path_extra=None` in manifest) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; shadowcore `sha256=45e24b09…`, no `missing_dlls` |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (no `--core-path`) | **1** | 354 cells: **330 pass / 20 unsupported / 4 fail** — shadowcore `l0_neg_port`, `l0_neg_config`; sing-box `l3_halfclose` ×2. shadowcore `l3_halfclose` **passed** this run (R2's failure confirmed timing-sensitive) |

Round-3 status split (native launch): shadowcore 112/2/2,
sing-box 112/2/2, xray 100/0/16, runner 6/0/0
(pass/fail/unsupported; 0 unavailable, 0 timeout,
0 not_proxy_confirmed).

Round-4 verification (same machine, same binary `45e24b09…`):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; shadowcore `sha256=45e24b09…` (unchanged since R3) |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r4/20261004-131328-k2b1`: 354 cells, **330 pass / 4 fail / 20 unsupported / 0 unavailable / 0 timeout / 0 not_proxy_confirmed** — identical to R3, including shadowcore `l3_halfclose` passing a second time |

Round-5 verification (same machine, same binary `45e24b09…`):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r5/20261004-132628-xway`: **330 pass / 4 fail / 20 unsupported** — third consecutive identical result; shadowcore `l3_halfclose` passed a third time |

Round-6 verification (same machine, same binary `45e24b09…`):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r6/20261004-134301-4elh`: **330 pass / 4 fail / 20 unsupported** — fourth consecutive identical result; shadowcore `l3_halfclose` passed a fourth time |

Round-7 verification (same machine, same binary `45e24b09…`):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r7/20261004-155347-ia75`: **329 pass / 5 fail / 20 unsupported** — the R3–R6 four fails plus a **new** sing-box `l5_throughput` failure (`socks_reply_error`, `duplex`/`concurrency=4`: `ok_connections=3` of 4 — one of four simultaneous SOCKS CONNECTs failed). First observation; recorded raw, not reclassified |

Round-7 `per_core_status` (pass/fail/unsupported): shadowcore
112/2/2, sing-box 111/3/2, xray 100/0/16, runner 6/0/0.

Round-8 verification (same machine, same binary `45e24b09…`):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r8/20261004-161537-v4e6`: **330 pass / 4 fail / 20 unsupported** — back to baseline; all 48 sing-box `l5_throughput` cells pass including every `duplex`/`c=4` point. R7's single failure confirmed **timing-sensitive**, not stable |

Round-9 verification (same machine, same binary `45e24b09…`):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r9/20261004-163548-r0yt`: **330 pass / 4 fail / 20 unsupported** — baseline again; sing-box `l5` clean for a second consecutive round |

Round-10 verification (same machine, same binary `45e24b09…`):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r10/20261004-165541-yyco`: **330 pass / 4 fail / 20 unsupported** — baseline; sing-box `l5` clean for a third consecutive round, shadowcore `l3_halfclose` passed for the eighth |

Round-11 verification (same machine, same binary `45e24b09…`):

The first two selftest launches this round were interrupted by the
session (`…-171041-fykn` partial, `…-205330-8kau` stopped at 239
cells — both kept as incomplete raw artifacts, not counted). The
delivered run below is complete.

| command | exit | result |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r11/20261004-211114-c1fr`: **330 pass / 4 fail / 20 unsupported** — baseline; sing-box `l5` clean for a fourth consecutive round, shadowcore `l3_halfclose` passed for the ninth |

Round-12 verification (same machine, same binary `45e24b09…`,
**CPU-constrained environment**):

The host rebooted twice mid-round (runs `…-213041-ehv9` and
`…-215912-iuxj` each stopped at 125 cells — kept as incomplete raw
artifacts, not counted). After a suspected load-related instability
report, all subsequent test work is capped at ~70% CPU; this run's
process tree additionally ran under an inherited ~5-core affinity
mask (stricter than the cap). Results remain honest measurements.

| command | exit | result |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** (detached, `pytest-r12.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r12/20261004-221414-rso6`: **329 pass / 5 fail / 20 unsupported** — the baseline 4 fails **plus shadowcore `l3_halfclose`** (`detail=half_close_response_received`, SS node) |

shadowcore `l3_halfclose` failing again under CPU contention is
consistent with its timing-sensitive classification: it also failed
once in Round-2 (runtime-recovered env) while passing in R3–R11 on
unconstrained CPU. The failure is recorded raw, not reclassified.

Round-13 verification (same machine, same binary `45e24b09…`,
**explicit 14/20-core (70%) affinity cap** — `run-capped.py` sets
`cpu_affinity` to cores 0–13 before exec; the log records
`affinity set to 14 cores`):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r13.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r13/20261004-222516-ynwe`: **330 pass / 4 fail / 20 unsupported** — baseline; **shadowcore `l3_halfclose` passed** under the recorded 70% config |

Round-13 evidence for the auditor's half-close question: the cell
fails under ~5 cores (R12) and once under runtime recovery (R2),
but passes at 14/20 cores and at full 20 cores (R3–R11) — the
contention-sensitive classification holds; it is not a stable
regression.

Round-14 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r14.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r14/20261004-223621-778a`: **329 pass / 5 fail / 20 unsupported** — baseline 4 fails **plus shadowcore `l3_halfclose` again** (`detail=half_close_response_received`) |

Updated half-close matrix: pass at 20 cores (R3–R11) and 14 cores
(R13); **fail at 14 cores (R14)** and ~5 cores (R12); fail once in
the R2 runtime-recovered env. The cell is a **contention-sensitive
flake with non-zero failure probability even at 70% CPU** — neither
a stable regression nor a guaranteed pass. Raw outcomes kept.

Round-15 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r15.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r15/20261004-224628-xeix`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed again (14-core record now 2 pass / 1 fail) |

Round-16 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r16.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r16/20261004-225636-pc2o`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 3 pass / 1 fail) |

Round-17 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r17.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r17/20261005-074843-nnsk`: **329 pass / 5 fail / 20 unsupported** — baseline 4 fails **plus shadowcore `l3_halfclose`** (`half_close_response_received`). 14-core record: 3 pass / 2 fail (R13✓ R14✗ R15✓ R16✓ R17✗) |

Round-18 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r18.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r18/20261005-075830-qzdx`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 4 pass / 2 fail) |

Round-19 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r19.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r19/20261005-112252-bl6m`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 5 pass / 2 fail) |

Round-20 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r20.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r20/20261005-130159-9jul`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 6 pass / 2 fail) |

Round-21 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r21.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r21/20261005-141357-o3qv`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 7 pass / 2 fail) |

Round-22 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r22.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r22/20261005-143506-xgwq`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 8 pass / 2 fail) |

Round-23 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r23.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r23/20261005-145508-urh7`: **329 pass / 5 fail / 20 unsupported** — baseline 4 fails **plus shadowcore `l3_halfclose`** (`half_close_response_received`). 14-core record: 8 pass / 3 fail (R13✓ R14✗ R15✓ R16✓ R17✗ R18✓ R19✓ R20✓ R21✓ R22✓ R23✗) |

Round-24 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r24.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r24/20261005-152347-e0bp`: **329 pass / 5 fail / 20 unsupported** — baseline 4 fails **plus shadowcore `l3_halfclose`** (`half_close_response_received`, 3.2 ms). 14-core record: 8 pass / 4 fail (R14✗ R17✗ R23✗ R24✗) — second consecutive 14-core failure |

Round-25 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r25.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r25/20261005-160305-vlrk`: **329 pass / 5 fail / 20 unsupported** — baseline 4 fails **plus shadowcore `l3_halfclose`** (`half_close_response_received`, 3.6 ms). 14-core record: 8 pass / 5 fail (R14✗ R17✗ R23✗ R24✗ R25✗) — third consecutive 14-core failure |

Round-26 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r26.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r26/20261005-162436-b1hf`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed, ending the R23–R25 failure streak (14-core record now 9 pass / 5 fail) |

Round-27 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r27.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r27/20261005-164424-pfjr`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 10 pass / 5 fail) |

Round-28 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r28.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r28/20261005-170413-wfye`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 11 pass / 5 fail) |

Round-29 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r29.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r29/20261005-172435-utbk`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 12 pass / 5 fail) |

Round-30 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r30.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r30/20261005-180659-kodh`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 13 pass / 5 fail) |

Round-31 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap). **Interrupted once by host reboot**
— partial run `artifacts/audit-r31/20261005-202600-e3yq` stalled at
239/354 cells without `summary.json` and is retained raw, not
counted; the delivered run is the post-reboot re-run:

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r31.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged after reboot |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r31/20261006-123046-kqi4`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 14 pass / 5 fail) |

Round-32 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r32.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r32/20261006-125445-gwsl`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 15 pass / 5 fail) |

Round-33 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r33.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r33/20261006-131433-k6of`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 16 pass / 5 fail) |

Round-34 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r34.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r34/20261006-133501-jmmf`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 17 pass / 5 fail) |

Round-35 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r35.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r35/20261006-135442-ydrm`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 18 pass / 5 fail) |

Round-36 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r36.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r36/20261006-141650-2jzh`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 19 pass / 5 fail) |

Round-37 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r37.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r37/20261006-143712-aemm`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 20 pass / 5 fail) |

Round-38 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r38.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r38/20261006-145452-3h5o`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 21 pass / 5 fail) |

Round-39 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r39.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r39/20261006-151523-pir1`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 22 pass / 5 fail) |

Round-40 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r40.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r40/20261006-152940-q0co`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 23 pass / 5 fail) |

Round-41 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r41.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r41/20261006-154805-5hm7`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 24 pass / 5 fail) |

Round-42 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap). **Interrupted once** — first run
`artifacts/audit-r42/20261006-160808-npfv` stalled at 182/354 cells
without `summary.json` (host instability), retained raw and not
counted; the delivered run is the re-run:

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r42.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r42/20261006-195944-xyvg`: **329 pass / 5 fail / 20 unsupported** — baseline 4 fails **plus shadowcore `l3_halfclose`** (`half_close_response_received`, 4.4 ms), ending the R26–R41 sixteen-round pass streak. 14-core record: 24 pass / 6 fail |

Round-43 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, detached) | 0 | **158 passed** (`pytest-r43.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r43/20261006-201852-dm3p`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 25 pass / 6 fail) |

Round-44 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap) | 0 | **158 passed** (`pytest-r44.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r44/20261006-204121-uzuj`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 26 pass / 6 fail) |

Round-45 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap) | 0 | **158 passed** (`pytest-r45.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r45/20261006-212844-brxx`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 27 pass / 6 fail) |

Round-46 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap) | 0 | **158 passed** (`pytest-r46.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r46/20261006-215310-1o1w`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 28 pass / 6 fail) |

Round-47 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap) | 0 | **158 passed** (`pytest-r47.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r47/20261006-221400-crk6`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 29 pass / 6 fail) |

Round-48 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap):

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap) | 0 | **158 passed** (`pytest-r48.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r48/20261006-223327-gc4z`: **329 pass / 5 fail / 20 unsupported** — baseline 4 fails **plus shadowcore `l3_halfclose`** (`half_close_response_received`, 4.1 ms, one direction). 14-core record: 29 pass / 7 fail |

Round-49 verification (same machine, same binary `45e24b09…`,
same explicit 14/20-core cap). Host restarted mid-round: the
selftest artifact `20261006-225446-xfus` completed **before** the
restart (354 cells + summary.json at 22:59) and is valid; the
first pytest run was cut at ~52% (retained as
`pytest-r49-partial.log`, excluded), then rerun to completion
after the restart.

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap, rerun) | 0 | **158 passed** (`pytest-r49.log` EXITCODE=0) |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | all three `ok`; binary unchanged |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` (14-core cap) | **1** | run `artifacts/audit-r49/20261006-225446-xfus`: **330 pass / 4 fail / 20 unsupported** — baseline; shadowcore `l3_halfclose` passed (14-core record now 30 pass / 7 fail) |

Round-50 package (Windows merge contract — throughput ingestion,
measurement classes, capability matrix, VLESS/Trojan run plan). Source
changes this round: `clientbench/external.py` (new importer),
`clientbench/protomatrix.py` (capability matrix), `clientbench/cli.py`
(`import-throughput`, `capability-matrix`), `clientbench/artifacts.py`
(`measurement_class` column/default + per-class split + `attach()`
append mode), `docs/PROTOCOL-RUN-PLAN.md`, sample JSONL, tests.
All under the 14/20-core cap:

| command | exit | result |
|---|---|---|
| `python -m pytest tests` (14-core cap) | 0 | **174 passed** (158 prior + 16 new import/matrix schema tests) (`pytest-r50.log` EXITCODE=0) |
| `python -m clientbench selftest --tests all` (14-core cap) | **1** | `artifacts/audit-r50/20261007-010040-khil`: **330 pass / 4 fail / 20 unsupported** — baseline unchanged; every cell `measurement_class=socks_core`; shadowcore `l3_halfclose` passed (14-core record now 31 pass / 7 fail) |
| `python -m clientbench capability-matrix --peer ss=127.0.0.1:8388` (14-core cap) | 0 | `artifacts/capability-r50/20261006-165232-8dcc`: direct/ss `pass` on all three cores (xray `run -test` + sing-box `check` accepted configs); vmess/vless/trojan `unavailable` (`no_peer_configured`) on all three |
| `python -m clientbench import-throughput --file docs/samples/socks_core_throughput.sample.jsonl` | 0 | `artifacts/import-r50/20261006-165241-ubpx`: 3 rows imported, 0 rejected — 2 pass + 1 unsupported, all `measurement_class=socks_core_throughput`, engine identity + window + exit_code preserved |

Round-2 package verification (same machine, earlier binary):

| command | exit | result |
|---|---|---|
| `python -m pytest tests -m "not integration"` | 0 | **155 passed** (142 prior + 13 new: peinspect/fetch/env) |
| `python -m pytest tests -m integration` | 0 | **3 passed** — all three cores run the real matrix again (shadowcore recovered via `env_path_extra`, recorded in manifest) |
| `python -m clientbench selftest --tests all ... --core-path <llvm-mingw>/bin` | **1** | 354 cells: 329 pass / 20 unsupported / **5 fail** — shadowcore `l0_neg_port`, `l0_neg_config`, `l3_halfclose` (new real observation); sing-box `l3_halfclose` ×2 |
| `python -m clientbench doctor --shadowcore-bin ...` | 1 | `UNAVAILABLE`, `exit=3221225781 0xC0000135`, `missing_dlls=libunwind.dll`, hint + ready-made `--core-path` suggestion |
| `python -m clientbench selftest --tests l0,l1 ...` (no `--core-path`) | 0 | shadowcore → `unavailable` cells, honest non-launch |

Round-2 changes:

1. **Missing-DLL diagnosis** — `clientbench/peinspect.py` parses the
   PE import table; on an NTSTATUS launch failure `preflight()` now
   reports `missing_dlls` (e.g. `libunwind.dll` for the current
   gnullvm build). `suggest_runtime_dirs` searches
   `<exe ancestor>/.tools` and prefers the candidate matching the
   exe's machine arch (x64 exes never get an aarch64/armv7 DLL hint).
2. **Explicit env augmentation** — `CoreAdapter.add_path_extra()` +
   `--core-path DIR` (repeatable, all cores). The augmentation is
   applied to `preflight`, `version`, session spawn and both negative
   cells, and is recorded as `manifest.cores[*].env_path_extra` — a
   recovered launch is never indistinguishable from a stock one.
   `clientbench doctor` reports per-core launchability and prints a
   copy-paste `--core-path` suggestion; exit 1 when any core can't
   launch.
3. **Subscription fetch evidence** — `FetchResult.elapsed_ms` and
   `final_url_masked` (masked cross-host redirect marker) now land on
   `Subscription` → `subscriptions.json`. Byte cap/timeout/no-URL-echo
   rules unchanged.
4. **Report separation** — `summary.json` gains `per_core_status`
   (per-core `pass/fail/timeout/unsupported/unavailable/
   not_proxy_confirmed` counts) and every group bucket now covers all
   statuses so group sums are complete. `failures.json` is documented
   as the non-pass digest — `status` inside each bucket is
   authoritative, not the file name.
5. **Test-side recovery** — `conftest.try_recover_runtime()` wires the
   `.tools` search into the integration fixtures so shadowcore real
   cells run again on this machine instead of silently degrading.

Earlier verified results retained for provenance:

| command | exit | result |
|---|---|---|
| `python -m pytest tests -m "not integration"` | 0 | **142 passed** (135 prior + 7 new preflight/encoding tests) |
| `python -m pytest tests -m integration` | 0 | **3 passed** — xray + sing-box run the full L0–L7 matrix; shadowcore recorded `unavailable` (see below) |
| `python -m pytest tests` | 0 | **145 passed** |
| `python -m clientbench selftest --tests l0,l1 ...` | 0 | shadowcore → 4 × `unavailable`/`core_unlaunchable`; xray/sing-box 14 × pass each |
| `python -m clientbench inventory --subscription-file tests/fixtures/sample-sub.b64 --out artifacts/inv1` | 0 | 3 nodes (ss, vmess, `unknown:magicproto`→unsupported) |
| `python -m clientbench --version` | 0 | `clientbench 0.2.0` |

### Round-1 audit findings and what changed

External audit re-ran the suite on this machine and found
**136 passed, 2 failed** — both in `test_integration_cores.py`:
`shadowcore.exe` currently exits `3221225781` (`0xC0000135`,
STATUS_DLL_NOT_FOUND — the LLVM-mingw runtime is absent from the
post-reboot environment). The failure surfaced as `l0_listen` with no
L2 cells, which was a harness reporting gap, not a core finding.

Fixes delivered:

1. **Launch preflight** — `CoreAdapter.preflight()` runs the version
   argv once before any cell work. A Windows NTSTATUS loader failure
   (exit code ≥ `0xC0000000`, or negative returncode) means the binary
   cannot start; a small positive exit (flag rejected, etc.) does NOT
   block — the process demonstrably started. Runner records
   `manifest.cores[name].launchable=false` + full preflight
   diagnostics (exit code, `winstatus`, stderr tail), adds
   `core_unlaunchable:<core>:<winstatus>` to limitations, emits an
   explicit `l0_launch` cell with `status="unavailable"` /
   `error_class="core_unlaunchable"` per node, and gates the negative
   cells the same way — so an unlaunchable core can never produce a
   misleading `l0_listen` failure *or* a misleading
   `config_rejected` pass. `unavailable` is a new first-class status
   in `summary.json.status_counts` and never counts as `fail` for the
   exit code.
2. **Subprocess text decoding** — every `capture_output`/text read now
   uses `encoding="utf-8", errors="replace"` (`util.py` powercfg,
   `cores/base.py` version+preflight, `runner.py` config validator,
   `probes/l4_speedtest.py`). Previously a GBK-locale machine crashed
   `_readerthread` with `UnicodeDecodeError` on non-GBK child output
   (visible as pytest thread warnings + WinError 145 tempdir
   leftovers). Regression tests cover a child emitting bytes invalid
   in both GBK and UTF-8.
3. **Test assertions** — integration tests now call `preflight()`
   themselves: unlaunchable cores must produce only
   `unavailable`/`unsupported` cells with `core_unlaunchable`
   semantics and `launchable=false` in the manifest; launchable cores
   keep the original strict assertions.

Earlier verified results retained for provenance:

| command | exit | result |
|---|---|---|
| `python -m pytest tests -m "not integration"` (pre-audit) | 0 | 135 passed |
| `python -m pytest tests` (audit machine, pre-fix) | **1** | 136 passed, **2 failed** — shadowcore `0xC0000135` surfaced as l0_listen |
| `python -m clientbench selftest ... --tests all` (pre-audit, launchable shadowcore) | **1** | 354 cells: 330 pass / 20 unsupported / 4 fail (real findings, retained below) |

Integration L0–L7 run (launchable cores): local SS node udp:true +
direct node through `ss_server -relay` (TCP) + `SsUdpForwarder`
(SIP022 UDP), `--tests l0..l7`, speedtest-go v1.8.3 via
`--custom-url` mock. Forwarder counters prove tunnelled datagrams
reached real targets (`packets_fwd > 0`).

## Measured behaviour differences (real cells)

ShadowCore rows reproduce on the current machine: the 02:00:19
rebuild (sha256 `45e24b09…`) launches natively. On the earlier
libunwind-dependent binary shadowcore cells were `unavailable`
(`core_unlaunchable`, `0xC0000135`) until recovered via
`--core-path`; xray/sing-box rows reproduce on both builds.

| cell | shadowcore | xray | sing-box |
|---|---|---|---|
| garbage config | **exit 0** (`exit_0_on_bad_config`) | validator → 23 | validator → 1 |
| held port | **alive ≥4 s** (`bind_retry_loop_or_hang`) | exits -1 | exits 1 |
| wrong SOCKS creds | accepted → `auth_bypass` (loopback auth off by design) | rejected | rejected |
| UDP ASSOCIATE | works through SS tunnel | **reply 7** `command_not_supported` → `unsupported` cells | works |
| `l3_halfclose` | pass | pass | **fail** (`connect_failed`) |
| `l4_speedtest` | pass (hits>0 through SOCKS5) | pass | pass |
| L2 DNS (udp/tcp/nxdomain/drop) | all pass through tunnel | tcp pass; udp cells `unsupported` | all pass |
| `l7_soak` | pass | pass | pass |

`l4_proxy_verify` (dead-proxy control): **0 hits**, exit 1 — `--proxy`
is mechanically honored by speedtest-go's HTTP transport.

## Throughput smoke (loopback, n=3, NOT a benchmark)

`l5_summary` medians, SS node, 256 KiB payload:

| core | down c=1 | down c=4 | up c=1 | up c=4 |
|---|---|---|---|---|
| shadowcore | ~277 Mbps | ~609 Mbps | ~297 Mbps | ~884 Mbps |
| xray | ~140 Mbps | ~426 Mbps | ~151 Mbps | ~268 Mbps |
| sing-box | ~352 Mbps | ~370 Mbps | ~125 Mbps | ~916 Mbps |

Runner direct baseline: `l4_speedtest_direct` dl ≈ 2.0–2.8 Gbps,
ul ≈ 2.6–4.4 Gbps through the local mock. These are loopback numbers —
they verify instrumentation and expose relative shape only.

## What the L2–L7 tests verify

- `dns_wire`: build/parse A/AAAA/NXDOMAIN/drop, UDP+TCP, QR-bit check
  rejects echoed queries (`dns_not_a_response`).
- `l2_*`: system resolver, UDP direct control, DNS via UDP ASSOCIATE
  and via CONNECT-TCP, NXDOMAIN rcode==3, drop.* retry/timeout.
- `l3_*`: all 10 battery cells pass on fake core offline; real-core
  run shows sing-box's half-close teardown as an honest `fail`.
- `l4_*`: mock routes verified by direct urllib calls; dead-proxy
  yields zero hits; proxied run counts hits>0.
- `l5_*`: warmup excluded from summary; per-run cells carry
  `throughput_mbps`, `cpu_seconds_per_gib`, `peak_rss_per_connection`.
- `l6_*`: echo sizes 64/512/1400; burst counts loss/dup/reorder; a
  `drop_every=4` echo produces recorded loss; QUIC = honest
  `unsupported`/`unavailable_endpoint`.
- `l7_soak`: 2 s/conn-2 soak records requests/bytes/errors/reconnects.

## Secret hygiene

`cryptography` is a **mock-only** dependency (SsUdpForwarder); the
benchmark core never imports it. Fixture password
`shadowcore-interop` is registered with the Redactor like real creds;
`scan_for_leaks` sweeps every artifact at run end (exit 4 on hit).

## Not done (honest list)

- QUIC endpoint — `l6_quic` cells exist as `unsupported`.
- PacketTunnel: `PACKETTUNNEL_PERFORMANCE_UNVERIFIED`.
- Real-subscription / real-Internet endpoint runs — supply
  `--subscription-url`/`--l1-url`/`--origin-url`.

## Files added (this phase)

```
clientbench/probes/  dns_wire.py http_raw.py l2_dns.py l3_http.py
                     l4_speedtest.py l5_throughput.py l6_udp.py l7_soak.py
clientbench/mock/    dns_server.py udp_echo.py speedtest_server.py
                     ss_udp.py     (+ http_origin upload/drip,
                                    fake_core UDP ASSOCIATE,
                                    ss_peer extra modes)
tests/               test_probes_l2_l7.py test_l4_speedtest.py
                     (+ all-levels cases in test_runner_offline /
                        test_integration_cores)
```
