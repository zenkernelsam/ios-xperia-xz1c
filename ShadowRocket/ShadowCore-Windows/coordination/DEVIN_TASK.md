# 当前工作包：W3 — Windows TUN 真实收发与系统集成

task_id: W3-001
owner: Devin
branch: main
status: ASSIGNED
review_reference: R007

## 阶段状态

W0/W1/W2 已分别由 R003/R005/R007 通过。当前仅批准 Windows 构建、数据完整性/关闭契约和独立互通量具；真实 Wintun 网卡、系统路由与管理员场景尚未通过。

## 硬约束

唯一可写项目：`C:\Users\Cisco He\Desktop\Git\Patch\ShadowRocket\ShadowCore-Windows`。不得编辑或构建 `../ShadowCore`。工具、DLL、缓存、临时文件放 `.tools`；构建放 `core/target`；日志放 `core/artifacts/W3-001`。

不得修改用户的全局代理、默认路由、防火墙、证书库或永久系统配置。真实网卡实验只能操作明确命名的 Wintun 测试接口和专用测试前缀；每次运行必须保存实验前状态并在成功、失败、Ctrl-C 后恢复。禁止把出站节点重新路由进隧道。

## 本轮目标

验证 Wintun ABI、资源生命周期、socket+device 共同等待、发送背压和真实 Windows TUN 双向收发。免权限项先全部完成；只有确需管理员/DLL 的步骤才请求用户行动。

## 必做

1. 开始时将 `DEVIN_STATUS.md` 标为 `WORKING`，`iteration: W3-001`，`feedback_seen: R007`。
2. 准备项目内、架构匹配的官方 `wintun.dll`，记录来源、版本、SHA-256 和 x64 检查；不得从系统 PATH 隐式加载。DLL/下载缓存留 `.tools`，按部署测试需要复制到隔离的测试输出，不提交二进制。
3. 核对 `tun/wintun.rs` 全部公开 ABI：calling convention、指针/handle 宽度、ring capacity、错误码、LoadLibrary/GetProcAddress 失败诊断；缺导出、错误架构、缺 DLL 均有免权限负向测试。
4. 证明资源顺序：借用 receive packet 在下一次 receive/recv_into/drop 时恰好释放一次；session 在 adapter 前结束；DLL 最后卸载；borrowed read event 永不 CloseHandle；错误/早退路径无双释放或泄漏。
5. 证明发送队列满映射 WouldBlock，调用层保留完整 packet 并在可写/重试后发送；不得静默丢包或忙等。
6. 复核 Windows `DeviceWait`：真实 socket READ/WRITE/CLOSE 与 Wintun/manual event 共同等待；注册、Reset、解除、重复 pass、wait failure、FD_CLOSE、POLLNVAL 都有定向测试，不丢唤醒、不无限空转。
7. `-tun-selftest` 必须是 Windows 专用、可恢复、目标明确的测试步骤；配置命令、ping 参数、接口名、地址/前缀和恢复动作逐项记录。不得调用 Unix `ifconfig`/ping 参数。
8. 在管理员条件可用时运行真实 Wintun：host→TUN、TUN→host、至少双向多包、最大允许 packet、队列背压/恢复、进程退出后接口/session 清理。记录命令、退出码、接口前后状态和日志。
9. 如果当前会话没有管理员权限或合法 Wintun DLL：不要伪造 PASS。完成全部免权限项，生成项目内可审查的单次管理员验证脚本/说明，状态标 `BLOCKED`，明确用户只需执行的命令和预期恢复；不得要求关闭安全控制或改全局网络。
10. 运行 probe，写准确 candidate HEAD/fingerprint；READY/BLOCKED 后保持源码稳定。

## 验收条件

- DLL 来源/哈希/架构与加载诊断可复核；运行时加载路径不受 DLL search hijack。
- packet/session/adapter/event/module 生命周期和错误路径有定向测试。
- socket+event 共同等待及背压无丢包、无阻塞翻转、无忙等。
- 真网卡双向收发实际执行并恢复系统状态；若受权限阻塞，只有该项保持未验证且用户步骤具体、安全、可恢复。
- 所有命令、exit code、执行数量、日志与未验证项写入 `DEVIN_STATUS.md` 和 `core/artifacts/W3-001/`。

## 范围

只处理 Windows TUN/Wintun、共同等待和系统集成验证。不得顺手新增协议、规则、DNS 功能或性能优化；benchmark 留 W4。

## 交付

按 ABI、生命周期、等待、背压、真实网卡五部分列证据。READY 时保持候选稳定等待审核；BLOCKED 时也必须提供已完成免权限结果、唯一阻塞和用户可执行步骤。
