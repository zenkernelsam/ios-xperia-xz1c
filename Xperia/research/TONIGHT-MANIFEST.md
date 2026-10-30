# TONIGHT MANIFEST 2026-10-30

| img | sha256 | kernel | purpose |
|---|---|---|---|
| shim-4k-v338-el-secvid-boot-gzdtb.img | dce4f1b2f43188ae | see AGENTS | control, no pre-resume |
| shim-4k-v340-preresume-boot-gzdtb.img | 9e4a79dedd0fd37b | see AGENTS | SCM resume before zap |
| shim-4k-v341-ringsplit-boot-gzdtb.img | e7b81d465d64fb3f | see AGENTS | two-cycle ring (ME_INIT / secure+fence) |
| shim-4k-v343-minit-first-boot-gzdtb.img | 88f14067c11505ab | see AGENTS | single cycle, ME_INIT first |
| shim-4k-v344-rm-boot-gzdtb.img | a25855ab7c07c04d | see AGENTS | direct CP IRAM load probe |
| shim-4k-v342-ringsplit-nozap-boot-gzdtb.img | 1239a26cfed9cb6e | see AGENTS | v341 without our PAS/ZAP |

## 屏幕信标解码（y≈390，左→右 5 格；绿=1，红=0）
- b0 绿：CP consumed（RPTR==WPTR；split 模式只在 B 周期有包时为 1）
- b1 绿：trust==0（trustoff）
- b2 绿：ME_CNTL==0x404（旧失败特征）
- b3 绿：scratch==0xc0ffee01（CP 真的写了内存）
- b4 绿：页表已分配
示例：`01011`（绿红绿红绿）= consumed+trustoff+scratch —— CP LIVE。
