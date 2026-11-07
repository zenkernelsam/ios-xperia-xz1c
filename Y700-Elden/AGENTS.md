# AGENTS.md — Lenovo Legion Y700 Gen4 (TB322FC / elden) 工作日志

## 当前状态（2026-11-07，断线后的离线启动/USB候选已交付）

**先读**`research/HANDOVER-STARTUP-USB-CANDIDATES-20261107.md`及
`research/AUTONOMOUS-XNU-DEBUG-LOOP-20261107.md`。用户睡前明确断开平板、改做离线，
之后没有再访问或写入设备。今晚最终硬件目标为真实挂根/用户态＋PC串口日志，尚未验收，不标Goal完成。

- 最后现场：`ipados-6g-entry-20261107/boot-signed.img`（87ab466b…）在boot_a；
  用户确认6GiB下仍status0/windows2，且panic字符不重复。随后用户回fastboot并断线。
- **推荐明天首发**：`edl_work/startup-candidates-20261107/manual/boot-signed.img`，SHA256
  `b0e9511be64f9d9231c2950516f857c3e61218f07abc5667d2df174fb5844255`；session `02e0a963035676e7`。
- 自动倒数件：`edl_work/startup-candidates-20261107/autostart/boot-signed.img`，SHA256
  `f452ebd40f0c664ca9bb07a569970d51ccc48019719afebc13b209c0e935f910`；session `3d6093d65eec3b14`。
  两件96MiB、boot1738713600@0，RSA/data/stock Prop/真实FAT组件审计通过，**都未刷、未实机**。
  手动菜单设计为120秒默认Power off；自动件8秒入首项，不能混称已具备自动回fastboot闭环。
- 新kernel源码d56d20cf…，签名派生9f8d3109…，老FD/128B Shim/56MiB FAT不变；6GiB内存，
  原TrustCache两模块和已有4处受原字约束的用户态内存修补保留。
- 新UFS根发布验证：完整OS/SystemOS SHA对版→生成并保护约70MiB逐4KiB散列→后续每块读校验；
  活IOMedia还必须UUID、只读状态、真实已验证提供者祖先匹配。无未知UUID或无验证发布绕过。
  SystemOS原生只读union及owner image-set路径编译启用；Data用新512MiB APFS RAM种子。
- Data种子只取原OS初始private/var和空运行目录，39文件/1symlink，无个人账号/密钥；每次重启丢失。
  packed1007712B/SHAeb99e737…，实际C解包完整还原512MiB/SHA81048949…及负例通过；
  设备端权限/服务初始化未验。UFS仍READ_ONLY=1，不是持久化iPadOS Data。
- USB CDC代码已编译：通用MIT核心原字节参考在research/qcom-usb-core-20261107；
  独立elden继承态适配，不修改姊妹项目的private-DMA适配器。准确SM8750资源在soc头文件；
  要求已供电/DEVICE/64B cache line/可达连续DMA/唯一SID40 identity，无GCC/GPIO/SMMU写入或冷初始化主张。
  成功后配置DWC3和已核对的QSCRATCH。128KiB非阻塞日志环、CPU绑定轮询、有界panic TX drain。
  **USB硬件状态/枚举未验**；必需模式失败会报ELDEN_USB qualification，不能用SID60成绩代替SID40。
- PC工具`edl_work/elden_usb_console.py`默认离线；显式listen匹配1209:7004/ELDEN-XNU，DTR/150ms超时。
  ping/status只读；reboot/fastboot明确未资格化。已做候选session绑定和PID1真实EL0 syscall观察，
  必须两次相隔至少10秒的健康status＋无panic才记启动观察；仅出现launchd文字不算。
- 主机实际两镜像哈希/块校验、DWC3协议/边界/高DMA、环队列、权限/故障拒绝、session状态门通过；
  最终ARM64调用点和12个所需符号均核过，13区porting检查通过；无QEMU、无推送。
  报告`edl_work/startup-candidates-20261107/audit.json`及同目录callsite-audit.json。
- 旧Android密文/metadata/密钥材料及stock boot恢复件继续保留。旧联想账号/Wi-Fi恢复留后续；
  KShimC成果未删，新的Android环境下其KSU watcher是否仍在尚未复验。

## 当前判卷件（2026-11-07，panic去重源码版已刷；待用户回来验屏）

boot_a已换`edl_work/ipados-console-entry-20261107/boot-signed.img`，SHA256
`6532da22bd197eb378f758854033423a1bb76bebc0c09eb51a1336516a0dfeef`，96MiB，boot1738713600@0。
fastboot指定HA2A1PT2→COM7/05c6:9008/location1-5，读取LUN4主GPT/CRC与boot_a边界后写入；
目标基准9cb08e…摘要匹配，delta2335块，完整设备SHA匹配后reset。未改GPT或根分区。
仅新增`elden-panic-console-alias.patch`：两条consdebug输出在PE_kputc等于console_write_unbuffered时
跳过第二条同目标输出；普通console、panic buffer及未来独立serial/USB sink保留。
实际修后函数17个native host分发测试通过，无QEMU；新source kernel7d50eae3…/派生95e8869c…。
老FD/ADT464f1053…/菜单/256MiB保持。**尚未验证真机去重**；用户洗澡前已要求保持工作，回来选第一项检查字符。
EFI可用内存照片已得到：高址0x8c0000000＋0x340000000（13GiB）；实际分配仍待验。
已装DarwinBoot确切PE指令验证窗口上限8GiB，native4KiB bootstrap预留16页按6GiB设计，
不能由13GiB空闲快照直接推出12/16GiB可引导。详见`research/MEMORY-WINDOW-LIVE-20261107.md`。

## 当前判卷件（2026-11-07，根镜像已落盘；新LUN0内核读根头通过）

**boot_a当前为**`edl_work/ipados-readcheck-entry-20261107/boot-signed.img`，96MiB，SHA256
`9cb08e1d9ef48803b69d37bc923c40119b5489c5333f8b7fe7c777c2c713ae8d`。
boot1738713600@0、独立RSA/data/stock Prop检查通过，ADB刷入后全像SHA匹配，已重启。
Mac新`elden-ufs_ipados_defconfig` build=0/restore=0；source kernel4bc7186a…，蓝带/原AMFI诊断派生81fc05fc…。
源修复`sheng-ufs-elden-mmio-load.patch`强制read32为定址LDR，仍完整SID唯一性检查、只读UFS。
老FD不变，56MiB FAT，已验ADT464f1053…不变。本轮没有QEMU/入口仿真。
菜单第一项`ELDEN IPADOS ROOT CHECK - LUN0`，probe10/native-ufs-lun0、编译目标ipados；
**用户照片已确认SHNGROOT manifest status0/windows2**，partition=ipados，first=0xcd4f700/
last=0xed4f7fa、LUN0 last=0xed4f7ff均与GPT一致。magic474e4853/544f4f52即SHNGROOT；
SID60 slot0 CB0、no SMMU writes。是probe10预期诊断panic，不是data abort，**尚未挂根/进入用户态**。
证据`device-rootcheck-original.jpg`/`device-result.json`随镜像保存。新的源码定址LDR实机回归通过。
另有`Available memory - read only`，复用ae8e5938…/31744B EFI内存报告；当前仍256MiB诊断配置。
Android实测MemTotal15517668KiB，System RAM分多段，高地址0x8c0000000..0xbffffefff约13GiB，
不能从低地址直接宣称连续16GiB；EFI分配图待验。证据在root-install-20261107/android-iomem.txt。
此前Android重启保留setup/root已机器与用户双重确认，旧账号/Wi-Fi恢复留待后续，原密文备份保留。
回Android可恢复stock boot8b8e72da…；原kernel-less TWRP依赖stock Linux boot，不把此次XNU菜单当作已验救援链。

## 当前状态（2026-11-07，128GiB分区已落地；Android原数据保留未通过）

**本轮续：普通Android与root已确认。** zygote=running、boot_completed=1、TWRP属性空，green/locked。
重装原配套KernelSU32525-2（APK SHA14170814…），管理器显示Working LKM，Shell授权后`su -c id`=uid0。
已重新disable-user联想OTA。设备现有四份AVB签名元数据独立RSA通过，index/location仍严格等于
boot1738713600@0、recovery1@0、vbmeta0@0、vbmeta_system1772668800@0；父chain位置3/1/2未变。
证据`edl_work/root-install-20261107/avb-current/report.json`，这不是RPMB floor读数。
用户后来明确希望恢复旧联想账号/Wi-Fi，因此旧数据恢复任务保留；不得删除旧密文/metadata/密钥材料备份。
当前F2FS UUID与缩容前后原UUID相同，不能仅凭初始设置界面断言重新mkfs；原因仍需调查。
**根镜像已完整写入并验证。** `edl_work/root-install-20261107/result.json`中
device_written和complete_device_sha256_verified均true；9,381,609,472B/SHA256
`ae3c0e19e224c01a2291d1cd58da337062fd1240a3a089af1ccead4f591884c8`。
Windows adb shell二进制stdin实测在0x1a（镜像byte220）截断；exec-in小32MiB哈希通过，但整像
接收端报EIO/在90MiB断流。普通整像push也失败且自动删除临时文件，未保留其错误文本，原因未定。
最终由`install_ipados_root_chunks.py`完成，128MiB adb sync块逐个SHA校验，再拼接到root拥有的磁盘暂存文件。
完整暂存SHA通过后调用有界写入器，写ipados载荷→flush/失效缓存→全量校验→最后提交4KiB头→再次全量校验，全部通过。
成功后已删除本轮临时上传块/暂存文件（旧userdata备份不动）。**重启复验通过**：正常Android/boot_completed1、
zygote运行、green/locked、初始设置标记1、KSU管理器及uid0保留；再次完整读取8947MiB根像，SHA仍匹配。
证据`root-install-20261107/post-reboot-verification.json`。**用户人工确认：正常进入桌面，没有再次初始化。**
源内核新目标也在Mac编译中：
`out/ipados-rootcheck-20261107/`；设备仓新增`elden-ufs_ipados_defconfig`及固定地址LDR源码patch，尚未实机验收。

最新交接：`research/PARTITION-128G-LIVE-20261107.md`。本节覆盖下方历史“未分区/当前boot_a”表述。
- 已完成原userdata有效块密文备份、逐extent校验和NTFS稀疏恢复像验证；metadata及软件密钥材料已备份。
  证据`edl_work/prepartition-128g-20261106/`。没有导出硬件主密钥，不要把packed密文文件直接dd整刷。
- 内核原地缩F2FS后两份superblock一致，实际209310803块，完整只读fsck exit0；缩容前后锁屏/CE账户数据库哈希一致。
- LUN0 userdata=5972392..215283455（857338118144B，约798.46GiB）；新增ipados=
  215283456..248838138（137439981568B，128GiB+1004KiB），unique GUID
  `2c04d4b8-e95c-466a-9436-308318ea82c8`。主备GPT写后独立读回、CRC/互指通过；其他原条目保留。
  证据`edl_work/partition-128g-20261106/`。旧GPT写入器已完成，勿重复运行或回灌旧布局。
- boot_a已恢复原厂Linux签名件`signing/phase5_resign/boot_signed.img`，SHA8b8e72da…；
  recovery_a仍a1033902…已验TWRP。boot1738713600@0，未升级签名地板。
- **用户回报Android能开机，但回到出厂状态；原数据保留验收失败。** 用户接受先继续，后来要求保留恢复旧账号/Wi-Fi的任务；
  仍保留全部备份。尚未取得重启后的文件系统/Android日志，不能断言发生了格式化或判定原因。
  `sys.boot_completed=1`单独不足以证明Android：TWRP也设置它；早期启动成功判断已纠正。
- HA2A1PT2完成首次设置并开启USB调试后，普通shell恢复；原配套管理器安装/授权后root已证。
- 新ipados已写root.img，未挂根/进入iPadOS；XNU USB串口日志仍待实现。
  Goal工具本次读回为paused，目标未完成；没有标complete或自行创建重复Goal。

## 当前状态（2026-11-06，XNU＋UFS只读块路径实机通过）

第14发CB0 ONLY实机报告：SMR80000060/S2CR0/CBAR1f000/CBA2R1，SCTLR低位0（读作0a9f00e0）。
不再data abort，符合本次CB0恒等通路条件；仍需正式入口对完整stream表与DMA范围资格检查。
第15发`edl_work/fix-smmu-load-form-20261106/boot-signed.img` SHA f779569b…已刷，
boot1738713600@0，设备端全像SHA匹配。仅将正式SMR扫描一条post-index LDR改成
固定基址+原循环索引的非回写LDR，132槽/唯一性门槛保持。当前boot_a即此件。
**用户照片确认probe10通过**：`inherited SID60 identity slot=0 CB=0; no SMMU writes`，
随后`NATIVE_UFS root check`报ARMADA_BACKUP first=0x67d14/last=0xe7d13，精确匹配现场GPT。
LUN0–5容量对应248838144/5120/5120/8192/1048576/8192个4096B块。
代码要求GPT主头/表项CRC及边界检查、所选分区首块READ(10)通过才打印此报告。
manifest status=1/windows=0表示未找到SHNGROOT头，符合尚未灌根；不是本次读盘失败。
照片和结构化结果在同目录`device-ufs-readcheck.jpg`/`device-result.json`。
已证明内核、GOP文字、SMMU路由资格、实际块读取；未证明根挂载、iPadOS用户态或长时间I/O稳定性。
当前仅2GiB ARMADA测试区；原始根准备件约9.38GB不能直接写这里。未改GPT/根分区。
详见`research/UFS-SMMU-LIVE-20261106.md`。

## 当前状态（2026-11-06，SMMU路由已读；CBAR0读取形式试验待判）

详见`research/UFS-SMMU-LIVE-20261106.md`。第13发probe7读出SID60→slot0/CB0，SMR80000060/S2CR0，
GFSR0；旧报告仅扫描128/硬件132槽，不能宣称完整唯一性资格已过。
probe8在第一项CBAR0@PA0x15001000触发外部abort，PC0xfffffff007968ad8为post-index LDR，
尚未读CB0 SCTLR，不是已完成bank检查。暂不进入块传输。
**第14发已刷待判**：`edl_work/fix-cb0-read-form-20261106/boot-signed.img` SHA33dc2e52…，
boot1738713600@0且设备端全像SHA匹配。菜单banks项现仅采CB0、普通无回写LDR、
先核SID60路由，MMIO只读；用来区分访问形式问题与配置页不可访问。当前boot_a即此件。

## 当前状态（2026-11-06，XNU与NativeUfs inspect实机通过）

**第十二发已实机进入Darwin23.6.0黑底白字**：`fix-arm-io-rootcheck-20261106/boot-signed.img`
SHA3476c83d…，原R1 kernel3fd40e9f…完全不变，仅修正ADT arm-io ranges和等价reg偏移。
照片证实pmap_startup、VM bootstrap done、调度/日志子系统初始化；之后Kernel data abort。
新图读准PC=0xfffffff00788b3cc，LR=0xfffffff007889694，x0=0，ESR约0x96000005/FAR0；
PC落IODTGetICellCounts的`ldr x8,[x0]`，调用来自IODTMapInterruptsSharing。
根因：UFS interrupt-parent=1，但intc只有Linux phandle=1，缺XNU AddPHandle要求的AAPL,phandle。
**第十三发已刷、实机probe2通过**：`edl_work/fix-arm-io-phandle-rootcheck-20261106/boot-signed.img`
SHA555ac3f5…，ADT13664B/SHA464f1053…仅新增intc的AAPL,phandle=1，其他属性/内核/FD/菜单不变。
boot1738713600@0、RSA/data/内容核对通过；COM7 delta后设备端全像SHA匹配并reset。
当前boot_a即第十三发；用户照片确认corecrypto全部自检通过、AMFI/Sandbox加载后
到达预期`NATIVE_UFS inspect`诊断panic，UFS MMIO报告可见。照片在同目录device-native-ufs-inspect.jpg。
这证明XNU/console与寄存器读取，不代表UFS块传输、根挂载或iPadOS桌面已完成。
同一镜像后续可选SMMU route/banks、ELDEN UFS READ CHECK，不需重刷。
可重现ADT修复：`python edl_work/make_arm_io_adt_variant.py --interrupt-alias`，复现SHA464f1053…完全相同。
用户明确要求节省token：后续不跑QEMU，必要静态/签名校验后直接真机。

## 当前状态（2026-11-06，ADT回归确认；已跨过arm_init早死窗口）

**第十一发实机通过**：`edl_work/bisect-arm-io-vmcheck-20261106/ufsprobe-bisect-signed.img`
SHA1c23725b…，与第二发相同kernel，只改ADT；用户确认蓝带后自动复位，
到达arm_vm_init调用前0xfffffff0079bd910。所有本轮写入仅boot_a，1738713600@0且写后全像SHA匹配。
Jerry upstream已fetch，仍33b5508，无新提交。他的PHASE3-STORAGE记录arm-io应为
base0x1000000/size0x16000000，当前R1 ADT却base0/size4GiB；base0让pe_identify_machine
提前返回、时钟信息未初始化。原WFE零频率算术可触发UBSan，后续timebase callback也拒绝零频率。
第十发局部CNTFRQ修复能过WFE但第九发仍到不了VM；第十一发恢复总线基准后不需该内核修补。
修正ADT SHAe1d94a39…；GIC两段/UFS HC/PHY的实际物理地址与尺寸全部保持不变，
仅ranges与对应reg相对偏移调整。生成器`edl_work/make_arm_io_adt_variant.py`及audit.json可复核。
目前准备无reset桩的原R1＋修正ADT，尚未宣称完整XNU/console/UFS报告成功。

## 当前状态（2026-11-06，师傅续查；arm-tbi-return已到达）

详见`research/ARMINIT-BISECT-CONTINUATION-20261106.md`。
用户要求继续实机：确认HA2A1PT2 fastboot/a/bootable，经指定serial进入COM7。
本次只读LUN4主GPT核实boot_a位置和ARMADA，未改GPT。
新件`edl_work/bisect-arm-tbi-return-20261106/ufsprobe-bisect-signed.img`
SHA75201115…，boot1738713600@0，已delta写入boot_a、设备端全像SHA匹配并reset。
检查点0xfffffff0079bd1dc（arm_init+0x40）；**用户回报蓝带后自动重启回菜单，到达确认**。
第二发arm-before-vm SHA89299f0f…已刷并全像SHA匹配；检查0xfffffff0079bd910调用arm_vm_init前，
**用户回报蓝带后冻结**。故此次失败在arm_vm_init之前。
第三发0xfffffff0079bd750（第一次PE_init_platform返回处）SHA8efffe7e…已刷，
**用户明确第三发蓝带后重启**；第二发仍冻结。窗口0x79bd750→0x79bd910。
第四发arm-cpuboot-return SHAcdcd1621…已刷并设备端全像SHA匹配，检查0xfffffff0079bd868
（cpu_bootstrap返回处／rtclock_early_init调用前），**用户判卷冻结**。窗口0x79bd750→0x79bd868。
第五发arm-topology-return SHA1effdf5e…已刷并设备端全像SHA匹配，检查0xfffffff0079bd7e8
（ml_parse_cpu_topology返回处），待用户判卷。当前boot_a即第五发。
静态勘误：此件_arm_set_kernel_tbi只有ret；此前是栈保存/stack guard读取，尚无GOP调用。
PE_create_console在arm_vm_init之后，pmap调用须往arm_vm_init内部追，不能直接认定console根因。
仅该48B检查点相对R1 kernel改变，老FD/BootShim/ADT不变；恢复件8b8e72da…已复验。

## 当前状态（2026-11-06 深夜，指令级二分；死亡窗口已锁定）

**先读 `research/HANDOVER-BISECT-ARMMINIT-2026-11-06.md`**（reset-at 二分全案卷）。

- **死亡窗口收窄到 `_arm_init` → `_pmap_bootstrap`**：
  firstinstr(0x73ef05c)✅重启 / `_arm_init`✅重启 / `_pmap_bootstrap`❌冻 /
  `_machine_startup`❌冻 / `_initialize_screen`❌冻。
  内核真执行、死在 arm_init 内部最早段（MMU/页表/源码console 嫌疑）。
- 嫌疑头号：**源码 GOP console 在页表建好前访问 fb VA `0xFC800000`** → data abort 无声死；
  次嫌：启动页表不含新 `__ELDEN_PROBE` 段（0x83c4000 高VA）或异常向量未装。
- R1 四条目全部同签名（蓝带+`V03010019`冻）→ 与条目/UFS 无关，共性早死。
- **师傅 minifh 升级**：delta 刷机 ~36MiB/s，一发往返 <1min。
- 判卷协议：蓝带后**自动重启=到达，冻住=没到达**；7 个变体已签（`edl_work/bisect-*-20261106/`）。
- 下一发：`_arm_set_kernel_tbi` 返回后（0x79bd1dc）、pmap_bootstrap 调用点前、arm_init 内 BL 扫描二分。
- boot floor 铁律 `1738713600@0` 每发签名核过；boot_a=pmap_bootstrap 判卷像，恢复件照旧。
- **此轮交接师傅**：完整复刻命令+检查点+嫌疑排序在 handover §3/§5。

---

## 当前状态（2026-11-06，夜班继续；仅离线）

**最新GPT离线审计**：`research/GPT-OFFLINE-AUDIT-20261106.md`，69组历史输入。
B/C主表CRC/条目通过、对应文件全同，但`gpt_backup*.bin`只有表项没有备份头，
配套XML的24条GPT长度均大于文件。**纠正旧记录：A的`orig/`与`images/`六LUN完整
主备均与B有效内容对版；加工问题在`generate/`，不能一概否定A。**这些仍是历史布局，
不是现场GPT；动分区前重新读取完整主备。LUN0尾划256GiB后userdata约670.46GiB，
仍须先完成密文备份和真实F2FS缩容。LUN4保留ARMADA 2GiB及386.90MiB尾部，
历史KSHIMLOG目标949760（至少8MiB+4KiB），不能当空区覆盖。本轮未动设备/备份二进制。

**资料归档规则（用户11-06明确要求）**：参考仓、第三方源码快照、网页摘录与参考对照文档
统一放在本项目`research/`下；不要把新reference散落到`edl_work`或其他目录。
最新来源筛选见`research/REFERENCE-SCOUT-20261106.md`。已pull sheng/Pagani/hummer/
NativeAdreno/ShengUfs等研究副本；新发现miro与社区SM8750公共层，固定源码摘录在
`research/reference-scout-20261106/`。作者实机报告、host-only与冲突记录已分开标注。
**最新策略入口**：`research/STRATEGY-Y700-XNU-20261106.md`；定向审核证据在
`research/strategy-audit-20261106/`。miro SMMU的128截断/共享bank反例已模型回放，
不替换我们的只读identity检查。用户态RAM/root配置、TWRP动态属性、备份和KShimC接回
各有独立门槛；当前256MiB探针配置不能直接当完整系统配置。

**最新前置准备交付**：`research/PREREQUISITES-DELIVERY-20261106.md`；文件/证据清单在
`edl_work/prerequisites-20261106/packet.json`，只读复验入口`check_prerequisites.py`。
- 新直接试验包`combined/boot-signed.img` SHA9ebc7b6a…；新KShimC48MiB试验包
  `kshim48/boot-signed.img` SHA6af63b3e…；均96MiB、boot1738713600@0，独立RSA/data/Prop通过。
  KShimC使用原dual11安全runtime8c1e18d4…；旧控制件逐字节重建一致，Android默认与原内核保留。
  CopySizeMax由16MiB正确扩到64MiB，包可容纳；**未证明链下菜单或TWRP实机成功**。
- 最新EFI入口31744B/ae8e5938…，新增本次FDT/原initrd动态属性继承和内存信息菜单。
  完整145697280B原CPIO不变；metadata、FDT、失败重试、memory模式及同一XNU注册门AAVMF通过。
- 外部载荷`external/stage2.fat` SHAd26daaaf…，实际VM九项菜单/冷复位通过。原R1=345e…仍作第一发。
- 已补齐官方21H461 OS/SystemOS，SHA和ZIP CRC通过；原trust bundle61356B/SHA7416ca4f…。
  Mac操作均在Y700 repo内，只读APFS确认版本/卷UUID，4处修补原字吻合但未应用。
  `root-prepared/root.img`=9381609472B/SHAae3c0e19…，RootLayout原解析器和文件读回通过，
  **不可直接刷现有userdata/ARMADA_BACKUP**；目标LUN0/ipados未创建、Data/正式root内核仍待配置。
- 内存规划器及当前EFI图采集方式已备；旧FDT仅给高址4GiB候选，不能替代本次实机分配证明。
  本轮没有访问平板、没有GPT/格式化/分区写入；长期Goal保持暂停。

**用户已要求暂停长期Goal以节省额度。后续按新请求做定向离线核对，不自动重启长期循环。**
11-06后续按用户要求先pull：tb322fc-linux-kernel `v7.2.8-elden`、droidspaces `main`、
UniXNU_elden `main` 均Already up to date，未覆盖本地改动。新增定向成果见
`research/EVENING-LINUX-CROSSCHECK-20261106.md`：USB双口共享且Linux长边口优先、
TWRP动态启动属性来源待验；`collect_evening_evidence.py`默认离线、显式采集时只读。
另已完成真实stock 6.6.118内核F2FS ioctl/原指令审计与缩容余数规划，证据在
`edl_work/stock-f2fs-20261106/`；没有执行任何设备缩容。

**先读 `research/HANDOVER-NIGHT-2026-11-06.md`、`PLAN-NOV06.md`、
`UNIXNU-RESCUE-UPDATE-DESIGN-20261106.md` 与 `USERDATA-256G-REVIEW-20261106.md`。**

- **外部UniXNU整合件已签，仍无设备操作**：
  `edl_work/combined-stage2-20261106/boot-signed.img`，96MiB，SHA256
  `3ffa745d4c062f069149561484901b9bb7df2c9e10307d354fe4de70c55c1f23`，boot1738713600@0。
  老FD/内置完整XNU/TWRP保持；新增UFS inspect/current/previous三项，默认仍reset。
  独立RSA/stock Prop/FAT/十一菜单项/完整组件/FDT槽/蓝带仿真通过；它是额外实验件，
  **345e…推荐首发与cae…联合对照仍保留，不代表真机救援已可用**。
- 外部完整56MiB卷`edl_work/external-stage2-20261106/stage2.fat`，SHA
  `f3bbbdcafdf402f1662fe1eb7fb1c0c615d6dfd512756203c10158fe52d4ecdc`。
  旧FD的实际UniXNU应用faa98d76…+原kernel/ADT/Linux/initrd/decoder；继承本次EFI FDT。
  实际九项菜单在AAVMF显示并优先自身卷配置；返回后走生产冷复位路径。
  再经同菜单选XNU，**仅换QEMU ADT、采用中性日志DarwinBoot**，实跑EBS→相同kernel→
  存储类注册返回1，停在UFS MMIO前。报告`qemu-external-xnu-20261106/audit.json`。
  最新stage2 EFI=06c44676…/26624B；C完整选择新增15故障用例全过。
  生产代码执行外部程序后不假定全局状态可清理，返回即冷复位；测试消费者才允许直接清理重试。
  外部UniXNU本体/配置/kernel可更新；DarwinBoot当前仍选固件协议，不能声称随便放新EFI就替换它。
- **独立UEFI UFS/stage2源码已落地，仍仅离线**：设备仓`drivers/EldenUfsStage2/`保留
  GPL核心原字节与许可证；`EldenUfsProbe.efi`22528B（93472a7c…）、
  `EldenStage2.efi`26624B（初版91dbba72…，现06c44676…）已单独编译。
  精确SID60/CPU映射门检、只读LUN4分区、控制器归还后5寄存器回读、异常quarantine；
  两份提交记录+完整FAT SHA校验，归还UFS后再从RAM卷启动EFI子程序。
  五套原始/session测试、114 SHA向量、512头交叉检查、6更新中断点通过；AAVMF实跑
  非SM8750拒绝、独立RAM卷子程序失败/清理/重试。**没有实机UFS读取证据**。
  `stage2_store.py`只更新本地普通文件；另有`stage2_adb.py`，默认完全离线，显式设备
  操作才检查LUN/挂载/容量；首次安装须全分区备份匹配。root/su模拟传输各34条shell
  语法检查通过；没有执行真实adb。实际外部卷/菜单整合已完成上节离线验证，硬件待验。
  详见设备仓`docs/UFS-STAGE2-20261106.md`。
- 推荐待实机验证件现为蓝带＋源码console＋只读UFS完整接口：
  `edl_work/rootcheck-entry-20261106/boot-signed.img`，SHA
  `345e50526b6c78806470203d7e9f9b652b7ef124ec4e7b59fc2214179b4afb47`。
  boot1738713600@0；老FD、56MiB FAT；独立FAT/Mach-O/AVB及真实ARM64蓝带桩仿真均过。
  菜单含probe10/LUN4、probe2、SMMU7/8及等待根模式；旧af11…源码console件保留作对照。
  **未刷；不能称已解决真机EBS或已启动系统。**
- 新minifh/ADB工具支持严格AVB admission、流式短ACK、partial writes、末尾ACK/NAK保留、
  diff合并及目标基准摘要检查；无法确认基准时写已admit完整新像。15项主机测试过。
  短ACK模型旧付30s timeout、新无此等待；没有实际USB吞吐测量。COM可承载USB数据，
  115200配置不证明它按物理UART速率传输。TWRP root shell不再强依赖su。
- TWRP/Linux EFI救援原型已签：`edl_work/rescue-20261106/boot-signed.img`，SHA
  `18ae38353371e8cbfdf0b44a59d69fb9a18039603ec6ea20972a1e980b3ee9d2`。
  它是更大160MiB RAM FAT的独立实验；不是推荐首发，TWRP/USB/FBE解密未验。
  UEFI内部UFS读取后端和明确跨卷stage2更新仍未实现。
- **新增56MiB联合实验包**：`edl_work/combined-rescue-20261106/boot-signed.img`，SHA
  `40fc9e6c4dca674d7790d4533751c0c89ae47ee073edde0a2172adef830bf393`。
  XNU+stock Linux+完整vendor/TWRP内容经EDK LZMA共48.3MiB，无删减；保持老FD和56MiB发布尺寸。
  新EFI入口22528B（364b0d79…）的完整三件解压在AAVMF实跑，长度/CRC全对；联合像独立验签/
  FAT/解压/bootconfig/蓝带全过。**TWRP实机启动、USB、触摸和解密仍未验，不替代345e…首发。**
  AAVMF中经采用BaseDebugLibNull的DarwinBoot测试构建，实跑EBS→同一XNU→GOP文字→UFS注册门1。
  精确旧FD DarwinBoot在AAVMF缺平台图形日志游标，停于DEBUG输出，尚未到EBS；不能混称完整旧固件已验。
- **联合实验包FDT修订版已签**：`edl_work/combined-rescue-fdt-20261106/boot-signed.img`，SHA
  `cae0750e8008f6b666398ac480e1f6ae3b8d0baba0891c17a049bab1371a21b4`。
  旧embed路径未传原始FDT，旧FD也无该HOB；修订版以128B BootShim把本次ABL x0写入RAM FAT
  保留槽（非磁盘写入），24KiB EFI入口校验内存范围/FDT结构、复制发布并在失败返回后恢复。
  六组shim实指令测试、四组EFI地址/尺寸拒绝与完整initrd读取/失败清理/重试全过。
  标准恢复LoadFile2读取同一145697592B原始initrd两次，CRC=4407361e；用了测试EFI消费者，
  **未宣称Linux/TWRP或FBE实机通过**。此件替代40fc…作为联合实验，345e…首发件不变。
  `edl_work/elden.fdt`原件有CRLF污染（887082B，头声明885898B）；原件保留，修复副本仅取证，
  未塞进恢复包。新方案读取每次启动的实际FDT，不依赖陈旧dump。
- 新UFS root-check保留经实时验证的SMMUv2 identity路由，显式LUN0/4，READ_ONLY=1。
  真实IOBlockStorageDevice绑定已补：190槽、23覆盖、11原始导入；archive448104B。
  完整kernel52023296B已编译/预链接，SHA=`07d4df1d49e0dd64acab02e84a74d452c7034acd92e5a44b0ce37d67f53e4b15`；
  Mac`out/rootcheck-20261106/result.json` build=0/restore=0，原probe配置已恢复。
  最终kernel静态+live ABI全过；QEMU原代码执行至`elden_ufs_storage_class_ready`返回1，
  probe_calls/matched/requested均1，在UFS MMIO之前停下。**没有实机读盘/挂根证据。**
  真SCTLR由原kernel的MSR输入独立验证=0x3454593d，不是异常值；初始两次AMFI panic
  来自简化QEMU ADT漏`crypto-hash-method`和`amfi-only-platform-code`，硬件候选已有正确字段。
  签名派生kernel=3fd40e9f…；全字节对账证明UFS代码/数据不变，仅入口/头/AMFI诊断改动。
  旧FD的MuVarPolicy DebugAssert实码在ARM64模拟器中格式化后返回，未入breakpoint/deadloop；
  仅替代输出sink，不能据此声称完整EBS或实机输出通道已验。见`edl_work/ebs-20261106/`。
- user要求从userdata划256GiB但保Android/加密；优先验证F2FS原地缩容，不凭PIN在PC
  重造wrapped-key userdata。新LBA仅规划，先验证备份/两个superblock/kernel ioctl/真实dm路径。
- 全AGENTS已扫描/核对作用域；旧lilac档案不当当前指令。KShimC既有双系统成果、源码、
  FreeExec/交接和以后小stage1＋ESP路线全部保留。本轮没有平板读写、格式化、GPT操作或推送。

---

## 当前状态（2026-11-05 深夜，console 判卷已出）

**先读 `research/HANDOVER-UNIXNU-CONSOLE-2026-11-05.md`**（冻结屏全量转录+poke表+下一步）。

- ✅ **embed56 实机全通**：菜单 4 条目（TOML-OK-MARKER / ELDEN 3 UFS PROBE / Restart /
  Power off），payload 截断根因修复；`adb_flash.sh` 秒刷是首选写通道。
- ❌ **console poke 判卷失败**：`edl_work/console-20261106/ufsprobe-console56-signed.img`
  （7 处补丁全验原字）刷后选 probe → **冻结点不变**，卡在 ExitBootServices 进度码
  `V03010019`，零内核文本。屏上 `video base=0xFC800000` 实锤帧缓冲地址正确。
- **二分岔**：H1 内核根本没跑（冻在 EBS/`MuVarPolicyFoundationDxe ASSERT`）vs
  H2 跑了死得早——**下一发 = `make_entry_probe_kernel.py` 蓝带入口桩**定案。
- boot_a 现 = console56-signed；Android/数据无损；恢复照旧。
- **已交师傅**：两份 handover 都在 `research/`。

## 当前状态（2026-11-05，离线工单交付；无设备操作）

**本轮先读** `research/OFFLINE-DELIVERY-20261105.md` 和
`research/NATIVEUFS-ELDEN-AUDIT-20261105.md`。用户任务是完成离线任务；
本轮未读写平板、未刷机/改GPT、未推远端。历史“当前boot_a”不是本轮现场确认。

- **已签首发件**：`edl_work/offline-20261105/ufsprobe-embed56-signed.img`，96MiB；
  SHA256=`291b59741d5ff221204afb09feb5a909f28dd359d10b4feff90559a6d9bc24c4`；
  boot **1738713600@0**、SHA256_RSA4096、testkey2597c218、3Prop同stock；
  RSA/auth/hash descriptor独立复验全过，**尚未上机**。
- 老FD=e50e1d6e…原样保留；Mac重编128B BootShim按56MiB传x3。
  两条路径ARM64仿真证明旧件x3=8MiB、新件x3=56MiB，FD复制/x0不变。
  **光改ARM64 header不改变x3**；现在verifier明确拒绝这种坏件，也拒绝FAT BPB越界。
- `build_phase2_image.py` 修复ramdisk参数错插、检查FD精确4MiB、gzip固定mtime；
  `build_offline_ufs_packet.py` 构建/核验完整候选。真实FAT菜单四项已提取核对，
  fallback=600s；NativeUfs kernel沿用a7725002…，未新编内核。
- **老FD无UniXNURamDiskDxe**，只有EldenPayloadDxe；ramdisk打包修好不代表老FD能消费。
  v3/v4 ramdisk_size@0x0c就是标准格式。新FD比老FD多AdvancedLogDxe，另有多模块
  二进制变化；未将其认定为复位根因，当前继续使用老FD。
- **重要勘误**：probe2正常以`NATIVE_UFS inspect` panic展示只读报告；7/8分别是
  SMMU/CB只读诊断，**不是GPT/块设备发布**；3被SM8750白名单拒绝；root=1被PROBE_ONLY拒绝。
- **SMMU并非全局关闭**：CR0 bit0=CLIENTPD=0，bit3=EXIDENABLE=0；SMR0 MASK=0
  （VALID不是MASK）；SID60→CB0，CBAR type1(stage2 bypass)、CBA2R VA64、SCTLR.M=0。
  原始4152B native-LE快照已重解，原C identity函数主机回放+三反例全过。
  GPT unique GUID不是APFS/HFS卷UUID；ARMADA_BACKUP目前只有空块读证据。
- `UFS-RECIPE`校正PHY v6偏移（TX/RX=0x1000/0x1200，TX2/RX2=0x1800/0x1a00）
  与供电后calibrate顺序；`KSHIM-BOOT-NOTES`补齐结构体/显示/按键/色带/预检。
  当前kShimC源码在C层prepare_handoff关闭MMU/cache，不能只看br就判断继承页表。
- 旧dual槽offset0x2800000+新raw载荷0x3c00080超过boot_a 96MiB，不能原位塞新版；
  首发用本轮**直载**件。C线mkfs后仅回写GPT+metadata无法回滚，PLAN已补备份/恢复缺口。
- 13区porting记录、变更归属、DTS、Python、kernel/ADT/FAT/FD校验、同输入重复构建、
  签名与四份恢复件索引全过；报告在`edl_work/offline-20261105/`。
  实机四项菜单、probe2/7/8、NativeUfs接管/root、多引导及C线手术仍是后续硬件阶段。

---

> 本文件是跨会话交接的**权威状态记录**。接手前先读 `
## >>> 2026-11-03 下午 🔬 UFS 白天班收成（dual16 已签待发）<<<

**任务**：师兄接手 elden UFS（11/1 OFFLINE-PACKET 任务A 拖欠产出落地）。

### 核心发现——kShimC 就是金标准
- 我们 `WSL:/root/kshimc` 的 UFS 栈**早已在真机全通**：`kshim_ufs_claim`
  （接管 ABL 活控制器）→UTRL 事务→BCB 写/GPT 读/LUN4 尾写——
  **ABL 交接时 UFS 完全存活已实锤**（Jerry PH3 的"固件已初始化"赌本机升级为事实）。
- `src/drivers/storage_probe.c` = **UFS+SMMU 只读快照采集器**（33 UFS 寄存器+
  SMMU CR0/IDR0-2+SID 0x60 匹配 SMR/S2CR+命中 CB 全量）；
  `storage_ufs_dma.c` 恒等判定；`src/dt/*_export.c` 序列化进 DT
  `/chosen/kshim,*`——**今晚所需全部探针机械早已在仓，只是 defconfig 没开**。
- `storage_ufs_read_probe` = NOP+READ CAPACITY+备份 GPT+首尾块 CRC32 读探针，
  借用后必须恢复 ABL 现场否则拒绝交接硬停（安全设计）。

### 产出
- `configs/tb322fc_android_ufsprobe_defconfig` = android 件 +
  `KSHIM_STORAGE_ENTRY_PROBE` + `KSHIM_UFS_READ_PROBE`；
  构建 `build/tb322fc-ufsprobe/` 绿（两 flag 生效）。
- **`edl_work/boot_dual16_signed.img` 已签**（floor `1738713600@0`、
  testkey `2597c218` 全绿）——v15 的 DRAM 全扫已改回 1MiB 映射窗
  （`ADVLOG_PTR_PA..0xC2100000`，v15 教训注释在源码里）。
- `research/UFS-RECIPE-SM8750.md`——配方全文：接管序列表/
  kShimC→NativeUfs 移植清单/SMMU 0x60 语义/hummer substrate/
  Linux DTS 拓扑/风险表。
- `edl_work/kshim_dt_read.py`——adb 拉 `/chosen/kshim,*` 四属性+全字段解码。

### 今晚操作单（回家版）
1. **先救砖**：v15 卡 logo→反复长按电源 ~8 次烧重试位→掉 fastboot/9008；
   fastboot `oem edl`→QSahara loader→`minifh.py` 写 `boot_dual11_signed.img`→boot_a。
   （若某次自己进了 Android：`adb_flash.sh` 同件回滚更快）
2. 刷 `boot_dual16_signed.img`（`adb_flash.sh` 或 minifh，floor 已验）。
3. 菜单→选**原厂 Android**（探针进场已跑完，选哪个载荷都一样有 DT 属性）。
4. `python edl_work/kshim_dt_read.py --save-dir out/`：
   - `kshim,storage-entry-v1` = ABL 交接态全清单（UFS 33 寄存器+SID60 SMMU 实况）
   - `kshim,ufs-read-v1` handoff_safe=1+block_count = 读通路双向实锤
   - 判读表见 RECIPE §6。**SID 0x60 是 bypass 还是 translate 一次定案**。
5. 探针 halt 不开机=release 失败也是情报（烧重试位回 dual11 即可）。
6. 数据回来 → 喂 upstream：`NativeUfs` elden bring-up 门表照清单写。

### UniXNU 菜单线（未动，等跳板）
跳板验证仍待跑——v14+ 机制在（菜单进场扫 0xC2000000 1MiB 窗），走原操作单：
UniXNU→崩→回菜单→进 Android→读 misc+1 `KSHIMDBG`。

---
## >>> 2026-11-02 深夜 23:2x 🏆 recovery/fastboot 菜单项全通（BCB+SDAM 双链破案）<<<

**结论**：菜单 advanced 两项（recovery/fastboot）原本 -102 全灭——根因链完整破解：

- **abl 对重启去向的真判据 = PMIC SDAM `0x7148` 字节**（DT `restart@48` @ `sdam@7100`，
  nvmem `restart_reason` cell）。recovery=1/bootloader=2。
- **kShimC 上下文写不进 SDAM**：CrDK SpmiLib 枚举的写通道全是 foreign-EE（-102）。
- **misc BCB**：UFS 写路径全通（`storage_settings_native_write_bcb`，自建 UFS 事务
  GPT 扫 misc + RMW 32B command 字段）——但 **abl 只认 `bootloader` 命令，不认
  `boot-recovery`**。所以 fastboot 项 = BCB 直写即通。
- **IMEM restart_reason cookie**（`0x1468065C`，值 `0x77665501/02`）：写入+读回验证
  成功但 abl 不读（该 cookie 是给下个内核看的，非引导判据）。保留无害。
- **recovery 项最终链**：菜单选 recovery → 写 BCB `boot-recovery` + IMEM cookie →
  链入默认 Android payload → **KSU 模块 watcher**（`/data/adb/modules/kshim_chain/
  post-fs-data.sh`）读 misc BCB → 清 BCB → `reboot recovery`（内核写 SDAM，abl 认）
  → TWRP。全程无人值守 ~25s。
- 实测：fastboot 菜单项直接落 fastboot（BCB 原生）；recovery 项经 Android 中转到
  TWRP；fastboot UI 内选 recovery 也能直进 TWRP。
- **KSU watcher 模块**：`edl_work/ksu_mod/`（module.prop + post-fs-data.sh），已装
  `/data/adb/modules/kshim_chain/`。注意装模块前必须先清 misc BCB 残留。
- UFS BCB 写调试编码仍在（`-(stage*100+|rc|)`）：1 参数/2 无io/3 claim/4 GPT/5 读/
  6 写/7 release——settings 会话 io_begin/io_end 在本机**从未绑定**（无内部设置仓，
  source=NONE），别借道它。

---

## >>> 2026-11-03 上午 🛰️ 侦察战报：上游大丰收 + GPU突破定位 + 师弟路线建议 <<<

### 一、fetch 全景（本地仓 vs upstream，b=落后数）
- **GPU 系**：UniXNU-Pagani_SM8750 b=100、NativeAdreno b=105（今晨还有提交）、
  AdrenoMetal-ipados27 b=27、Adreno740-ipados27 b=22、GopFramebuffer b=5
- **设备/平台**：UniXNU-sheng b=266(Y700仓)/b=445(Xperia仓)、uefi-sheng b=33、
  UniXNU-hummer b=106、data-a-live b=122（已归档→迁移 yechenan/data-a-live）、
  mu-silicium b=8（v4.1）、ShengUfs b=5、sm8550-common b=1、UniXNU-dada b=1
- UniXNU_elden 已与 jerry-2009 upstream 同步（阶段2.5 = XNU 入口执行确认、
  卡在 PE_create_console 读 0x3C0F0000 外部异常 + 里程碑16 未返回）

### 二、GPU 突破实锤 = A830/iPadOS17 Metal 真机跑通（IssacL04/Pagani_SM8750）
- 设备 OnePlus 13T（SM8750，elden 同代 SoC）：Metal run 8 全项过（cache/trace/
  export/presenter/compiler/heap/scanout/双接口）；run 90/91 真机 389→525MHz、
  28-40 presentations/s、色彩正确、无 CPU fallback
- 钉住组件：Adreno740 a9a2cbb + AdrenoMetal 831a9dc + AdrenoFirmware 20ad3d7 +
  a830-sm8750 分支 fork；配套仓：UniXNU-Pagani-Drivers、IssacL04/UniXNU_Enc3l
- 已知坑：A830 GMEM 未合格→SYSMEM,nocb 兜底；六SP三slice拓扑；OPP 389/525MHz

### 三、SM8750 家族已壮（unixnu.com/devices 官方页收录 elden）
- **oneplus13t**（GPU 已跑）＋**Odin3**（darkplace/UniXNU-Odin3：Pagani 底座
  iPadOS17.7.11 从 SD-ESP 起到 SpringBoard 锁屏、8核在线、GOP交接+软旋）＋
  **dada**（Xiaomi15，userland 到 SpringBoard，native-ufs-diagnostics=1 开关）＋
  ace6/dada2/erhai/hummer/piano 各有进度 → elden 的 console/UFS 卡点有现货参照
- 新堂兄弟（SM8850 Canoe）：pandora/lafa/fairlady/songyuan；yechenan/data-a-live
  = 原 data-a-live 正统续作（Xiaomi17Pro iOS16 原生，435 commits）
- **MSM8998 新战友**（lilac 同 SoC）：fcxuhaq3/UniXNU-nash（Moto Z2 Force，
  B线 UniXNU+DarwinBoot+4KiB XNU+stock ABL，2026-10-22 G1 硬体验收过）、
  DinnerABC/UniXNU-cheeseburger（OnePlus5）

### 四、给师弟的路线建议（减少走歪路）
1. **elden GPU 别自己开路**——Pagani 的 a830-sm8750 fork 已把 A830 Metal 的
   寄存器/拓扑/时钟/heap/presenter 全部铺平，直接 pin 它的组件集 + drivers 仓；
   但 **GPU 是下游**：先把 XNU 过 console/UFS（抄 Odin3 的 GOP 交接和 dada 的
   ufs-diagnostics），AMFI/root-device 通了再谈 Metal。
2. **lilac GPU 勿追 A830**——A540 是 a5xx 代际，寄存器面完全不同；继续走
   sagit 原厂 Metal 配方。可借鉴 nash/cheeseburger 的 MSM8998 UniXNU 格式2
   移植（ADT/board.toml/defconfig 现成）走通 XNU 本身。
3. **日志/调试**：NativeAdreno 今晨的 "seven-issue GPU trace" 系列（refusal
   text 进 trace、帧延迟 capture）抄来直接提升 GPU 排障效率。
4. **UFS 显示通路**：ShengUfs 最新 TCR2 SEP(17:15) 修复——IOVA bit31 翻译问题，
   对 GPU 显示银行建 stage-1 窗时必中，提前吸收。

---

## >>> 2026-11-03 凌晨 01:0x ⚠️ v15 全DRAM扫描挂菜单 + 跳板取证结论 <<<

**跳板取证实锤（v14 灯读数）**：`rc=-110 / scan_hit=-1`，`0xC2000000` 前 32B =
`DBGC...`+Android printk 尸体——**该址被 Android ramoops 长期霸占**，UniXNU 要么
没在写跳板，要么写在别处。

**v15 事故**：扫描扩到 `[0x80000000,0x200000000)` @4KB 步进——**踩未映射 PA 洞
data abort，kShimC 死在菜单前，卡 Lenovo 屏**。教训：kShimC 平坦映射不覆盖全
DRAM，裸扫必须先查 `dt_reservations`/可用内存图或只扫已知映射窗。v15 件：
`boot_dual15_signed.img`（floor 验过）——**勿再刷**。

**救援预案（今晚）**：卡 logo → 反复长按电源重启 ~8 次烧 GPT 重试位 → `_a` 判
unbootable → 掉 fastboot/9008 → minifh 写回 `boot_dual11_signed.img`（boot_a）。
若直接能进 Android：`adb_flash.sh` 回滚同件。

**下一版方向**：扫描范围改成**只扫有效 DRAM 区间**（从 FDT `memory@` 节点取
reg，或先探 `0xC2000000` 邻近 ±256MB——UniXNU 动态分配一般在 FreeExec 窗附近
`0xC0000000-0xE0000000`）；或干脆让师弟在固件里把跳板地址也**打进 DXE 异常 dump**
屏（崩溃时屏喷 ELR/SP，顺便打 `Alog_Ptr@PA` 一行，零回读成本）。

---

## >>> 2026-11-03 凌晨 00:3x UniXNU 日志打捞链建成（v14 待试）<<<

**目的**：UniXNU FreeExec 崩溃后从 kShimC 菜单侧捞全量 DXE 日志（师弟 unixnu_log.bin
的 SEC 跳板架构配套回读端）。

**机制**（`storage_settings_native_export_advlog`，main.c 在 select_image 前挂钩，
每次菜单进场自动跑）：

- 扫 `[0xC2000000, 0xC2100000)` 找 `Alog_Ptr` 跳板或 `ALOG` 直签名（跳板挪位/直布都兼容）；
- 命中→尾随 INFO（含一次迁移跳转）→按 buf_size 拖 `[INFO_PA, +total)` →写 **LUN4 GPT
  空闲尾** `(max_end+256)&~255` = **LBA 425472**：先 1 扇区 `KSHIMLOG` 头
  （total/info_pa/dest），后接 blob，最长 8MB；写完烧毁跳板防重复导出；
- **状态灯**：misc 第 2 扇区（`misc_lba+1`）永远写 `KSHIMDBG` + rc + info_pa + dest +
  total + scan_hit + 0xC2000000 前 32B 原始取证。Android 读法：
  `su -c 'dd if=/dev/block/by-name/misc bs=4096 skip=1 count=1 | base64'`
- 跳板**不在**也写灯（rc=-110）→ 区分「钩子没跑」与「跳板缺失」；
- 日志拉回：`dd if=/dev/block/sde bs=4096 skip=425473 count=N` →
  `python3 edl_work/advlog_read.py` 解 `[phase] lvl text`。

**已验证**：钩子+UFS+misc 灯全链实锤（v13 跑出 rc=-110 灯）；跳板在崩后菜单进场时**不存在**
（-110）——怀疑 UniXNU 根本没在 0xC2000000 写跳板（PCD 未生效/写法不符），v14 带 32B 取证
+ ±1MB 签名扫描定位它到底在哪/写没写。

**⚠️ devmem 死路**：stock 与 TWRP 内核都没开 CONFIG_DEVMEM（mknod 得起节点但驱动不在）；
firehose 功能表无 peek——裸读 RAM 只剩 kShimC MMIO 这条路（本机制）。adb shell 传二进制有
CRLF 污染（+12B 漂移），设备侧 dump 一律 `| base64` 再解。

**镜像**：`boot_dual14_signed.img`（sha `30ed44f9`）floor `1738713600@0` 已验已刷。

**明早操作单**：
1. 菜单→`UniXNU elden`→崩→长按电源回菜单→等倒计时进 Android；
2. 读 misc+1 的 `KSHIMDBG`：rc/scan_hit/32B 取证三元组定位跳板去向；
   - rc=-110 且 scan_hit=-1 → 1MB 窗内无签名，跳板没写（找师弟核对 PCD/SEC 写入点）
   - scan_hit=有效 PA → 签名挪了位，同次应该已经拖出日志
   - rc=-120/-130/-140 → 跳板在但 INFO 校验挂，看 info_pa 值
3. LBA 425473 起 `dd` 出 blob 喂 `advlog_read.py`，末几行 = DXE 崩点。

---

## >>> 2026-11-02 深夜 23:3x 派单师弟：UniXNU 菜单失踪 + 早期日志通道 <<<

**TWRP 状态**：`twrp_TB322FC_signed.img` 在 `recovery_a` 可起（index=1@loc0）；进 TWRP 弹
"输入密码解锁" = **/data FBE 解密要锁屏密码**，正常行为，功能验收暂缓。

**UniXNU 新现象**（kShimC 链下）：选 `UniXNU elden` → EFI 起、DXE 日志狂喷 →
**UniXNU 自己的 boot 菜单不出现**，继续引导/异常。对照：直灌 boot_a 时菜单正常出现
→ 差异在启动链（FreeExec@0xC2400000 vs abl 直载）。

**已派单** `research/HANDOVER-UNIXNU-MENU-AND-EARLYLOG.md`：
- 任务A：UniXNU 菜单在 kShimC 链下为何消失（嫌疑：无输入设备自动跳菜单/timeout/渲染前崩/fb 脏状态/toml 不可达）
- 任务B：启动瞬间日志→PC（B1=AdvLogger 接线已探明最快见效，B2/B3=屏/USB-CDC）
- 迭代链已给师弟（WSL 打包 + sign + adb_flash.sh <1s）

**待办（师兄侧）**：菜单 recovery/fastboot 已通；TWRP 功能验收（touch/adb/解密/flash）待做；UniXNU DXE 晚期 dump 归师弟。

---
## 当前状态` 和 `## 红线`。
> 沟通用简体中文。姊妹项目 lilac 的权威日志在 `D:\Desktop\Git\Patch\Xperia\AGENTS.md`。

---

## >>> 2026-11-02 晚 🏆 KernelSU root + adb自刷管道全通（9008退役）<<<

### 战果
- **自研 Sahara 上传器**（`edl_work/minifh.py` 的 `sahara_upload()`）：QSaharaServer/bkerler 全部僵死的9008会话被一条 Python 串口状态机救活——设备常停在"已发 READ_DATA 等数据"的中态，直接喂数据即续命；`ksu_full` = sahara→configure→写→reset 一条龙。协议实现对照 bkerler `edlclient/Library/sahara.py`。
- **KSU root 落地**：`vendor-pack/ziqian/ksu1.5.10.259.zip` 的 init_boot 已含 ksuinit+.ko 注入（底座=stock .229 同件）→ 顶 vbmeta 重建 init_boot hash 描述符（digest=sha256(salt‖data)）→ testkey 签（index=0@loc0 照抄 stock）→ firehose 三件写 vbmeta_a@LUN4:137946(16s)+init_boot_a@LUN4:205962(2048s)+boot_a delta。开机 KernelSU 管理器显示 Working 32525-2。
- **⚠️ 管理器版本红线**：KernelSU 管理器必须 **=32525**（与注入 .ko 配套）。升 32680 会要求"更新内核"——它自己刷 init_boot 不会同步 vbmeta hash→重启验签失败半砖。**内核模块更新永远走我们链**。降级装法：`pm uninstall me.weishu.kernelsu` → `pm install -r`（本系统不认 -d downgrade 标志）。
- **App 安装绕过联想账号验证**：`pm install -r`（shell 为特权安装方零弹窗）；/sdcard 路径被 SELinux 挡→先 `cp` 到 `/data/local/tmp`。
- **adb 自刷管道**（`edl_work/adb_flash.sh`）：`adb push` + `su -c dd` 直写 by-name 分区——96MB 推送 214MB/s + dd + sha256 读回校验全程 <1s。内置 floor 锁（boot index 必须=1738713600、vbmeta=0@loc0，index 不符拒写）。**9008 从此只做救砖**。
- root 已授权 Shell(com.android.shell)→`adb shell su -c` 全权。块设备：boot_a=sde12 vbmeta_a=sde15 init_boot_a=sde27。

### 当日实机验证
- `boot_dual3_signed.img`（藏 ArmadaOS 行 + 重启错误码上屏）已上 boot_a（读回 sha256 `ce0c12d3` MATCH）——菜单实测待回报（ArmadaOS 两行应消失；recovery/fastboot 现应报数字错误码）。
- Android 正常启动 + root 可用；KSU 三件套写后 hash 全 MATCH。

---

## >>> 2026-11-01 晚 21:1x 🏆 UniXNU 0.1.0 在 elden 实机运行（首个非安卓代码执行）<<<

**屏幕实锤**：UniXNU 菜单完整呈现——logo/version 0.1.0/`config:\EFI\UniXNU\unixnu.toml`，
菜单项 `ELDEN 2.3 PROBE - initrd FAT`/`Restart`/`Power off`，GOP 显示正常，倒计时条活。

**成功链**：`PBL→XBL→旧ABL→vbmeta_signed(链3/1/2)→boot_a←edl_work/probe_signed.img→UniXNU`
- `probe_signed.img`（96MB）：签名参数与 boot_signed **逐字节同模板**（boot名/idx=1738713600/footer loc=0）→ boot 链 loc3 验签必过、不抬地板。
- **boot_a 直灌法是 elden 的 UniXNU 迭代车**：写 probe→boot_a → 复位自动加载，免 BCB 杂技。恢复=写回 boot_signed。
- 磁盘状态此时：boot_a=探针、recovery_a=probe_recovery_loc0（kernel>0 被拒验）、其余=备份/签名件。

**recovery 打包规则新证（lilac TWRP 经验迁移验证）**：
- stock recovery `kernel_size=0`、ramdisk=LZ4 cpio（kernel 藏 ramdisk 内）；
- **abl 对 kernel_size>0 的 recovery 镜像拒验**（probe kernel=2.7MB 触发 corrupt——footer loc4/loc0 两次均败，排除 footer loc 因素）。

**迭代基建（今晚全通）**：
- `oem edl`(锁态可用)→`QSaharaServer -p \\.\COM3 -s 13:"xbl_s_devprg_ns.melf"`→`minifh.py` write-only 流
- **增量写可行**：probe loc4→loc0 只差 1 扇区（AVB元数据块@658）——签名参数小改=秒级迭代
- GPT 旗子修复方（gpt_main4+gpt_main0+sbsd）已两次实机验证救砖
- ⚠️ 拒验型失败会**重新标 unbootable**——每次试新镜像备好 GPT 修复药
- 📋 **已派发师弟**：`research\HANDOVER-UNIXNU-SERIAL-LOGGING.md`——打通 UniXNU/探针→PC 日志通道（拉上游 commit 找 serial/uart 实现；elden 无外露 UART 预期走 USB-CDC 路线，参考 lilac HANDOVER-USB-CDC）

---

## >>> 2026-11-01 晚 20:45 大突破：槽位旗子案告破 + 免GUI全自动9008迭代链 <<<

### 一、当日事故链（怎么走到"砖状"的）
1. 18:38 testkey 签名链 Android green 正常启动（Phase6/7 复验 OK）。
2. 尝试 `adb reboot recovery` 验证 recovery 通道 → 屏幕 "Your device is corrupt" → 掉 fastboot。
3. 之后多次 recovery/探针试验全被拒，**`getvar` 报 `slot-unbootable:a:yes`**，设备陷入"开机→ffbm→fastboot"死循环。
4. 连续误判排查：清 misc（`ffbm-00` 每次被重写）、全分区逐字节 diff（**111分区内容零差异**）、写满 _b 槽签名链（abl 根本不试 b，retry:b:0）、`fastboot set_active`/`--set-active`（锁态全禁）、`fastboot continue`（`Load Error`，被旗子挡）、`oem verity`（崩回9008）。**`continue` 对已验证可用的签名链都报 Load Error → 证明旗子是总闸**。

### 二、核心破案：槽位元数据在 GPT 分区属性位，不在 RPMB/分区内容！
- **藏身处**：各 LUN 的 **GPT 分区表项属性字段**（QC A/B 标准位），所以全分区内容 diff 全零也有旗子。
- **编码解码**（备份B健康态 vs 工具箱7月缓存"砖态"对比）：
  - 属性字节6 = `优先级nibble|重试nibble`：`boot_a` 健康=`0x77`(优先级7+重试7)，其余_a件=`0x44`，_b全套=`0x00`（清零=不可启动）
  - 属性字节7 `0x10` = 分区类型标记（非槽位语义）
  - `gpttool print` 报 `[BasicInfo]Slot_Current a/undefined`——undefined 即砖态
- **解法（已实机验证）**：写回备份B的健康 GPT → `setbootablestoragedrive` → reset → **Android 复活，`sys.boot_completed=1`**：
  ```
  LUN4 @sector0 写 Backup/B_edl_stock/lun4/gpt_main4.bin（20480B=5扇区）
  LUN0 @sector0 写 Backup/B_edl_stock/lun0/gpt_main0.bin（12288B=3扇区）
  <setbootablestoragedrive value="1"/>  （UFS: a→1, b→2，来自工具箱 slot.bat）
  <power value="reset"/>
  ```
- **工具箱等效手术**（vendor-pack/y700-hyper-cloud/tool/bin/slot.bat SET-QCEDL 段）：
  `gpttool.exe -p gpt_mainN.bin -f switchslot:a -o gpt_mainN_new.bin` → 写回各 LUN GPT → sbsd。gpttool 在 `tool/bin/tool/Win/`。**下次砖状复发 = 照方抓药，不用再排查**。

### 三、免GUI全自动迭代链（今晚打通，工具箱GUI退役）
```
fastboot -s HA2A1PT2 oem edl          # 锁态也能进9008！
QSaharaServer.exe -p \\.\COM3 -s 13:"xbl_s_devprg_ns.melf"   # 送loader（bat内用双引号裹，MSYS会吃反斜杠）
python edl_work\minifh.py            # 自写firehose客户端：configure/program/read_part/send_xml/reset
```
- `minifh.py` 要点：COM3，发送 `XML+NUL`？不——直接 `s.write(xml.encode())`；`read_resp` 必须读到含 `<response`/error 的 `<data>` 块才停（前面会有 log 块）；program 流数据时要边发边排异步 log。
- **⚠️ firehose 毒化规律（血泪）**：`read` 命令一旦被 kill 中断 → 设备留 rawmode-out 债 → 之后所有 XML 报 `parse error at offset 42` → **会话死透，只能设备复位**。`program` 写完要等 `OK`；中断写同样欠债（喂满剩余字节可救）。**写路径稳定，读路径易碎，能少读就少读**。
- `fh_loader.exe` 间歇 `SetPortTimeouts:5551`（pyserial 开关端口后偶发复活，不可靠）；**minifh 全程可用，只是 ~200KB/s**。
- 实测加载器 dump 过的功能列表：`program/read/nop/patch/configure/setbootablestoragedrive/erase/power/firmwarewrite/getstorageinfo/benchmark/emmc/ufs/fixgpt/getsha256digest`（**无 RPMB 接口**，但根本不需要——旗子在 GPT）。
- `fastboot oem` 可用面（锁态）：`oem edl` ✅、`oem device-info` ✅（Verity/unlocked 状态）、其余 unknown；`oem verity` 会崩回9008（勿再试）。

### 四、未决悬案 & 下一步
- **recovery 通道仍死**：stock recovery_signed（testkey）与 UniXNU 探针均被"corrupt"拒——最大嫌疑 `floor@loc1>1`（recovery 在 stock vbmeta 用 chain loc1，index=1；联想或已把 loc1 地板推过1）。loc4 变体试验（recovery链移loc4）未及证实——**验签过没过未知，可能加载后运行时崩**（表现相同）。`signing/phase5_resign/loc3/` 有现成的 `vbmeta_loc4.img`+`boot_as_recovery.img`+`probe_recovery_loc4.img`。
- `_b` 槽灌了完整 testkey 链（含探针在 boot_b）但 abl 永不选 b（b 属性 0=不可启动，与今破案情吻合）。
- **当前盘上状态**：abl_a/b=旧abl，vbmeta_a=`vbmeta_signed`（链3/1/2原案），recovery_a=`recovery_signed`，boot_a=`boot_signed`，misc=备份件，GPT LUN0+4=备份B原件 → Android 正常跑。
- **迭代车选型**：recovery 路（floor 疑云）vs **boot_a 直灌探针**（index@loc3=1738713600 有效，但会顶掉 Android 正常启动——迭代期可考虑，恢复=写回 boot_signed）。待定。
- 索尼 lilac（`BH905ND69G`/`SO-02K`）同机共插，**所有 fastboot 命令必须 `-s HA2A1PT2`**，曾误抓过一次（无损害）。

---

## 当前状态（2026-10-30 深夜）

> **⚠️ 路径迁移公告（11/01 晚）**：原 `D:\Desktop\Y700-Elden\` 已并入本项目——`Y700_Backup`→`Backup\A_toolbox_stock`、`Y700_Backup_B`→`Backup\B_edl_stock`、`Y700_Backup_C`→`Backup\C_edl_signed`（清单见 `Backup\README.md`）；`phase5_resign`/`phase5_violet_gui`/`紫罗兰签名后`→`signing\`（紫罗兰改名 `violet_output`）；`y700-hyper-cloud`/`联想拯救者y700四代自签`→`vendor-pack\`（原名保留，压缩包入 `vendor-pack\archive\`）；`edl_work`→`edl_work\`。**历史日志里的 `D:\Desktop\Y700-Elden\X` 路径按此映射读**。UNIXNU 工作仓=`D:\Desktop\Git\UniXNU_elden`（zenkernelsam fork，upstream=jerry-2009）。
>
> **📦 lilac 营地情报收编（11/01 晚）**：散落在 `Patch\Xperia\` 文档里的 elden 战略情报已全量收编——5 份文档（RESEARCH-FRONTIER/METHOD-DEBUG-PORTABLE/SUBAGENTS/PORTING-BIBLE/lilac-AGENTS 快照）副本入 `research\lilac-archive\`（含含量地图 README）；**22 个 SM8750/elden 专属研究仓**搬入 `research\`（Pagani_SM8750 最近亲、tb322fc-linux-kernel 硬件宪法、mu-silicium/edk2-gunyah/uefi-sheng UEFI 系、Sheng 四 kit、data-a-live Turnip 参照、a8xx GPU 物资等）；`UNIXNU_elden` 重复克隆与 `tb322fc-droidspaces-kernel` 冗余副本已删（fork 与既有 `droidspaces-kernel` 为权威）。lilac 侧的通用 kit（DarwinBoot/SMMU/QcomXnuUsbDebug 等）与原档不动。**调试军火库同步收编**：`tools\lilac-toolkit\`（70 件九大类——DroidCam 抓屏、unattend 无人值守发射+USB 继电器硬重启、panic/assert 解尸、boot 手术刀、ADT 解剖、IDA 逆向、GPU 状态抓取、iOS rootfs 打包、方法论卷宗；各件附 elden 适配注记，见该目录 README）。lilac 专属的 patch_v*/make_v* 系列未收（址绑 MSM8998，过来是废铁）。
>
> **💾 备份 C ✅ 收官（11/01 17:40）**：`Backup\C_edl_signed`——签名后实机态完整备份，129文件/25GB。**B/C 对账**：6 件签名件字节级对版（abl_a/b=`92551b2e`、vbmeta_a=`23a17592`、vbsys=`171098e2`、boot=`8b8e72da`、recovery=`58e741f9`）+ 3 件有机漂移（logfs/metadata/persist 开机必变，非写入件）+ MATCH=120。**=第一份"已签名可用"基线存档**。
>
> **🗂 迁移终态（11/01 晚）**：`D:\Desktop\Y700-Elden` 已全空——vendor-pack 两个目录被隐身句柄锁时改用"挪件留壳"全部搬出（`vendor-pack\y700-hyper-cloud` 与 `vendor-pack\ziqian\联想拯救者y700四代自签\` 内容齐整），原址仅剩 `y700-hyper-cloud\tool\bin` **三层空壳**（某进程持目录句柄，重开机后可顺手 rmdir）。
>
> **2026-11-01 上午进展**：Phase 0 ✅——SN=`HA2A1PT2`、版本 `ZUXOS_1.5.10.229_ST_260514`、slot=`_a`、device_state=`locked`、verifiedbootstate=`green`、bootload_sn=`51B4E3CF…0705842`。adb reboot edl → **9008 已在 COM3 上线**。Phase 1 备份A 完成并已验证（见下）。
>
> **Phase 1 备份A ✅（11/01 12:11 完成）**：`D:\Desktop\Y700-Elden\Y700_Backup\QCTool_ParReadback_2026.11.01_12.11.15.305\`——209文件/25GB，verify 报告 **111/113 分区全数落盘**（缺=仅 userdata 主动跳过 + LUN1-5 last_parti 工具只读尾部 19.7MB 属工具行为）；`for_ROM_maker/orig/` 里 **gpt_main0-5+gpt_backup0-5 全含 EFI PART 有效签名**＋全套 rawprogram/patch XML（恢复包已自动生成）；零写设备。
> **GPT 实锤（A/B 双槽全对）**：`abl_a`/`abl_b`=256扇区(1MB)双双存在 LUN4；boot/init_boot/vendor_boot/recovery/vbmeta/dtbo 全部 `_a`/`_b` 对；LUN0 `vbmeta_system_a` Active=True 与 _a 活动槽互证；LUN4 尾部 623335 扇区(≈2.4GB)空闲留档。
>
> **实机已确认**：扇区=4096B；LUN1 实锤 `xbl_a/xbl_config_a/multiimgqti_a/multiimgoem_a/apdp`（multi-LUN 引导冗余对上）；userdata=242865747 扇区(≈995GB)。
> **资产已验**：自签包 melf(`a3899380`)=推荐用；旧版abl.img(`92551b2e`)=.259重签包 abl_a 同件；.259 成品链全结构已逆向（testkey `2597c218`=仓库私钥指纹一致；index 为时间戳真值非 0——boot=`1738713600`@loc3/vbsys=`1777939200`@loc2/recovery=`1`@loc1/顶vbmeta=`0`@loc0；链式 boot→3/recovery→1/vbsys→2 + hash三件(dtbo/init_boot/vendor_boot)+Prop全套）。
> **Phase1 备份B ✅ + A/B互验通过（11/01 12:59）**：bkerler/edl 打补丁修复 `get_supported_functions` 解析崩溃后 `edl rl --skip userdata --genxml` → `Y700_Backup_B\`（lun0-5 目录+rawprogram XML，129文件/25GB）。**compare_backups.py：111个真实分区 sha256 逐字节全同、MISMATCH=0、ONLY_B=0**——双独立工具互证，Phase1+2 收工。注意：**工具箱 gpt_main*.bin 是加工版**（altlba/lastuse 清零、GUID 重生成、userdata 尾LBA写坏）——**GPT 以 edl dump（B）为真机原版**；分区 LBA 布局两边一致。

- **设备已到手**：Y700 Gen4 TB322FC，**1TB UFS**，出厂 **ZUXOS 1.5.10.229**（Android 16），BL **锁定且永不解锁**。
- **路线已定稿**：锁 BL + AOSP testkey 重签 + 旧版 abl + 9008/EDL 全程读写——**免解锁、免官方 sn.img、保修可回退**。
- **当前任务**：✅**Phase1/2/3/5/6/7 全线收工**——testkey 信任链已实机落地，设备 green/locked 正常跑 .229。下一步：KSU patch init_boot（Android root）或 Phase 8 混合 recovery。

## >>> Phase 6/7 写操作记录（11/01 ~14:00，已开机验证）<<<

**写入序列**（`adb reboot edl`→工具箱焐热会话→bkerler/edl `w`，全部 firehose 模式，COM3）：

| 分区 | LUN | 扇区 | 写入文件 | sha256 前缀 | 回读校验 |
|---|---|---|---|---|---|
| abl_a | 4 | 96518 | `edl_work/abl_old.img` | `92551b2e` | MATCH |
| abl_b | 4 | 305024 | 同上 | `92551b2e` | MATCH |
| vbmeta_a | 4 | 137946 | `phase5_resign/vbmeta_signed.img` | `23a17592` | MATCH |
| vbmeta_system_a | **0** | 5857672 | `phase5_resign/vbmeta_system_signed.img` | `171098e2` | MATCH |
| boot_a | 4 | 113318 | `phase5_resign/boot_signed.img` | `8b8e72da` | MATCH |
| recovery_a | 4 | 179850 | `phase5_resign/recovery_signed.img` | `58e741f9` | MATCH |

**6/6 回读 sha256 全 MATCH → `edl reset` → 首次开机**：getprop=`.229_ST_260514`/`_a`/**`verifiedbootstate=green`**/`locked`/`flash.locked=1`——**新链全验通过、无警告、系统原样**。Phase7 ✅。

**edl 坑位备忘**：冷启动 sahara 握手本机易卡死（工具箱上传 loader 后 firehose 会话才稳）——**流程定为：adb reboot edl → 工具箱跑到"等待确认分区表"停住 → edl 接管**；edl 命令行文件路径**避开中文**（mojibake 读不到文件）；`edl reset` 不带 `--memory`。**9008 长按电源=断电非重启**。

**⚠️ 红线新增（已实机生效）**：**永久禁 OTA/系统更新**——OTA 会带回新 abl+Lenovo CA 签名，旧 abl 拒验=半砖（9008 可救）。`com.lenovo.ota` 已 `pm disable-user`（enabled=3，可逆）。

## >>> UniXNU 编译 + recovery 探针实验 + unbootable 事件（11/01 深夜，进行中）<<<

**Mac 编译链全通**（`~/Desktop/UniXNU_elden` + `~/toolchains/` 公用件，师弟共享）：
- `basecrypto.zip` = 微软官方 `mu_crypto_release` v1.1.3（`Mu_CryptoBin_v1_1_3.zip`，sha256 `2136c410…f5cf` 与 Jerry ext_dep pin 逐字节同）→ 解到 `.cache/phase1/basecrypto`（须含 `Driver/Bin/CryptoDriver.inc.dsc`）
- `SILICIUM_UEFI.fd` 4MiB sha `e50e1d6e`（`out/phase2.3/`，ELDEN_PHASE2+INITRD_HANDOFF）
- `elden-phase2-embed-probe.img` 2.7MB sha `ed2eff06`（FAT 探针卷嵌进 kernel gzip，v4 头/4096页）；probe 卷不加载 XNU 纯验链路
- 构建：`make -C third_party/mu_wide_platforms/MU_BASECORE/BaseTools/Source/C -j4` → `.venv/bin/python scripts/build_phase2_firmware.py --toolchain ~/toolchains/llvm-20/bin --crypto-path .cache/phase1/basecrypto` → `PATH=~/toolchains/mtools/bin:$PATH python3 scripts/build_phase2_image.py --kind probe --embed-payload --header-version 4`
- **Jerry 脚本 bug**（可回哺上游）：`build_phase2_image.py` 非 embed 路径 `command[5:5]` 把 `--ramdisk` 插进 `-o` 与输出路径之间，正常 ramdisk 布局是坏的

**锁态 fastboot 实测**：`boot`=`'not available in locked device'`、`flash`=`'Flashing is not allowed'`、`set_active`=`'Slot Change is not allowed'`——读写全封。**但 `oem edl` 锁态照吃**（OKAY→直接 9008）→ **全自动闭环成立**：fastboot `oem edl` → QSaharaServer → fh_loader 写 → reset → 观察，零按键。

**免 GUI 9008 流程（已纯熟）**：`QSaharaServer.exe -p \\.\COM3 -s 13:"xbl_s_devprg_ns.melf"`（要 `cmd` 跑防 MSYS 吃反斜杠；端口被占先查残留进程）→ `fh_loader.exe --port=\\.\COM3 --memoryname=ufs --sendxml=X.xml [--mainoutputdir=DIR] --noprompt`；`<power value="reset"/>` XML 复位。工具在 `vendor-pack\y700-hyper-cloud\tool\bin\tool\Win\`。**`\\.\COM3` 必须用 bat/cmd，bash 会吃掉反斜杠**。

**ABL 逆向判死**：旧 abl=EM_ARM Thumb-2 32位，段熵 7.96/8=**加密件**（stock .229 同加密），zlib/gzip/lzma/zstd 全灭 → XBL 解密上机，静态 patch 无路。devinfo flag 全 1 仍报 locked → **锁态/槽位态真源在 RPMB（TZ 安全存储），devinfo 是兼容壳**。

**recovery 通道实测全灭**（三发递减）：
1. testkey 探针(`probe_recovery_signed`)→ "Your device is corrupt"
2. testkey stock recovery(`recovery_signed`)→ 同 corrupt
3. **Lenovo 原装 stock recovery + misc BCB `boot-recovery`** → 仍败回 fastboot → **floor@loc1>1 高度可能**（recovery 链验签地板早被 OTA 推过 1，连原装件都回不去）→ **recovery 迭代车报废，转 _b 槽方案**
- 注：recovery 失败是唯一未隔离变量（flag 拦截 vs floor 二选一），但两解释都判死此路

**slot-unbootable 事件（当前病灶）**：
- 现场：`current-slot:a`、`successful:a:yes`、`retry:a:6`、**`unbootable:a:yes`**——a 槽被标记后 abl 拒试 → 试 b（全零）→ 失败 → **写 `ffbm-00` 进 misc** → 强制 fastboot 死循环
- **32 个嫌疑分区全扫**（devinfo/uefivarstore/secdata/spunvm/ssd/keystore/frp/misc/metadata/proinfo/lenovolock/lenovoraw/persist/devcfg×2/featenabler×2/toolsfv/logfs/storsec/connsec/dpm/xbl_sc_*/tzsc/qweslicstore/xbl_ramdump/qmcs/mdcompress/pvmfw/soccp_*/cdt/ddr/apdp×2/imagefv/shrm/cpucp*/pdp*/vbmeta_system_b）：**对备份 B 全部字节级零差异**（misc/metadata/persist/logfs 为有机漂移）→ **unbootable 旗子在 RPMB，firehose 分区写碰不到**
- 循环机理：每次开机 abl 见 a 不可启 → ffbm-00 → fastboot；清 misc 无效（失败重启又写回）
- **救治路线**：①abl 命令清旗（oem 族活着，探测中）②_b 槽灌 testkey 链让它真启（进行中）③`fastboot continue` 绕试

**⚠️ 双机陷阱**：师弟 Sony lilac（`BH905ND69G`/`SO-02K`/MSM8998/unlocked）同插一条总线——**Y700 一切命令必须 `-s HA2A1PT2`**，刚才裸 `fastboot getvar` 抓到的是索尼。索尼件绝不许碰。

**签名件现址**：`signing/phase5_resign/`（boot/vbmeta/vbsys/recovery `_signed.img`）；探针 `edl_work/probe_signed.img`(boot签法)、`probe_recovery_signed.img`(recovery签法)。recovery_a 现已归回 **Lenovo 原装 stock**（备份 B 原件回写）。

## >>> Phase 5 重签产物（11/01 午后，已过验证）<<<

`D:\Desktop\Y700-Elden\phase5_resign\`——stock 改名件 + `*_signed.img` 重签四件套：

| 产物 | pubkey | index | 与 stock diff |
|---|---|---|---|
| vbmeta_signed.img | `2597c218`(testkey) | 0 | **仅公钥+链描述符顺序**（链挪尾部，loc 3/1/2 全同） |
| vbmeta_system_signed.img | 同上 | 1772668800 | **仅公钥**，其余字节级等价 |
| boot_signed.img | 同上 | 1738713600 | **仅公钥**（salt 照抄→digest 与 stock 相同） |
| recovery_signed.img | 同上 | 1 | 同上 |

**验证**：`resign_229.py` 生成；四件 `info_image` diff 全绿；**自写 RSA 验签（Cryptodome）签名有效+auth hash 全 PASS**（avbtool verify_image 因 Windows temp 权限跑不动，自验替代）。链结构=stock 原样：顶 vbmeta chain boot@loc3/recovery@loc1/vbsys@loc2 + hash×3(dtbo/init_boot/vendor_boot) + hashtree×4 + Prop 全套。

**Phase 6 待写入清单**：`abl_a`+`abl_b`←旧版abl.img(92551b2e)；`vbmeta_a`←vbmeta_signed；`vbmeta_system_a`←vbsys_signed；`boot_a`←boot_signed；`recovery_a`←recovery_signed。dtbo/init_boot/vendor_boot 不动（被 vbmeta hash 罩）。

## >>> 紫罗兰 GUI 签名审计（11/01，`紫罗兰签名后\`）<<<

用户用紫罗兰"联想AVB签名(新版本AOSP模式)"产出两批：`VioletToolAVB_133704`（四件套）+`VioletToolAVB_133757`（init_boot+二次vbmeta）。**审计工具**：`research/avb_sig_verify.py`（Cryptodome 验签，avbtool verify_image 的 Windows 替代）。

| 件 | sig | index | vs stock |
|---|---|---|---|
| vbmeta(v1) | PASS | 0=stock | 仅公钥+链挪尾，salt/digest/hashtree/14Prop 逐字节同 |
| vbsys | PASS | 1772668800=stock | 仅公钥 |
| boot | PASS | 1738713600=stock | 公钥+新随机salt（合法，我方保 stock salt 更保守） |
| recovery | PASS | 1=stock | 公钥+新salt+多2条Prop(os_version/security_patch) |
| vbmeta(v2) | PASS | 0 | ⚠️ init_boot×3 Prop 重复两遍（二次签未去重）→ **弃用** |
| init_boot | NONE | — | sha256=stock 逐字节同，签名=纯复制（stock 本带 NONE footer） |

**判定**：rollback index 全部=stock 原值、floor 不动、全链 testkey `2597c218`——紫罗兰产物本身可刷（vbmeta 取 v1 版弃 v2）。**双工具（我方 resign_229.py vs 紫罗兰）独立产出等价签名=交叉验证成立**。若用我方产物：Phase6 清单不变；若用紫罗兰产物：vbmeta 用 `VioletToolAVB_20261101_133704\VioletAVB_vbmeta.img`。

## >>> Phase 3 审计结果（.229 stock，实测）<<<

**签名公钥 `8fcb864f11f53ed11284615fb67685522085d3a2`（全链统一）= 非 AOSP testkey_rsa2048(`cdbb7717`)/rsa4096(`2597c218`) → 实锤为 Lenovo 自有钥（.183 换 CA 那次）→ 旧 abl 换法为必选项，方案成立。**

| 镜像 | index 值 | footer内 Location | 父 vbmeta chain loc | 结构 |
|---|---|---|---|---|
| vbmeta_a(顶) | 0 | 0 | — | chain×3 + hash×3(dtbo/init_boot/vendor_boot) + hashtree×4(odm/system_dlkm/vendor/vendor_dlkm) + Prop 全套 |
| vbmeta_system_a | **1772668800**(=patch 2026-03-05) | 0 | **2** | hash pvmfw + hashtree×3(product/system/system_ext) + Prop |
| boot_a | **1738713600**(=patch 2025-02-05) | 0 | **3** | 自hash + 3Prop(os_version/fingerprint/security_patch) |
| recovery_a | **1** | 0 | **1** | 自hash + 1Prop(fingerprint) |
| init_boot/vendor_boot/dtbo | 无独立签名（顶 vbmeta hash 罩着） | — | — | footer 自带 hash，重签=顶 vbmeta 描述符重算即可 |

**Phase 5 重签参数 = 上表逐个照抄**（index 值 + 描述符结构 + Prop 原样 + chain loc 1/2/3 + footer loc 全 0）。

**`_b` 槽重大发现**：boot/vbmeta/vbsys/init_boot/vendor_boot/dtbo/recovery/`abl_b` **全部全零**——出厂只装 `_a` 槽。Phase 6 只需写 `_a` 系 + `abl_b` 顺手补旧 abl 保险（空件写什么都无害）。

## >>> stock index / floor / GPT手术 三项确认（11/01）<<<

**① stock index 已抄齐（重签值）**：顶vbmeta=0、vbsys=`1772668800`@chain-loc2、boot=`1738713600`@chain-loc3、recovery=`1`@chain-loc1、各镜像 footer 自带 loc 全 0。**设备 floor ≤ 各 stock 值恒成立**（.229 在跑=已验签通过）→ 签名照抄=既不拒启也不提交，天然安全。设备 floor 精确值读法：日后进 fastboot `getvar`（非必须）。

**② GPT 手术可行性实锤（edl dump 真值）**：
- LUN0 userdata `0x5b21a8..0xed4f7fa`=926.5GiB，直接顶到 LastUsableLBA——**缩尾方案成立**：如割 128GiB → userdata 新尾 `0xcd4f7fa`，新分区 `0xcd4f7fb..0xed4f7fa`
- LUN0 表项 16/128，空 112 槽；表项 128B/条，空间管够
- LUN4 尾空闲 623335 扇区=2.38GiB（装不下 iPadOS 根，仅备选小件仓）
- 手术方式定调：**机上 TWRP sgdisk**（Phase8+，不急）；现条目逐字节保留、GUID 随机、4K 对齐、主备 GPT+CRC 同步；Android 容忍度=未知数#6（备份在手可逆）

## >>> 钢丝路线：三段论 <<<

```
PBL(固化) → XBL(验 abl,Lenovo真钥) → ABL(=fastboot,验AVB/vbmeta) → boot/recovery/…
                                        │
   testkey 信任长在 abl.elf 里：≤1.5.10.138 的 abl 认 AOSP testkey
   .183 起联想换 Lenovo CA，新 abl 把 testkey 拔了 → .229 原厂 abl 不认 testkey

所以整套操作 = 换掉验签官 + 换掉所有印章：
   ① 旧版 abl（≤.138 时代，联想正版签名，XBL 照收）
   ② 全部分区用 testkey 重签（内容字节不动，只换签名外壳）
   ③ rollback index 照抄 stock 原值
→ 开机仍跑 .229 系统，但整条链回到"testkey 时代"，我们的魔改件从此能签
```

- **"不降级"含义**：.229 系统内容 100% 保留，唯一"旧件"是几 MB 的 abl——它是门卫不是系统（1.1.11.076 的 Android15 时代 abl 实测能引导 Android16 的 .183/.259）。
- **先验 abl 再验签**：只刷旧 abl 不重签 = 拒启；只重签不换 abl = 拒验。**abl 和重签链必须同一 9008 会话一起落地**。

## >>> 明日执行清单（严格按序，前序不过不往下走）<<<

### Phase 0 — 设备盘点（不进 9008，无风险）
- **工具路径（硬编码）**：`D:\Desktop\Git\SchoolBox\Tools\platform-tools_ADB`（adb/fastboot 都用这里的，别用系统 PATH 里别家的）
- [ ] `adb shell getprop ro.product.device` / `ro.build.display.id` / `ro.build.version.incremental`（确认 .229）
- [ ] `adb shell getprop ro.serialno`（序列号，存档）
- [ ] `adb shell getprop ro.boot.bootload_sn`（64位SN，存档）
- [ ] `adb shell getprop ro.boot.slot_suffix`（活动槽，预期 `_a`）
- [ ] `adb shell ls -l /dev/block/by-name`（分区名清单，预演 GPT）
- [ ] 开发者选项开 OEM解锁+USB调试；**adb USB模式=仅充电**否则 PC 认不到
- [ ] `adb reboot bootloader` → `fastboot getvar all`（找 anti/rollback/slot 字段，存底）
- [ ] **关掉系统更新/自动 OTA**（之后禁 OTA 是常态，OTA 会塞回新 abl+CA签名 → 旧abl拒验变砖状）

### Phase 1 — 进 9008 + 全量备份（只读，理论零风险）
- [ ] 进入 9008：**关机 → 按住音量上 → 插长边 USB-C 口**（短边口不行）；备用 `adb reboot edl`
- [ ] 设备管理器确认 `Qualcomm HS-USB QDLoader 9008` 出现
- [ ] 用 `xbl_s_devprg_ns.melf` 当 loader（作者云盘件 或 从 QFIL 包抽取）
- [ ] qdl-rs / LTBox / bkerler-edl 任选：**先 dump GPT（全部 LUN0-5）**
- [ ] **从 GPT 实锤分区表**：`abl_a`/`abl_b` 在不在、各分区 LUN 归属、userdata 末尾布局（GPT 手术要用）
- [ ] 全分区 read 备份（userdata 是加密字节照样备份镜像）

### Phase 2 — 备份验证（不做验证等于没备份）
- [ ] 每个文件大小 vs GPT 记录比对
- [ ] 抽查 2-3 个分区**回读 + sha256** 对比
- [ ] 冷备份存两份（本地+网盘/U盘）；备份=设备指纹（含SN），**不外传不刷别机**

### Phase 3 — vbmeta 审计（5 分钟定生死）
- [ ] `avbtool info_image vbmeta.img` 记录：**签名公钥指纹**（确认是不是 Lenovo CA / 若还是 testkey 则 abl 都省）、**Rollback Index 原值**、descriptor/Prop/链式结构
- [ ] `vbmeta_system.img`、`boot`、`init_boot`、`recovery`、`dtbo`、`vendor_boot` 同查
- [ ] **recovery 单独记**：`info_image recovery_a.img` 拿 `Rollback Index` + `Rollback Index Location` 两字段——签名时照抄的是**镜像自己的值**（floor ≤ stock index 恒成立，抄它=必过验+必不提交）；同时确认 recovery 是自带 footer 还是仅被 vbmeta hash 描述符覆盖（决定它 index 记在哪个槽位）
- [ ] **rollback index 原值抄下来 = 全方案护身符**

### Phase 4 — 备料
- [ ] 旧 abl：作者云盘 `abl.img` vs 官方老包（1.1.11.076/1.5.10.117）抽出的 `abl.elf` **对 sha256**（正版货才用；推荐 .076 版，附带"最后可解锁版"彩蛋）
- [ ] testkey 签名工具：紫罗兰"联想AVB签名(新版本AOSP模式)" 或 `showdo/AOSP-Testkey-BootSigner`（开源可控）或裸 avbtool
- [ ] 签名四+件套工作副本：**vbmeta、vbmeta_system、boot、recovery、init_boot**（dtbo/vendor_boot 看 vbmeta descriptor 覆盖范围再定）

### Phase 5 — 重签 + 输出审计
- [ ] testkey 重签四件套：**rollback index 用 Phase3 抄的原值**（不得更大！更大=提交新 floor=唯一不可逆位）
- [ ] **紫罗兰输出必须过 `avbtool info_image` diff 门**——逐字段跟 stock 对比；有出入→弃用改手搓
- [ ] Prop 描述符（fingerprint/os_version/security_patch）原样保留

### Phase 6 — 一把刷（唯一写操作）
- [ ] 9008 同一会话写入：`abl_a`(+`abl_b` 若存在) + 重签 vbmeta 家族（活动槽 _a；_b 槽按需）
- [ ] 分区→LUN 对照（**VBmeta_system 在 LUN0**，其余在 LUN4，见下表），qdlrs 逐条 `--phys-part-idx`

### Phase 7 — 开机验证
- [ ] 正常进 .229 系统、无黄字警告（锁BL+验签过=green态）
- [ ] 若卡 logo/回 fastboot/无限重启 → 9008 刷回原版（Phase1 备份）回原点
- [ ] 成功后：KSU patch init_boot 重签刷入 → Android 有 root（推 payload 用）

### Phase 8+ — 混合 recovery + GPT 手术（第二阶段，不急）
- [ ] UniXNU loader 包成 recovery 镜像格式 → testkey 签 → 写 recovery_a/b → `adb reboot recovery` 验证 hello
- [ ] TWRP 进机上 `sgdisk`：userdata 尾缩 → **新建两个分区**（见"GPT 双系统"）：
      `unixnu`(FAT32 ~8G, loader读) + `ipados`(裸APFS ~128G, XNU读)；4K对齐/随机GUID/主备GPT+CRC
- [ ] 迭代循环：`adb push payload → mount /dev/block/.../unixnu → 换文件 → adb reboot recovery → UniXNU→XNU→iPadOS`
- [ ] rootfs 更新 = `dd` 整镜像覆盖 ipados 区（低频操作）；kernel/dtb/kext 更新 = FAT32 换文件（高频操作）
- [ ] fork `github.com/jerry-2009/UNIXNU_elden` 续推

---

## UniXNU 格式2 铁律（开发纪律，fork 工作必须遵守）

> 出处：`unixnu.com/zh/porting/device-repository` + `.../migration`。Jerry 的 `docs/FORMAT2-MIGRATION.md` 记录了他 2026-10-25 的迁移实况。**不遵守格式2 = 上游不收、设备目录页（unixnu.com/zh/devices）不会收录我们**。

**仓库布局（模板一件不能少）**：
```
UniXNU-elden/  =  AGENTS.md README.md .gitignore board.toml porting.toml
  feeds.toml unixnu.lock local.toml.example proprietary-files.txt
  configs/<device>_defconfig  dts/<device>.dts  patches/xnu/series
  package/  scripts/package.sh
  .github/workflows/porting-record.yml + package.yml
  (local.toml = 本机覆盖路径, gitignore, 永不提交)
```

**board.toml 关键约束**：
- `schema_version = 2`；`[board] name/soc/soc_source/os_profile/model_id/kit/stage`
- `[components] include` 用**规范组件 ID**（NativeUfs→`ShengUfs`、NativeAdreno→`Adreno740`、NativeMobileDisplay→`GopFramebuffer`、NativeHidInput→`ShengHidInput`、NativeNovatekTouch→`ShengNovatekTouch`、NativeGeniSpi→`QcomGeniSpi`、NativeAES→`SoftwareAES`——新旧名对照表见迁移文档 §3）
- `[kernel]`：`defconfig` 指向 `configs/` 实文件；`config_fragments`/`patch_series` **有序**，前缀 `arch:`/`soc:`/`os:`/`device:`/`component:<ID>`；series 文件每行一补丁按行序应用，`#` 注释
- `[device_tree]`、`[ipsw]`（product/version/build/device_class/chip_id + `[ipsw.sha256]` 成员哈希）、`[userdata]`（first/last_lba + lba_bytes=4096）、`[firmware]`、`[payload]`

**源码固定**：`feeds.toml [[source]]`（name/kind/git/**40位commit**）→ `unixnu fetch` 写 `unixnu.lock` → lock 必须提交。开发本地 SoC 改动用 `--local-module soc:sm8750=<path>` 覆盖并在记录注明。

**验证命令**（在 UniXNU 主仓执行）：
```
./unixnu defconfig elden_defconfig -D <device_dir>
./unixnu fetch -D <device_dir>   → ./unixnu status --json -D <device_dir>
./unixnu tree -D <device_dir>    → python3 scripts/porting-record.py check --device <device_dir>
# 产物路径: out/<device>/<os_profile>/<config>/  kit 在 tree/kits/<board.kit>/
```

**发布链**：推到自己 GitHub → `gh repo edit --add-topic unixnu` → Porting record CI 过 → board.toml+porting.toml 发布 → 每日两次目录工作流生成设备页。

**Jerry 现况 & 我们的补位点**：
- ✅ 已格式2：board.toml/四层 profile/soc/sm8750 过渡 profile/porting.toml 13区全过/`dts/elden.dts` dtc 验证
- ⚠️ 发布前必须：`soc/sm8750` 迁到共享仓 `UniXNU-sm8750-common` 并 pin 审核 commit（`feeds.toml` 现在标 local）；补 kernelcache/ABI 输入+unique seed；UFS/DPU/touch 硬件描述；payload 尺寸+boot 格式
- **我们的活**：在他 fork 上补这些缺口时，新文件一律进格式2位置（驱动→`drivers/`或组件包、补丁→`patches/xnu/series`、常量→`dts/`+`soc/sm8750/`、证据→`docs/`+`porting.toml` 区域），**本机路径永远进 local.toml 不进 git**

## 红线（违反任何一条 = 可能不可逆）

1. **永不 `fastboot oem unlock` / `fastboot flashing lock`**——relock 有变砖实锤，解锁=单程票；且新固件解锁通道已封（最后可解版 1.1.11.076）。我们根本不需要解锁。
2. **永不 Erase All / 全格式化 / 配置UFS(provision)**——UFS 几何配置不在字节备份里，动了备份救不回。
3. **永不写 `filename=""` 的身份分区**：proinfo、lenovolock、persist、modemst1/2、fsg、fsc、ssd、keystore、frp、devinfo、uefivarstore、secdata、spunvm、dpm、qmcs——只读不写。
4. **rollback index 永不超 stock 原值**——等于 floor 不提交；大于 = 提交新 floor（唯一可能的不可逆位，存安全存储刷不回来）；小于 = 拒启（无害）。
   **⚠️⚠️ 自制镜像签名时 index 必须硬编码=stock 原值（用户硬性要求 2026-11-01）⚠️⚠️**
   以后编译 XNU/UniXNU loader 打包成 recovery/boot 镜像、或任何重签动作，
   `--rollback_index` **唯一合法值 = 下表 stock 原值，一个都不能动**：
   | 镜像 | index 必须填 | chain loc |
   |---|---|---|
   | 顶 vbmeta | `0` | 0 |
   | vbmeta_system | `1772668800` | 2 |
   | boot | `1738713600` | 3 |
   | recovery（含 UniXNU loader 伪装的 recovery） | `1` | 1 |
   | init_boot/dtbo/vendor_boot | 无自带签名，跟随顶 vbmeta=0 | — |
   填大=提交新 floor（RPMB 存储，9008 刷不回去=唯一不可逆位）；
   填小=旧 abl 拒启。**floor 已实机提交到 stock 值**（green 开机那次已落定），
   所以任何 index 偏离 stock 都会出事——**照抄原值是唯一安全选择**。
5. **刷完禁 OTA**——OTA 会把新 abl + Lenovo CA 签名刷回来，旧 abl 拒验 → 砖状（9008 能救但烦）。
6. **拔线禁忌**：9008 刷写中不拔线不休眠。
7. **xbl 别碰**——bootloader 冗余副本在 LUN1+2（multi-LUN），我们要动的只有 LUN4 的 abl/vbmeta 家族和 LUN0 的 vbmeta_system。

## >>> 已验证情报库（全部有出处，不是道听途说）<<<

### testkey/AVB 机制
- **CVE-2026-92777 / JVN#33436631**：Lenovo 多平板 AVB 用公开 AOSP testkey，CVSS7.0，官方背书存在
- **学术文**《AVBTestKeyInTheWild》（SPICES'25）同漏洞类别
- **时间线**：≤1.5.10.138 abl 认 testkey → **.183 换 Lenovo CA**（4PDA原文："в обновлении 183 поменяли ключи...на собственные от Lenovo CA"）→ 最新 .294
- **abl 换法实锤**（三重）：
  1. LTBox 作者 miner7222 **亲自在 .183 锁BL root 成功**（换旧 abl）
  2. 4PDA 成品包"Resigned 1.5.10.183"（abl←1.1.11.076 + 全链 testkey 重签）
  3. **酷安教程在 .259 上走通**（技术小白白11，feed/74466264）——比你 .229 还新，覆盖成立
- **紫罗兰"新版本AOSP签名"** = 新固件结构的签名**模板**，不是新私钥——签名私钥永远是 AOSP testkey（Lenovo CA 私钥谁也拿不到）。教程第六步自带证据：**照样要刷旧 abl**
- 教程步骤（.259 实测版）：包内抽 vbmeta/boot/recovery/vbmeta_system/init_boot → 工具重签四件 → 非链式模式签补丁 init_boot → **9008 刷 重签四件+旧abl** → 开机 → 再刷签名 init_boot+二次vbmeta
- **boot footer 需 3 个 Prop 描述符**（ll1zt 的 AOSP-Testkey-BootSigner 脚本有现成处理）

### 分区/LUN 实锤（LTBox 源码 partition_lun.rs，解密六机型 rawprogram 对比出品）
- `abl_a` **存在**（`flash_partition("abl_a")`、`dump_row("abl_a")`、`format!("abl{slot}")` 多处代码实锤）
- `abl_b` **大概率存在**（rawprogram 有 _b 条目；Gen2/3 GPT 有 abl_a；Gen2 abl_flash 包写双槽）——**GPT dump 时自己实锤，别猜**
- LTBox 只刷**活动槽** abl；建议我们双槽都写（防 b 槽回退切到新 abl 拒验）
- **LUN 映射（TB322FC）**：
  - LUN0：userdata、super、vbmeta_system、persist、metadata、misc、frp、keystore、proinfo、ssd、lenovocust、lenovolock、lenovoraw、oemowninfo、pstoredump、rawdump、dataext
  - LUN1：apdp　LUN2：apdpb　LUN3：cdt、ddr、align_to_128k_1
  - **LUN4**：**abl、boot、init_boot、recovery、vbmeta、vendor_boot、dtbo**、devinfo、modem、tz、hyp、uefi、uefisecapp、uefivarstore、devcfg、dsp、bluetooth、aop、qupfw、qmcs、secdata、spunvm、splash、xbl_ramdump 等
  - LUN5：fsg、fsc、modemst1/2、fs_bkup、align_to_128k_2
  - 多 LUN（不能静态映射）：primarygpt、backupgpt、last_parti、**xbl、xbl_config、multiimgqti、multiimgoem**（bootloader 冗余副本）
- **⚠️ vbmeta_system 在 LUN0**，其余签名链在 LUN4——刷写时 `--phys-part-idx` 别搞错
- UFS 共 6 LUN（rawprogram0~5.xml）
- **AP/FP 术语**（紫罗兰/社区固件包分层）：AP=Android 层（boot/init_boot/vendor_boot/recovery/dtbo/vbmeta/super/userdata）；FP=底层固件层（xbl/abl/tz/hyp/aop/uefi/modem/devcfg/dsp/cmnlib/keymaster…硬砖区）。按角色不按 LUN：abl 与 boot 同在 LUN4 但分属 FP/AP。**找旧 abl 去 FP 半包；重签模板在 AP 半包**。备份不挑半包=全 LUN 全分区照做。

### 9008/EDL
- 进法：关机音量上+长边口（ROM乐园/4PDA/limzei89 一致）；`adb reboot edl` 备用
- **端口未加密**（ROM乐园实测全系列），`xbl_s_devprg_ns.melf`（non-secure 版）即插即用
- qdl-rs 实例（polygraphene 文档）：
  `qdl-rs-windows-x64.exe --loader-path xbl_s_devprg_ns.melf --storage-type ufs --backend serial --dev-path COM<n> --phys-part-idx 4 write recovery_a recovery.img`
- 社区刷机包惯例：**只写 _a 槽**（_b 条目全空 filename）——设备钉在活动槽 a

### rollback / ARB
- **是软 AVB index 不是 e-fuse**：LTBox"读设备 floor(fastboot)→按匹配 index 重签"；降级包刷成功史（.120→.073）；换 abl 成功史——都没熔断
- **.259 成品包实测（自签包逆向，全方案黄金样板）**：
  - top vbmeta：testkey 签（pubkey sha1=`2597c218aae470a130f61162feaae70afd97f011`=AOSP 标准 testkey）、index=0/loc0、avbtool 1.3.0 生成
  - chain 描述符：boot→loc3、recovery→loc1、vbmeta_system→loc2；hash 描述符：dtbo/init_boot/vendor_boot；Prop 全套 fingerprint/os_version/security_patch
  - **index 真值（非零！）**：boot=`1738713600`(≈patch日2025-02-05)、vbmeta_system=`1777939200`(≈构建日)、recovery=`1`、vbmeta=`0`——Lenovo 用时间戳当 index，**分区各不同**
  - **Phase3 铁律确认：逐镜像抄真值，绝不填 0**；footer 里 `Location:0` 字段被 chain 描述符的槽位覆盖，真正记账用 loc1/2/3
- index 按分区记账（boot + vbmeta_system 两条 floor），且各有独立 `rollback_index_location` 槽位——签时**值和槽位都要照抄 stock**
- 提交规则（官方 README 868-934 实锤）：**A/B 设备仅当槽位被标 SUCCESSFUL 后、下次进 bootloader 才写新 floor**——失败镜像（卡logo/回fastboot）不记账，天然安全网；非A/B 才是验签即提交。厂商实现可能有差异，保守规则不变
- floor 抬过原值后连 stock 备份都成"降级"→ 拒启，只能等官方更高 index 包
- **第三方移植包铁律**：刷前必 `avbtool info_image` 审计 index；index>floor 的包 = 开机一次即永久抬地板。要么信它 index，要么 erase_footer 后按 stock 原值自签
- floor 打包方法：footer 分区 `erase_footer` → `add_hash_footer --rollback_index <原值> --rollback_index_location <原loc>`；vbmeta `make_vbmeta_image --rollback_index <原值> --rollback_index_location <loc> --chain_partition 名:loc:公钥`；testkey=AOSP `test/data/testkey_rsa4096.pem`（公私钥皆公开）
- **avbctl 没有 get-rollback**（源码实测只有 verity/verification 开关）——设备 floor 读法：fastboot getvar / LTBox ARB / 以 stock 镜像 index 为代理（.229 已开机=floor 即该值）；开机后 `getprop ro.boot.verifiedbootstate` 应得 `green`
- 9008 备份救不了的只有：e-fuse（本机证据不支持存在）、UFS provision（红线不碰）、RPMB 计数器（我们不写）、坏备份（Phase2 验证防）

### 解锁/保修
- 官方解锁：zui.com/iunlock 申请 sn.img（联想留记录）→ `fastboot flash unlock sn.img` → `fastboot oem unlock`（清数据）；官方 KB 原文"BL解锁后会影响您机器质保"
- 本地 sn.img 生成器 lenovobl.neko.ink（MlgmXyysd/lenovoubl，纯前端开源）——**本方案不需要，永不解锁**
- **新固件解锁已封**：最后可解锁版 = 1.1.11.076（4PDA）；relock 变砖实锤（ll1zt 警告+XDA先例）→ 解锁=单程票，路线里不存在
- 免解 root 的加分项：锁BL过验签=green态，**开机无黄字警告**（ROM乐园原文确认）
- 保修还原：9008 全量回写=字节级出厂；rollback floor 用原值=没提交过；无解锁记录——**售后无可检测面**

### GPT 双系统（第二阶段）——双分区定稿设计
- **核心原则：谁读谁决定文件系统**
  - `unixnu` 分区 = **FAT32 ~8G**：UEFI 规范只保证 FAT32 原生可读（ESP 同款），loader 免费读；放 xnu/adt/kext/menu/TWRP.img（全部 <4G）。APFS/HFS+ 在 UEFI 侧无现成驱动，别妄想
  - `ipados` 分区 = **裸 APFS ~128G**：apfs.kext 是 iPadOS 内建驱动，XNU 原生 mount；**loader 不读它**，只在 ADT/启动参数里指个路
  - **为什么不单分区**：FAT32 单文件上限 4G，17G rootfs 镜像放不进去；exFAT/ext4 在 UEFI 侧非标配。两个消费者各配各的原生 fs = 零自研文件系统代码
- 写入方式：unixnu=Android root 下 `mount -t vfat` 换文件（高频）；ipados=`dd` Mac 构建的 rootfs 整镜像（低频）
- pmOS 通用套路：TWRP 内 `sgdisk` 机上手术，userdata 尾部缩+追加新分区——**设备上做，不用离线 hex**
- 规则：现有条目逐字节留（unique GUID/name/起始）；只改 userdata size+追加两条目；4K 对齐；主备 GPT+CRC；新 name Android 无视；FBE 只管 userdata（我们的区不加密，loader 才读得到）
- 机器全新无数据，正是动刀黄金期；**先备份再做，GPT 手术是全流程第二大风险点**
- 混合 recovery 设计：单镜像菜单 shim（kShimC/armadaos-freedom 先例）→ [UniXNU]/[chainload TWRP.img(FAT32上的文件)]/[回 Android]；recovery 分区 ~100M（TWRP刷写日志实锤），薄存根 ~15M 管够

## >>> 工具/资产清单 <<<

| 资产 | 来源 | 用途 |
|---|---|---|
| `xbl_s_devprg_ns.melf` | 作者云盘 / QFIL 包 image/ | Firehose programmer，9008 入场券 |
| `abl.img`（旧版） | 作者云盘 / 1.1.11.076 包抽 abl.elf | testkey 信任验签官；**用前跟官方包对 sha256** |
| qdl-rs | github.com/qualcomm/qdlrs + polygraphene build | 命令行 EDL 读写（主用） |
| LTBox | github.com/miner7222/LTBox（GPLv3 Rust） | GUI 全流程：EDL读写/root/换区/ARB绕过；源码是最好的分区资料 |
| bkerler/edl | github.com/bkerler/edl | Python EDL 瑞士军刀，备份主力候选 |
| 紫罗兰工具箱 | violettool.top | 闭源 GUI；联想AVB签名(新版AOSP模式)；输出必须过 avbtool 审计 |
| AOSP-Testkey-BootSigner | github.com/showdo/AOSP-Testkey-BootSigner | Y700 专用开源重签（release 名 TB322FC_1.5.10.096） |
| avbtool | AOSP external/avb | info_image 审计 + 手搓签名（rollback_index 显式参数） |
| 固件包 | lolinet/firmwarefile/4PDA/HalabTech | TB322FC_S200001、ZUXOS_1.1.11.263、**ZUXOS_1.5.10.117**（≤138天然testkey签名）有完整 QFIL 包 |
| 旧 abl 首选 | **1.1.11.076 包** | testkey信任 + 最后可解锁版（彩蛋） |
| TWRP | github.com/polygraphene/android_device_lenovo_TB322FC | 锁BL EDL 刷 recovery_a/b 的活先例；机上 sgdisk 载体 |
| 高通工具箱.exe | 酷安@某贼 BFF 框架（HyperOS 包内自带） | 「发送引导/回读全分区/xml批量刷入/刷入单个分区」；imaegoo 教程实机验证；备份出 `images\`+`for_ROM_maker\`(GPT/XML 恢复套装)。**禁用其「配置UFS/擦除分区」功能** |
| imaegoo 教程 | imaegoo.com/2026/y700-tb322fc-flash-hyper | TB322FC 9008 备份/刷入实机流程文档（HyperOS 移植包向，备份套路通用）；实操贴士：路径无中文、关杀毒、电量≥50%、"forgot to send" 报错重发引导即可 |
| ll1zt kernel | github.com/ll1zt/tb322fc-droidspaces-kernel | testkey签名+KSU+Turnip 锁BL实跑；KMI/clang r510928/KABI 细节 |
| UniXNU | github.com/jerry-2009/UNIXNU_elden | fork 续推；GPU 走 Turnip+metal2vulkan+NativeMetal（data-a-live SM8850 ~110fps 先例） |

## >>> 常见故障 → 对策 <<<

| 症状 | 原因 | 对策 |
|---|---|---|
| 进不了 9008 | 插错短边口/时机错 | 关机按住音量上再插长边口；或 adb reboot edl |
| 刷完卡 logo/无限重启 | abl 与签名链没配平（只换其一） | 9008 刷回原版；确认 abl+重签链同批写 |
| 刷完掉 fastboot | rollback index 低于 floor | 检查签名 index=stock 原值 |
| Android 提示黄色警告 | 不可能——锁BL+验签过=green | 若出现说明流程错了，回滚 |
| OTA 后变砖 | 新 abl+CA 签名回灌 | 事前禁 OTA；救：9008 重走 Phase6 |
| 切到 b 槽起不来 | abl_b 留新版 | 双槽都刷旧 abl（Phase6 默认动作） |

## >>> 未知数清单（自信度分级，未验不当事实）<<<

> ⚠️ 本表是全案的**真正风险地图**。社区证据=别台机器/别版固件的事；
> 落到我们这台 .229 上，每一项都要按"验证手段"拿到自己的实锤才翻绿。

| # | 未知数 | 自信度 | 怎么验 | 错了怎么办 |
|---|---|---|---|---|
| 1 | .229 的 ABL 到底信谁（avbtool 看 vbmeta 签名钥） | 中（旁证=Lenovo CA） | Phase3 `info_image` | 万一是 testkey → 连 abl 都省 |
| 2 | abl_b 是否存在 | 高 | Phase1 GPT dump | 不存在就只写 abl_a |
| 3 | XBL 是否拒旧版 abl（abl 自身 rollback） | 中高（社区成功史） | Phase6 刷完开机 | 拒了 → 刷回原 abl，方案重议 |
| 4 | vbmeta 覆盖的分区全集（dtbo/vendor_boot/splash/logo 漏签一个=拒验） | 中 | Phase3 descriptor 全清单 | 漏哪个补签哪个再刷 |
| 5 | 签名工具输出 byte 正确性 | 中 | avbtool diff 门 | 不过门→手搓 |
| 6 | **Android 对 GPT 新条目的容忍**（XBL/ABL 是否校验 GPT 完整性、sector 数变化） | 中 | GPT 手术后首启 | 不启→9008 还原 GPT |
| 7 | userdata 缩小后 FBE/metadata 重建 | 中高（标准 Android 行为） | 手术后首启 | 失败→还原+格式化重来 |
| 8 | **UFS4.0 存储驱动在 SM8750 可行性**（UniXNU 侧，没它 XNU 连盘都看不见） | **低-中，已探明**：UEFI 厂商 UFSDxe 实机崩（含补丁版）；XNU `NativeUfs` 仅支持 SM8550/SM7325 需新移植；Linux mainline 已通可对照 | Phase3 硬战；早期 RAM payload 不需要 | 工程硬仗非配置问题，见"深夜研究"节 |
| 9 | XNU 扫描 GPT 找 root 分区（rootdev/ADT 匹配机制） | 中高（XNU 标准行为） | 依赖 #8 通了才有意义 | 调 ADT/boot-args |
| 10 | iPadOS sealed-snapshot 卷构建正确性（iOS15+签名校验） | 中（lilac 有 mk 工作流可搬） | 首次挂载实测 | 回 lilac 流程修 |
| 11 | chainload TWRP.img(FAT32) 菜单实现 | 中高（kShimC 先例） | 混合 recovery 首测 | 菜单退化为只留 UniXNU |
| 12 | recovery 镜像格式版本（boot v4/v5、dtb 槽位、pagesize） | **高**：elden 产物已是 **Android v3**（BootShim 112B+4M FD），phase1=2.6M/phase2=61M 都装得下 100M recovery | Phase3 拆 stock recovery.img 对齐 header 字段 | 按 stock 字段仿造 |
| 13 | 锁BL下 `adb reboot recovery` 后 ABL 是否走 vbmeta→recovery 同链验签 | 高（AVB 规范如此） | Phase8 首测 | 行为不同再调 |

**心智模型**：Phase0-7 里的未知数全是"拒验即拒启、9008 能还原"的可逆实验；
#6/#7 在 Phase8+ 同样可逆（备份在手）；**真正可能卡项目的是 #8 UFS 驱动**——
那不是钢丝问题是工程问题，先查 elden fork 的存储栈现状再排期。

## >>> 深夜研究成果（2026-11-01 凌晨，elden 仓库体检）<<<

### elden 项目现状（research/UNIXNU_elden = jerry-2009/UNIXNU_elden 克隆）
- **进度：Phase 2.3 已实机验证**（文档更新于 2026-11-01）——56MiB FAT16 payload
  卷(ELDENRAM)→BlockIo→Partition→FAT→`unixnu.toml`配置发现全链通，
  UniXNU 菜单显示；`kernel.status="phase-2-pending"`，下一步 2.4 loader→2.5 XNU 入口
- **目标系统**：iPad7,1 / **iPadOS 17.7.11 / 21H461**；ADT 现在是占位符
  （unique-chip-id=1+随机seed，真 ADT 要设备所有者供 chip ID 重生成）
- **他们设备已解锁**（交付用 `fastboot boot`）；我们的锁BL等价路径 =
  recovery 分区 + testkey 签名
- **镜像格式实锤**：Pakala `PostBuild.makeAndroidImage` 产 **Android v3** 启动镜像
  = BootShim(112B, FD基址0xFF300000) + 4MiB `SILICIUM_UEFI.fd`；
  phase1.img 仅 **2.6MB**，phase2 boot.img **61MB**（内嵌56M payload）
  → recovery 分区 ~100MB 完全装得下；v3 容器可直接当 recovery.img 刷
- **他们的纪律**：阶段0已完成（9008路径+恢复包+全量备份），测试只走 RAM boot，
  禁 flash/GPT——因为解锁机有 fastboot boot；我们的等价物 =
  recovery 刷一次 + payload 全程换文件

### 未知数#8 UFS——底牌彻底翻清
- **UEFI 侧**：厂商 `UFSDxe`（含 mu_wide_platforms 的 PatchedBinaries 补丁版）
  **实机崩溃**——`Data abort: Translation fault second level`，调用栈在
  `UFSDxe.efi` 内，死在 UniXNU 菜单之前。elden 已刻意摘除
  （`EldenRamDiskDxe` 发布 FD 内嵌 FAT payload，绕开 UFS）
  - 根因方向：vendor UFSDxe 期望 XBL 的 SMMU/stream 配置，Mu UEFI 环境没复现
  - 同 SoC `piano`（小米平板8 Pro）同样内部存储未打通——**平台共性瓶颈**
  - 修法线索：Mu-Silicium 有 "SMMU Detach" 修复先例（v3.6 Palawan）；
    文档建议核对 MCQ vs legacy doorbell + APP SMMU UFS stream 配置
- **XNU 侧**：UniXNU 生态有 `NativeUfs` IOKit 驱动，但**仅支持 SM8550/SM7325**——
  SM8750 要新加：时钟、PHY(0x1d80000)、GDSC、regulator、SMMU stream、
  MCQ/legacy 判定、4KiB LBA（不能写死512）
- **好消息**：Linux mainline SM8750 UFS **已可用**（高通官方补丁，寄存器级文档全有：
  host ctrl `0x1d84000`）——硬件没敌意，是软件工程问题
- **定位**：阶段2不需要（RAM payload 管到 rootfs 之前）；是 Phase3 的硬门槛，
  不是开波第一道关

### 其他硬件情报（porting-analysis 摘要，写代码时要用）
- GICv3：distributor `0x16000000`，redistributor `0x16080000`；timebase 19.2MHz
- DRAM base `0x80000000`；1TB 版内存档位注意 12/16GiB
- 显示：SM8750 DPU `0xae00000`、双 bonded DSI+DSC、面板 1904×3040
  NT36536/CSOT；Linux 侧有冷启动竞态史——早期走 GOP presenter 路线
- 触摸：Novatek NVT SPI 接 `qupv3_se4`/SPI4，IRQ GPIO 162
- GPU：Adreno 830 / gen80000（本轮不做，Turnip+metal2vulkan 后备）

### 签名工具链实物审查（research/testkey-signer）
- `rebuild_avb.py`：**"照抄 stock 模板+testkey重签"流水线已写成代码**——
  解析 `info_image` 提取 rollback_index/prop描述符/链式分区/盐值，
  `erase_footer`→`add_hash_footer`/`make_vbmeta_image` 重签，保留原 metadata。
  我们的 Phase5 直接可用（开源，可控，rollback index 显式处理）
- LTBox `arb_overlay.rs`：旧 abl 换法的官方实现——`dump_verified_active_abl`
  + `format!("abl{active_slot}")` 只写活动槽 + EFISP 加载检测

### 关键修正：Phase8+ 的"GPT分区"不是唯一选项
- elden 官方 Phase3 约束**不改 GPT**：计划"只读专用介质发布 OS/SystemOS 窗口"
- 他们设备解锁（payload 走 fastboot boot RAM），我们锁BL走 recovery+文件——
  **GPT 手术对我们仍是最优**（载荷大、迭代频、要双系统菜单），但记录这条
  备选：若 Android 对 GPT 不容忍（未知数#6），退而求其次 = payload 塞 RAM/
  recovery 大 img 或 userdata 内偏移方案

### research/ 目录现状（全部克隆已归位）
`UNIXNU_elden` `ltbox` `twrp-device` `droidspaces-kernel` `testkey-signer`
`qdlrs` `mwp`(mu_wide_platforms,sparse=Device包) `armadaos-freedom`
`elden-linux`(tb322fc-linux-kernel,sparse=dts)

## >>> 手搓驱动物料地图（XNU 移植时去哪抄）<<<

| 子系统 | XNU 侧模板（抄骨架） | 寄存器/行为参考（抄血肉） | 备注 |
|---|---|---|---|
| **UFS 4.0** | UniXNU `NativeUfs`（SM8550/SM7325） | **armadaos-freedom `packages/kernel`（Linux 7.2.6+Freedom补丁，本机已实跑）**＋`h0cheung/tb322fc-linux-kernel`＋上游官方补丁 `[PATCH v2 0/6] Add UFS support for SM8750`（PHY 复用 `sm8650_ufsphy_g5_pcs`） | host `0x1d84000`/PHY `0x1d80000`/4KiB LBA/MCQ vs legacy 判定 |
| **SMMU/IOMMU** | sheng `NativeUfs` 的 SMMU 路由 | mwp `PatchedBinaries`（HALIOMMUDxe 等二进制可逆）＋Linux dts stream 分配 | UFSDxe 崩溃根因极可能在 stream 配置 |
| **显示 DPU/DSI** | sheng 显示驱动（SM8550 DPU）；早期=GOP | **armadaos-freedom**（Steam 模式=真 DPU 在用）＋ elden-linux（冷启动竞态缩小到 MDSS复位/DYN clk/DSI engine 顺序）＋ mwp DSDT/framebuffer | DPU `0xae00000`、双 bonded DSI+DSC、1904×3040 NT36536 |
| **触摸** | `NativeNovatekTouch`+`NativeGeniSpi` | **armadaos-freedom**（触摸已实机确认）＋elden-linux dts | NVT SPI 接 `qupv3_se4`/SPI4，IRQ GPIO 162 |
| **GPU A830** | data-a-live（SM8850 Turnip+NativeMetal+metal2vulkan，~110fps 先例） | `droidspaces-kernel`（ll1zt：TB322FC 上 Turnip 已验证，KMI=clang r510928） | 本轮不做，后备方向 |
| **时钟/PMIC/SCM** | lilac/sagit 的 QcomSCM/QcomOSM 血统 | **armadaos kernel**（运行中）＋mwp PatchedBinaries（ClockDxe/SPMIDxe/PmicDxeLa） | PM8550 系 PMIC；SCM 走 EL1→Gunyah→TZ |
| **启动/菜单** | **armadaos-freedom `boot/kshim-success-source`**（4MiB runtime，TB322FC 上中文菜单+按键已实机验证）＋`repack_boot_v4.py` | stock boot/recovery.img 拆解 | **stock boot 是 v4 格式**；elden 自产镜像是 v3（自构造） |
| **ADT** | `dts/elden.dts`（elden 仓）＋lilac `mkadt.py` 工作流 | 设备 dump 的原厂 DTB（boot/dtb 或固件分区） | 需机器唯一 chip ID 重生成 |
| **WiFi** | ios-flame `wland` userland 方案 | 9008 备份里的固件分区 | 不写内核驱动 |
| **GIC/CPU** | UniXNU `ArmCpu`/`ArmDTPlatform`（piano 同 SoC 实证） | dts/elden.dts | GICD `0x16000000`/GICR `0x16080000`/19.2MHz |

**运行模型**：kShimC/UniXNU/XNU 全在 **EL1**；**EL2=Gunyah 常驻**（高通新 hypervisor，不能动——
SCM/PAS/时钟全靠它）。与 lilac/sagit 同款 EL1 模型，SCM 调用经验直接平移。

## >>> 记录原则 <<<

- 每完成 Phase 更新 `## 当前状态` + 追加 `## 变更日志`
- 所有分区操作记录：分区名/LUN/文件/sha256/时间
- 备份文件命名 `YYYYMMDD_TB322FC_<分区>.img`，随附 GPT dump + avbtool 输出
- **未验证的社区说法一律标注"待实锤"**，不当时髦真理写进决策链

## 变更日志

- 2026-11-02 深夜 **师弟：菜单失踪案主根因实锤 + toml 修复件**（`research/UNIXNU-MENU-DIAG.md`）——拉起链源码级钉死：`UniXNUDxe` 注册 `Boot####`→BDS 拉起 app→`UniXNURun`。**根因**：`unixnu.toml` `[boot] timeout=-1` 只在**有输入**时无限等；FreeExec 链下按键驱动未起（`CountInputDevices()=0`）→ `-1` 被 `fallback_timeout`(默认10s) 顶替 → 静默倒计时 → `default="reset"` → **整机重启回 kShimC**——"菜单不出现"=headless 不画屏或文本菜单 10s 闪现被 DXE 日志淹没。修复件 `edl_work/unixnu_menu.bin`（sha `9503f857`，同 advlog 固件+重打 toml：`timeout=600`/`fallback=600`/`default="tools"`/`[ui] console="text"`）——无输入等10分钟、到点进 Tools（顺带 QR）、文本菜单绕 GOP。刷写链归师兄（manifest repack→sign→adb_flash）。备选案仍列（DXE崩/ConnectAll脏硬件崩/变量写失败），判据行在文档 §2；代码 patch 候选：`Main.c` ConnectAll 看 `Config->ConnectAll`（现为 firmware host 无条件跑，可回哺）。任务B 加强：`PcdAdvancedLoggerFixedInRAM+Base` 钉址=重启 `dd /dev/mem` 拿全量日志的硬兜底（备选，等菜单案验证）。
- 2026-10-30 建档。情报冲浪完成：testkey窗口(≤.138)、abl换法（.259教程+4PDA+LTBox作者三重实锤）、LUN映射（LTBox源码）、rollback软机制、relock变砖、保修模型定稿。明日 Phase0-7。深夜追加：GPT 双分区设计定稿（unixnu=FAT32 / ipados=裸APFS）；新增"未知数清单"13 条分级。
- 2026-11-01 凌晨 research 收网：克隆 UNIXNU_elden 全体检——**Phase2.3 已实机验证**（菜单+FAT16 payload 链通）、目标 iPadOS 17.7.11/iPad7,1、镜像为 Android **v3**（2.6M/61M 适配 100M recovery）；**#8 UFS 底牌翻清**（UEFI 厂商 UFSDxe 实机崩=平台共性、XNU NativeUfs 仅 SM8550/SM7325 需移植、Linux mainline 已通）；签名工具链实物审查（rebuild_avb.py 已含 rollback_index 保留逻辑）；新增"GPT 非唯一选项"备选 + 手搓驱动物料地图 + EL1/Gunyah 运行模型 + AP/FP 分层术语；research/ 克隆归位 8 个仓。
- 2026-11-01 中午 **Phase 0+1 落地**：adb reboot edl 进 9008@COM3；备份A（高通工具箱）落盘 25GB/209件、verify=111/113 全收（仅 userdata 主动跳过+last_parti 尾读属正常），gpt_main/backup0-5 全有效、rawprogram/patch 恢复XML自动生成——零写设备。GPT 实锤 abl_a/b 双存在、全分区 _a/_b 对、vbsys_a Active=True。.259 testkey 链全逆向（abl=92551b2e、pubkey=2597c218=仓库私钥、index=时间戳真值+loc分布、chain×3+hash×3+Prop）。edl 打补丁修好"0) Chip ID"解析崩溃后 B 线备份开跑至 Y700_Backup_B。
- 2026-11-01 午后 **Phase 5 重签+验证完成**（详见上文 Phase5 节）：`resign_229.py` 产出四件套至 `phase5_resign\`；diff 门全绿（vbsys/boot/recovery 除公钥外字节级等价，顶 vbmeta 仅链描述符顺序差异）；Cryptodome 自验 RSA 签名有效+auth hash 全 PASS。index 全照 stock 原值→floor 不动。**为紫罗兰 GUI 签名备料**：`phase5_violet_gui\` 拷入 stock 五件（vbmeta/vbsys/boot/recovery/init_boot，去 _a 后缀），待用户 GUI 签名后做双工具 diff（pubkey 应=2597c218、index 应=stock 原值）。**退出 9008 体检**：9008 长按电源=断电非重启（USB 零枚举），再按电源正常开机→adb `HA2A1PT2` 上线→getprop 全绿（.229/_a/green/locked 与备份前指纹一致）——备份+进出 9008 全程零副作用，恢复通道已实证。
- 2026-11-01 午后 **Phase 1/2/3 全收工**：B备份完成（lun0-5+rawprogram×6，25GB/129件）；**A/B互验=111真实分区sha256全同零差异**——双工具互证备份可靠；工具箱gpt_main系加工版（GUID重生成/LBA尾字段抹零），真GPT以edl dump为准。**Phase3审计**：stock公钥`8fcb864f`∉{testkey2048,testkey4096}→实锤Lenovo自有钥、旧abl必换；index全表抄齐（顶0/vbsys=1772668800@loc2/boot=1738713600@loc3/recovery=1@loc1/footer loc全0）；结构=chain×3+hash×3+hashtree×7+Prop全套与.259样板一致；**`_b`家族全零（含abl_b）——出厂只装_a槽**，Phase6只写_a系。
- 2026-11-01 傍晚 **上游复活+离线任务包**：`git fetch` 发现 **jerry-2009 很活跃**——13h 前推 Phase2.4/2.5（`52a6418` 已拉入本地）：**Phase2.4 实机 2 次 RAM 冷启动验证 DarwinBoot 交接**（EL1 实锤、256MiB 窗口、ExitBootServices→Entry.S 绿带→br x1，之后内核无声）；**Phase2.5 入口探针**=`make_entry_probe_kernel.py` 注入 `__ELDEN_PROBE` 段画蓝带证明内核入口执行（macho 段注入=色带探针手法，XNU bring-up 排障通用武器）。**关键解锁：fastboot boot RAM 测试路径**——他测试机是解锁 BL；我们旧 abl 已落地→**testkey 签 probe boot.img(index 照抄 boot=1738713600)→fastboot boot=RAM 零写入迭代**。ADT 是主机占位符(chip-id=1)，同机型可试。fork 策略改为「fork+持续跟踪上游」。**离线任务包**：`research/OFFLINE-PACKET-20261101.md`——师弟工单=UFS 方法论挖掘（kShimC 自带裸机 UFS 驱动 + armadaos kernel + 上游 SM8750 UFS 补丁三链交叉）、kShimC 双系统菜单逆向（tb323fu 下 375 文件 LVGL 引导器，TB322FC 实机验证过）、UNIXNU_elden 移植点盘点；产出 UFS-RECIPE-SM8750.md + KSHIM-BOOT-NOTES.md。回家活：全 NAND 检查点备份（userdata 995GB 放不下=需外接盘或再跳）。
- 2026-11-01 午后 **紫罗兰审计+Phase6/7 落地**：紫罗兰 GUI 签名产物经 `avb_sig_verify.py`（自写 Cryptodome 验签器，修 avbtool verify 的 Windows 故障）全 PASS——五 index 全=stock、公钥=testkey，v1 vbmeta 仅公钥差异，v2 vbmeta 有 init_boot Prop 重复瑕疵（弃用），init_boot 产物=stock 逐字节（NONE footer 本就免签）；双工具交叉验证成立。**Phase6 写入**（工具箱焐 firehose→edl `w` 六连，冷 sahara 会卡死）：abl_a+abl_b←`92551b2e`、vbmeta_a←`23a17592`、vbsys_a(LUN0)←`171098e2`、boot_a←`8b8e72da`、recovery_a←`58e741f9`——**6/6 回读 sha256 全 MATCH**。`edl reset`→**首开机 getprop 全绿：.229/_a/verifiedbootstate=green/locked/flash.locked=1**——锁 BL testkey 信任链实机生效，Phase7 ✅。**红线新增：永久禁 OTA**（OTA 带回新abl+CA签名→旧abl拒验半砖）。
- 2026-11-01 晚 **备份C收官+工作区大扫除+收编**：备份C=`Backup\C_edl_signed`（签名后实机态，129件/25GB）；**B/C对账**：6件签名件字节级对版+3件有机漂移+MATCH=120——首份"已签名可用"基线。`D:\Desktop\Y700-Elden` 全部并入本项目（Backup/signing/vendor-pack/edl_work 分组收纳，原址仅留被句柄锁的 y700-hyper-cloud\tool\bin 空壳）。**lilac 营地收编**：5 文档副本入 `research\lilac-archive\`（含量地图在内）、22 个 SM8750/elden 专属仓迁入 `research\`、调试军火库 70 件入 `tools\lilac-toolkit\`（DroidCam抓屏/unattend无人值守+USB继电器/panic解尸/ADT解剖/IDA逆向等，附 elden 适配注记）。
- 2026-11-01 晚 **OTA 硬禁**：`pm disable-user com.lenovo.ota`（enabled=3，入口即死，`pm enable` 可还原，不碰分区）——红线 #5 从"手动关开关"升级为包级封死。
- 2026-11-01 晚 **Phase8 构建链备战中**：Mac(黑苹果, 15.8.1 x86_64) clone `UniXNU_elden`@`33b5508`；工具链 `~/toolchains\`=py312+LLVM-20.1.7(官方x64唯一mac包)+mtools 编译中（公用目录，师弟共享，README 已写）；`bootstrap --clean-build-deps` 完成（UniXNU@`c62bf12`+mu_wide_platforms@`3e1d052`+25个overlay全过）；`--init-submodules` 数GB克隆中。**缺口：`basecrypto.zip`（EDK2 CryptoDriverBin 二进制包，`Driver/Bin/CryptoDriver.inc.dsc`，Jerry pin sha=2136c410）来源待问原作者**。stock 实锤：boot/recovery=Android **v4 hdrsize=1584**，`build_phase2_image.py --header-version 4` 原生支持。**格式2铁律已写入本日志**（新文件按布局归位、组件规范ID、feeds pin 40位、local.toml 不入 git、发布链 gh topic+porting record CI）。

## >>> 2026-11-01 晚 Mac 编译链全通 + fastboot 通道实锤（先读）<<<

**UniXNU_elden 首次本地编译成功**（Mac `ciscohe@192.168.68.54:~/Desktop/UniXNU_elden`，origin=zenkernelsam fork）：
- 工具链（免 sudo 全装 `~/toolchains/`）：llvm-20.1.7 官方 tarball + py312 standalone + mtools-4.0.50 源码装 `~/toolchains/mtools`；`~/toolchains/README.txt` 有师弟共享说明
- **basecrypto 之谜破解**：`MU_BASECORE/CryptoPkg/Binaries/BaseCryptoDriver_ext_dep.json` 实锤来源 = **微软官方 `mu_crypto_release` release `Mu_CryptoBin_v1_1_3.zip`**（tag v1.1.3），sha256 `2136c410…f5cf` 与 unixnu.lock pin 逐字节一致——**全公开无秘密**，下载→`.cache/phase1/basecrypto` 即可
- `bootstrap_third_party.py --clean-build-deps --init-submodules` 全过（third_party 5.9GB，11 子模块）
- `make -C MU_BASECORE/BaseTools/Source/C -j4` 一次过
- **`build_phase2_firmware.py --toolchain ~/toolchains/llvm-20/bin --crypto-path .cache/phase1/basecrypto` → `out/phase2.3/SILICIUM_UEFI.fd` 4MiB**，sha `e50e1d6e…` ✅
- `make_phase2_probe.py`（8MiB FAT16，**不加载 XNU** 的 initrd 通道探针）+ `build_phase2_image.py --kind probe --embed-payload` → **`elden-phase2-embed-probe.img` 2.7MB**（v4 头/1584/4096 页隐式，kernel=gzip(shim+FD+probe.img)）✅
- **Jerry 脚本 bug 发现**：`build_phase2_image.py` 非 embed 路径 `command[5:5]` 把 `--ramdisk` 插进 `-o` 参数中间→mkbootimg 崩；他只测过 embed 路径没踩到。**首个可回哺上游的 fix**

**fastboot 通道实测（锁态旧 abl，两发零写入）**：
- `fastboot boot` → `FAILED remote: 'Fastboot boot command is not available in locked device'` —— **锁态禁 boot，签名没走到验证步**
- `fastboot flash recovery_a` → `'Flashing is not allowed in Lock State'` —— **锁态 flash 全禁**
- **结论：Jerry 的 fastboot 迭代循环只在解锁机成立；我们的迭代路 = 9008/edl 写 recovery_a + `adb reboot recovery`**（每轮 ~1min 写，正常开机仍 .229）
- 探针双签名件已备：`edl_work/probe_signed.img`（boot 式，index=1738713600@loc0）+ `edl_work/probe_recovery_signed.img`（recovery 式，**index=1@loc0=stock原值**，testkey `2597c218`，part=104857600=stock）
- 设备实回 Android 复核：green / locked=1 / _a / boot_completed——floor 零触碰实锤

## >>> 免工具箱 GUI 的 9008 自主流（18:37 实战跑通，技能点已固化）<<<

**工具箱 GUI 从此非必需**——`vendor-pack\y700-hyper-cloud\tool\bin\tool\Win\` 里两个官方件直驱全流程：

```bat
:: ① Sahara 投递 loader（COM3，一次会话一次）
D:\...\tool\bin\tool\Win\QSaharaServer.exe -p \.\COM3 ^
    -s 13:D:\...\y700-hyper-cloud\images\xbl_s_devprg_ns.melf
:: 判据：输出含 "File transferred successfully" + "Sahara protocol completed"

:: ② firehose 写分区（单条 program XML）
tool\Win\fh_loader.exe --port=\.\COM3 --memoryname=ufs ^
    --search_path=<文件目录> --sendxml=<program.xml> --noprompt
:: 判据：{All Finished Successfully}；速率 ~34MB/s 写 / ~43MB/s 读

:: ③ 读回校验：同一 program XML + --convertprogram2read
:: ④ firehose 软复位：<data><power value="reset"/></data> 走 --sendxml
```

**坑位备查**：
- `\.\COM3` 的**双反斜杠前缀是硬需求**（QSaharaServer 会明文警告）；Git Bash/MSYS 会吞反斜杠→**一律写成 .bat 用 powershell 调**
- `devprgchk.exe <文件>` 可吐出该件的 `qsaharaservercmd/...` 参数（melf=single，elf 多镜像另算）
- bkerler `edl --portname=COM3` 在 firehose 模式下握手卡死（sahara 模式也卡）——**写入只用 fh_loader，不用 edl 串口**；edl 的 libusb USB 路径需 Zadig 换驱动，不动
- 端口被占排查：`Stop-Process` 杀残留 python/edl；`pyserial` 试开 COM3 验证空闲
- 现成脚本：`edl_work\send_loader.bat` / `write_recovery.bat` / `readback_recovery.bat` / `do_reset.bat` + `write_recovery_a.xml` / `reset.xml`

**18:37 首件落地**：`recovery_a`(LUN4@179850) ← `probe_recovery_signed.img`（UniXNU phase2.3 probe，testkey/index=1@loc0），回读 sha256 `0d0c6d2e…` **逐字节一致**。

## >>> 2026-11-01 深夜 战略资源盘点 + kShimC 双系统实机落地（先读这段）<<<

### 🎉 kShimC 双系统菜单——TB322FC 实机跑通（屏幕实拍为证）
- `edl_work/boot_dual.img`（96MB, testkey/idx=1738713600@loc0/3Prop 同 probe 模板）已刷入 boot_a：
  **电源开机 → kShimC 中文 LVGL 菜单（STAR_CHART）→ 8s 倒计时 → 自动进"原厂 Android"**——音量键导航实测可用。
- 菜单自带电源/高级操作：**`进9008(EDL)` 实测有效**（选后黑屏=已进 9008）；`recovery`/`fastboot` 两项报失败待修（qcom_reboot 的 SPMI restart_reason 路径问题，备选=改用 misc BCB 写 `boot-recovery`/`bootloader`，该路径火管实测过有效）。
- 构成：boot_a kernel槽=FakeKernel[ kShimC.bin 4MiB + Manifest + stock Android kernel(BaseImage) ]，ramdisk=0。

### 构建链（全部已跑通，可复现）
| 环节 | 位置/命令 | 状态 |
|---|---|---|
| kShimC runtime | WSL `Ubuntu-22.04`(免密sudo) `~/kshimc`：deps CrDK@b6c3335+picolibc@f7edb08+LVGL@7f07a12+libfdt@82ce6ea(+`stdlib.h`补丁, sha256=132cb14b 与文档吻合) → `tools/build_runtime.py --config configs/tb322fc_android_defconfig` → `build/tb322fc-android/kShimC.bin` 恰 4MiB | ✅ PASS |
| 打包器 | WSL `~/mbkp`=`Project-Aloha/DualBootKernelPatcher@feature/2610` cmake 构建 → `output/MultiBootKernelPatcher`+`UnpackTool` | ✅ |
| FakeKernel | `~/dualboot/out/PackedKernel` 41.5MB（stock kernel + shim + manifest），pack/unpack/repack 往返自检全过 | ✅ |
| boot 重打包 | 自搓：stock 头改 kernel_size + PackedKernel + 页对齐 → `avbtool add_hash_footer` testkey 签（弃用 armadaos 的 repack_boot_v4.py——它保留 Lenovo 原签名区对我们无用） | ✅ |
| manifest 语法 | `[Pack] Shim=/Output=/Default=/Timeout=` + `[Image-N] Name/Path/Type={Linux,FreeExec,DTB,BLOB,Manifest}/BaseImage/Align=21/CopyTo/CopySizeMax/EntryOffset/DeviceTreeBlob`；无 CopyTo=就地执行 | ✅ |
| **CRLF 坑** | Windows checkout 的 `ports/crdk/patches/*.patch` 须 `sed -i 's/\r$//'` 转 LF 才过哈希校验 | ✅已排 |

### ⚡ minifh 增量写上线（`edl_work/minifh.py`）
- `python minifh.py delta_boot_a <new.img> <ref.img>` / `delta <lun> <start> <nsec> <new> <ref> [label]`——扇区级 diff 只写变化段；`ref` 缺省=全量自动退化。不变量：写完 `盘==new.img`。
- 实测：probe→boot_dual 换系统级 36MB/19段（vs 全量96MB），签名参数微改可低至1扇区秒级。
- 防呆：尺寸≠分区满尺寸直接拒绝；ref 断链自愈。
- **fastboot 路全封**（`fastboot boot`/`flash` 均被锁拒）+ `oem edl` 锁态照吃 → 9008+minifh 是唯一迭代道。
- 血泪：**firehose `read` 中断=毒化会话只能复位；write 从不翻车**——全程只写不读。

### 师弟并行战果（串口第①阶段 ✅）
- `edl_work/probe_advlog_signed.img` 96MB：AdvancedLogDxe QR 导出已编入（FV 实锤 `8D4E7F50`），菜单有 `Tools→Advanced Logger`→QR 轮播→OneSend 收 `elden-*.log`。UniXNU payload=gzip 内嵌 kernel 槽（2689179B, ramdisk=0），解压=12.58MB 标准 ARM64 Image（`edl_work/unixnu_advlog.bin` 已导出）。
- 他的改法/坑/命令链：`research/UNIXNU-SERIAL-FINDINGS.md`；签名固化脚本 `research/sign-probe-bootimg.py`。

### 下一棒（并行无冲突）
1. **manifest 爆改**（进行中）：`[原厂Android默认] + [UniXNU FreeExec(无CopyTo就地执行或高址CopyTo)] + [可选 Linux诊断]` → 重打包→testkey签→delta刷→验证"双系统船新菜单"。
2. **修 recovery/fastboot 菜单项**：qcom_reboot 的 SPMI restart_reason 在 elden 上败——改 misc BCB 写（`boot-recovery`/`bootloader`@misc+0，火管验证过 abl 认），kShimC 有 UFS 写能力（storage_ufs_native_io.c）。
3. **刷 `probe_advlog_signed.img` 验 QR 日志**（师弟交付的刷写命令在 UNIXNU-SERIAL-FINDINGS.md）。
4. 物理按键备忘：**音量上+电源=fastboot**（音量下不是）；UniXNU 菜单无 fastboot 出口须按键进。

### 2026-11-01 深夜补记：FreeExec CopyTo 踩坑实录
- **症状**：v2 manifest(+UniXNU FreeExec) 刷入后**菜单消失、直进 Android**——v1(仅Android)有菜单。
- **根因**：kShimC `get_manifest` 校验里 copy 项有重叠检查——`load_address < packed_end && copy_end > linux_base` 即拒→静默 `booting base image`。我首版 CopyTo=`0xA8000000` **撞上 abl 的 initrd/加载区**（UniXNU_elden `docs/PHASE2-HANDOFF.md` 白纸黑字：`[0xA8000000,0xB8000000)` 被 live initrd 排除）。
- **修复**：CopyTo 改 **`0xC2400000`**（官方认证安全窗 `[0xC2400000,0xD2400000)`：live RAM+DXE conventional+避开全部保留区/initrd），CopySizeMax=0x0100000。manifest 解码：`[0]原厂Android Linux BASE|EXEC @0` `[1]UniXNU FREE_EXEC COPY|EXEC @0x2800000 size 0xc00080` `[2]Attached Shim @0x23a0000`。
- **manifest 校验全规则**（src/core/main.c get_manifest，复用备查）：flags 白名单按 index、entry 必须在 manifest_offset 前、exec 项 entry_offset<4B对齐、copy 项必须有 EXECUTABLE+load≠0+4B对齐+copymax≠0+size≤copymax+不撞打包镜像。
- delta 复刷同位置 payload 只要 ~4MB/20秒级。
- **ABL→9008 又通一条**：Android 在线 `adb reboot edl` 直达（免去菜单里选 EDL）。

### 2026-11-01 收官：v3 已签待发 + Sahara 僵死悬案

**本日实锤**：
- **双系统菜单全通**：kShimC 菜单（STAR_CHART 中文 LVGL）→ `原厂 Android` 默认 10s 自动进 ✅；`UniXNU elden` 项 → UniXNU 自家 UEFI 起来了（DXE 调度几十个驱动刷屏）→ 晚期撞异常留寄存器 dump 死屏。链载链路 100% 通，崩因属 UniXNU 侧（kShimC FreeExec 交接=x0=DT+x1~3=abl 原参，跟 abl 直跳几乎同构，疑似更深层驱动/EL 上下文差）。
- **EDL 菜单项 100% 能用**（黑屏即 9008）；**recovery/fastboot 项失败**（屏显"切换启动模式失败"，错误码只 printf 到控制台）。
- v3 改动（`platform.c` 三补丁）：①主页/默认页 **无候选的 INTERNAL/TF(机身/TF卡 ArmadaOS) 行整行隐藏**（有真候选照常出现）；②**重启失败码上屏**（`mode_failure[80]` snprintf，错误码表：-100 UNSUP/-101 INVALID_DT/-102 IO_FAIL/-103 VERIFY/-104 RESET_RET/-105 ROLLBACK；预判 -102=SPMI 通道问题）。kShimC.bin 重建仍恰 4MiB PASS。
- **v3 件**：`edl_work/boot_dual3_signed.img` 96MB testkey/index=1738713600/props 同模板；WSL `/root/dualboot/v3/`。盘上仍是 v2。
- **重打包定式**（已字节级复验）：`img = stock头4K(kernel_size@+8=PackedKernel) + PackedKernel + 零填充至4K` → `sign-probe-bootimg.py` 原地签（96MB）。

**⚠ 悬案**：EDL 里 `adb reboot edl` 到 9008 后 **QSaharaServer 零输出挂死**、pyserial 探针 COM3 读 0 字节（端口 mode 能开、Sahara 静默）；edl --serial 认到 sahara 态但握手也挂。**疑似该 9008 会话半僵**（UniXNU crash 屏后 adb reboot edl 的进法不干净）。明日首试：干净重启→fastboot `oem edl` 或菜单 EDL 重进 9008→重投 loader→delta v3（ref=`boot_dual2.img`）。若再僵：重启电脑救驱动，或 bkerler edl 串口模 debug。

---

## >>> 2026-11-03 深夜 🏆 UFS 探针全绿 + advlog 持久化通道打通（s9 rc0 rel0）<<<

**今晚战果链**：9008 救砖（v15 DRAM 扫描雷）→ dual16 进场 → 发现探针数据只进
Linux payload HandoffDtb（Android 路径拿不到，设计如此）→ 标题读码
`UFS Settings 11 s6 rc-5 rel10` = 死在 GPT 段找 `ARMADA_BACKUP`（LUN0 没有）→
**一轮修三件**：①adb dd 写 LUN4 GPT（新分区 `ARMADA_BACKUP` @425236..949523
恰好 2GiB，已回读验证在盘）②探针 `open_lun 0→4` ③新增**报告→advlog 桥**
（0xC2000000 放 ALOG 帧 → export_advlog 每 boot 自动刷 LUN4 尾，免屏/免 9008）
→ dual17 签名（**floor 1738713600@0 钉死**）→ adb_flash → **s9 rc0 rel0 全绿**。

**探针判决（详见 UFS-RECIPE-SM8750.md §13）**：
- **SMMU 全局关（CR0.SMMUEN=0）**——所有流 bypass，UFS 0x60 直通 PA，
  NativeUfs 走最简路：物理地址 + adopt 固件请求列表（UTRLBA=0xd7521000）
- UFS 主机活：claim→NOP→DEVICE→LUN4→GPT→首尾块读全绿，ocs=0
- ARMADA_BACKUP unique GUID `56643202-f2d7-546f-8ac2-1a8956e48e4c`
  → 即 root_match_volume_uuid

**工具更新**：
- `edl_work/make_armada_part.py`（ARMADA_BACKUP 2GiB 生成器，已产 gpt_armada/）
- `edl_work/advlog_tail.bin`/`entry_snapshot.bin`/`read_report.bin` = 首份实机证据
- advlog 桥是**永久资产**——以后任何探针报告都能 adb dd 拉 LUN4 尾，不再靠屏/串口
- minifh 新坑：`<peek>` NAK 不支持；firehose `read` 在旧会话被 peek 毒化后静默，
  解决= `power reset` 重进 9008 全刷新 sahara
- LUN4 块设备 = **sde**（boot_a=sde12），不是早前猜的 sdf

**下一步**：NativeUfs 移植清单按"SMMU off/物理地址/adopt@0xd7521000"写；
GPT 侧可选把 ARMADA_BACKUP 改名/扩成 unixnu 根窗；UniXNU 菜单线仍挂。

## 2026-11-03 dual18：全 LUN 枚举实锤（UFS 里程碑收官）
- `boot_dual18_signed.img`（floor `1738713600@0`）——探针 DONE 后扫 LUN0-7，
  `lun_mask=0x3f`：**LUN0/1/2/3/4/5 全活**，LUN0=949GiB(userdata)、LUN4=4GiB。
- 打包提速：PackedKernel shim 槽固定 `0x23a0000`（4MiB），dd 直换 kShimC.bin
  免 packer：`cp v3/PackedKernel X && dd if=kShimC.bin of=X bs=1 seek=$((0x23a0000)) conv=notrunc`
- 签名链：sign18 工作目录=vbmeta.img+boot.img → `rebuild_avb.py -p boot -k pem/testkey_rsa4096.pem`
  （tk4096.pk 是加密私钥 avbtool 不认，**必须用 pem/testkey_rsa4096.pem**）
- **UniXNU XNU 构建跑黑苹果 Mac `ciscohe@192.168.68.54`**（用户 11-03 指令）。
- NativeUfs 移植单：`research/NATIVEUFS-ELDEN-INTEGRATION.md`（SMMU off/PA/adopt/LUN表全实测）。

## 2026-11-03 晚 📋 本周作战图定稿（PLAN-NOV03.md）
- **五战线**：A=XNU NativeUfs probe2→3→7/8→root（Mac构建，对照值见
  NATIVEUFS-ELDEN-INTEGRATION.md）/ B=kShimC基建+UniXNU菜单悬案
  （交接机制已查实：COPY→0xC2400000，MMU保kShimC页表，x0=HandoffDtb；
  二分判据=toml timeout=-1）/ **C=256GB iPadOS APFS根卷软迁手术已定**
  （userdata尾界前移256GB→unixnu；密码`725988`已`locksettings verify`实锤；
  /data仅11G用量备份极轻）/ D=floor铁律+救援链 / E=远期。
- 执行序：先A线在2GiB LUN4窗验证协议，再动C手术。

## 2026-11-03 深夜 🏗 Mac 构建链全通 + phase3 UFS 探针已上 boot_a
- **Mac 侧**（`ciscohe@192.168.68.54:~/Desktop/UniXNU_elden`）：UniXNU 工具升 `73a793d`
  （pin c62bf12 不认 kind="soc"）；cmake/ninja/dtc1.8.1/mtools4.0.49/.venv 全配好；
  完整 runbook 在 `research/NATIVEUFS-ELDEN-INTEGRATION.md` §8。
- kernel.macho `a7725002…`（NativeUfs+libShengUfs probe-only）→ payload.img 56M
  （toml 换 `phase3-ufs-probe` 带 `native-ufs-probe=2 native-ufs-diagnostics=1`）→
  `elden-phase3-ufsprobe-boot.img` `7dab89e1…`（12.5MB v3 头）。
- Windows 签名：`add_hash_footer` 直签（新像无 footer 不走 rebuild_avb）
  partition=boot idx=`1738713600@0` → `ufsprobe_v1.img` sha `76660283…`，已刷 boot_a。
- **待实机回报**：UniXNU 菜单 → 选 `ELDEN 3 UFS PROBE` → 看 NATIVE_UFS 诊断链
  （对照 UTRLBA=0xd7521000/HCS=0x10f/IDR1=0x60000053）。
- 恢复件：`boot_dual18_signed.img`（菜单+探针）/ `boot_dual11_signed.img`（安全底）。

## 2026-11-03 深夜 🔧 DXE挂死事故 + unbootable旗子真编码破案（已救回）

### 事故链
1. `ufsprobe_v1.img`（Mac 首编 phase3 NativeUfs payload, kernel `a7725002`）刷 boot_a
   → **DXE 驱动派发阶段挂死**（满屏 `Loading driver at .. EntryPoint=..` 后冻结，
   Android 永不进）。与 kShimC 链下 UniXNU 菜单失踪**同源现象** → 嫌疑锁定在
   新构建 payload/DXE 驱动集，不在交接链。
2. 救砖途中 USB 拔线 → boot_a 半写 → corrupted 屏 → bootloop →
   **ABL 立 unbootable 旗 → fastboot 死循环**（`slot-unbootable:a:yes`、
   `continue` 报 Load Error）。

### unbootable 旗子真实编码（本次法医级破解）
- **位置：GPT 分区表项属性域 bit7**——条目偏移 +48..55（8字节 attr），
  **字节+54**：健康 `0x77`（优先级7|重试7）→ 病灶 `0xf7`（0x80|0x77 = unbootable）。
  只有 `boot_a` 一个条目被标。
- 之前"GPT 属性健康"的误判 = **读错偏移**（attr 在 +48 不是 +32，+32 是 first-LBA）。
- 工具法医学：`gpttool -p <gpt.bin> -f switchslot:a -o out.bin` 然后 diff——
  直接暴露编码位（注意 `switchslot:a` 语义=标记a已试→全清零，不是"激活a"）。
- **解法**（今次实机）：LUN4 sector1-5 读回→条目 attr 按 Backup B 同名录件
  恢复→重写 CRC 双份→写回→`setbootablestoragedrive 1`→misc 清零→reset。
  手术保留 ARMADA_BACKUP（不用整表回滚）。
- 工具：`edl_work/gpt_attr_fix.py`（备下次复发一键用）。
- AGENTS 早前"旗子在 RPMB"的记法**不完全对**——GPT attr bit7 即可解释全部症状，
  RPMB 可能有镜像副本但不需要碰。

### minifh 血泪补充
- 读中断会留 rawmode 债 → 会话毒化；**杀进程必须先 `power reset` 干净会话**
- 端口换口后记改 `PORT=`；sahara 只在真 9008 态跑，`<?xml` 签名=已在 firehose。

### 存货
- `boot_dual19_signed.img`（+PHY@0x1d80000 寄存器组捕获）已签好备用，未刷。
- `ufsprobe_v1.img` DXE 挂死待查：payload.img 56MiB + c62bf12 Tools 插件系统
  + 新 edk2；下一步二分——用 phase2.3 旧 payload.img 或砍驱动集复测。
- boot_a = `boot_dual18_signed.img`（菜单+UFS探针），Android 全健康。

### 2026-11-04 oldfd-fat16 判卷前置：FAT 布局公约实锤
- 11-01 出菜单的老 payload = 8MiB **FAT16**，布局 `EFI/UNIXNU/unixnu.toml`（仅340B，定义 ELDEN 2.3 PROBE/Restart/Power off 条目）。FAT16 挂载+toml 解析路径 11-01 已验证通。
- 新 oldfd-fat16 镜像布局完全同构：`EFI/UNIXNU/unixnu.toml` + `EFI/UNIXNU/PAYLOADS/{kernel.macho,kernel.macho.adt}`；size 字段 0x3c00000、payload 贴 0x400080——均已字节级验证。
- 若菜单仍只有 Return to firmware → toml 语法/entry type 嫌疑；若有 ELDEN 3 UFS PROBE → 直接选跑 native-ufs-probe=2。
- **老 FD = DXE 崩凶排除完成**：新编 FD（当前 feed）DXE 派发段整机复位；老 FD（11-01 工作件）菜单稳出。
- GPT A/B 旗子法医：unbootable 标记 = GPT 条目属性域 **byte54 bit7**（0xf7 vs 健康 0x77）；修复=backup B attr 域写回 + misc 清零 + setbootablestoragedrive。已验证救回。

### 2026-11-04 收官：marker 判卷子在机（boot_a = ufsprobe_marker_raw.img）
- **当前 boot_a**：oldfd + FAT16，toml 已换 marker 版（条目序：TOML-OK-MARKER[action] → ELDEN 3 UFS PROBE[xnu] → Restart → Power off），floor 1738713600@0 已验。
- **明早第一眼屏 = 判卷**：
  - 见 4 条目（含 TOML-OK-MARKER）→ toml/FAT16 全通，直接选 `ELDEN 3 UFS PROBE` 跑 native-ufs-probe=2
  - 仍只有 `Return to firmware` → FAT16 卷没挂，查 ElderPayloadDxe 卷发布（可能卷标/大小/GUID 条件）
  - 见 marker 但无 probe 项 → `type="xnu"` 或 path 解析问题
- 若意外 bootloop → 老药方：9008 → fix_gpt_attr.py（boot_a attr byte54 bit7）+ misc 清零 + setbootablestoragedrive。
- 备选恢复件：edl_work/ufsprobe_oldfd_fat16.img（toml 原版）、signing/.../boot_dual18_signed.img（菜单+探针稳态）。
- delta 写入范式确认有效：同系镜像差异极小（本发 44KB/3 段）。
- 9008 端口注意：双 QDLoader 共存时 **COM7=Y700、COM3=别机**，minifh.py PORT 已钉 COM7。

### 2026-11-04 深夜 💸 学费清单：DXE 喷列表 ≠ 卡死（一晚上买的判据）
- **现象**：UniXNU 镜像 boot 后满屏 `EntryPoint=0x… Dxe.efi` 驱动派发日志滚几分钟——**这是 MU_BASECORE DxeCore 的标准 DEBUG 输出（Image.c），是正常慢，不是挂死**。放着等 3-5 分钟自然进菜单。
- **真挂死判据**：整机复位重启循环（屏黑掉重来），或冻结同一行 >2min。真崩案例=新编 FD 派发段整机复位。
- **误工链**：把"慢"当"死"→连发三版变体（nofat/fat16/marker）+一次全量9008——其实首版 fat32+oldfd 就没病。
- **配套判据**：发旧图前先对版文件名/时间戳（微信 RWTemp 同名缓存会发重图）。
- 当夜事故全链：fat16 未验收→marker 同底→用户误以为 DXE 崩→实际只是慢。
- **现状**：boot_a=`ufsprobe_marker_raw.img`（oldfd+FAT16+marker toml）正常进 UniXNU 菜单。

### 2026-11-04 收官判卷：FAT16 不上菜（实锤）
- marker 像（oldfd+FAT16+marker toml）实机：菜单出，**但只有 `Return to firmware`**——TOML-OK-MARKER 和 ELDEN 3 UFS PROBE 全无 → **FAT16 卷未被 UniXNU 找到/挂载**（不是 toml 语法问题：同 toml 待 fat32marker 对版）。
- **明早第一发**：刷 `edl_work/ufsprobe_fat32marker_raw.img`（已签名 floor 1738713600@0；=出过菜单的 FAT32 + 同 marker toml，ref=当前 boot_a 用 ufsprobe_marker_raw.img 做 delta 基准）→ 出 4 条目=FAT16 独病；仍只有 Return=toml 通读但 entry 渲染/路径问题。
- FAT16 独病嫌疑清单（明天按序排）：卷标差异（老件无标/新件有标）、56MiB vs 8MiB 尺寸、mtools FAT16 几何 vs 原构建参数、ElderPayloadDxe 描述符 type 字段。
- 备件齐：ufsprobe_fat32marker_raw.img（明早用）、ufsprobe_oldfd.img（fat32 原版，菜单已验证）、boot_dual18_signed.img（稳态恢复件）。
- ⚠️ 收尾注意：设备在用户手工复原中——若刷回 dual18/stock 记得 GPT attr byte54 旗子与 misc 状态（药方同上，已三次验证）。

### 2026-11-04 上午 🎯 悬案根因：EMBEDDED_PAYLOAD_SIZE 编译期截断
- **现象链**：11-01 菜单有条目(FAT16被读到) → 后续所有新像"有菜单没条目(只有Return to firmware)"。
- **根因**：`scripts/build_boot_shim.py` 用 `-DEMBEDDED_PAYLOAD_SIZE` 把 payload 尺寸**编译期烧进 BootShim**——老 FD 的 BootShim 按 **8MiB** 编（probe_signed 时代）。新像贴 56MiB payload → BootShim 只发布前 8MiB → toml 在 ~50MB 偏移被截 → UniXNU 挂残卷 → 只剩 builtin `Return to firmware`。**fat16/fat32 都同病，不是文件系统问题**。
- **canonical 正路**（docs/PHASE2.3）：FAT 进 Android ramdisk 字段 → `UniXNURamDiskDxe` 收 initrd HOB → 无尺寸上限。v3 头字段：ramdisk_size @0x0C（本 mkbootimg 简化布局，不是标准 0x14！）。
- **上次 nofat 假阴性**：手跑 mkbootimg 漏塞 ramdisk（rd_sz=0x62c=1580 其实是 header_size 误读）——payload 根本不在像里。
- **判卷子备好**：`edl_work/ramdisk_marker_signed.img`（kernel=gzip(老shim+FD 4.19MB)，ramdisk=56MiB FAT32 ELDENRAM 含 marker toml+kernel.macho+adt，floor 1738713600@0）。
- **预期**：菜单出 4 条目（TOML-OK-MARKER/ELDEN 3 UFS PROBE/Restart/Power off）→ 选 probe 跑 native-ufs-probe=2。
- **备选 B 路**：重编 BootShim `--payload-bytes 0x3800000` + embed（需验证新 shim 不受 FD 回归影响）。
