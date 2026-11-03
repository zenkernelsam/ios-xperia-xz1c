# TONIGHT MANIFEST 2026-10-30

| img | sha256 | kernel | purpose |
|---|---|---|---|
| shim-4k-v338-el-secvid-boot-gzdtb.img | dce4f1b2f43188ae | see AGENTS | control, no pre-resume |
| shim-4k-v340-preresume-boot-gzdtb.img | 9e4a79dedd0fd37b | see AGENTS | SCM resume before zap |
| shim-4k-v341-ringsplit-boot-gzdtb.img | e7b81d465d64fb3f | see AGENTS | two-cycle ring (ME_INIT / secure+fence) |
| shim-4k-v343-minit-first-boot-gzdtb.img | 88f14067c11505ab | see AGENTS | single cycle, ME_INIT first |
| shim-4k-v344-rm-boot-gzdtb.img | a25855ab7c07c04d | see AGENTS | direct CP IRAM load probe |
| shim-4k-v342-ringsplit-nozap-boot-gzdtb.img | 1239a26cfed9cb6e | see AGENTS | v341 without our PAS/ZAP |
| shim-4k-v345-cb-boot-gzdtb.img | 4531b3b179bebef1 | c0dd088f | vendor-exact SMMU CB0 (TCR SH0, SCR0/CBAR/CBA2R, TLBIALL) |
| shim-4k-v346-tsbap-boot-gzdtb.img | f1f28b23e33b94dc | c0dd088f | TSB window = 0xFC000000 aperture hypothesis |
| shim-4k-v347-dma-boot-gzdtb.img | 09ef919ab2110fc1 | 4a6a4df1 | split B + real Fill32/Copy32 DMA probe |

## 屏幕信标解码（y≈390，左→右 5 格；绿=1，红=0）
- b0 绿：CP consumed（RPTR==WPTR；split 模式只在 B 周期有包时为 1）
- b1 绿：trust==0（trustoff）
- b2 绿：ME_CNTL==0x404（旧失败特征）
- b3 绿：scratch==0xc0ffee01（CP 真的写了内存）
- b4 绿：页表已分配
示例：`01011`（绿红绿红绿）= consumed+trustoff+scratch —— CP LIVE。

## 2026-10-31 shim-stage images
| img | purpose |
|---|---|
| shim-4k-v361-shimgpu-boot-gzdtb.img | 901670b8f6789ed6 |
| shim-4k-v362-shimgpu2-boot-gzdtb.img | 39c216f75067d327 |
| shim-4k-v363-shimgpu3-boot-gzdtb.img | caa3d06370a5aed6 |
| shim-4k-v369-tzstate-boot-gzdtb.img | 75608b989175dbd7 |
| shim-4k-v370-pwrstate-boot-gzdtb.img | b785a1431dcd008f |
| shim-4k-v371-pwrstate2-boot-gzdtb.img | 74c517b330cbe17d |
| shim-4k-v372-pon-boot-gzdtb.img | cba314bfb4694e6e |
| shim-4k-v373-rail-boot-gzdtb.img | 8ba381e5cb6993e2 |
| shim-4k-v374-clean-boot-gzdtb.img | 696ad562226e7960 |
| shim-4k-v375-shimcp-boot-gzdtb.img | 0bff0dd22d6d51a9 |
| shim-4k-v376-shimrst-boot-gzdtb.img | d3a4dada93626c68 |
| shim-4k-v377-shimgpmu-boot-gzdtb.img | f1b965ec2d836947 |
