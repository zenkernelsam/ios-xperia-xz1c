#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
oes_local_sync.py

作者: ciscohe
创建: 2026-09-17

目的:
  让运行在虚拟化 NAT 网络下的 macOS 虚拟机(宿主为 iPadOS 的 VirtualMacOniPad)也能通过
  mDNS 名字 oes.local 访问家里的飞牛 NAS, 且 NAS 重启换 IP 后自动跟随。

背景与设计原因(重要):
  1. 虚拟机 en0 拿到的是 Apple VZ 的 NAT 网段 192.168.64.0/24, 网关 192.168.64.1,
     与 NAS 所在的 192.168.68.0/24 不在同一个二层广播域。实测 ping NAS 得到 ttl=63、
     1 跳, 说明是三层路由, 因此 mDNS 组播(224.0.0.251)永远到不了 NAS。
  2. .local 后缀在 macOS 上被 mDNSResponder 独占, 系统只会对它做组播, 既不会交给网络
     设置里的 DNS, 也无法用 /etc/resolver/xxx 劫持到自建 DNS。所以"解析时现扫网段"
     这个思路无法用普通 resolver 实现。
  3. 等价且更稳的做法: 后台主动发现 + 写 /etc/hosts。因为 macOS 解析顺序是
     本地缓存 -> /etc/hosts -> mDNS(.local) -> DNS 服务器, hosts 中的 oes.local 优先命中,
     浏览器与命令行全部生效。
  4. 宿主是 iPadOS, 既装不了 mDNS 反射器(Avahi)，虚拟机也拿不到桥接接口, 因此只能
     在本机内部解决。

风险说明:
  - 本脚本会主动扫描 SUBNETS 配置的网段(并发 TCP 连接 + 单播 mDNS 探测)以定位 NAS,
    只应在自己的内网中使用, 禁止把 SUBNETS 指向非自有网段。
  - 会以 root(LaunchDaemon)身份幂等改写 /etc/hosts 中的托管标记块, 不动其它内容。

变更记录:
  2026-09-17 ciscohe 首次实现: 多级发现(状态缓存 / 现有 hosts / mDNS 组播 / 单播 mDNS
               扫描 / TCP 端口并发扫描) + HTTP 指纹校验 + 幂等维护 /etc/hosts + 刷新 DNS 缓存。
  2026-09-20 ciscohe 增加 DoH 端点黑洞: 由符号表与字符串定位到飞牛同步的 sync_resolver.rs,
               它先用 DoH 问 dns.alidns.com、仅在 DoH 失败时回退系统 DNS, 而阿里 DoH 对本地
               名字会正常返回 NXDOMAIN 故永不回退。将 dns.alidns.com 指向 127.0.0.1 逼其回退。
"""

import argparse
import concurrent.futures
import ipaddress
import re
import socket
import struct
import subprocess
import sys
import time
import urllib.request
from datetime import datetime

# ---------------- 配置 ----------------

# 期望解析到的主机名(mDNS 名)。
HOSTNAME = "oes.local"

# 待扫描的网段列表, 可按需增删。
SUBNETS = ["192.168.68.0/24"]

# NAS 的 Web 端口。
NAS_PORT = 5666

# HTTP 探测超时(秒)。
HTTP_TIMEOUT = 3.0

# NAS 首页标题指纹, 用于把"端口开放"和"确实是这台飞牛 NAS"区分开, 避免误判到别的设备。
FINGERPRINT = "飞牛 fnOS"

# 飞牛同步的加密 DNS(DoH) 端点。
# 该应用实现了一个 reqwest::dns::Resolve, 逻辑是"先用 DoH 问 dns.alidns.com, 只有 DoH 失败
# 才回退到系统 DNS"。而阿里 DoH 对本地名字会正常返回 NXDOMAIN —— 这是成功应答、不算失败,
# 于是它永远不回退, /etc/hosts 与本地 DNS 全部轮不到。把该域名指向 127.0.0.1 让连接立刻被拒,
# 就能逼它回退, 回退时才走系统解析(会读 /etc/hosts)。
DOH_ENDPOINT = "dns.alidns.com"
DOH_BLACKHOLE_IP = "127.0.0.1"

# 系统 hosts 文件与托管标记块。
HOSTS_PATH = "/etc/hosts"
STATE_PATH = "/var/db/oes-local-sync.state"
MARK_BEGIN = "# >>> oes-local-sync >>>"
MARK_END = "# <<< oes-local-sync <<<"

# 单播 mDNS 扫描: 全部包发完后等待应答的时间窗口(秒)。
MDNS_SWEEP_WAIT = 2.5

# 调用系统 dns-sd 做组播解析的等待时间(秒)。
MDNS_CLI_TIMEOUT = 3.0

# TCP 扫描参数。实测不存在的主机会静默超时约 2s, 所以必须高并发, 不能顺序扫。
TCP_SWEEP_TIMEOUT = 1.5
TCP_SWEEP_WORKERS = 64

QUIET = False


def log(message):
    if QUIET:
        return
    stamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    print("[%s] %s" % (stamp, message), flush=True)


# ---------------- 网段展开 ----------------

def iterHosts(subnets):
    """把 CIDR 列表展开成待探测的 IP 迭代器(去掉网络号与广播地址, 自动去重)。"""
    seen = set()
    for cidr in subnets:
        network = ipaddress.ip_network(cidr, strict=False)
        for ip in network.hosts():
            text = str(ip)
            if text in seen:
                continue
            seen.add(text)
            yield text


# ---------------- 身份校验 ----------------

def httpProbe(ip, port, timeout=HTTP_TIMEOUT):
    """请求首页并用标题指纹确认目标确实是那台飞牛 NAS。"""
    url = "http://%s:%d/" % (ip, port)
    try:
        request = urllib.request.Request(url, headers={"User-Agent": "oes-local-sync/1.0"})
        with urllib.request.urlopen(request, timeout=timeout) as response:
            if response.status != 200:
                return False
            body = response.read(65536).decode("utf-8", "ignore")
            return FINGERPRINT in body
    except Exception:
        return False


# ---------------- 状态与现有记录 ----------------

def readState():
    """读取上次成功记录的 IP 与端口, 返回 (ip, port) 或 (None, None)。"""
    try:
        with open(STATE_PATH, "r", encoding="utf-8") as handle:
            parts = handle.read().strip().split("\t")
        if len(parts) >= 2 and parts[0]:
            return parts[0], int(parts[1])
    except (OSError, ValueError):
        pass
    return None, None


def writeState(ip, port):
    try:
        with open(STATE_PATH, "w", encoding="utf-8") as handle:
            handle.write("%s\t%d\t%d\n" % (ip, port, int(time.time())))
    except OSError as error:
        # 非 root 手动运行时写不进去是正常的, 不影响主流程。
        log("写状态文件失败(可忽略): %s" % error)


def readHostsEntry():
    """从 /etc/hosts 里读出 oes.local 当前指向的 IP。"""
    try:
        with open(HOSTS_PATH, "r", encoding="utf-8", errors="ignore") as handle:
            content = handle.read()
    except OSError:
        return None
    pattern = r"^\s*(\d+\.\d+\.\d+\.\d+)\s+%s\s*$" % re.escape(HOSTNAME)
    matched = re.search(pattern, content, re.M)
    return matched.group(1) if matched else None


# ---------------- 发现方式一: mDNS 组播 ----------------

def probeMdnsCli():
    """用系统自带 dns-sd 做一次组播解析。组播可达(例如未来换成桥接)时秒成功。"""
    process = subprocess.Popen(
        ["dns-sd", "-G", "v4", HOSTNAME],
        stdout=subprocess.PIPE,
        stderr=subprocess.DEVNULL,
    )
    try:
        output, _ = process.communicate(timeout=MDNS_CLI_TIMEOUT)
    except subprocess.TimeoutExpired:
        # dns-sd 不会自己退出, 到点主动杀掉再回收已产生的输出。
        process.kill()
        output, _ = process.communicate()
    matched = re.search(r"(\d+\.\d+\.\d+\.\d+)", output.decode("utf-8", "ignore"))
    return matched.group(1) if matched else None


# ---------------- 发现方式二: 单播 mDNS 扫描 ----------------

def buildMdnsQuery(name):
    """手工拼一个 mDNS 查询包; QCLASS 带上 QU 位, 让目标直接以单播回包。"""
    header = struct.pack("!HHHHHH", 0, 0, 1, 0, 0, 0)
    qname = b"".join(bytes([len(part)]) + part.encode("utf-8") for part in name.split("."))
    qname += b"\x00"
    # 类型 A(1), 类别 IN(1) | 0x8000 单播应答请求
    return header + qname + struct.pack("!HH", 1, 0x8001)


def skipName(data, offset):
    """跳过可能是压缩指针的域名, 返回其后第一个字节的下标。"""
    while offset < len(data):
        length = data[offset]
        if length == 0:
            return offset + 1
        if length & 0xC0 == 0xC0:
            return offset + 2
        offset += 1 + length
    return offset


def parseAnswers(data):
    """从 DNS 应答里取出全部 A 记录地址。"""
    answers = []
    if len(data) < 12:
        return answers
    qdcount, ancount = struct.unpack("!HH", data[4:8])
    offset = 12
    for _ in range(qdcount):
        offset = skipName(data, offset) + 4
    for _ in range(ancount):
        offset = skipName(data, offset)
        if offset + 10 > len(data):
            break
        rtype, _rclass, _ttl, rdlen = struct.unpack("!HHIH", data[offset:offset + 10])
        offset += 10
        if rtype == 1 and rdlen == 4:
            answers.append(".".join(str(byte) for byte in data[offset:offset + 4]))
        offset += rdlen
    return answers


def probeMdnsSweep(hosts):
    """
    向整个网段逐个单播投递 mDNS 查询(端口 5353), 谁持有 oes.local 谁就回包。
    比 TCP 全端口扫描便宜得多(只发 UDP, 不需要等每个地址超时), 作为首选扫描手段。
    """
    query = buildMdnsQuery(HOSTNAME)
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setblocking(False)
    sent = 0
    for ip in hosts:
        try:
            sock.sendto(query, (ip, 5353))
            sent += 1
        except OSError:
            pass
    found = []
    deadline = time.time() + MDNS_SWEEP_WAIT
    while time.time() < deadline:
        try:
            sock.settimeout(max(0.05, deadline - time.time()))
            data, _addr = sock.recvfrom(4096)
        except OSError:
            break
        for ip in parseAnswers(data):
            if ip not in found:
                found.append(ip)
    sock.close()
    log("单播 mDNS 扫描: 已发包 %d, 收到应答 %d" % (sent, len(found)))
    return found


# ---------------- 发现方式三: TCP 端口并发扫描 ----------------

def tcpOpen(ip, port, timeout=TCP_SWEEP_TIMEOUT):
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.settimeout(timeout)
    try:
        return sock.connect_ex((ip, port)) == 0
    finally:
        sock.close()


def probeTcpSweep(hosts, port):
    """兜底手段: 并发探测网段内哪些地址开着 NAS 的 Web 端口。"""
    opened = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=TCP_SWEEP_WORKERS) as pool:
        futures = {pool.submit(tcpOpen, ip, port): ip for ip in hosts}
        for future in concurrent.futures.as_completed(futures):
            try:
                if future.result():
                    opened.append(futures[future])
            except Exception:
                pass
    log("TCP 扫描 %d 个地址: %d 个端口开放" % (len(futures), len(opened)))
    return opened


# ---------------- hosts 维护 ----------------

def writeHosts(ip):
    """幂等地把 oes.local 写进 /etc/hosts 的托管标记块, 不触碰其它内容。

    必须同时写 A 和 AAAA: 只写 A 的话, 系统解析 oes.local 时因为 hosts 里缺 AAAA,
    会把 AAAA 查询交给 mDNS 去做组播, 在 NAT 环境下要等满 5 秒超时(实测 5.01s),
    导致浏览器和 curl 每次新建连接都先卡 5 秒。
    这里的 AAAA 故意用 v4-mapped 形式: 既能让 IPv6 查询在本地立即命中, 连接时又会
    自动映射回 IPv4, 因此不依赖虚拟机自身是否有 IPv6 出口(NAS 只通告了 fe80:: 的
    link-local 地址, 内网也用不上)。
    """
    block = "\n".join([
        MARK_BEGIN,
        "%s\t%s" % (ip, HOSTNAME),
        "::ffff:%s\t%s" % (ip, HOSTNAME),
        "# 黑洞掉飞牛同步的 DoH 端点(见 DOH_ENDPOINT 注释), 逼它回退到系统 DNS:",
        "%s\t%s" % (DOH_BLACKHOLE_IP, DOH_ENDPOINT),
        MARK_END,
    ])
    try:
        with open(HOSTS_PATH, "r", encoding="utf-8", errors="ignore") as handle:
            content = handle.read()
    except OSError as error:
        log("读取 %s 失败: %s" % (HOSTS_PATH, error))
        return False

    pattern = re.compile(re.escape(MARK_BEGIN) + r".*?" + re.escape(MARK_END), re.S)
    if pattern.search(content):
        newContent = pattern.sub(block, content)
    else:
        newContent = content.rstrip("\n") + "\n" + block + "\n"

    if newContent == content:
        log("hosts 已是最新, 无需改动")
        return True
    try:
        with open(HOSTS_PATH, "w", encoding="utf-8") as handle:
            handle.write(newContent)
    except OSError as error:
        log("写入 %s 失败(需要 root 权限, 请用 sudo 或装成 LaunchDaemon): %s" % (HOSTS_PATH, error))
        return False
    log("已更新 %s: %s -> %s" % (HOSTS_PATH, HOSTNAME, ip))
    return True


def flushDns():
    """刷新系统 DNS 缓存, 让新的 hosts 记录立即生效。"""
    for command in (["dscacheutil", "-flushcache"], ["killall", "-HUP", "mDNSResponder"]):
        try:
            subprocess.run(command, stdout=subprocess.DEVNULL,
                           stderr=subprocess.DEVNULL, timeout=10)
        except Exception:
            pass


# ---------------- 主流程 ----------------

def discover(subnets, port, forceScan):
    """
    按成本从低到高逐级发现 NAS, 全部命中后都要过一遍 HTTP 指纹校验。
    返回 (ip, 来源) 或 (None, None)。
    """
    hosts = list(iterHosts(subnets))

    if not forceScan:
        cachedIp, cachedPort = readState()
        if cachedIp and httpProbe(cachedIp, port or cachedPort):
            log("命中状态缓存: %s" % cachedIp)
            return cachedIp, "cache"

        existingIp = readHostsEntry()
        if existingIp and httpProbe(existingIp, port):
            log("命中 /etc/hosts 现有记录: %s" % existingIp)
            return existingIp, "hosts"

        mdnsIp = probeMdnsCli()
        if mdnsIp and httpProbe(mdnsIp, port):
            log("命中 mDNS 组播: %s" % mdnsIp)
            return mdnsIp, "mdns"

    for ip in probeMdnsSweep(hosts):
        if httpProbe(ip, port):
            log("命中单播 mDNS 扫描: %s" % ip)
            return ip, "mdns-sweep"

    for ip in probeTcpSweep(hosts, port):
        if httpProbe(ip, port):
            log("命中 TCP 扫描: %s" % ip)
            return ip, "tcp-sweep"

    return None, None


def main():
    global QUIET

    parser = argparse.ArgumentParser(
        description="让 NAT 网络下的 macOS 虚拟机也能用 oes.local 访问飞牛 NAS")
    parser.add_argument("--subnet", action="append",
                        help="待扫描网段, 可重复; 默认 %s" % ",".join(SUBNETS))
    parser.add_argument("--port", type=int, default=NAS_PORT, help="NAS Web 端口")
    parser.add_argument("--force-scan", action="store_true",
                        help="跳过缓存/现有 hosts/mDNS 组播, 直接全量扫描")
    parser.add_argument("--dry-run", action="store_true",
                        help="只发现不写 hosts, 用于验证扫描是否有效")
    parser.add_argument("--status", action="store_true", help="打印当前映射状态")
    parser.add_argument("--quiet", action="store_true", help="静默模式")
    args = parser.parse_args()

    QUIET = args.quiet
    subnets = args.subnet or SUBNETS

    if args.status:
        cachedIp, cachedPort = readState()
        print("状态文件  : %s" % ("%s:%s" % (cachedIp, cachedPort) if cachedIp else "(无)"))
        print("/etc/hosts: %s" % (readHostsEntry() or "(无)"))
        print("系统解析  : ", end="")
        result = subprocess.run(["dscacheutil", "-q", "host", "-a", "name", HOSTNAME],
                                stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        text = result.stdout.decode("utf-8", "ignore").strip()
        print(text if text else "(无法解析)")
        return 0

    log("开始发现 %s (网段 %s, 端口 %d)" % (HOSTNAME, ",".join(subnets), args.port))
    ip, source = discover(subnets, args.port, args.force_scan)

    if not ip:
        log("未找到 NAS, 保留现有 hosts 记录不动")
        return 1

    if args.dry_run:
        log("[dry-run] 将写入 %s -> %s (来源: %s)" % (HOSTNAME, ip, source))
        return 0

    if not writeHosts(ip):
        return 1

    writeState(ip, args.port)
    flushDns()
    log("完成: %s -> %s (来源: %s)" % (HOSTNAME, ip, source))
    return 0


if __name__ == "__main__":
    sys.exit(main())
