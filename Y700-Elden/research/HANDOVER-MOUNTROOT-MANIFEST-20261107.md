# HANDOVER：挂根超时第二关——`boot-uuid-media` 无人认领（2026-11-07）

给师傅。第一关（`system-volume-auth-blob` 缺失）已修过并**实机验证 import 成功**；
现在 mount 仍超时 panic，位置更深一格。本文记录全部证据、反汇编地图和
候选修法，避免重复排查。

## 0. TL;DR

```
import_iboot_forwarded_roothash:3491: importing root hash (basesystem ? 0)...
        ← blob 找到、import 成功、无 ENOENT（上一发修复生效 ✅）
NativeUfs: SystemOS volume 8B46FE7B-… ready
NativeUfs: OS volume 04769D26-… ready          ← 两卷都发布了
AMFI: finished: 1 0
Still waiting for root device
panic(cpu0): Failed to mount root device @IOKitBSDInit.cpp:984
```

**根因定性**：`IOKitBSDInit.cpp:984` = `waitForService(matching)` 超时——
匹配条件是 `IOResources` 上 `IOResourceMatch=('IOBSD','boot-uuid-media')`。
**没有任何服务把 `boot-uuid-media` 认领到 OS 卷上**，等了 ROOTDEVICETIMEOUT
秒后 panic。卷发布了（"ready"），但没人认领它当 boot root。

## 1. 本轮做了什么（全在 Windows 离线完成）

1. 解出上一发 panic：`system-volume-auth-blob` 缺失 → 从目标 IPSW
   （`iPad_Pro_HFR_17.7.11_21H461_Restore.ipsw`，CDN URL 见
   `research/UniXNU-myron/docs/devices/sheng.md:26`）用 **zip range 请求**
   抓回三件 `Firmware/*.dmg.root_hash`（229B IM4P，sha384 对 BuildManifest）。
2. 解 IM4P 外壳 → 208B payload，注入 ADT `/device-tree/chosen`
   属性 `system-volume-auth-blob`（np 19→20，ADT 13768→14012B）。
3. 打包签名 `edl_work/authblob-20261107/startup-authblob-signed.img`
   （SHA `c264290c…`，`1738713600@0`），delta 刷入 boot_a 实跑。
4. **实机结果：import 成功，panic 不变（但语义已变，见 §2）。**
5. 同法抓回 `Firmware/044-76040-038.dmg.mtree`（**24,102,932B IM4P `msys`**，
   sha384 `1a9ff873…` 对 BuildManifest `Ap,SystemVolumeCanonicalMetadata`），
   存 `edl_work/root-hash-20261107/044-76040-038.dmg.mtree` 备用。
6. 反汇编定位 apfs 挂根函数链（§4）。

## 2. 关键证据与判读

### 2.1 panic 点源码语义（`research/pinned-root-20261107/IOKitBSDInit.cpp`）

- L786-816：先查 `/chosen/root-matching` dict（我们的 ADT 没有），
  再查 `/chosen/boot-uuid`；都没有 → 走 boot-args `rd=uuid` + `boot-uuid=`。
- 屏上 `Waiting for boot volume with UUID 04769D26-…` + `Waiting on <dict
  IOProviderClass=IOResources IOResourceMatch=(IOBSD,boot-uuid-media)>` =
  走的就是 `rd=uuid` 路径（L911 `IOUUIDMatching()`）。
- L954-987：`waitForService` 循环，超时或 mountAttempts==10 →
  `Still waiting for root device` → L984 `panic("Failed to mount root device")`。

**所以是"匹配等待超时"，不是 mount 内部报错**——`boot-uuid-media` 这个
IOResources 属性从头到尾没人发布。

### 2.2 谁应该发布 `boot-uuid-media`

真 iOS 上 apfs.kext 挂载 sealed system volume：验证 roothash+manifest 后把
boot-uuid 对应的卷组 media 发布成 `boot-uuid-media`。**验证不过 → 不发布 →
本 panic**。roothash 已修成功，剩下嫌疑全部集中在 **manifest（`msys` mtree）**
或 manifest 之后的 SSV 校验步骤。

### 2.3 屏上只有一个 import

`importing root hash (basesystem ? 0)` 只出现一次，夹在 disk0（SystemOS，
806400 blk≈3.3GB）的 nx_mount 行之间；disk2（OS，1403776 blk≈5.7GB）
挂载块里**没有第二个 import 行**（也没有报错行）。两种可能：
a) import 只跑一次（按"root mount"而非按卷）；b) SystemOS 那次就是唯一一次，
OS 卷挂载路径没走到 import。`basesystem ? 0` 标志位含义待解（在 SystemOS
挂载段内打印却是 0，略反常）。

## 3. manifest / mtree 的传输机制（未定型，三个候选）

`apfs_extract_root_hash_and_manifest` 要 roothash+manifest 两件。roothash 由
`import_iboot_forwarded_roothash` 从 `/chosen/system-volume-auth-blob` 取
（已通）。**mtree 24MB，不可能当普通 DT 属性塞**，候选通道：

| 候选 | 证据 | 修法草图 |
|---|---|---|
| A. `/chosen/manifest-properties` 属性 `Ap,SystemVolumeCanonicalMetadata` | 真 iBoot 把 im4m MANP 属性复制进该节点；`AppleImage4` 有 `panic: failed to get manifest properties`；我们节点存在但**空** | 把 mtree（或其 IM4P payload/引用）作为属性塞入；24MB 偏大，需确认内核是否按此取 |
| B. `/chosen/memory-map` 占位区 | `/chosen/memory-map` 已有 RAMDisk/PackedRAMDisk/TrustCache 占位；`copyTrustCacheAndManifestFromInputArgument`、`loadTrustCacheWithExternalManifest` 字符串表明 **manifest 可能随 trustcache 走** | 查 payload 的 `kernel.macho.trustcache` 是否应含 mtree 段 |
| C. `IOAPFSPreBootDevice` / `apfs-preboot-uuid` | import 函数在 blob 之后引用 `IOAPFSPreBootDevice`；`/chosen/apfs-preboot-uuid` 是内核读的属性 | 真机上 manifest/boot 工件存在 preboot 卷；需在卷集里补一个 preboot 设备 |

**内核字符串里没有 `Ap,SystemVolumeCanonicalMetadata`**（grep 无），所以若走
DT，属性名可能是 `msys`/`manifest`/`sfr-*` 之类，或者直接读 memory-map 区。
`handle_fsioc_graft` 里有 `validate_payload_and_manifest`（image4 payload+
manifest）——SystemOS graft 时也要 manifest。

## 4. 反汇编地图（manual 内核 `kernel.macho`，基址按 macho 段表）

段：`__PLK_TEXT_EXEC` VA `0xfffffff004920000` foff `0x18f4000`；
字符串在 `__PRELINK_TEXT` VA `0xfffffff00427c000` foff `0x1250000`。

| VA | 内容 |
|---|---|
| `0xfffffff00566b4e8` | `import_iboot_forwarded_roothash` 函数体附近：打印 importing、调 `/chosen` 取 `system-volume-auth-blob` |
| `0xfffffff00566b578` | 打印 `apfs_extract_root_hash_and_manifest failed with error` |
| `0xfffffff00566b6a8/6c4` | `IOAPFSPreBootDevice` 引用（import 成功后的下一步） |
| `0xfffffff00566b748` | `apfs_extract_root_hash_arm`：`/chosen` 查找 + `could not retrieve %s from device tree` |
| `0xfffffff0056e24ac` | `handle_eval_rootauth`（FSIOC_KERNEL_ROOTAUTH ioctl 路径） |
| `0xfffffff0056e271c` | `handle_eval_roothash` 里第二次读 `system-volume-auth-blob` |
| 字符串 `0x12acb96` | `/chosen/manifest-properties`（AppleImage4 用，缺节点 panic——我们已有空节点） |
| 字符串 `0x12acc4d/0x12aeb04` | `panic: failed to get manifest properties`（×2，我们没踩到） |
| 字符串 `0x12ad22c/0x12ad23f` | `boot-manifest-hash` / `apfs-preboot-uuid`（`/chosen` 属性名） |
| 字符串 `0x158f474` | `validate_payload_and_manifest`（graft 用） |

IOKitBSDInit 相关：`root-matching`、`boot-uuid`、`apfs-preboot-uuid`、
`associated-volume-group`、`boot-objects-path` 全是 `/chosen` 可查属性名
（源码 §1 已 pin）。

## 5. 我们 `/chosen` 与真机/Pandora 的差距（备查）

现有：random-seed/dram-*/nvram-*/unique-chip-id/chip-id/darwinboot-memory-size/
text-fixups/osenvironment/crypto-hash-method/certificate-*-status/effective-production-status-ap/
certificate-security-mode/effective-security-mode-sep/amfi-only-platform-code(=1)/
system-volume-auth-blob(新)。

真机有我们没有：`boot-manifest-hash`(48B)、`boot-nonce`(8B)、`root-matching`(dict)、
`mix-n-match-prevention-status`(u32)、`effective-security-mode-ap`(u32)、
`apfs-preboot-uuid`、`associated-volume-group`、`boot-objects-path`、
`image4-supported`、`debug-enabled`、`firmware-version`、`display-scale`。

Pandora（data-a-live，SM8850 真机跑 iPhoneX 用户态）补的值得抄：
`mix-n-match-prevention-status=0`、`effective-security-mode-ap=1`、
`protected-data-access=1`、`amfi-allows-trust-cache-load=0`、
`boot-manifest-hash`=固定值、`manifest-properties` 里放 `BNCH`=48 零字节
（iOS16+ AppleImage4 要，缺了 panic "failed to read boot nonce hash"）。
注意：**我们 kernel 有 `native_owner_publish_boot_manifest`**，mountroot 找到根后
会自己算 synthetic `boot-manifest-hash` 写进 /chosen——不要预先注入同名属性，
否则 owner 路径按设计跳过（status=3）。BNCH 加上无害。

## 6. 建议下一发（一发一验，别打包赌）

**首选**：在 `manifest-properties` 里加 `Ap,SystemVolumeCanonicalMetadata`
（或 `msys`）= mtree 的 IM4P payload——如果 24MB 属性 ADT 放不下/内核不这么取，
退而求其次查 trustcache 打包（payload 里 `kernel.macho.trustcache` 的来源与格式，
看 `loadTrustCacheWithExternalManifest` 的输入契约）。

次选：补 `apfs-preboot-uuid` + preboot 设备发布（改动面大，留后）。

诊断增强（任意一发可加）：boot-args 加 `iolog=0xff` 类选项开
`kIOLogServiceTree`/`kIOLogDTree`——panic 前会自动 dump service plane，
直接看见 `boot-uuid-media` 链上缺哪一环（IOKitBSDInit.cpp:965-978 已内置）。

## 7. 件与签名

- 待刷验证件：暂无（本轮=诊断+资产收集）。
- 上一发（已刷、已验证 import 成功）：
  `edl_work/authblob-20261107/startup-authblob-signed.img` SHA `c264290c…`，
  `1738713600@0`。
- 新资产：`edl_work/root-hash-20261107/044-76040-038.dmg.mtree`
  （24,102,932B，sha384 `1a9ff87306357f25cbaaca4bf15b3aa1ec98b643e840276a31ef694a7c638426a3f75877ac1c3f787389a74ddc871c08`，BuildManifest 对版）。
- 屏照：`edl_work/authblob-20261107/device-mountroot-panic.jpg`（本轮 panic 屏）、
  `device-usbonly-panic.jpg`（USB-only 条目的 CDC 资格全过屏）。
- 工具：`research/UniXNU-myron/scripts/unixnu/ipsw.py` 的 `RangeFile`
  直接 zip-range 抓 IPSW 任意成员；ADT 解析用
  `research/UniXNU-Odin3/scripts/d1/adtlib.py`。
