# TONIGHT MANIFEST 2026-10-30

| img | sha256 | kernel | purpose |
|---|---|---|---|
| shim-4k-v338-el-secvid-boot-gzdtb.img | dce4f1b2f43188ae | see AGENTS | control, no pre-resume |
| shim-4k-v340-preresume-boot-gzdtb.img | 9e4a79dedd0fd37b | see AGENTS | SCM resume before zap |
| shim-4k-v341-ringsplit-boot-gzdtb.img | e7b81d465d64fb3f | see AGENTS | two-cycle ring (ME_INIT / secure+fence) |
| shim-4k-v343-minit-first-boot-gzdtb.img | 88f14067c11505ab | see AGENTS | single cycle, ME_INIT first |
| shim-4k-v344-rm-boot-gzdtb.img | a25855ab7c07c04d | see AGENTS | direct CP IRAM load probe |
| shim-4k-v342-ringsplit-nozap-boot-gzdtb.img | 1239a26cfed9cb6e | see AGENTS | v341 without our PAS/ZAP |
