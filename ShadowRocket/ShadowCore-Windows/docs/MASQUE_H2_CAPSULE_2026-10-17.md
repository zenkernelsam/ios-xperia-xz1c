# MASQUE H2：有界 capsule、发送所有权与终止处理

本轮继续用户限定的稳定性、低内存、少复制与少锁审核，不做性能跑分。
MASQUE 的 HTTP/2 接收原先先攒齐整个 capsule，未知类型也会分配、复制完整载荷；
发送则可在已经收下包后返回错误，让 `Net` 留存并重试同一包。
现已改为有界增量接收、最多一个待发送 capsule，并明确终止错误和普通背压的区别。

## 原版依据与实现边界

原版 PacketTunnel SHA-256 为 `973b3142b0e859296f6f3873cbc911a88883999cf5f830cf5a0105855a67c176`。
本轮 13337 端口连接被拒绝，因此使用只读反编译文件及 `llvm-objdump` 对原二进制取证，未修改原版或 IDA 数据库。

- `DLWMasqueSocket setupSessionOnQueue:`（0x1000306c0）把配置偏移 76 的 wire MTU 设为 1400。
- `masque_h2_init`（0x100447f50）分配 `wire_mtu + 16` 字节，接收指针/已用/容量在偏移 544/552/560。
- DATA 回调（0x100448a1c）在复制前检查剩余容量，超限返回 -902；完整 type 0 调用 IP 回调，其他完整 capsule 消耗后忽略。
- `masque_h2_send_ip`（0x10044834c）有待发送 capsule 时返回 -9，只保留一个待发送项。

证据目录 `core/artifacts/packet-tunnel-audit-2026-10-12/` 中的
`native-masque-h2-capsule-contract-v1.json` 与 `native-masque-h2-capsule-disasm-v1.txt`
保留地址、文件 SHA 和判断依据。静态函数缺少符号时，objdump 的邻近导出符号标签不是函数名称；以指令地址为准。

Windows 按**单个编码后 capsule 不超过 1416 字节**检查实际 type/length varint 宽度。
读完头部即可拒绝不可能容纳的长度，比原版等待复制溢出更早；不声称错误时刻相同。
H2/TLS 一次读取可能合并多个合法 capsule，不能把合并后的读取长度误当单个 capsule 长度。
截断 capsule 的 EOF 诊断和底层终止处理也明确记录为 Windows 接口策略，不冒称原版错误文本。

## 修复内容

- 头部只有固定 16 字节暂存；允许范围内的未知载荷直接跳过，不积累或分配完整载荷。
- 连续完整 IP 包直接复制到最终消费者的所有者；半包仅保留有界当前包，完成后移动 Vec 所有权，不再复制整个包或移动后续残留。
- 1416 是编码长度边界，另外仍有解析器字段、队列和传输缓冲，不是全进程内存上限。
- 截断 EOF、不可恢复写出错误、接收错误和解析错误关闭 carrier，释放未完成输入/输出，保留先前已经解析完毕的有效 IP 包。
- `send_pending` 只登记一个已接收的 capsule，直到 H2 与下层缓冲实际刷出。
  已接收但暂未写完返回成功；尚未接收下一包才返回 WouldBlock，避免 `Net::staged_tx` 重复提交。
- 零窗口不增加 POLLOUT 监听；窗口更新、短写或 flush 阻塞解除后按原顺序发送一次。
  会话终止后拒绝继续发送。不新增线程或 mutex。

## 真实验证结果

当前源码指纹：`a7a0b33c9f1d084874e3f692091dd098f2b572fbc5a191fb472697bd65d1f345`。
当前 debug 测试程序 SHA：`eb4314f5a363ee6856f269c5353266b488f50c5b73486bb871ef995165bf4da9`。

- 原始接收/终止回归：1 通过、3 失败；原始发送所有权回归阶段：7 通过、1 失败。
  `masque-h2-capsule-red1` 和 `masque-h2-capsule-send-red1` 的日志保留。
- 修复后 9 项新回归通过，覆盖实际 H2 读写路径、超长头、截断 FIN、所有切分点、合并包、
  非最短 varint、未知载荷重复输入、半包 Vec 指针转移、致命 flush、零窗口和短写/flush 停顿。
- 当前完整相关分组：H2 40、MASQUE 30、HTTP2 backend 9，共 **79 通过、0 失败**；上述 9 项是其中子集，不重复相加。
  默认分组另有 12 项忽略。
- 另行运行独立对端检查 **7 项通过**：H2 TCP/UDP 两项，以及 H3 TCP/UDP/DNS/错误 pin/不可达端点五项。
  明确跳过 `masque_h2_perf` 和 `masque_h3_perf`。
- 首次 H2 对端运行缺少 `SHADOWCORE_MASQUE_H2_ENDPOINT`，两个测试在配置读取时失败；补齐夹具环境变量后，同源码两项通过。
  原失败及 `masque-h2-capsule-final1-h2-interop-v2` 后续结果均保留，不归咎于内核或删掉失败。

构建和验证串行，BelowNormal、affinity 0x3FFF、Cargo jobs 14；普通回归为 1/4 线程，独立夹具上限 14。
旧版的全套测试和 22 配置性能初筛没有移算给本版，也没有重复执行。

## 发布与复核

Release `masque-h2-capsule-v1` 构建和导入检查均 exit 0，12,222,976 字节（11.66 MiB），
SHA-256 `19b83c075971769796d7b7ded6c37af8d58f6dec0f3010f58ad04f4bc2c83d1f`，无 libunwind DLL。构建耗时 204.23 秒，源码未变化。
上述运行回归属于绑定的 debug 测试程序；发布构建通过不冒充完整 release 运行验证。

[本轮汇总证据](../core/artifacts/packet-tunnel-audit-2026-10-12/masque-h2-capsule-v1-assessment.json)
保留程序身份、输入证据 SHA、测试范围和原始失败。归档 exe 与原始日志留在本机忽略目录，
检查点保存源码和文档；本轮拥有的构建/测试/对端进程均已结束。

## 剩余边界

原版运行时性能对照已由用户取消为验收条件。当前结果证明本次资源与协议边界修复，
不证明所有协议变体、真实 WAN/TUN 和所有历史偶发异常已解决。
Windows 逐连接线程及较大的功能/平台缺口仍见既有交接；本轮不将未验证的共享调度器直接启用。
