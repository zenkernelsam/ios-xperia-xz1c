# HANDOVER-KVA-DESC.md — XNU KVA 映射矛盾侦破交接

> **2026-10-24 16:40 已结案 —— 本文第 1.3/1.4 节的"第三笔神秘写入"不成立。**
> 真因：`mkadt.py` 的 `PHYS_BASE=0x9f800000` 不是 32MB 对齐，块描述符掩码
> `0xFFFFFE000000` 截掉 bit23/24 → desc 实为 **0x9E000601**（原记录
> 0x9BE00601 是照片误读），KVA 取指落到 RAM 之外。修复 = PHYS_BASE
> 0xA0000000 / MEM_SIZE 0x5B000000。实验 A(x21=0) 与 B(p3 无异常项)
> 结果、新死点与后续，见 `AGENTS.md` 顶部 16:40 节。

> **接手者必读**：这是 `lilac` (Sony XZ1 Compact SO-02K, MSM8998) 实机 XNU 引导排障的最深悬案。
> 所有数值都已用 capstone 反汇编 + 寄存器快照验证，**不要再手算地址/索引**——上一位
> agent 在这上面烧了三发实机（教训已写入 AGENTS.md）。先读完本文再动手。

---

## 0. 一句话现状

内核启动汇编建完页表、`msr SCTLR_EL1` 开 MMU、`ret` 跳 `arm_init@KVA` 后死亡
（EC=0x21 取指中止 / IFSC=0 / FAR[31:24]=0x07 → KVA 空间 `0xFFFFFE0007xxxxxx`）。
页表 L1/L2 有效位全对，但 **KVA L2[3] 的最终内容 `0x9BE00601` 既不是修正前的
`0xA0000601` 也不是修正后的 `0x9F800601`**——存在第三笔写入，来源未定位。

---

## 1. 已验证事实（反汇编 + 实机屏显双重确认）

### 1.1 建表代码位置（k0146.macho 文件偏移，PA = fileoff + 0xA0804000）

| 偏移 | 内容 |
|---|---|
| `0x49527c` | `msr vbar_el1, x0` → VBAR = 低向量 PA |
| `0x495280-288` | `x22=[x20+8]`(virtBase) `x23=[x20+0x10]`(physBase) `x24=[x20+0x18]`(memSize) |
| `0x49528c` | `adrp x25` → x25 = `bootstrap_pagetables` PA = **0xA097C000** |
| `0x4952e0-2f4` | 清零 64KB（4页）：x25..x25+0xFFFF |
| `0x4952f8-32c` | 找 Mach 头：`x0` = mach hdr PA = **0xA0804000** |
| `0x495330-33c` | `x18=x0-x23`(**0x804000**) `x24-=x18` `x22+=x18` `x23+=x18` |
| `0x495340` | `mov x4, x0` — V=P PA 游标 |
| `0x495344` | `mov x14, x22` — KVA VA 游标 |
| `0x495348` | `b #0x4957b8` — **相位修正 cave**（原位是 `mov x15,x23`） |
| `0x49534c-3e0` | V=P 映射展开：游标 x0(VA)/x4(PA)，写 p2 |
| `0x4953e4-46c` | KVA 映射展开：游标 x14(VA)/x15(PA)，写 p3 |
| `0x495438` | `and x12, x15, #0xfffffe000000` — **KVA desc 计算点** |
| `0x495440` | `b #0x4957d8` — **DWR cave2**（抓取 desc+写入地址） |
| `0x495444-454` | `mov x13,#0x2000000; str x12,[x10],#8; add x12,x12,x13; subs; b.ne` — L2 填充循环 |
| `0x495458-46c` | 外层循环：多 L2 页时回 `0x4953f8`（本案只需1页） |
| `0x495470-530` | SWEET 设备映射：**全部写 x13=x25+0x8000 = p2**（fb→p2[0x4EA], imem→p2[0xA0], pstore→p2[0x7F0], spmi→p2[0x40]） |
| `0x495534` | `dsb ish` |
| `0x49562c-634` | `x0=x25&mask` → `bl #0x49a00c` (set_mmu_ttb→TTBR0=V=P L1) |
| `0x49563c-644` | `x0=(x25+0x4000)&mask` → `msr ttbr1_el1,x0` → **TTBR1=0xA0980000** ✓ |
| `0x495648-68c` | MAIR 配置 |
| `0x4956ac` | `cbz x21,#0x4956c0` — **若 x21≠0 → `ttbr1=[0x173928]`(cpu_ttep 全局)** ⚠️ 未验证 x21 |
| `0x4956c0-6d0` | `vbar = adrp(0x490000)+x22-x23` → KVA 向量 |
| `0x495744` | `msr vbar_el1` → **改回 PA 0x494000 低向量**（0115 探针向量） |
| `0x49576c-778` | 64KB 表拷贝 x25→0xffbff000（写洞，无效） |
| `0x49577c-790` | 读 p3[3] 低字节 +0x42 → PON 0x88e |
| `0x495794` | `b #0x4957ec` |
| `0x4957ec-7f8` | `movk x0` → **SCTLR=0x3454593D** |
| `0x4957fc` | `msr sctlr_el1,x0` + `isb` — **MMU 开** |
| `0x495814-820` | a2 门铃 0x88e=0xa2（带等待循环） |
| `0x495844-854` | `cbnz x21` → `add x0,x20,x22; sub x0,x0,x23; ret` → **跳 x30=arm_init@KVA** |
| `0x4957b8-7d0` | 相位 cave：`and x15,x22,#0x1ffffff; sub x15,x23,x15; stp x22,x23,[x25+0xffc0]; stp x24,x15,[x25+0xffd0]; b 0x49534c` |
| `0x4957d8-7e8` | DWR cave2：`mov x11,x9; mov x16,#0xffe0; add x16,x25,x16; stp x12,x10,[x16]; b 0x495444` |

### 1.2 页表布局（实测确认）

```
x25 = 0xA097C000
  page0  x25+0x0000 = 0xA097C000 = V=P L1   (TTBR0 → 这里)
  page1  x25+0x4000 = 0xA0980000 = KVA L1   (TTBR1 → 这里)
  p2     x25+0x8000 = 0xA0984000 = V=P L2
  p3     x25+0xC000 = 0xA0988000 = KVA L2
p3 表尾 x25+0xFFC0-0xFFFF = cave 寄存器快照区（p3[0x7F8-0x7FF]）
```

### 1.3 v42 实机快照（屏显，DroidCam 已核实）

```
x22 = FFFFFE0007004000   KVA vbase（x22&0x1FFFFFF = 0x1004000 = vphase）
x23 = 00000000A0804000   KVA pbase
x24 = 000000005A7FC000   memSize'（≈1.4GB，45个32MB块）
x15 = 000000009F800000   ← 修正后 PA 游标（cave 写入确认执行）

DWR  = 00000000A0000601  ← cave2 抓到的 KVA 循环写入值 = x12
                          = (x15&mask)|0x601 → x15当时=0xA0804000 未修正！！
DPTR = 00000000A0988018  ← 写入地址 = p3+0x18 = p3[3]
Tk2.3= 000000009BE00601  ← shim 下次启动读出的 p3[3] 最终内容

Tk1.7e0 = 0xA0988003     KVA L1[0x7E0] → 指向 p3 ✓
Tl2.50  = 0xA0000601     V=P L2[0x50] = 0xA0000000 块 ✓（覆盖内核文本PA）
```

### 1.4 三事实矛盾（本案核心）

```
A) cave 执行了     → x15 修正为 0x9F800000（R15 落盘为证）
B) KVA desc 写入   → DWR = 0xA0000601 → 写入时 x15 = 0xA0804000 未修正
C) p3[3] 最终值    → 0x9BE00601（既不是 A0000601 也不是 9F800601）
```

**A 与 B 互斥**：同一执行流中 x15 不可能既修正又未修正——除非代码跑了两次且两次
x15 来源不同，或 desc 路径没走 cave 之后的代码。

**B 与 C 互斥**：cave2 显示 p3[3] 被写了 0xA0000601，但最终内容是 0x9BE00601——
**建表循环之后有人覆写了同一槽位**。已排除：SWEET 设备映射（全写 p2）、外层 L2
循环（单页即够）、表拷贝循环（只读）。**p3[3] 之后到 ret 之间无表写入指令**。

### 1.5 死亡签名

```
EC=0x21   Instruction Abort（同级EL）
IFSC=0    Address size fault L0 / TTBR base 异常
FAR=0x07  → VA 0xFFFFFE0007xxxxxx = arm_init 入口附近（KVA 取指死）
```

---

## 2. 剩余嫌疑（按优先级）

### 嫌疑1：内核其实没死在 ret，而是多跑了一阵（最可能）

`desc=0xA0000601` 是**有效块描述符**：VA 0xFFFFFE0007xxxxxx → PA 0xA1xxxxxx。
PA 0xA1xxxxxx 落在已加载内核镜像内部（payload 起于 0xA0804000 约几十 MB）——
**取指成功但执行的是错位代码**。CPU 可能乱跑到 arm_vm_init/pmap，改写 KVA 表
（`0x9BE00601` 可能是 arm_vm_init 给某个 region 加的映射——ADT/ramdisk/低向量
KVA 版），随后踩雷死。FAR=0x07 符合"乱跑后再取指 KVA 死"。
**验证**：dump p3 全部非零项+索引，看 `0x9BE00601` 是孤例还是成批模式的一部分；
抓 `x21`（0x4956ac 的 cbz 分支）和 cpu_ttep 单元格（PA 0xA097B928）内容。

### 嫌疑2：x21≠0 → TTBR1 被 cpu_ttep 覆写

`0x4956ac cbz x21` —— 若 x21≠0，`ttbr1 = ldr[0x173928]`（cpu_ttep 变量，
初值应为 0/BSS 未初始化）。**x21 从未被快照过**——loader 跳转约定里 x21 装什么
没验证过。若 x21≠0 且 cpu_ttep=0/garbage → TTBR1 坏 → KVA 取指 L0 地址尺寸错
= **IFSC=0 完美吻合**。
**验证**：cave 里加存 x21；或把 0x4956bc 的 msr 换成 nop 试跑。

### 嫌疑3：存在第二条建表路径/第二份映射代码

全二进制只有一处 fb-movk、三处 msr ttbr1（0x495644/0x4956bc/0x49a000），
第二份完整建表代码基本排除。但 `msr ttbr1 @0x49a000` 在 set_mmu_ttb 内部——
**需反汇编 0x49a00c 确认它是否也写 TTBR1=BAD**。

### 嫌疑4：0x9BE00601 来自 arm_vm_init 的"补映射"

KVA L2[3] 覆盖 VA `0xFFFFFE0006000000-0x07FFFFFF`。若有区域（ADT@PA~0x9BExxxxx？
boot-args？trampoline？）被映射到 VA `0xFFFFFE0006xxxxxx` → 同槽覆写。
PA 0x9BE00000 在 fb(0x9d400000) 之下、RAM基(0xA0000000) 之下——**正好可能是
loader 放 ADT/payload 附属数据的位置**。查 mkpayload.py 的 PA 分配表 +
ios-sweet 源码里 arm_vm_init 的额外 map 调用。

---

## 3. 立即可做的实验（按信息量排序）

### 实验 A：抓 x21 + cpu_ttep（1发，最直接验证嫌疑2）

在 cave 追加：`stp x21, x26, [x13, #0x20]`（p3 表尾还有空位）；
shim 读 0xA097B928（cpu_ttep）显示。若 x21≠0 → 直接定位。

### 实验 B：p3 整页扫描（1发，看 0x9BE00601 是否孤例）

shim dump p3 全部非零项：`for i in 0..0x800: if p3[i]: print idx, val`。
若只有 slot3 异常 → 单点覆写（嫌疑4）；若成批 0x9BExxxxx → 系统性错误。

### 实验 C：desc 写入后立刻读回验证（1发，区分"写入错"vs"覆写"）

cave2 改成：写入后立即 `ldr x17,[x10,#-8]` 并存表尾。若读回=写入值 → 
覆写发生在更后；若读回≠写入值 → 内存有问题（别想了不可能）。

### 实验 D：nop 掉 0x4956bc 的 cpu_ttep 重载（1发，直接排嫌疑2）

`0x4956bc` `msr ttbr1_el1,x0` → `nop`（0xd503201f）。若内核活到更远 → x21≠0 实锤。

### 实验 E：dump 死亡时刻的表（配合 fastboot 路由）

让内核死→fastboot（0x88f=0x06 武装）→ shim 在 loader_boot 前读 0xA0988018。
（已实现——当前流程就是。但可扩展到 dump 全部4页进屏/日志。）

---

## 4. 已排除的假设（别再浪费时间）

- ~~L1/L2 索引算错~~ —— 全部重算+capstone 验证（AGENTS.md 有教训记录）
- ~~V=P 表空~~ —— L1[0]=0x03、L2[0x50]=0x01 有效
- ~~KVA L1 缺~~ —— L1[0x7E0]=0xA0988003 指向 p3 有效
- ~~KVA L2 缺~~ —— p3[3] 有内容（0x9BE00601，有效块描述符位）
- ~~第二份建表代码~~ —— fb-movk/ttbr1 全局唯一
- ~~SWEET 映射覆写~~ —— 全写 p2，碰不到 p3
- ~~外层 L2 循环回写~~ —— 单页即够（45<2045 项），无回绕
- ~~相位修正没执行~~ —— R15=0x9F800000 落盘为证

---

## 5. 操作环境速查

- **工作区**：`C:\Users\Cisco He\Desktop\Git\Patch\Xperia`
- **当前弹药**：`unlock/shim-dog65-v42-gzdtb.img`（0119内核+cave相位修正+DWR抓取）
- **macho**：`k0146.macho`（0119 内核 + 截至 v42 的所有探针补丁）
- **WSL shim**：`/root/xz1c/shim/`（重编 `make` → `out/shim-boot-gzdtb.img` → 拷回
  `unlock/` 改名）
- **发射**：fastboot 态 → `cd unlock && ./xperable.exe -I <img> -1 -c boot -1`
- **抓屏**：`curl http://192.168.68.60:4747/cam/1/af && sleep 2 && curl -o cam.jpg http://192.168.68.60:4747/cam/1/frame.jpg`（**先对焦再拍，字才清**）
- **PON**：`0x88e`=唯一可写 scratch（门铃）、`0x88f`=路由（0x04→Android, 0x06→fastboot，
  XBL 消费清零）；写 0x88f 必须同时武装有效路由
- **设备**：序列 `BH905ND69G`，adb/fastboot `-s` 指定
- **安全**：死→WDT→自动回 Android/fastboot（已闭环，屏幕不会常亮）

## 6. 工具链提速（血泪）

- **标记/字节改动** → 直接二进制 patch k*.macho（30秒，免Mac）
- **源码改动** → `INCREMENTAL=1 ./build.sh`（~4min，只重编改动）
- **全量** `./build.sh` ~7-10min，只用于结构变更
- **capstone 已装**（`pip install capstone`），所有索引/立即数/编码用它验证

## 7. 给下一位 agent 的话

兄弟，这个案子离破只差一层纸：三事实矛盾里必然有一个"看不见的写入者"。
最大的两个坑已经替你排了：① 不要手算任何地址/索引/立即数（我已错三次，
用 python+hex()+capstone）；② 不要认为"表写了就是对的"——低字节 valid ≠ 
PA 字段正确，必须 dump 完整 8 字节。

如果你 30 分钟内没头绪，直接做实验 A+B（一发抓 x21/cpu_ttep，一发整页扫描），
90% 概率当场定位。祝旗开得胜。
