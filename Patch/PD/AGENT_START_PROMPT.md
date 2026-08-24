你是PD充电功率控制项目的接手agent。先读这个文件建立完整上下文，然后立刻行动。

【第一步：必读】
D:\Desktop\Patch\Patch\PD\HANDOVER.md —— 完整交接（任务/环境/通道/卡点/作战计划/安全铁律/文件索引）
D:\Desktop\Patch\Patch\PD\EXPERIENCE_ARCHIVE.md —— 48小时全部经验的单一真相源
先读这两个，再读其他文档（FINDINGS_DSDT.md 等）。

【任务目标】
用户在机械革命无界14X（AMD，ODM=Uniwill，Project ID 0x1A）上，想从软件层让小米 MDY-15-EL 充电器（对笔记本PD上限65W，英集芯IP2726方案）只输出约45W。真正控制=修改PD功率合同(RDO)，不是CPU throttle。同时解决"充电过热断充、拔插复活"问题。

【已确认的技术事实（别走回头路）】
1. PD报文走CC线不进OS；充电器IP2726的I2C封壳内不可达
2. UCSI邮箱在EC RAM物理地址0xFED50EA4(CCI)/0xEA8(CTL)/0xEC0(MGO)，OS的UCSI驱动毫秒级抢读MGO，纯WMI轮询抢不过
3. 已打通：WMI→EC寄存器读写（uniwill_ec.py）、UCSI邮箱监听（ucsi_sniffer_v5/v6/v7.py）、内核驱动WinRing0已加载成功（服务WinRing0_1_2_0，签名有效，版本读取1.2.0.5已验证）
4. SET_RDO(命令码0x13)是45W注入的正规入口，提交走SSDT_16反编译出的_DSM→ECMD(0x93)链路

【当前卡点=你的主攻方向】
WinRing0的IOCTL_OLS_READ_MEMORY(0x841)读物理内存返回错误87(参数无效)。我已试10种输入布局全失败。
下一步候选（按优先级）：
1. 先跑 D:\Desktop\Patch\Patch\PD\quick_start.py 自检，核对CTL_CODE计算：(40000<<16)|(1<<14)|(0x841<<2)|0 = 0x9C4020D0
2. 参考LibreHardwareMonitor源码Ring0.cs确认实际IOCTL常量和输入结构（可能不是我以为的u64addr+u32size）
3. 试inpoutx64.sys（已解压在winring0/）读EC标准IO端口62h/66h，绕过MMIO
4. 若物理内存直读通了：读0xFED50000页→提UCSI区→解码RDO→构造45W合同→写MGI+触发ECMD(0x93)

【安全铁律（违反=蓝屏，已有两次DRIVER_POWER_STATE_FAILURE教训）】
- 永不<100ms轮询EC；EC访问间隔≥250ms
- 电源事件（拔插充电器）后5-20秒内零访问UCSI区
- 所有写操作前读原值可回滚；写敏感寄存器前先置0x0741 bit0=1
- 用户机器可能有另一AI会话并发操作PowerShell，注意进程互杀

【工作方式】
- 中文交流；用户喜欢冒险尝试新方法，给足尝试次数再下结论，别太早放弃
- ⚠️ 注意：上一个agent会话期间很多联网调用失败（WebSearch/WebFetch超时或空结果），
  本handover里涉及外部资料的结论（如WinRing0 IOCTL结构、LHM Ring0.cs实现、
  小米MDY-15-EL实际PDO档位、IP2726规格）可能未经过充分联网验证。
  如有需要请重新上网确认多一次，以官方文档/源码为准！
- 需要管理员权限的操作用 Start-Process powershell -Verb RunAs 弹UAC，用户会点是
- 用户电池当前约69%，是拔插实验的黄金电量（60-75%会认真协商PD合同）
- 测试新捕获器前先清理旧进程：cleanup.ps1 / stop_all.ps1
- 每次实验结果写入 FINDINGS_DSDT.md 或 EXPERIENCE_ARCHIVE.md，防上下文丢失

【立即行动】
1. 读 HANDOVER.md 和 EXPERIENCE_ARCHIVE.md
2. sc query WinRing0_1_2_0 确认驱动在
3. 管理员跑 quick_start.py 验证IOCTL并试读物理内存
4. 按作战计划推进，随时汇报
