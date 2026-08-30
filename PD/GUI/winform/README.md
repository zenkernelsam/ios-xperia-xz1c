# 无界14X 电池助手

这是面向机械革命无界14X（MECHREVO WUJIE14XA / AMD 8845HS）的 C# WinForms 前端。
底层协议和寄存器含义以项目中的 `GUI_PLAN.md`、`GUI_PLAN_TRAPS.md`、
`AI万能字典.md` 及其引用的实测脚本为准。

## 安全边界

- `0x800` 以上地址只能通过已完成独立对拍的 WinRing0 + I2EC 访问；ACPIDriver 不会被用于高地址。
- 启动时必须用 RSOC、`0x07B9` 和 SPCTRL1 多次采样完成 I2EC 自校验；失败时高地址写入锁定。
- EC 访问由单一实例内的访问锁和写队列串行化，最小节流间隔为 250ms。
- 控制写入遵循 READ → JUDGE → WRITE → WAIT → VERIFY；`0x0742`、`0x0768`、`0x0490`、
  `0x07CC`、`0x0802`、`0x0834`、`0x087F` 和未启用 FlexiCharge 的下限槽均不会被普通接口写入。
- `0x07A6`、`0x0767`、`0x0741`、`0x0727` 只能由专用 RMW 流程更新；`0x0522/0x0832/0x0836`
  及其字节不会接受裸写，必须组成完整电压杠杆事务。
- 充电上限只能走已验证的两步事务：`0x07B9 = 目标值`，随后保持 `0x07C3 = 0x04`，
  并回读 gate；不能单独调用寄存器写入。
- 45W 功率守护使用 I2EC 电压杠杆，默认 45W / 2W 滞回 / 250ms；退出时只在确认没有
  原生充电上限 gate 的情况下恢复正常电压，避免覆盖 EC 自主停充。
- 检测到 `GCUService`、`GCUBridge`、`OSDTpDetect` 或其它 EC 工具时，应用锁定控制并提示用户。
  不要让本工具与厂商控制中心、Python 守护脚本或其它 EC 工具同时运行。
- 电源拔插后的 10 秒冷却期间不访问 EC；若已保存充电上限，适配器重新稳定在线后会再次
  通过同一两步事务检查并恢复 gate。
- WinRing0 属于高权限内核驱动，使用前请评估其本地攻击面（包括公开记录的 CVE-2020-14979），
  并确认安全软件对驱动文件的处理符合你的安全策略。

本项目不会在普通诊断命令中执行 EC 写入。`diagnostics`、`backend-verify` 和 `safety-check`
在检测到并发控制器时会停止，避免污染 I2EC 状态。

## 启动方式（重要）

| 场景 | 行为 |
|---|---|
| 双击/正常启动 | UAC 自动请求管理员权限（app.manifest `requireAdministrator`） |
| 服务未加载（如刚重启） | 自动从内嵌资源释放 `WinRing0x64.sys` 到 `%LOCALAPPDATA%\Wujie14XBatteryHelper\drivers`，`sc create/start WinRing0_1_2_0` 后继续初始化，无需手动跑 install 脚本 |
| 检测到 GCUService/GCUBridge/OSDTpDetect 等占用 EC | **不再锁死**：状态栏黄色警告并列出进程名，继续运行——I2EC 自校验通过即共存可用（字典实测：守护脚本与机械革命控制中心共存正常工作）；自校验失败才会锁定高地址功能 |
| `winform.exe --debug` | 额外弹出控制台窗口滚动显示日志（CONOUT$ 重绑，WinExe 必需）；**文件日志无条件常开**：`%LOCALAPPDATA%\Wujie14XBatteryHelper\debug.log` |
| 窗口观感 | 物理像素固定 700×760（复刻 Wise 的 DPI 虚拟化行为），任何系统缩放下观感一致 |

## 构建与验证

```powershell
dotnet build .\winform.csproj -c Release --no-restore
dotnet build ..\tools\Snapshot\Snapshot.csproj -c Release --no-restore
# 诊断命令也需要提权（manifest），失败时请用管理员 PowerShell：
dotnet run --project .\winform.csproj -c Release --no-build -- diagnostics
dotnet run --project .\winform.csproj -c Release --no-build -- safety-check
dotnet run --project ..\tools\Snapshot\Snapshot.csproj -c Release --no-build -- .\ui_snapshot.png
dotnet publish .\winform.csproj -c Release -r win-x64 --self-contained true `
  -p:PublishAot=false -p:Trimming=false -o ..\publish
```

快照工具只创建离屏控件，不启动主窗口，也不访问 EC。`verify_rect.py`
用像素采样机器验证"按钮是矩形不是胶囊"（胶囊在角落采样点必为背景色）。

当前发布配置明确保持 `PublishAot=false`、`Trimming=false`：WinForms 的裁剪/NativeAOT 支持受
当前 .NET SDK 限制，先以可验证的非裁剪自包含发布保证运行正确性；不应通过强行开启裁剪绕过安全门。
