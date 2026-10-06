import Foundation
import NetworkExtension

/// BenchTunnel: a minimal but *real* NEPacketTunnelProvider for benchmarking.
///
/// It terminates TCP/UDP/ICMP traffic from packetFlow through a userspace
/// relay (PacketRelay) into mapped loopback endpoints — the same architecture
/// class as a production packet tunnel (raw IP in, sockets out). Everything
/// it does is observable: packet/flow counters are exported over
/// handleAppMessage so the agent can prove that test traffic crossed utun.
final class BenchTunnelProvider: NEPacketTunnelProvider {
    private let relay = PacketRelay()
    private var keepReading = false
    private var startDate = Date()

    override init() { super.init() }

    override func startTunnel(options: [String: NSObject]?,
                            completionHandler: @escaping (Error?) -> Void) {
        startDate = Date()
        let conf = (protocolConfiguration as? NETunnelProviderProtocol)?.providerConfiguration ?? [:]
        NSLog("BenchTunnel: startTunnel conf=%@", String(describing: conf))

        // endpoint map from providerConfiguration
        var map = [String: [String: String]]()
        if let m = conf["map"] as? [String: [String: String]] { map = m }
        relay.configure(map: map)
        relay.emit = { [weak self] pkt in
            self?.packetFlow.writePackets([pkt], withProtocols: [NSNumber(value: AF_INET)])
        }

        let remote = (conf["remote"] as? String) ?? "192.0.2.1"
        let tunAddr = (conf["tun_addr"] as? String) ?? "192.0.2.2"
        let tunMask = (conf["tun_mask"] as? String) ?? "255.255.255.0"
        let routes = (conf["routes"] as? [String]) ?? ["203.0.113.0/24"]
        let mtu = (conf["mtu"] as? NSNumber)?.uint16Value ?? 1500

        let settings = NEPacketTunnelNetworkSettings(tunnelRemoteAddress: remote)
        let v4 = NEIPv4Settings(addresses: [tunAddr], subnetMasks: [tunMask])
        v4.includedRoutes = routes.compactMap { r -> NEIPv4Route? in
            let p = r.split(separator: "/")
            guard p.count == 2, let bits = Int(p[1]), bits >= 0, bits <= 32 else { return nil }
            let mask = (0xFFFF_FFFF as UInt32) << (32 - bits)
            var a = in_addr(); a.s_addr = mask.bigEndian
            var buf = [CChar](repeating: 0, count: Int(INET_ADDRSTRLEN))
            inet_ntop(AF_INET, &a, &buf, socklen_t(INET_ADDRSTRLEN))
            return NEIPv4Route(destinationAddress: String(p[0]),
                               subnetMask: String(cString: buf))
        }
        v4.excludedRoutes = []
        settings.ipv4Settings = v4
        settings.mtu = NSNumber(value: mtu)
        // DNS deliberately unset: all test traffic is by literal vIP.

        setTunnelNetworkSettings(settings) { [weak self] err in
            if let err = err {
                NSLog("BenchTunnel: setTunnelNetworkSettings failed: %@", err.localizedDescription)
                completionHandler(err)
                return
            }
            self?.relay.start()
            self?.keepReading = true
            self?.readLoop()
            NSLog("BenchTunnel: tunnel up (remote=%@ tun=%@ routes=%@)",
                  remote, tunAddr, String(describing: routes))
            completionHandler(nil)
        }
    }

    private func readLoop() {
        guard keepReading else { return }
        packetFlow.readPackets { [weak self] pkts, protos in
            guard let self = self, self.keepReading else { return }
            for p in pkts { self.relay.handlePacketAsync(p) }
            self.readLoop()
        }
    }

    override func stopTunnel(with reason: NEProviderStopReason,
                             completionHandler: @escaping () -> Void) {
        NSLog("BenchTunnel: stopTunnel reason=%d", reason.rawValue)
        keepReading = false
        relay.stop()
        completionHandler()
    }

    override func handleAppMessage(_ messageData: Data,
                                   completionHandler: ((Data?) -> Void)? = nil) {
        // {"op":"stats"} -> RelayStats JSON; {"op":"ping"} -> "pong"
        var resp: Data = Data("pong".utf8)
        if let obj = try? JSONSerialization.jsonObject(with: messageData) as? [String: Any],
           let op = obj["op"] as? String, op == "stats" {
            var s = relay.snapshot()
            s.started_at = isoNowMs(startDate)
            if let d = try? JSONEncoder().encode(s) { resp = d }
        }
        completionHandler?(resp)
    }

    override func sleep(completionHandler: @escaping () -> Void) {
        completionHandler()
    }

    override func wake() {}
}

private func isoNowMs(_ d: Date) -> String {
    let f = ISO8601DateFormatter()
    f.formatOptions = [.withInternetDateTime, .withFractionalSeconds]
    return f.string(from: d)
}
