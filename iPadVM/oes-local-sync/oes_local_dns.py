#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
oes_local_dns.py

作者: ciscohe
创建: 2026-09-17

目的:
  给虚拟机提供一个小型的本地 DNS 服务(127.0.0.1:53), 专门回答 NAS 的名字, 其余域名
  原样转发给上游解析器。用于解决"应用自带 DNS 解析器, 不读 /etc/hosts"的问题。

背景与设计原因(重要):
  1. 飞牛同步(com.fn-sync-client.app)是 Rust 程序, 内核里带了 hickory-resolver, 它自己
     读 /etc/resolv.conf 去发单播 DNS 查询, 并不会走系统解析器, 所以 /etc/hosts 里
     写的 oes.local 对它完全无效。
  2. 本机 /etc/resolv.conf 只有 nameserver 8.8.8.8, 拿 .local 去问公网 DNS 必然
     NXDOMAIN, 应用就报"域名无法解析"。
  3. 局域网里没有任何设备能回答 oes.local(NAS 未开 53, 路由器返回 NXDOMAIN), 所以
     只能由本机自己充当这个解析器。
  4. 上游必须保留: 本服务对不认识的域名一律原样转发, 避免改坏正常上网。

风险说明:
  - 监听 127.0.0.1:53 并会被写入系统 DNS 列表(见 install.sh), 若本服务异常会导致
    解析变慢; 因此 install.sh 会把原上游(如 8.8.8.8)保留为备用 DNS。
  - ensureResolvConf() 会改写自动生成的 /etc/resolv.conf, 只做"补一条首选 nameserver"
    的动作, 不会删除原有条目。

变更记录:
  2026-09-17 ciscohe 首次实现: 本地权威应答 oes.local/oes/oes.lan + UDP/TCP 转发上游
               + resolv.conf 首选条目守护。
  2026-09-17 ciscohe 补充 mDNS(5353) 应答: 实测飞牛同步把 .local 后缀单独交给 mDNS 组播
               解析(它自己持有 5353 套接字), 组播在 NAT 下出不去, 单播 DNS 收不到查询,
               因此必须在 5353 上直接应答它的组播查询, .local 才能在应用内生效。
  2026-09-20 ciscohe 增加 DoH 端点黑洞: 由符号表与字符串定位到 sync_resolver.rs, 该应用先用
               DoH 问 dns.alidns.com、仅失败才回退系统 DNS, 而阿里 DoH 对本地名字会正常返回
               NXDOMAIN(算成功应答)故永不回退。把该域名解析到 127.0.0.1 以逼它回退。
  2026-09-20 ciscohe 修复致命缺陷: RD 位提取错误(将 1 直接或入 flags)导致应答 RCODE 被置为
               1(FORMERR), 所有客户端都会丢弃本服务应答并改问 8.8.8.8 得 NXDomain, 使
               oes.local 永远解析不到, DoH 黑洞也连带失效。排查教训: 不能用 dig +short 验收,
               必须看 status 字段。
"""

import argparse
import re
import socket
import struct
import subprocess
import sys
import threading
import time
from datetime import datetime

# ---------------- 配置 ----------------

LISTEN_HOST = "127.0.0.1"
LISTEN_PORT = 53

# 上游解析器; 正常由 install.sh 写入下面的文件, 拿不到时用这个兜底。
DEFAULT_UPSTREAM = "8.8.8.8"
UPSTREAM_FILE = "/usr/local/etc/oes-local-dns.upstream"

# NAS 地址来源: 同步服务写的状态文件, 以及 /etc/hosts 托管块。
SYNC_STATE_PATH = "/var/db/oes-local-sync.state"
HOSTS_PATH = "/etc/hosts"
RESOLV_CONF = "/etc/resolv.conf"

# 本服务负责权威回答的名字(末尾带根点)。多给两个别名, 以防某些解析器拒绝对 .local
# 走单播 DNS —— 那种情况下可以改用别名注册。
ZONE = {"oes.local.", "oes.", "oes.lan."}

# 需要打到黑洞的名字: 飞牛同步的 DoH 端点。该应用仅在 DoH 失败时才回退系统 DNS, 而阿里
# DoH 对本地名字会正常返回 NXDOMAIN(算成功应答), 于是永不回退。把这个域名解析到本机,
# 连接会立即被拒 → DoH 判定失败 → 回退到系统解析(读 /etc/hosts)。
# 在这里一并兜底, 是防止应用改用 127.0.0.1:53 查这个域名时被我们转发到上游拿到真地址。
BLACKHOLE = {"dns.alidns.com."}
BLACKHOLE_IP = "127.0.0.1"

# 记录 TTL 故意取短值, 让 NAS 换 IP 后能快速生效。
RECORD_TTL = 30

# 转发上游的超时(秒)。
FORWARD_TIMEOUT = 3.0

# mDNS(5353) 应答参数。
# 必需原因: 飞牛同步把 .local 后缀单独交给 mDNS 组播解析(它自己持有 5353 套接字), 而组播
# 在 NAT 下出不去, 因此 127.0.0.1:53 的单播 DNS 永远收不到这个查询。只能由本机在 5353 上
# 直接应答它的组播查询, 才能让 oes.local 在应用内原生生效。
MDNS_GROUP = "224.0.0.251"
MDNS_PORT = 5353
MDNS_TTL = 120

# resolv.conf 守护间隔(秒)。
RESOLV_GUARD_INTERVAL = 60

QUIET = False


def log(message):
    if QUIET:
        return
    stamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    print("[%s] %s" % (stamp, message), flush=True)


# ---------------- NAS 地址与上游 ----------------

def loadUpstream():
    try:
        with open(UPSTREAM_FILE, "r", encoding="utf-8") as handle:
            value = handle.read().strip()
        if value:
            return value
    except OSError:
        pass
    return DEFAULT_UPSTREAM


def knownIp():
    """取出当前已知的 NAS 地址: 优先状态文件, 其次 /etc/hosts 托管块。"""
    try:
        with open(SYNC_STATE_PATH, "r", encoding="utf-8") as handle:
            parts = handle.read().strip().split("\t")
        if parts and parts[0]:
            return parts[0]
    except OSError:
        pass
    try:
        with open(HOSTS_PATH, "r", encoding="utf-8", errors="ignore") as handle:
            content = handle.read()
    except OSError:
        return None
    matched = re.search(r"^\s*(\d+\.\d+\.\d+\.\d+)\s+oes\.local\s*$", content, re.M)
    return matched.group(1) if matched else None


# ---------------- DNS 报文处理 ----------------

def readNameRaw(data, offset):
    """读取域名原文, 返回 (原始字节, 结束下标); 兼容压缩指针。"""
    start = offset
    while offset < len(data):
        length = data[offset]
        if length == 0:
            offset += 1
            break
        if length & 0xC0 == 0xC0:
            offset += 2
            break
        offset += 1 + length
    return data[start:offset], offset


def decodeName(rawName):
    labels = []
    offset = 0
    while offset < len(rawName):
        length = rawName[offset]
        if length == 0 or length & 0xC0 == 0xC0:
            break
        offset += 1
        labels.append(rawName[offset:offset + length].decode("utf-8", "ignore"))
        offset += length
    return ".".join(labels).lower() + "."


def buildAnswer(query, question, qtype, ip):
    """按查询构造权威应答(A 用真实 IPv4, AAAA 用 v4-mapped)。"""
    queryId = query[0:2]
    # RD 是标志字的第 8 位, 标志值 0x0100, 在字节流里落在 query[2] 的最低位上。
    # 切勿把 query[2] & 0x01 的结果(值 1) 直接或进 flags —— 那会覆盖 RCODE 低 4 位,
    # 把应答变成 RCODE=1(FORMERR), 客户端会全部丢弃并转问下一个 NS(实测就是 8.8.8.8),
    # 导致本地名字永远解析不到。曾因此隐性失败很久, 不要再改回去。
    recursionDesired = 0x0100 if (query[2] & 0x01) else 0
    # QR | AA | RA | 原样回显 RD
    flags = 0x8000 | 0x0400 | 0x0080 | recursionDesired
    answers = b""
    if qtype == 1:
        rdata = socket.inet_aton(ip)
        answers = b"\xc0\x0c" + struct.pack("!HHIH", 1, 1, RECORD_TTL, 4) + rdata
    elif qtype == 28:
        rdata = socket.inet_pton(socket.AF_INET6, "::ffff:" + ip)
        answers = b"\xc0\x0c" + struct.pack("!HHIH", 28, 1, RECORD_TTL, 16) + rdata
    header = queryId + struct.pack("!HHHHH", flags, 1, 1 if answers else 0, 0, 0)
    return header + question + answers


def buildServfail(query, question):
    queryId = query[0:2]
    return queryId + struct.pack("!HHHHH", 0x8182, 1, 0, 0, 0) + question


def recvAll(sock, length):
    chunks = b""
    while len(chunks) < length:
        piece = sock.recv(length - len(chunks))
        if not piece:
            return None
        chunks += piece
    return chunks


def forward(query, overTcp):
    """不认识的域名原样转发给上游, 保证正常上网不受影响。"""
    upstream = loadUpstream()
    try:
        if overTcp:
            with socket.create_connection((upstream, 53), timeout=FORWARD_TIMEOUT) as sock:
                sock.sendall(struct.pack("!H", len(query)) + query)
                head = recvAll(sock, 2)
                if not head:
                    return None
                length = struct.unpack("!H", head)[0]
                return recvAll(sock, length)
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.settimeout(FORWARD_TIMEOUT)
        try:
            sock.sendto(query, (upstream, 53))
            data, _addr = sock.recvfrom(4096)
            return data
        finally:
            sock.close()
    except Exception as error:
        log("转发上游 %s 失败: %s" % (upstream, error))
        return None


def resolveTarget(name):
    """返回本服务应权威回答的地址; 不属于本服务管辖的名字返回 None。"""
    if name in ZONE:
        return knownIp()
    if name in BLACKHOLE:
        return BLACKHOLE_IP
    return None


def handle(query, overTcp):
    if len(query) < 12:
        return None
    try:
        rawName, offset = readNameRaw(query, 12)
    except Exception:
        return None
    if offset + 4 > len(query):
        return None
    question = query[12:offset + 4]
    qtype = struct.unpack("!H", query[offset:offset + 2])[0]
    name = decodeName(rawName)

    target = resolveTarget(name)
    if target is not None:
        return buildAnswer(query, question, qtype, target)
    if name in ZONE or name in BLACKHOLE:
        log("收到 %s 查询但暂无 NAS 地址, 回 SERVFAIL" % name)
        return buildServfail(query, question)
    return forward(query, overTcp)


# ---------------- 服务端 ----------------

def serveUdp():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.bind((LISTEN_HOST, LISTEN_PORT))
    log("UDP %s:%d 监听中(权威区 %s)" % (LISTEN_HOST, LISTEN_PORT, ",".join(sorted(ZONE))))
    while True:
        try:
            data, addr = sock.recvfrom(4096)
        except OSError:
            continue
        threading.Thread(target=udpWorker, args=(sock, data, addr), daemon=True).start()


def udpWorker(sock, data, addr):
    reply = handle(data, False)
    if reply:
        try:
            sock.sendto(reply, addr)
        except OSError:
            pass


def serveTcp():
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.bind((LISTEN_HOST, LISTEN_PORT))
    sock.listen(32)
    log("TCP %s:%d 监听中" % (LISTEN_HOST, LISTEN_PORT))
    while True:
        try:
            conn, _addr = sock.accept()
        except OSError:
            continue
        threading.Thread(target=tcpWorker, args=(conn,), daemon=True).start()


def tcpWorker(conn):
    try:
        conn.settimeout(5)
        head = recvAll(conn, 2)
        if not head:
            return
        length = struct.unpack("!H", head)[0]
        query = recvAll(conn, length)
        if not query:
            return
        reply = handle(query, True)
        if reply:
            conn.sendall(struct.pack("!H", len(reply)) + reply)
    except Exception:
        pass
    finally:
        conn.close()


# ---------------- mDNS(5353) 应答 ----------------

def ipv4InterfaceAddrs():
    """列出本机各网卡的 IPv4 地址, 用于逐个加入组播组(多网卡时更稳)。"""
    addresses = []
    try:
        output = subprocess.run(["/sbin/ifconfig"], stdout=subprocess.PIPE,
                                stderr=subprocess.DEVNULL, timeout=5).stdout
    except Exception:
        return addresses
    for line in output.decode("utf-8", "ignore").splitlines():
        stripped = line.strip()
        if stripped.startswith("inet "):
            parts = stripped.split()
            if len(parts) >= 2:
                addresses.append(parts[1])
    return addresses


def buildMdnsAnswer(rawName, qtype, ip, queryId):
    """
    构造 mDNS 应答。
    与单播 DNS 的区别: mDNS 应答不回显问题段(qdcount=0), 名字写全名, 并且 A/AAAA 这类
    唯一记录的 class 要带上 cache-flush 位(0x8000), 否则部分解析器会当普通记录处理。
    """
    recordTypes = []
    if qtype in (1, 255):
        recordTypes.append(1)
    if qtype in (28, 255):
        recordTypes.append(28)

    records = b""
    for recordType in recordTypes:
        if recordType == 1:
            rdata = socket.inet_aton(ip)
        else:
            rdata = socket.inet_pton(socket.AF_INET6, "::ffff:" + ip)
        records += rawName + struct.pack("!HHIH", recordType, 0x8001, MDNS_TTL, len(rdata)) + rdata

    # QR | AA
    header = queryId + struct.pack("!HHHHH", 0x8400, 0, len(recordTypes), 0, 0)
    return header + records


def parseMdnsQuery(data):
    """
    解析 mDNS 查询, 命中本服务负责的名字时返回 (原始名, 查询类型, 是否要求单播应答)。
    要求单播的判据是 QCLASS 里的 QU 位(0x8000)。
    """
    if len(data) < 12:
        return None
    flags = struct.unpack("!H", data[2:4])[0]
    if flags & 0x8000:
        return None  # 这是别人的应答, 忽略
    questionCount = struct.unpack("!H", data[4:6])[0]
    offset = 12
    for _ in range(questionCount):
        rawName, offset = readNameRaw(data, offset)
        if offset + 4 > len(data):
            return None
        qtype, qclass = struct.unpack("!HH", data[offset:offset + 4])
        offset += 4
        if decodeName(rawName) in ZONE:
            return rawName, qtype, bool(qclass & 0x8000)
    return None


def serveMdns():
    """在 5353 上监听组播 mDNS 查询, 并为我们的名字直接作答。"""
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEPORT, 1)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    try:
        sock.bind(("", MDNS_PORT))
    except OSError as error:
        log("mDNS 绑定 %d 失败(可忽略, 仅影响 .local 在应用内解析): %s" % (MDNS_PORT, error))
        return

    memberships = ["0.0.0.0"] + ipv4InterfaceAddrs()
    joined = []
    for address in memberships:
        if address in joined:
            continue
        try:
            sock.setsockopt(socket.IPPROTO_IP, socket.IP_ADD_MEMBERSHIP,
                            socket.inet_aton(MDNS_GROUP) + socket.inet_aton(address))
            joined.append(address)
        except OSError:
            pass
    log("mDNS %s:%d 监听中(已加入组播的接口: %s)" % (MDNS_GROUP, MDNS_PORT, ",".join(joined) or "无"))

    while True:
        try:
            data, addr = sock.recvfrom(4096)
        except OSError:
            continue
        hit = parseMdnsQuery(data)
        if not hit:
            continue
        rawName, qtype, wantsUnicast = hit
        ip = knownIp()
        if not ip:
            continue
        try:
            if wantsUnicast or addr[1] != MDNS_PORT:
                # 传统单播查询: 直接把应答发回查询方端口
                sock.sendto(buildMdnsAnswer(rawName, qtype, ip, data[0:2]), addr)
            else:
                # 标准组播查询: 以组播应答(报文 ID 必须为 0)
                sock.sendto(buildMdnsAnswer(rawName, qtype, ip, b"\x00\x00"),
                            (MDNS_GROUP, MDNS_PORT))
            log("mDNS 已应答 %s (type=%d, 来自 %s:%d)" % (decodeName(rawName), qtype, addr[0], addr[1]))
        except OSError as error:
            log("mDNS 应答发送失败: %s" % error)


# ---------------- resolv.conf 守护 ----------------

def ensureResolvConf():
    """
    保证 /etc/resolv.conf 的第一条 nameserver 是 127.0.0.1。

    原因: 应用自带的解析器只读这个文件, 且只会用第一条 nameserver; 若第一条是 8.8.8.8,
    它对 .local 会直接拿到 NXDOMAIN 并当作最终结果, 不会再来问本服务。
    /etc/resolv.conf 是系统自动生成的, 所以需要周期性补回首选条目。
    """
    try:
        with open(RESOLV_CONF, "r", encoding="utf-8", errors="ignore") as handle:
            lines = handle.read().splitlines()
    except OSError:
        return
    head = [line.strip() for line in lines[:6]]
    if any(line == "nameserver %s" % LISTEN_HOST for line in head):
        return
    remaining = [line for line in lines
                 if not line.strip().startswith("nameserver %s" % LISTEN_HOST)]
    newContent = "nameserver %s\n" % LISTEN_HOST + "\n".join(remaining).lstrip("\n") + "\n"
    try:
        with open(RESOLV_CONF, "w", encoding="utf-8") as handle:
            handle.write(newContent)
        log("已在 %s 顶部补入 nameserver %s" % (RESOLV_CONF, LISTEN_HOST))
    except OSError as error:
        log("改写 %s 失败: %s" % (RESOLV_CONF, error))


def resolvGuardLoop():
    while True:
        ensureResolvConf()
        time.sleep(RESOLV_GUARD_INTERVAL)


# ---------------- 主流程 ----------------

def main():
    global QUIET, LISTEN_PORT
    parser = argparse.ArgumentParser(description="为 oes.local 提供本地权威 DNS 并转发其余查询")
    parser.add_argument("--port", type=int, default=LISTEN_PORT, help="监听端口(默认 53)")
    parser.add_argument("--no-resolv-guard", action="store_true", help="不守护 /etc/resolv.conf")
    parser.add_argument("--no-mdns", action="store_true", help="不在 5353 上应答 mDNS 查询")
    parser.add_argument("--quiet", action="store_true")
    args = parser.parse_args()

    QUIET = args.quiet
    LISTEN_PORT = args.port

    # 首次启动时若还没有 NAS 地址, 主动跑一次同步脚本来补上, 避免开机后一阵子解析失败。
    if knownIp() is None:
        log("暂无 NAS 地址, 先触发一次同步发现")
        try:
            subprocess.run(["/usr/bin/python3", "/usr/local/bin/oes_local_sync.py"],
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=120)
        except Exception as error:
            log("触发同步失败: %s" % error)

    log("启动本地 DNS, 上游 = %s, 当前 NAS 地址 = %s" % (loadUpstream(), knownIp() or "(未知)"))

    if not args.no_resolv_guard:
        threading.Thread(target=resolvGuardLoop, daemon=True).start()

    if not args.no_mdns:
        threading.Thread(target=serveMdns, daemon=True).start()

    threading.Thread(target=serveTcp, daemon=True).start()
    serveUdp()  # 主线程跑 UDP, 阻塞不退出


if __name__ == "__main__":
    sys.exit(main())
