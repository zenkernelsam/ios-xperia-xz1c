# 明日实验计划：低电量冷启动 RDO 捕获
# 目标: 抓到 EC 与小米头的完整 PD 协商报文(148B GET_CONNECTOR_STATUS 应答)
#       从中解码当前 RDO 合同 → 为 45W 注入做准备

## 前置准备（明天开机后）
1. 把电池用到 ~60%（正常使用放电即可，或拔电用）
2. 确认 PD 文件夹在 D:\Desktop\Patch\Patch\PD\
3. 关闭其他 AI 会话的 PowerShell（避免进程互杀+资源竞争）

## 实验流程
### Step 1 - 布防（插电前！）
管理员 PowerShell 执行:
```
cd /d D:\Desktop\Patch\Patch\PD
del v5_capture.csv _v5_stream.txt _v5_err.txt 2>nul
powershell -NoProfile -Command "Start-Process powershell -Verb RunAs -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-File','D:\Desktop\Patch\Patch\PD\run_v5_admin.ps1' -WindowStyle Hidden"
```
(UAC 点是, 等 10 秒确认 _v5_stream.txt 出现 "[v5] SAFE mode")

### Step 2 - 冷启动协商（关键动作）
- **拔掉充电头**
- 等 30 秒（让 EC 彻底 forget 上次的合同）
- **插回充电头** —— 此刻 EC 必须从头协商，148B 大包必然出现！

### Step 3 - 补刀采样（可选，增加碎片）
- 再做 2-3 次拔插，间隔 40 秒
- 注意: 若电量已 >80% 且接近满，EC 可能再次偷懒 → 所以 60% 是黄金电量

### Step 4 - 收工分析
等 12 分钟窗口结束（或手动 Stop-Process python），然后让 AI 分析:
- v5_capture.csv 里找 "MGO-FRAG" 行 = 抢到的应答碎片
- 找 "BIG" / "len=148" 相关行 = 大包信号
- CCI 的 len 字段会告诉我们应答总长度

## 预期产出
RDO 合同格式形如:
  RDO=0x????????: PDO#N, XXV/XXmA
知道当前合同 + PDO 表(5V3A/9V3A/15V3A/20V3.25A)后,
45W 注入方案 = 构造 Request 20V@2.25A (或15V@3A) 的 RDO

## 安全红线（已验证的教训）
- ❌ 禁止 <100ms 轮询 EC (蓝屏元凶)
- ❌ 拔插前后 20 秒内不碰 UCSI 邮箱 (v5 自动处理)
- ✅ v5 参数 (250ms + 20s退避) 已实测安全
