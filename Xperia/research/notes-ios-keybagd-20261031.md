
## 2026-10-31 晚：keybagd 通路修复 + 激活真凶定位（FairPlay context）

### 事实（uart2-ks.log 本轮实测）

- AppleKeyStore::newUserClient 改返 I9StubClient 后：keybagd(pid=28)
  connect_to_service: Obtained connection —— 不再报
  "Can't find AppleKeyStore kext!"。pid=28/49 实测调用 client 方法
  selector 0/7/14。
- lockdownd 激活序列照旧走到：
  Creating activation keypair → create_cesm_context: Could not
  initialize necessary context → retryFairplay: Could not find context
  in ark → extract_cesm_certificate: certificate chain from vault:
  -42032 → No cached activation state → brick @ 16:03:28。
  结论：vault 不是 AppleKeyStore。
- lockdownd 二进制串证："vault" = data_ark 里的 FairPlay context。
  相关 key：FairPlayKeyData/FairPlayContextID/FairPlayCertChain/
  FairPlayCertificate/ark_load/ark_set/ark_add_entry。
  我们 wildcard.plist 里 FairPlayKeyData=AAAA 是 3 字节假货，
  cesm context 建不起来 → -42032。
  需要真实 FairPlayKeyData blob（真机激活记录）或补丁绕开。
- lockdown-certtype 已改整数 0（不再报 invalid）。
- DataMigrator 未被 sabotage（XataMigrator 实验已随 rootfs 回写
  覆盖失效），pid=74 正常 spawn，建 offscreen surface id=2/3/4，
  swap6 valid-transaction=1 → presented transaction=1（黑帧，
  进度页首帧即黑底）。此后转 id=3518 循环做真实迁移 I/O（QEMU 99%）。
- SpringBoard 完整握手复现：6001000→6001100→6001003→6001103→
  6001016→6003000，3 线程 runloop 等通知，无 ASL（未到可记录阶段）。
- display.services 握手后 backboardd 存活正常；无任何新崩溃。

### 猜测/待办

- 激活破局两条路（按性价比排）：
  1. 找真机捕获的 wildcard 激活记录（含真 FairPlayKeyData）——
     legacy-iOS-kit/sn0wbreeze 时代的 hacktivation 素材；
  2. 二进制补丁 lockdownd 的 _load_cached_activation_state/
     _set_brick_state（rootfs hfsplus 可写，decmpfs 需同格式重压缩）。
- DataMigrator 迁移时长未知；若它收敛 SpringBoard 应自然接屏。
