# 方案：用「root + utun」替代 NetworkExtension 拿到真实隧道数字

> 面向 `Benchmark/ClientBench/macos-agent`。撰写：2026-10-06。
> 目的：绕开 AMFI/entitlement 墙（`No matching profile found`, -413），在今天、不重启、不要开发者账号、
> 不改 SIP/AMFI 的前提下，让隧道类 cell 从 `unavailable` 变成**有真实数据**。

## 1. 结论

NE provider 走不通是**权限模型**问题（受限 entitlement 需要 provisioning profile）。
但**内核 utun 不需要任何 entitlement**，只要 root：

```c
// 建 utun：PF_SYSTEM + SOCK_DGRAM + SYSPROTO_CONTROL，control name = "com.apple.net.utun_control"
// ctl_info.ctl_id = 由 ctl_name 查得；sc_unit 指定 utun<N>（0 = 让内核分配）
// 读写时：缓冲区前 4 字节是「地址族」(AF_INET=2)，大端 —— 这是最常见的坑，少写多写都解不出包
```

把已有的 `PacketEngine` / `PacketRelay`（raw-IPv4 codec 不用改）从 **NE 的 `packetFlow` 读写**
换成 **utun fd 读写**，就是本方案的全部改造量。

## 2. 标签纪律（不许越界）

| 实测形态 | 允许的 `measurement_class` |
|---|---|
| 真 NE provider（Apple 签名 + entitlement 生效） | `native_packet_tunnel` |
| **root + 内核 utun + 用户态终结器（本方案）** | **`native_utun`** |
| 纯用户态 WireGuard（无内核接口，如 WARP proxy 模式） | `userspace_wg_proxy` |
| 只是本地 SOCKS 监听 | `socks5_proxy_local` |

**本方案不是 NE**：它可以回答"真实内核 IP 隧道 + 用户态终结"这条路径的**行为与代价**，以及让 agent 的
`start / health / stats / teardown` 链路**第一次真正执行**（现在 9 个 cell 全是 unavailable，等于这条链路从未被真实跑过）。
它**不能**用来声称"NE 跑通了"或"PacketTunnel 性能"。

## 3. 路由纪律（最重要的一条）

**不要动默认路由。** 只让测试目标进隧道，例如：

```sh
# 给 utun 配上地址（不要作为默认网关）
ifconfig utunN 198.18.0.1 198.18.0.2 up
# 只把测试网段/对端地址路由进隧道；默认路由保持原样（否则 VM 自己的 git/ssh 会断）
route -n add -net 198.18.0.0/15 -interface utunN
```

每个 cell：`netstat -rn` / `ifconfig` **前后快照 + diff**，teardown 后 diff 必须为空。

## 4. 最小验收（沿用你们 handover 的 8 项）

1. utun 建成（记录名字、`ifconfig` 快照）。
2. TCP 三次握手 + echo 确实经过 utun，且 **endpoint hit 计数**正确（防 loopback 直连绕过）。
3. UDP echo 一条。
4. 记录**用户态终结器 PID** 的 CPU/RSS/线程 + raw samples（这就是 extension 进程的对应物；
   归因必须写清是"内核 utun + 用户态终结器"，不是 extension）。
5. teardown 后：utun 消失、路由恢复、进程/端口 0 残留。
6. artifact 字段至少含：`measurement_class=native_utun`、`provider=userspace-terminator`、
   `privilege=root`、`kernel_iface=utunN`、`endpoint_hits`、`raw_sample_count`、真实 `exit_code`。
7. 每条命令留真实 exit code（含被信号终止的负值，像你们现在做的那样）。
8. `/tmp` 不可作为唯一产物目录（若将来走"改 boot-args + 重启"的路线，`/tmp` 会被清空）。

## 5. 我这边已提供的前置证据

- Next 的 Rust 核 `-tun-selftest` 在**本机**报 `open failed: Operation not permitted … requires root`
  → 说明**建 utun 的代码路径存在且走到了 open**，唯一缺的是 root ✓
- Legacy 的 Rust 核里已有 `utun` 抽象（F2 阶段做的）✓
- 本机 utun 机制可用：`ifconfig -l` 里有 4 个 utun，当前路由表 0 条 utun 路由 ✓
- **我尚未亲自用 sudo 实测**"本机能建 utun"。若要这一格证据，给我一句许可，
  我用 `sudo <shadowcore> -tun-selftest` 跑约 30 秒并把前后路由快照贴出来
  （Next 的二进制需在 `/tmp` 现编，约 2 分钟，跑完即删）。

## 6. 不建议的做法

- 用 `amfi_get_out_of_my_way=1` 只为"验证可行性"：**重启 + 全机放宽 AMFI**，且会清 `/tmp`；
  仅在"必须要 `native_packet_tunnel` 这个标签"时才值得。
- 把 utun 结果写成 `native_packet_tunnel`：标签一错，整张表就废了。
- 把默认路由指向 utun：会切断宿主/VM 自身网络，且容易在异常退出后留下坏路由。
