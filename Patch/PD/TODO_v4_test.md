# v4测试待办（回来后按此执行）
# 状态: 脚本已修复, 待实测
#
# 修复内容:
# 1. 双线程COM并发崩溃 => 每线程独立EcChannel实例(COM对象不能跨线程共享)
# 2. COM偶发错误(-2147221008) => safe_read_block 5次重试+通道重建(reconnect)
# 3. uniwill_ec.py 新增 reconnect() 方法, __init__ 复用之
# 4. main() 函数体曾被误删, 已恢复
#
# 回来后的测试流程:
# 1. cd /d D:\Desktop\Patch\Patch\PD
# 2. del v4_capture.csv _v4_stream.txt _v4_err.txt
# 3. powershell -NoProfile -Command "Start-Process powershell -Verb RunAs -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-File','D:\Desktop\Patch\Patch\PD\run_v4_admin.ps1' -WindowStyle Hidden"
#    (UAC点是)
# 4. 等15秒确认 _v4_stream.txt 出现 "[v4] started"
# 5. 拔充电头 -> 10秒 -> 插回 -> 30秒 -> 再拔插一次
# 6. 等8分钟自动结束(或提前看 _v4_stream.txt 尾部)
# 7. 找 "BIG148B" 行 => 完整应答包!
#    其中 DECODE 行会给出 RDO=0x... [PDO#5 20000mV/2250mA] 这样的合同信息
#
# 若再次崩溃: 查看 _v4_err.txt 的堆栈第一行定位线程与行号
