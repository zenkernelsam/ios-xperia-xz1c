#!/bin/bash
#
# 作者: ciscohe
# 变更说明: 由"只装同步服务"升级为"同步 + 本地 DNS"两个守护进程。
#           新增原因: 飞牛同步是 Rust 程序, 自带 hickory-resolver, 只读 /etc/resolv.conf
#           去发单播 DNS 查询, 完全不看 /etc/hosts, 所以必须由本机在 127.0.0.1:53 上
#           权威回答 oes.local, 其余域名原样转发上游(默认沿用原来的 8.8.8.8)。
# 风险说明: 需要 root; 会写 /etc/hosts 托管块、装两个系统级 LaunchDaemon、
#           并把网络服务的 DNS 改为 "127.0.0.1 原上游"(是否生效可随时还原)。
#           卸载方法见本文件末尾注释。
#
# 用法: sudo bash install.sh
#
set -euo pipefail

SYNC_LABEL="com.ciscohe.oes-local-sync"
DNS_LABEL="com.ciscohe.oes-local-dns"
SOURCE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SYNC_BIN="/usr/local/bin/oes_local_sync.py"
DNS_BIN="/usr/local/bin/oes_local_dns.py"
UPSTREAM_FILE="/usr/local/etc/oes-local-dns.upstream"
SYNC_LOG="/var/log/oes-local-sync.log"
DNS_LOG="/var/log/oes-local-dns.log"

if [ "$(id -u)" -ne 0 ]; then
    echo "需要 root 权限, 请用: sudo bash install.sh" >&2
    exit 1
fi

# 自动找出当前启用的网络服务名(本机为 Ethernet)
SERVICE="$(networksetup -listallnetworkservices | tail -n +2 | grep -v '^\*' | head -1 || true)"
if [ -z "${SERVICE}" ]; then
    echo "找不到可用的网络服务, 中止" >&2
    exit 1
fi
echo "网络服务: ${SERVICE}"

# 记录原有上游(去掉可能已存在的 127.0.0.1), 作为本地 DNS 的转发目标与备用 DNS
UPSTREAMS="$(networksetup -getdnsservers "${SERVICE}" 2>/dev/null \
    | grep -E '^[0-9a-fA-F:.]+$' | grep -v '^127\.0\.0\.1$' | tr '\n' ' ' || true)"
UPSTREAMS="${UPSTREAMS:-8.8.8.8}"
FIRST_UPSTREAM="$(echo "${UPSTREAMS}" | awk '{print $1}')"
echo "原上游 DNS: ${UPSTREAMS}"

# ---- 1) 安装文件 ----
install -d -m 755 /usr/local/bin /usr/local/etc
install -m 755 "${SOURCE_DIR}/oes_local_sync.py" "${SYNC_BIN}"
install -m 755 "${SOURCE_DIR}/oes_local_dns.py"  "${DNS_BIN}"
install -m 644 -o root -g wheel "${SOURCE_DIR}/${SYNC_LABEL}.plist" "/Library/LaunchDaemons/${SYNC_LABEL}.plist"
install -m 644 -o root -g wheel "${SOURCE_DIR}/${DNS_LABEL}.plist"  "/Library/LaunchDaemons/${DNS_LABEL}.plist"
printf '%s\n' "${FIRST_UPSTREAM}" > "${UPSTREAM_FILE}"
chmod 644 "${UPSTREAM_FILE}"

# 日志文件先建好, 避免首次写入时路径异常
install -m 644 -o root -g wheel /dev/null "${SYNC_LOG}"
install -m 644 -o root -g wheel /dev/null "${DNS_LOG}"

# ---- 2) 先起同步服务, 等它把 NAS 地址写出来 ----
launchctl bootout "system/${SYNC_LABEL}" 2>/dev/null || true
launchctl bootstrap system "/Library/LaunchDaemons/${SYNC_LABEL}.plist"
launchctl kickstart -k "system/${SYNC_LABEL}"

# 首轮发现要跑 mDNS 扫描(约 5 秒), 用轮询等待而不是固定 sleep, 否则自检会读到写入前的状态
for _ in $(seq 1 30); do
    grep -q ">>> oes-local-sync >>>" /etc/hosts 2>/dev/null && break
    sleep 2
done

echo
echo "==== 自检 1/5: /etc/hosts 托管块 ===="
grep -A3 ">>> oes-local-sync >>>" /etc/hosts || echo "(尚未写入, 请看 ${SYNC_LOG})"

# ---- 3) 再起本地 DNS(必须在改系统 DNS 之前确认它能作答) ----
launchctl bootout "system/${DNS_LABEL}" 2>/dev/null || true
launchctl bootstrap system "/Library/LaunchDaemons/${DNS_LABEL}.plist"
launchctl kickstart -k "system/${DNS_LABEL}"
sleep 2

echo
echo "==== 自检 2/5: 本地 DNS 应答 oes.local(必须 status: NOERROR) ===="
# 不能用 dig +short 验收: 它不检查 RCODE, 会把 FORMERR 当成成功(曾因此漏掉一个致命 bug)。
LOCAL_REPLY="$(dig +time=2 +tries=1 @127.0.0.1 oes.local 2>/dev/null || true)"
LOCAL_STATUS="$(echo "${LOCAL_REPLY}" | sed -n 's/.*status: \([A-Z]*\).*/\1/p' | head -1)"
LOCAL_ANSWER="$(echo "${LOCAL_REPLY}" | sed -n '/ANSWER SECTION/,/^$/p' | grep -E '^oes\.local' | awk '{print $NF}' | head -1)"
if [ "${LOCAL_STATUS}" != "NOERROR" ] || [ -z "${LOCAL_ANSWER}" ]; then
    echo "本地 DNS 应答异常(status=${LOCAL_STATUS:-空}, answer=${LOCAL_ANSWER:-空}), 已中止且未修改系统 DNS, 请看 ${DNS_LOG}" >&2
    exit 1
fi
echo "127.0.0.1:53 -> oes.local = ${LOCAL_ANSWER} (status: ${LOCAL_STATUS})"

# DoH 黑洞必须生效, 否则飞牛同步会一直走 DoH 解析而轮不到本地名字
BLACKHOLE_ANSWER="$(dig +time=2 +tries=1 @127.0.0.1 dns.alidns.com +short 2>/dev/null | head -1 || true)"
if [ "${BLACKHOLE_ANSWER}" != "127.0.0.1" ]; then
    echo "警告: DoH 端点黑洞未生效(得到 ${BLACKHOLE_ANSWER:-空}), 飞牛同步可能仍走 DoH 而解析不到本地名字" >&2
else
    echo "dns.alidns.com -> 127.0.0.1 (DoH 黑洞生效)"
fi

echo
echo "==== 自检 3/5: 本地 DNS 转发公网域名是否正常 ===="
dig +time=3 +tries=1 @127.0.0.1 www.apple.com +short 2>/dev/null | head -3 \
    || echo "(转发异常, 请看 ${DNS_LOG})"

# ---- 4) 把系统 DNS 指向本地, 原上游保留为备用 ----
networksetup -setdnsservers "${SERVICE}" 127.0.0.1 ${UPSTREAMS}

echo
echo "==== 自检 4/5: 网络服务 DNS 与 /etc/resolv.conf ===="
networksetup -getdnsservers "${SERVICE}"
grep -m1 '^nameserver' /etc/resolv.conf || true

echo
echo "==== 自检 5/5: 系统双栈解析耗时(应 < 0.5s) ===="
python3 - <<'PYEOF'
import socket, time
t = time.time()
try:
    socket.getaddrinfo("oes.local", 5666)
except Exception as error:
    print("解析失败:", error)
print("getaddrinfo(AF_UNSPEC) = %.2f s" % (time.time() - t))
PYEOF

echo
echo "==== 最近日志 ===="
tail -n 6 "${SYNC_LOG}" 2>/dev/null || true
tail -n 6 "${DNS_LOG}" 2>/dev/null || true
echo
echo "安装完成。常用命令:"
echo "  强制重扫 NAS : sudo python3 ${SYNC_BIN} --force-scan"
echo "  查看状态     : sudo python3 ${SYNC_BIN} --status"
echo "  同步服务日志 : tail -f ${SYNC_LOG}"
echo "  本地 DNS 日志: tail -f ${DNS_LOG}"
echo "  验证解析     : dig @127.0.0.1 oes.local +short"
echo
# 卸载(需要 root):
#   sudo launchctl bootout system/com.ciscohe.oes-local-dns
#   sudo launchctl bootout system/com.ciscohe.oes-local-sync
#   sudo rm -f /Library/LaunchDaemons/com.ciscohe.oes-local-{dns,sync}.plist
#   sudo rm -f /usr/local/bin/oes_local_{dns,sync}.py /usr/local/etc/oes-local-dns.upstream
#   sudo rm -f /var/db/oes-local-sync.state
#   sudo sed -i '' '/# >>> oes-local-sync >>>/,/# <<< oes-local-sync <<</d' /etc/hosts
#   建议把 DNS 还原: sudo networksetup -setdnsservers "Ethernet" 8.8.8.8
#   (若原本走 DHCP 自动获取, 用: sudo networksetup -setdnsservers "Ethernet" Empty)
