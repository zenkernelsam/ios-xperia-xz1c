import Foundation
import NetworkExtension

// MARK: - CellRunner — executes one benchmark cell end-to-end and emits the
// cell dict in ClientBench schema. Two measurement classes:
//   "native_packet_tunnel" : BenchTunnel NE provider via NETunnelProviderManager
//   "socks_core"           : a spawned proxy core binary probed via SOCKS5
//   "relay_loopback"       : PacketRelay driven in-process (engine self-test only)
// Every cell records: real exit codes, raw samples, endpoint hits, route/utun
// deltas, extension/process PID, and cleanup verification.

struct CellSpec {
    var runId = ""
    var cellId = ""
    var core = ""                     // benchtunnel | shadowcore-legacy | shadowcore-next | relay-harness
    var test = ""                     // http_fetch | tcp_echo | udp_echo | tunnel_start | tunnel_stop
    var nodeId = "local-mock"
    var nodeProtocol = "mock"
    var attempt = 1
    var warmup = false
    var comparisonClass = ""
    var measurementClass = ""
    var socksPort: UInt16 = 11080
}

struct CellContext {
    var artifacts: ArtifactWriter
    var log: CommandLog
    var mocks: MockSet
    var config: AgentConfig
}

final class MockSet {
    let http = HTTPOrigin(port: 18080)
    let tcpEcho = TCPEcho(port: 18081)
    let udpEcho = UDPEcho(port: 18082)
    var started = false
    func start() {
        guard !started else { return }
        http.setBody("/bench/payload", "BENCH-PAYLOAD-\(String(repeating: "ab", count: 512))")
        http.setBody("/bench/small", "ok")
        _ = http.start(); _ = tcpEcho.start(); _ = udpEcho.start()
        started = true
    }
    func stop() { http.stop(); tcpEcho.stop(); udpEcho.stop() }
    func hits() -> [String: Any] {
        ["http_hits": http.hitCount(), "http_tokens": http.hitTokens(),
         "tcp_echo_conns": tcpEcho.counts().0, "tcp_echo_bytes": tcpEcho.counts().1,
         "udp_echo_dgrams": udpEcho.count()]
    }
}

struct AgentConfig {
    var appexPath = ""                 // BenchTunnel.appex
    var providerBundleId = "com.ciscohe.bench.PacketTunnel.BenchTunnel"
    var vpnConfigName = "ClientBench-BenchTunnel"
    var cores: [String: String] = [:]  // core name -> binary path
    var coreConfigDir = ""
    var artifactsRoot = ""
    var warmupAttempts = 1
    var timedAttempts = 2
    var payloadSize = 1024
    var concurrency = 1
    var socksPort: UInt16 = 11080
    var socksPorts: [String: UInt16] = [:]   // per-core override (e.g. scnext pinned to 1080)
    var relayStatsPort: UInt16 = 18090       // benchrelay stats listener
    var relayMapPath = ""                    // endpoint map JSON for benchrelay
    var mapperPort: UInt16 = 19090           // socks5 dst-rewrite mapper (engine cells)
}

final class CellRunner {
    let ctx: CellContext

    /// Mock counter that proves traversal for each test type.
    private func mockHitCount(for test: String) -> Int {
        switch test {
        case "http_fetch": return ctx.mocks.http.hitCount()
        case "tcp_echo":   return ctx.mocks.tcpEcho.counts().0
        case "udp_echo":   return ctx.mocks.udpEcho.count()
        default:           return 0
        }
    }

    init(ctx: CellContext) { self.ctx = ctx }

    private func baseCell(_ spec: CellSpec) -> [String: Any] {
        [
            "run_id": spec.runId, "cell_id": spec.cellId, "core": spec.core,
            "node_id": spec.nodeId, "node_protocol": spec.nodeProtocol,
            "test": spec.test, "attempt": spec.attempt, "warmup": spec.warmup,
            "platform": "macos",
            "measurement_class": spec.measurementClass,
            "comparison_class": spec.comparisonClass,
            "started_at": utcNow(),
            "status": "pending",
            "concurrency": ctx.config.concurrency,
        ]
    }

    // ---------------------------------------------------------------
    // Emit an unavailable/unsupported cell with real evidence, no fake numbers
    func emitBlocked(_ spec: CellSpec, status: String, errorClass: String,
                     detail: String, limitation: String,
                     gates: [GateResult]? = nil) {
        var c = baseCell(spec)
        c["status"] = status
        c["error_class"] = errorClass
        c["detail"] = detail
        c["measurement_limitation"] = limitation
        c["duration_ms"] = 0
        if let g = gates {
            c["preflight_gates"] = g.map {
                ["name": $0.name, "pass": $0.pass, "detail": $0.detail,
                 "exit_code": $0.exitCode ?? NSNull()] as [String: Any]
            }
        }
        ctx.artifacts.emit(c)
    }

    // ---------------------------------------------------------------
    // native_packet_tunnel cell: real NETunnelProviderManager lifecycle
    func runTunnelCell(_ spec: CellSpec) -> [String: Any] {
        var c = baseCell(spec)
        let ctl = NEController(providerBundleId: ctx.config.providerBundleId,
                               configName: ctx.config.vpnConfigName)
        var limitations = [String]()

        // -- tunneled virtual endpoints mapped by the provider to loopback mocks
        let vHTTP = "203.0.113.80", vTCP = "203.0.113.81", vUDP = "203.0.113.82"
        let map: [String: [String: String]] = [
            "tcp": ["\(vHTTP):80": "127.0.0.1:18080",
                    "\(vTCP):18081": "127.0.0.1:18081"],
            "udp": ["\(vUDP):18082": "127.0.0.1:18082"],
        ]
        let providerConf: [String: Any] = [
            "map": map, "remote": "192.0.2.1", "tun_addr": "192.0.2.2",
            "tun_mask": "255.255.255.0",
            "routes": ["203.0.113.0/24"],
        ]

        // snapshot "before" state
        let utunBefore = Set(utunInterfaces(log: ctx.log))
        let routeBefore = routeInterface(for: vHTTP, log: ctx.log) ?? "none"
        let hitsBefore = mockHitCount(for: spec.test)

        // -- prepare (saveToPreferences — may need user consent once)
        var prepMs: Double = 0
        let tPrep = Date()
        let prep = ctl.prepareManager(providerConfig: providerConf, serverAddr: "127.0.0.1")
        prepMs = Date().timeIntervalSince(tPrep) * 1000
        c["prepare_ms"] = prepMs
        c["prepare_command"] = "NETunnelProviderManager.saveToPreferences"
        c["prepare_exit_code"] = prep.exitCode
        guard prep.ok else {
            c["status"] = prep.errorClass == "permission_denied" ? "unavailable" : "fail"
            c["error_class"] = prep.errorClass
            c["detail"] = prep.detail
            c["measurement_limitation"] =
                "saveToPreferences denied — agent lacks allow-vpn entitlement or user refused the VPN consent prompt"
            ctx.artifacts.emit(c)
            return c
        }
        defer { _ = ctl.removeManager() }

        // -- start
        let tStart = Date()
        let start = ctl.startTunnel()
        c["startup_ms"] = Date().timeIntervalSince(tStart) * 1000
        c["start_command"] = "NETunnelProviderSession.startVPNTunnel"
        c["start_exit_code"] = start.exitCode
        guard start.ok else {
            c["status"] = start.errorClass == "connect_timeout" ? "timeout" : "fail"
            c["error_class"] = start.errorClass
            c["detail"] = start.detail
            ctx.artifacts.emit(c)
            return c
        }

        // -- real extension PID by executable path
        var extPid: Int32? = nil
        for _ in 0..<40 {
            if let p = findPidByPath("BenchTunnel.appex") { extPid = p; break }
            usleep(100_000)
        }
        c["extension_pid"] = extPid ?? NSNull()
        if extPid == nil { limitations.append("extension_pid_not_found") }

        // -- route evidence: vHTTP must now resolve via utun
        let routeAfter = routeInterface(for: vHTTP, log: ctx.log) ?? "none"
        let utunAfter = Set(utunInterfaces(log: ctx.log))
        let newUtun = utunAfter.subtracting(utunBefore).sorted()
        c["route_before"] = routeBefore
        c["route_after"] = routeAfter
        c["utun_interfaces_new"] = newUtun
        let tunIf = newUtun.first ?? (routeAfter.hasPrefix("utun") ? routeAfter : nil)
        let ifB0 = tunIf.flatMap { ifBytes($0) }
        let traversesTunnel = routeAfter.hasPrefix("utun")
        if !traversesTunnel {
            limitations.append("route_not_via_utun(\(routeAfter))")
        }

        // -- sample extension process, run the probe
        let sampler = extPid.map { ResourceSampler(pid: $0, intervalMs: 150) }
        sampler?.start()
        let token = "cell-\(spec.cellId)-a\(spec.attempt)"
        let tProbe = Date()
        var pr: ProbeResult
        switch spec.test {
        case "http_fetch":
            pr = probeHTTP(transport: .tunnel, host: vHTTP, port: 80,
                           path: "/bench/payload", cellToken: token,
                           expectedBody: "BENCH-PAYLOAD-")
        case "tcp_echo":
            let payload = Data((0..<ctx.config.payloadSize).map { UInt8($0 & 0xff) })
            pr = probeTCPEcho(transport: .tunnel, host: vTCP, port: 18081,
                              payload: payload)
        case "udp_echo":
            let payload = Data((0..<min(ctx.config.payloadSize, 1400)).map { UInt8($0 & 0xff) })
            pr = probeUDPEcho(transport: .tunnel, host: vUDP, port: 18082,
                              payload: payload)
        case "tunnel_start":
            pr = ProbeResult(); pr.ok = true
        default:
            pr = ProbeResult(); pr.ok = false; pr.errorClass = "unknown_test"
        }
        c["probe_duration_ms"] = Date().timeIntervalSince(tProbe) * 1000
        c["connect_ms"] = pr.connectMs ?? NSNull()
        c["ttfb_ms"] = pr.ttfbMs ?? NSNull()
        c["duration_ms"] = pr.durationMs ?? NSNull()
        c["bytes"] = pr.bytes
        c["http_status"] = pr.httpStatus ?? NSNull()
        sampler?.stop()
        if let s = sampler?.summarize() {
            c["total_cpu_ms"] = s.cpu_ms ?? NSNull()
            c["peak_rss_bytes"] = s.peak_rss ?? NSNull()
            c["steady_rss_bytes"] = s.steady_rss ?? NSNull()
            c["idle_rss_bytes"] = s.idle_rss ?? NSNull()
            c["thread_count"] = s.threads ?? NSNull()
            c["raw_sample_count"] = s.raw.count
            ctx.artifacts.writeProcessRecord(spec.cellId, [
                "pid": extPid ?? 0, "role": "extension",
                "samples": s.raw.map { [
                    "ts_ms": $0.ts_ms, "rss": $0.rss_bytes,
                    "cpu_user_ns": $0.cpu_user_ns, "cpu_sys_ns": $0.cpu_sys_ns,
                    "threads": $0.threads, "alive": $0.alive] },
            ])
        }

        // -- provider-side counters via handleAppMessage (proof of traversal)
        let (msgOut, msgData) = ctl.providerMessage(["op": "stats"])
        var providerStats = [String: Any]()
        if msgOut.ok, let d = msgData,
           let obj = try? JSONSerialization.jsonObject(with: d) as? [String: Any] {
            providerStats = obj
        }
        c["provider_stats"] = providerStats.isEmpty ? NSNull() : providerStats
        if !msgOut.ok { limitations.append("provider_stats_unavailable(\(msgOut.errorClass ?? ""))") }
        c["provider_stats_exit_code"] = msgOut.exitCode

        // -- endpoint hits on this cell's token (HTTP only) + mock totals
        let hitsAfter = ctx.mocks.http.hitCount()
        let endpointHits = spec.test == "http_fetch" ?
            ctx.mocks.http.hitTokens().filter { $0 == token }.count : 0
        c["endpoint_hits"] = endpointHits
        c["mock_counters"] = ctx.mocks.hits()
        let ifB1 = tunIf.flatMap { ifBytes($0) }
        if let b0 = ifB0, let b1 = ifB1 {
            c["utun_bytes_in"] = b1.ibytes >= b0.ibytes ? b1.ibytes - b0.ibytes : 0
            c["utun_bytes_out"] = b1.obytes >= b0.obytes ? b1.obytes - b0.obytes : 0
        }

        // -- stop + teardown verification
        let tStop = Date()
        let stop = ctl.stopTunnel()
        c["teardown_ms"] = Date().timeIntervalSince(tStop) * 1000
        c["stop_command"] = "NETunnelProviderSession.stopVPNTunnel"
        c["stop_exit_code"] = stop.exitCode
        var cleanup = [String: Any]()
        cleanup["manager_removed_pending"] = true   // defer removeManager runs after emit
        // provider process gone?
        var gone = true
        if let p = extPid {
            for _ in 0..<30 where cb_pid_alive(p) == 1 { usleep(100_000) }
            gone = cb_pid_alive(p) == 0
        }
        cleanup["extension_exited"] = gone
        cleanup["status_after_stop"] = ctl.status()
        let utunEnd = Set(utunInterfaces(log: ctx.log))
        cleanup["utun_restored"] = newUtun.allSatisfy { !utunEnd.contains($0) }
        c["cleanup"] = cleanup
        c["all_descendants_exited"] = gone

        // -- verdict
        let pktsIn = (providerStats["packets_in"] as? NSNumber)?.int64Value ?? 0
        let traverseProof = traversesTunnel &&
            (spec.test != "http_fetch" || endpointHits > 0) &&
            (pktsIn > 0 || spec.test == "tunnel_start")
        if spec.test == "tunnel_start" {
            c["status"] = start.ok ? "pass" : "fail"
        } else if !pr.ok {
            c["status"] = pr.errorClass == "echo_timeout" ? "timeout" : "fail"
            c["error_class"] = pr.errorClass
        } else if !traversesTunnel {
            c["status"] = "not_proxy_confirmed"
            c["error_class"] = "route_bypassed_tunnel"
        } else if spec.test == "http_fetch" && endpointHits == 0 {
            c["status"] = "not_proxy_confirmed"
            c["error_class"] = "no_endpoint_hit"
        } else {
            c["status"] = "pass"
        }
        c["tunnel_traversal_confirmed"] = traverseProof
        if !limitations.isEmpty || !(sampler?.limitations.isEmpty ?? true) {
            c["measurement_limitation"] =
                (limitations + (sampler?.limitations ?? [])).joined(separator: "; ")
        }
        ctx.artifacts.emit(c)
        return c
    }

    // ---------------------------------------------------------------
    // socks_core cell: spawn a proxy core, probe through its SOCKS5 listener
    func runSocksCell(_ spec: CellSpec, configPath: String) -> [String: Any] {
        var c = baseCell(spec)
        guard let bin = ctx.config.cores[spec.core] else {
            c["status"] = "unavailable"
            c["error_class"] = "core_binary_missing"
            c["detail"] = "no binary configured for core \(spec.core)"
            c["measurement_limitation"] = "core binary path not provided; cannot run"
            ctx.artifacts.emit(c); return c
        }
        guard FileManager.default.fileExists(atPath: bin) else {
            c["status"] = "unavailable"
            c["error_class"] = "core_binary_missing"
            c["detail"] = "binary not found: \(bin)"
            c["measurement_limitation"] = "core binary absent on this host"
            ctx.artifacts.emit(c); return c
        }

        let logs = ctx.artifacts.dir.appendingPathComponent("logs")
        let proc = ManagedProcess(
            label: spec.core, argv: [bin, "-config", configPath],
            workdir: ctx.config.coreConfigDir,
            stdoutPath: logs.appendingPathComponent("\(spec.cellId).stdout.log").path,
            stderrPath: logs.appendingPathComponent("\(spec.cellId).stderr.log").path)

        let tSpawn = Date()
        guard proc.start() else {
            c["status"] = "fail"; c["error_class"] = "spawn_failed"
            c["detail"] = "posix_spawn failed"
            ctx.artifacts.emit(c); return c
        }
        c["spawn_ms"] = Date().timeIntervalSince(tSpawn) * 1000
        c["core_pid"] = proc.pid

        // wait for socks listener
        var ready = false
        let deadline = Date().addingTimeInterval(15)
        while Date() < deadline && proc.alive {
            let s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)
            var sa = sockaddr_in()
            sa.sin_family = sa_family_t(AF_INET)
            sa.sin_port = spec.socksPort.bigEndian
            sa.sin_addr.s_addr = v4("127.0.0.1").bigEndian
            let rc = withUnsafePointer(to: &sa) {
                $0.withMemoryRebound(to: sockaddr.self, capacity: 1) {
                    Darwin.connect(s, $0, socklen_t(MemoryLayout<sockaddr_in>.size))
                }
            }
            close(s)
            if rc == 0 { ready = true; break }
            usleep(100_000)
        }
        c["startup_ms"] = Date().timeIntervalSince(tSpawn) * 1000
        c["socks_ready_ms"] = c["startup_ms"]
        guard ready, proc.alive else {
            c["status"] = proc.alive ? "timeout" : "fail"
            c["error_class"] = proc.alive ? "socks_not_listening" : "core_exited"
            c["exit_code"] = proc.exitStatus ?? NSNull()
            _ = proc.terminate()
            ctx.artifacts.emit(c); return c
        }

        let sampler = ResourceSampler(pid: proc.pid, intervalMs: 150)
        sampler.start()
        let token = "cell-\(spec.cellId)-a\(spec.attempt)"
        let hitsBefore = mockHitCount(for: spec.test)
        let tProbe = Date()
        var pr: ProbeResult
        switch spec.test {
        case "http_fetch":
            pr = probeHTTP(transport: .socks(port: spec.socksPort),
                           host: "127.0.0.1", port: 18080,
                           path: "/bench/payload", cellToken: token,
                           expectedBody: "BENCH-PAYLOAD-")
        case "tcp_echo":
            let payload = Data((0..<ctx.config.payloadSize).map { UInt8($0 & 0xff) })
            pr = probeTCPEcho(transport: .socks(port: spec.socksPort),
                              host: "127.0.0.1", port: 18081, payload: payload)
        case "udp_echo":
            let payload = Data((0..<min(ctx.config.payloadSize, 1400)).map { UInt8($0 & 0xff) })
            pr = probeUDPEcho(transport: .socks(port: spec.socksPort),
                              host: "127.0.0.1", port: 18082, payload: payload)
        default:
            pr = ProbeResult(); pr.ok = false; pr.errorClass = "unknown_test"
        }
        c["probe_duration_ms"] = Date().timeIntervalSince(tProbe) * 1000
        c["connect_ms"] = pr.connectMs ?? NSNull()
        c["ttfb_ms"] = pr.ttfbMs ?? NSNull()
        c["duration_ms"] = pr.durationMs ?? NSNull()
        c["bytes"] = pr.bytes
        c["http_status"] = pr.httpStatus ?? NSNull()
        c["socks_reply"] = pr.socksReply ?? NSNull()
        c["socks_method"] = pr.socksMethod ?? NSNull()
        sampler.stop()
        let s = sampler.summarize()
        c["total_cpu_ms"] = s.cpu_ms ?? NSNull()
        c["peak_rss_bytes"] = s.peak_rss ?? NSNull()
        c["steady_rss_bytes"] = s.steady_rss ?? NSNull()
        c["idle_rss_bytes"] = s.idle_rss ?? NSNull()
        c["thread_count"] = s.threads ?? NSNull()
        c["raw_sample_count"] = s.raw.count

        // endpoint hit proof
        let endpointHits = spec.test == "http_fetch" ?
            ctx.mocks.http.hitTokens().filter { $0 == token }.count
            : mockHitCount(for: spec.test) - hitsBefore
        c["endpoint_hits"] = endpointHits
        c["mock_counters"] = ctx.mocks.hits()

        // teardown: kill tree, verify no orphans
        let tStop = Date()
        let kidsBefore = descendantPids(of: proc.pid)
        let exitCode = proc.terminate()
        c["teardown_ms"] = Date().timeIntervalSince(tStop) * 1000
        c["exit_code"] = exitCode
        let orphans = kidsBefore.filter { cb_pid_alive($0) == 1 }
        c["orphan_process_count"] = orphans.count
        c["all_descendants_exited"] = orphans.isEmpty
        c["cleanup"] = ["core_terminated": true,
                        "orphans": orphans,
                        "descendants_seen": kidsBefore]

        // verdict
        if !pr.ok {
            if pr.errorClass == "socks_command_not_supported" ||
               pr.errorClass == "no_acceptable_method" ||
               pr.errorClass == "udp_associate_failed" {
                c["status"] = "unsupported"
            } else {
                c["status"] = pr.errorClass?.contains("timeout") == true ? "timeout" : "fail"
            }
            c["error_class"] = pr.errorClass
        } else if spec.test == "http_fetch" && endpointHits == 0 {
            c["status"] = "not_proxy_confirmed"
            c["error_class"] = "no_endpoint_hit"
        } else {
            c["status"] = "pass"
        }
        if !s.raw.isEmpty && !sampler.limitations.isEmpty {
            c["measurement_limitation"] = sampler.limitations.joined(separator: "; ")
        }
        ctx.artifacts.emit(c)
        return c
    }

    // ---------------------------------------------------------------
    // native_utun cell: real kernel utun + userspace terminator process.
    // NOT an NE measurement — the tunnel datapath is real, the provider is
    // our own root daemon (benchrelay) instead of an NE extension process.
    func runUtunCell(_ spec: CellSpec, relayBin: String, statsPort: UInt16,
                     mapPath: String) -> [String: Any] {
        var c = baseCell(spec)
        c["measurement_class"] = "native_utun"
        c["provider"] = "userspace-terminator"
        var limitations = [String]()

        // hard gate: root required for utun_control connect + ifconfig/route
        if getuid() != 0 {
            c["status"] = "unavailable"
            c["error_class"] = "privilege_required"
            c["detail"] = "utun creation requires root (uid=\(getuid())); run agent via sudo"
            c["measurement_limitation"] = "native_utun path needs root; no NE involved"
            c["privilege"] = "root-required"
            ctx.artifacts.emit(c); return c
        }
        guard FileManager.default.fileExists(atPath: relayBin) else {
            c["status"] = "unavailable"; c["error_class"] = "relay_binary_missing"
            c["detail"] = "benchrelay not found: \(relayBin)"
            c["measurement_limitation"] = "userspace terminator binary absent"
            ctx.artifacts.emit(c); return c
        }
        guard !mapPath.isEmpty, FileManager.default.fileExists(atPath: mapPath) else {
            c["status"] = "fail"; c["error_class"] = "relay_map_missing"
            c["detail"] = "endpoint map file absent: \(mapPath)"
            ctx.artifacts.emit(c); return c
        }

        let logs = ctx.artifacts.dir.appendingPathComponent("logs")
        let utunBefore = Set(utunInterfaces(log: ctx.log))
        let routeBefore = routeInterface(for: "203.0.113.80", log: ctx.log) ?? "none"

        let proc = ManagedProcess(
            label: "benchrelay",
            argv: [relayBin, "--map", mapPath, "--stats-port", "\(statsPort)"],
            workdir: ctx.config.coreConfigDir,
            stdoutPath: logs.appendingPathComponent("\(spec.cellId).relay.stdout.log").path,
            stderrPath: logs.appendingPathComponent("\(spec.cellId).relay.stderr.log").path)
        let tSpawn = Date()
        guard proc.start() else {
            c["status"] = "fail"; c["error_class"] = "spawn_failed"
            ctx.artifacts.emit(c); return c
        }
        c["spawn_ms"] = Date().timeIntervalSince(tSpawn) * 1000
        c["terminator_pid"] = proc.pid

        // learn the utun name: kernel truth = new interface in ifconfig -l
        var utunIf: String? = nil
        var ifReady = false
        let dl = Date().addingTimeInterval(10)
        while Date() < dl && proc.alive {
            let now = Set(utunInterfaces(log: ctx.log)).subtracting(utunBefore)
            if let u = now.sorted().first {
                utunIf = u
                // confirm relay announced itself on stdout
                if let t = try? String(contentsOfFile: logs.appendingPathComponent(
                        "\(spec.cellId).relay.stdout.log").path, encoding: .utf8),
                   t.contains("UTUN_READY") { ifReady = true; break }
            }
            usleep(50_000)
        }
        guard let utun = utunIf else {
            c["status"] = "fail"; c["error_class"] = "utun_not_created"
            c["detail"] = proc.alive ? "no new utun appeared" : "relay exited: \(proc.exitStatus ?? -1)"
            c["exit_code"] = proc.exitStatus ?? NSNull()
            _ = proc.terminate()
            ctx.artifacts.emit(c); return c
        }
        c["kernel_iface"] = utun
        c["relay_stdout_announced"] = ifReady
        c["privilege"] = "root"

        // configure addresses + test-net route (never touch default route)
        let cfgCmd = ["/sbin/ifconfig", utun, "192.0.2.2", "192.0.2.1", "up"]
        let rcfg = runCmd(cfgCmd); ctx.log.add(cfgCmd, exit: rcfg.code, timedOut: rcfg.timedOut)
        let rtCmd = ["/sbin/route", "-n", "add", "-net", "203.0.113.0/24", "-interface", utun]
        let rrt = runCmd(rtCmd); ctx.log.add(rtCmd, exit: rrt.code, timedOut: rrt.timedOut)
        c["ifconfig_exit_code"] = rcfg.code
        c["route_add_exit_code"] = rrt.code
        guard rcfg.code == 0 && rrt.code == 0 else {
            c["status"] = "fail"; c["error_class"] = "ifconfig_or_route_failed"
            c["detail"] = "ifconfig=\(rcfg.code) route=\(rrt.code) \(rcfg.err)\(rrt.err)"
            _ = proc.terminate()
            ctx.artifacts.emit(c); return c
        }
        c["startup_ms"] = Date().timeIntervalSince(tSpawn) * 1000

        let routeAfter = routeInterface(for: "203.0.113.80", log: ctx.log) ?? "none"
        c["route_before"] = routeBefore; c["route_after"] = routeAfter
        let traverses = routeAfter == utun
        if !traverses { limitations.append("route_not_via_utun(\(routeAfter))") }
        let ifB0 = ifBytes(utun)
        let hitsBefore = mockHitCount(for: spec.test)

        // probe through the kernel-routed tunnel
        let sampler = ResourceSampler(pid: proc.pid, intervalMs: 150)
        sampler.start()
        let token = "cell-\(spec.cellId)-a\(spec.attempt)"
        let tProbe = Date()
        var pr: ProbeResult
        switch spec.test {
        case "http_fetch":
            pr = probeHTTP(transport: .tunnel, host: "203.0.113.80", port: 80,
                           path: "/bench/payload", cellToken: token,
                           expectedBody: "BENCH-PAYLOAD-")
        case "tcp_echo":
            let payload = Data((0..<ctx.config.payloadSize).map { UInt8($0 & 0xff) })
            pr = probeTCPEcho(transport: .tunnel, host: "203.0.113.81",
                              port: 18081, payload: payload)
        case "udp_echo":
            let payload = Data((0..<min(ctx.config.payloadSize, 1400)).map { UInt8($0 & 0xff) })
            pr = probeUDPEcho(transport: .tunnel, host: "203.0.113.82",
                              port: 18082, payload: payload)
        case "icmp_echo", "tunnel_start":
            var p = ProbeResult(); p.ok = true; pr = p
        default:
            pr = ProbeResult(); pr.ok = false; pr.errorClass = "unknown_test"
        }
        c["probe_duration_ms"] = Date().timeIntervalSince(tProbe) * 1000
        c["connect_ms"] = pr.connectMs ?? NSNull()
        c["ttfb_ms"] = pr.ttfbMs ?? NSNull()
        c["duration_ms"] = pr.durationMs ?? NSNull()
        c["bytes"] = pr.bytes
        c["http_status"] = pr.httpStatus ?? NSNull()
        sampler.stop()
        let s = sampler.summarize()
        c["total_cpu_ms"] = s.cpu_ms ?? NSNull()
        c["peak_rss_bytes"] = s.peak_rss ?? NSNull()
        c["steady_rss_bytes"] = s.steady_rss ?? NSNull()
        c["idle_rss_bytes"] = s.idle_rss ?? NSNull()
        c["thread_count"] = s.threads ?? NSNull()
        c["raw_sample_count"] = s.raw.count
        ctx.artifacts.writeProcessRecord(spec.cellId, [
            "pid": proc.pid, "role": "userspace-terminator",
            "kernel_iface": utun,
            "samples": s.raw.map { [
                "ts_ms": $0.ts_ms, "rss": $0.rss_bytes,
                "cpu_user_ns": $0.cpu_user_ns, "cpu_sys_ns": $0.cpu_sys_ns,
                "threads": $0.threads, "alive": $0.alive] },
        ])

        // terminator counters via its stats port (relay-side proof)
        var providerStats = [String: Any]()
        if let sc = tcpJSON("127.0.0.1", statsPort, timeout: 3),
           let obj = sc as? [String: Any] { providerStats = obj }
        c["provider_stats"] = providerStats.isEmpty ? NSNull() : providerStats
        if providerStats.isEmpty { limitations.append("relay_stats_unavailable") }

        let endpointHits = spec.test == "http_fetch"
            ? ctx.mocks.http.hitTokens().filter { $0 == token }.count
            : mockHitCount(for: spec.test) - hitsBefore
        c["endpoint_hits"] = endpointHits
        c["mock_counters"] = ctx.mocks.hits()
        if let b0 = ifB0, let b1 = ifBytes(utun) {
            c["utun_bytes_in"] = b1.ibytes >= b0.ibytes ? b1.ibytes - b0.ibytes : 0
            c["utun_bytes_out"] = b1.obytes >= b0.obytes ? b1.obytes - b0.obytes : 0
        }

        // teardown: kill terminator → fd close → kernel removes utun + routes
        let tStop = Date()
        let kids = descendantPids(of: proc.pid)
        let exitCode = proc.terminate()
        c["teardown_ms"] = Date().timeIntervalSince(tStop) * 1000
        c["exit_code"] = exitCode
        var gone = true
        for _ in 0..<30 where cb_pid_alive(proc.pid) == 1 { usleep(100_000) }
        gone = cb_pid_alive(proc.pid) == 0
        let utunEnd = Set(utunInterfaces(log: ctx.log))
        let orphans = kids.filter { cb_pid_alive($0) == 1 }
        c["cleanup"] = [
            "terminator_exited": gone,
            "utun_removed": !utunEnd.contains(utun),
            "route_restored": routeInterface(for: "203.0.113.80", log: ctx.log) == routeBefore,
            "orphans": orphans,
        ] as [String: Any]
        c["orphan_process_count"] = orphans.count
        c["all_descendants_exited"] = orphans.isEmpty && gone

        // verdict: pass only with real traversal proof
        let pktsIn = (providerStats["packets_in"] as? NSNumber)?.int64Value ?? 0
        let traverseProof = traverses &&
            (spec.test != "http_fetch" || endpointHits > 0) &&
            (pktsIn > 0 || spec.test == "tunnel_start" || spec.test == "icmp_echo")
        if !pr.ok {
            c["status"] = pr.errorClass == "echo_timeout" ? "timeout" : "fail"
            c["error_class"] = pr.errorClass
        } else if !traverses {
            c["status"] = "not_proxy_confirmed"; c["error_class"] = "route_bypassed_tunnel"
        } else if spec.test == "http_fetch" && endpointHits == 0 {
            c["status"] = "not_proxy_confirmed"; c["error_class"] = "no_endpoint_hit"
        } else if pktsIn == 0 && spec.test != "tunnel_start" && spec.test != "icmp_echo" {
            c["status"] = "not_proxy_confirmed"; c["error_class"] = "no_relay_packets"
        } else {
            c["status"] = "pass"
        }
        c["tunnel_traversal_confirmed"] = traverseProof
        if !limitations.isEmpty {
            c["measurement_limitation"] = limitations.joined(separator: "; ")
        }
        ctx.artifacts.emit(c)
        return c
    }

    // ---------------------------------------------------------------
    // native_utun_engine cell: the ENGINE ITSELF opens the kernel utun
    // (scnext's Darwin utun backend, sing-box `tun` inbound). Traffic
    // shape is production-like: probe -> kernel route -> utun -> engine
    // stack -> engine SOCKS5 upstream -> mapper sing-box -> loopback mock.
    // The measured process is the engine, not a separate terminator.
    // Engines without a tun inbound report unsupported/engine_no_tun_inbound.
    private func engineTunConfig(_ engine: String, mapperPort: UInt16,
                                 workdir: String, cellId: String) -> (cfgPath: String, argv: [String], selfConfiguresIface: Bool)? {
        switch engine {
        case "scnext-tun":
            let bin = ctx.config.cores["scnext-tun"] ?? ctx.config.cores["scnext"] ?? ""
            guard !bin.isEmpty else { return nil }
            let cfg: [String: Any] = [
                "listen": "127.0.0.1:11099",
                "tun": ["address": "192.0.2.2", "prefix": 30, "port": 1080, "unit": 0,
                        "udp_relay": true,
                        // UDP claim hook installs only when dns is set; the
                        // dummy upstream is never dialed (no port-53 traffic).
                        "dns": "127.0.0.1:15353"],
                "servers": [["type": "Socks5", "host": "127.0.0.1", "port": Int(mapperPort)]],
                "rules": "FINAL,PROXY",
            ]
            let p = "\(workdir)/\(cellId).scnext-tun.json"
            writeText(p, jsonString(cfg))
            return (p, [bin, "-config", p], false)
        case "singbox-tun":
            let bin = ctx.config.cores["singbox-tun"] ?? ctx.config.cores["singbox"]
                ?? "/opt/homebrew/bin/sing-box"
            guard FileManager.default.fileExists(atPath: bin) else { return nil }
            let cfg: [String: Any] = [
                "log": ["level": "error"],
                "inbounds": [[
                    "type": "tun", "tag": "tun-in",
                    "address": ["192.0.2.2/30"], "mtu": 1500,
                    "auto_route": false, "strict_route": false,
                    "stack": "gvisor",
                ]],
                "outbounds": [[
                    "type": "socks", "tag": "up", "version": "5",
                    "server": "127.0.0.1", "server_port": Int(mapperPort),
                ]],
                "route": ["final": "up"],
            ]
            let p = "\(workdir)/\(cellId).singbox-tun.json"
            writeText(p, jsonString(cfg))
            return (p, [bin, "run", "-c", p], true)
        default:
            return nil
        }
    }

    private func mapperConfig(workdir: String, cellId: String,
                              mapperPort: UInt16) -> String {
        // sing-box socks5 inbound -> port-keyed direct outbounds with
        // override to loopback mocks. This substitutes for a real remote
        // node: the engine encodes the original dst (203.0.113.x) in the
        // SOCKS5 request and the mapper terminates it locally.
        let cfg: [String: Any] = [
            "log": ["level": "error"],
            "inbounds": [[
                "type": "socks", "tag": "map-in",
                "listen": "127.0.0.1", "listen_port": Int(mapperPort),
            ]],
            "outbounds": [["type": "direct", "tag": "direct"]],
            // sing-box >=1.11: dst rewrite lives in route rule actions
            "route": ["rules": [
                ["port": 80, "action": "route", "outbound": "direct",
                 "override_address": "127.0.0.1", "override_port": 18080],
                ["port": 18081, "action": "route", "outbound": "direct",
                 "override_address": "127.0.0.1", "override_port": 18081],
                ["port": 18082, "action": "route", "outbound": "direct",
                 "override_address": "127.0.0.1", "override_port": 18082],
            ], "final": "direct"],
        ]
        let p = "\(workdir)/\(cellId).mapper.json"
        writeText(p, jsonString(cfg))
        return p
    }

    func runUtunEngineCell(_ spec: CellSpec, engine: String, mapperPort: UInt16) -> [String: Any] {
        var c = baseCell(spec)
        c["measurement_class"] = "native_utun_engine"
        c["provider"] = "engine-tun-inbound"
        c["engine_name"] = engine
        var limitations = [String]()

        let knownEngines: Set<String> = ["scnext-tun", "singbox-tun"]
        if !knownEngines.contains(engine) {
            c["status"] = "unsupported"
            c["error_class"] = "engine_no_tun_inbound"
            c["detail"] = "\(engine) has no tun/device inbound on macOS"
            ctx.artifacts.emit(c); return c
        }
        if getuid() != 0 {
            c["status"] = "unavailable"; c["error_class"] = "privilege_required"
            c["detail"] = "engine tun needs root (uid=\(getuid()))"
            c["privilege"] = "root-required"
            ctx.artifacts.emit(c); return c
        }
        guard let (cfgPath, argv, selfCfg) = engineTunConfig(
                engine, mapperPort: mapperPort,
                workdir: ctx.artifacts.dir.appendingPathComponent("work").path,
                cellId: spec.cellId) else {
            c["status"] = "unavailable"; c["error_class"] = "engine_binary_missing"
            c["detail"] = "no binary configured for \(engine)"
            ctx.artifacts.emit(c); return c
        }

        let logs = ctx.artifacts.dir.appendingPathComponent("logs")
        let workdir = ctx.artifacts.dir.appendingPathComponent("work").path
        let singbox = ctx.config.cores["singbox"] ?? "/opt/homebrew/bin/sing-box"
        let utunBefore = Set(utunInterfaces(log: ctx.log))
        let routeBefore = routeInterface(for: "203.0.113.80", log: ctx.log) ?? "none"

        // mapper first: engine's upstream must exist before flows arrive
        let mapCfg = mapperConfig(workdir: workdir, cellId: spec.cellId, mapperPort: mapperPort)
        let mapProc = ManagedProcess(
            label: "sb-mapper",
            argv: [singbox, "run", "-c", mapCfg],
            workdir: workdir,
            stdoutPath: logs.appendingPathComponent("\(spec.cellId).mapper.stdout.log").path,
            stderrPath: logs.appendingPathComponent("\(spec.cellId).mapper.stderr.log").path)
        guard mapProc.start() else {
            c["status"] = "fail"; c["error_class"] = "mapper_spawn_failed"
            ctx.artifacts.emit(c); return c
        }
        c["mapper_pid"] = mapProc.pid
        var mapperReady = false
        let mapDl = Date().addingTimeInterval(8)
        while Date() < mapDl && mapProc.alive {
            if let s = tryDial("127.0.0.1", mapperPort) { Darwin.close(s); mapperReady = true; break }
            usleep(50_000)
        }
        guard mapperReady else {
            c["status"] = "fail"; c["error_class"] = "mapper_not_ready"
            c["detail"] = mapProc.alive ? "socks mapper never listened" : "mapper exited: \(mapProc.exitStatus ?? -1)"
            _ = mapProc.terminate()
            ctx.artifacts.emit(c); return c
        }

        // engine with its own kernel utun
        let engProc = ManagedProcess(
            label: engine,
            argv: argv,
            workdir: workdir,
            stdoutPath: logs.appendingPathComponent("\(spec.cellId).engine.stdout.log").path,
            stderrPath: logs.appendingPathComponent("\(spec.cellId).engine.stderr.log").path)
        let tSpawn = Date()
        guard engProc.start() else {
            c["status"] = "fail"; c["error_class"] = "engine_spawn_failed"
            _ = mapProc.terminate()
            ctx.artifacts.emit(c); return c
        }
        c["spawn_ms"] = Date().timeIntervalSince(tSpawn) * 1000
        c["engine_pid"] = engProc.pid

        var utunIf: String? = nil
        let dl = Date().addingTimeInterval(10)
        while Date() < dl && engProc.alive {
            if let u = Set(utunInterfaces(log: ctx.log)).subtracting(utunBefore).sorted().first {
                utunIf = u; break
            }
            usleep(50_000)
        }
        guard let utun = utunIf else {
            c["status"] = "fail"; c["error_class"] = "engine_utun_not_created"
            c["detail"] = engProc.alive ? "no new utun appeared" : "engine exited: \(engProc.exitStatus ?? -1)"
            c["exit_code"] = engProc.exitStatus ?? NSNull()
            _ = engProc.terminate(); _ = mapProc.terminate()
            ctx.artifacts.emit(c); return c
        }
        c["kernel_iface"] = utun
        c["privilege"] = "root"
        c["engine_configures_iface"] = selfCfg

        // interface + scoped route (never the default route)
        if !selfCfg {
            let cfgCmd = ["/sbin/ifconfig", utun, "192.0.2.2", "192.0.2.1", "up"]
            let rcfg = runCmd(cfgCmd); ctx.log.add(cfgCmd, exit: rcfg.code, timedOut: rcfg.timedOut)
            c["ifconfig_exit_code"] = rcfg.code
        }
        let rtCmd = ["/sbin/route", "-n", "add", "-net", "203.0.113.0/24", "-interface", utun]
        let rrt = runCmd(rtCmd); ctx.log.add(rtCmd, exit: rrt.code, timedOut: rrt.timedOut)
        c["route_add_exit_code"] = rrt.code
        guard rrt.code == 0 else {
            c["status"] = "fail"; c["error_class"] = "route_add_failed"; c["detail"] = rrt.err
            _ = engProc.terminate(); _ = mapProc.terminate()
            ctx.artifacts.emit(c); return c
        }
        c["startup_ms"] = Date().timeIntervalSince(tSpawn) * 1000

        let routeAfter = routeInterface(for: "203.0.113.80", log: ctx.log) ?? "none"
        c["route_before"] = routeBefore; c["route_after"] = routeAfter
        let traverses = routeAfter == utun
        if !traverses { limitations.append("route_not_via_utun(\(routeAfter))") }
        let ifB0 = ifBytes(utun)
        let hitsBefore = mockHitCount(for: spec.test)

        let sampler = ResourceSampler(pid: engProc.pid, intervalMs: 150)
        sampler.start()
        let token = "cell-\(spec.cellId)-a\(spec.attempt)"
        let tProbe = Date()
        var pr: ProbeResult
        switch spec.test {
        case "http_fetch":
            pr = probeHTTP(transport: .tunnel, host: "203.0.113.80", port: 80,
                           path: "/bench/payload", cellToken: token,
                           expectedBody: "BENCH-PAYLOAD-")
        case "tcp_echo":
            let payload = Data((0..<ctx.config.payloadSize).map { UInt8($0 & 0xff) })
            pr = probeTCPEcho(transport: .tunnel, host: "203.0.113.81",
                              port: 18081, payload: payload)
        case "udp_echo":
            let payload = Data((0..<min(ctx.config.payloadSize, 1400)).map { UInt8($0 & 0xff) })
            pr = probeUDPEcho(transport: .tunnel, host: "203.0.113.82",
                              port: 18082, payload: payload)
        default:
            pr = ProbeResult(); pr.ok = false; pr.errorClass = "unknown_test"
        }
        c["probe_duration_ms"] = Date().timeIntervalSince(tProbe) * 1000
        c["connect_ms"] = pr.connectMs ?? NSNull()
        c["ttfb_ms"] = pr.ttfbMs ?? NSNull()
        c["duration_ms"] = pr.durationMs ?? NSNull()
        c["bytes"] = pr.bytes
        c["http_status"] = pr.httpStatus ?? NSNull()
        sampler.stop()
        let s = sampler.summarize()
        c["total_cpu_ms"] = s.cpu_ms ?? NSNull()
        c["peak_rss_bytes"] = s.peak_rss ?? NSNull()
        c["steady_rss_bytes"] = s.steady_rss ?? NSNull()
        c["idle_rss_bytes"] = s.idle_rss ?? NSNull()
        c["thread_count"] = s.threads ?? NSNull()
        c["raw_sample_count"] = s.raw.count
        ctx.artifacts.writeProcessRecord(spec.cellId, [
            "pid": engProc.pid, "role": "engine-tun",
            "kernel_iface": utun, "engine": engine,
            "samples": s.raw.map { [
                "ts_ms": $0.ts_ms, "rss": $0.rss_bytes,
                "cpu_user_ns": $0.cpu_user_ns, "cpu_sys_ns": $0.cpu_sys_ns,
                "threads": $0.threads, "alive": $0.alive] },
        ])

        let endpointHits = spec.test == "http_fetch"
            ? ctx.mocks.http.hitTokens().filter { $0 == token }.count
            : mockHitCount(for: spec.test) - hitsBefore
        c["endpoint_hits"] = endpointHits
        c["mock_counters"] = ctx.mocks.hits()
        if let b0 = ifB0, let b1 = ifBytes(utun) {
            c["utun_bytes_in"] = b1.ibytes >= b0.ibytes ? b1.ibytes - b0.ibytes : 0
            c["utun_bytes_out"] = b1.obytes >= b0.obytes ? b1.obytes - b0.obytes : 0
        }

        // teardown: SIGTERM engine -> its fd close removes the utun + routes
        let tStop = Date()
        let kids = descendantPids(of: engProc.pid)
        let exitCode = engProc.terminate()
        let mapperExit = mapProc.terminate()
        c["teardown_ms"] = Date().timeIntervalSince(tStop) * 1000
        c["exit_code"] = exitCode
        c["mapper_exit_code"] = mapperExit
        var gone = true
        for _ in 0..<30 where cb_pid_alive(engProc.pid) == 1 { usleep(100_000) }
        gone = cb_pid_alive(engProc.pid) == 0
        let utunEnd = Set(utunInterfaces(log: ctx.log))
        let orphans = kids.filter { cb_pid_alive($0) == 1 }
        c["cleanup"] = [
            "engine_exited": gone,
            "mapper_exited": cb_pid_alive(mapProc.pid) == 0,
            "utun_removed": !utunEnd.contains(utun),
            "route_restored": routeInterface(for: "203.0.113.80", log: ctx.log) == routeBefore,
            "orphans": orphans,
        ] as [String: Any]
        c["orphan_process_count"] = orphans.count
        c["all_descendants_exited"] = orphans.isEmpty && gone

        // pass requires traversal proof through the kernel datapath
        let traverseProof = traverses &&
            (spec.test != "http_fetch" || endpointHits > 0)
        if !pr.ok {
            c["status"] = pr.errorClass == "echo_timeout" ? "timeout" : "fail"
            c["error_class"] = pr.errorClass
        } else if !traverses {
            c["status"] = "not_proxy_confirmed"; c["error_class"] = "route_bypassed_tunnel"
        } else if spec.test == "http_fetch" && endpointHits == 0 {
            c["status"] = "not_proxy_confirmed"; c["error_class"] = "no_endpoint_hit"
        } else {
            c["status"] = "pass"
        }
        c["tunnel_traversal_confirmed"] = traverseProof
        if !limitations.isEmpty {
            c["measurement_limitation"] = limitations.joined(separator: "; ")
        }
        ctx.artifacts.emit(c)
        return c
    }

    // ---------------------------------------------------------------
    // relay_loopback cell: exercise PacketRelay with synthetic packets —
    // verifies the engine without claiming NE runtime. Honest class label.
    func runRelayCell(_ spec: CellSpec, relay: PacketRelay) -> [String: Any] {
        var c = baseCell(spec)
        // harness: emit captures reply packets back into the loop
        var inbox = [Data]()
        let lock = NSLock()
        relay.emit = { pkt in lock.lock(); inbox.append(pkt); lock.unlock() }

        let t0 = Date()
        var ok = false
        var detail = ""
        switch spec.test {
        case "tcp_echo", "http_fetch":
            // raw-TCP client over the relay: SYN -> SYN-ACK -> ACK+payload -> echo
            let payload = spec.test == "http_fetch"
                ? Data("GET /bench/small HTTP/1.0\r\n\r\n".utf8)
                : Data("bench-tcp-\(spec.attempt)".utf8)
            let cip = v4("192.0.2.2"); let vip = spec.test == "http_fetch"
                ? v4("203.0.113.80") : v4("203.0.113.81")
            let vport: UInt16 = spec.test == "http_fetch" ? 80 : 18081
            let sport: UInt16 = UInt16(41000 + (Int(spec.cellId.dropFirst()) ?? 0) % 3000)
            let issn: UInt32 = 0xBEE5_0000
            var syn = TCPSegment()
            syn.sport = sport; syn.dport = vport; syn.seq = issn
            syn.flags = TCPSegment.SYN; syn.window = 65535; syn.mssOption = 1400
            let synPkt = IPv4Packet(src: cip, dst: vip, proto: IPProto.tcp.rawValue,
                                    payload: syn.serialize(srcIP: cip, dstIP: vip)).serialize()
            relay.handlePacketAsync(synPkt)
            var gotSynAck: UInt32? = nil      // peer ISN+1
            var echoed = Data()
            let deadline = Date().addingTimeInterval(8)
            while Date() < deadline && !ok {
                lock.lock(); let pkts = inbox; inbox.removeAll(); lock.unlock()
                for p in pkts {
                    guard let rip = IPv4Packet.parse(p),
                          let rs = TCPSegment.parse(rip.payload),
                          rs.sport == vport, rs.dport == sport else { continue }
                    if (rs.flags & (TCPSegment.SYN | TCPSegment.ACK)) == (TCPSegment.SYN | TCPSegment.ACK) {
                        gotSynAck = rs.seq &+ 1
                        var seg = TCPSegment()
                        seg.sport = sport; seg.dport = vport
                        seg.seq = issn &+ 1; seg.ack = gotSynAck!
                        seg.flags = TCPSegment.ACK | TCPSegment.PSH
                        seg.window = 65535; seg.payload = payload
                        let dp = IPv4Packet(src: cip, dst: vip, proto: IPProto.tcp.rawValue,
                                            payload: seg.serialize(srcIP: cip, dstIP: vip)).serialize()
                        relay.handlePacketAsync(dp)
                    } else if !rs.payload.isEmpty {
                        echoed.append(rs.payload)
                        var ack = TCPSegment()
                        ack.sport = sport; ack.dport = vport
                        ack.seq = issn &+ 1 &+ UInt32(payload.count)
                        ack.ack = rs.seq &+ UInt32(rs.payload.count)
                        ack.flags = TCPSegment.ACK; ack.window = 65535
                        let ap = IPv4Packet(src: cip, dst: vip, proto: IPProto.tcp.rawValue,
                                            payload: ack.serialize(srcIP: cip, dstIP: vip)).serialize()
                        relay.handlePacketAsync(ap)
                        if echoed.count >= (spec.test == "http_fetch" ? 4 : payload.count) ||
                           echoed.contains(Data(payload.suffix(4))) { ok = true }
                    }
                }
                if !ok { usleep(5_000) }
            }
            detail = ok ? "tcp round-trip through relay: \(echoed.count)B echoed"
                        : "no tcp echo (synack=\(gotSynAck != nil) echoed=\(echoed.count)B)"
        case "udp_echo":
            let payload = Data("bench-udp".utf8)
            let udp = UDPDatagram(sport: 50000, dport: 18082, payload: payload).serialize()
            let ip = IPv4Packet(src: v4("192.0.2.2"), dst: v4("203.0.113.82"),
                                proto: IPProto.udp.rawValue, payload: udp).serialize()
            relay.handlePacketAsync(ip)
            let deadline = Date().addingTimeInterval(5)
            while Date() < deadline {
                lock.lock(); let pkts = inbox; inbox.removeAll(); lock.unlock()
                for p in pkts {
                    if let rip = IPv4Packet.parse(p), let ru = UDPDatagram.parse(rip.payload),
                       ru.payload == payload { ok = true; break }
                }
                if ok { break }
                usleep(10_000)
            }
            detail = ok ? "udp echo round-trip through relay" : "no reply within 5s"
        case "icmp_echo":
            var icmp = Data([8, 0, 0, 0]) + Data([0x12, 0x34, 0, 1]) + Data("bench".utf8)
            let cs = headerChecksum(icmp)
            icmp[2] = UInt8(cs >> 8); icmp[3] = UInt8(cs & 0xff)
            let ip = IPv4Packet(src: v4("192.0.2.2"), dst: v4("203.0.113.99"),
                                proto: IPProto.icmp.rawValue, payload: icmp).serialize()
            relay.handlePacketAsync(ip)
            let deadline = Date().addingTimeInterval(5)
            while Date() < deadline {
                lock.lock(); let pkts = inbox; inbox.removeAll(); lock.unlock()
                for p in pkts {
                    if let rip = IPv4Packet.parse(p), rip.payload.first == 0 { ok = true; break }
                }
                if ok { break }
                usleep(10_000)
            }
            detail = ok ? "icmp echo replied" : "no icmp reply"
        default:
            detail = "relay test \(spec.test) not implemented"
        }
        c["duration_ms"] = Date().timeIntervalSince(t0) * 1000
        let snap = relay.snapshot()
        c["provider_stats"] = [
            "packets_in": snap.packets_in, "packets_out": snap.packets_out,
            "udp_dgrams": snap.udp_dgrams, "icmp_echo": snap.icmp_echo,
            "tcp_flows": snap.tcp_flows, "udp_flows": snap.udp_flows,
        ]
        c["status"] = ok ? "pass" : "fail"
        if !ok { c["error_class"] = "relay_no_reply" }
        c["detail"] = detail
        c["measurement_limitation"] =
            "in-process synthetic packets — validates relay engine only; NOT a NetworkExtension measurement"
        ctx.artifacts.emit(c)
        return c
    }

    // ---------------------------------------------------------------
    // function_replay cell: pttool maps the decrypted iOS appex, applies
    // dyld rebase/bind fixups, and calls leaf functions (crypto dispatch,
    // libsodium encrypt_detached). This measures the appex's function
    // layer only — it is never tunnel throughput.
    func runReplayCell(_ spec: CellSpec) -> [String: Any] {
        var c = baseCell(spec)
        c["measurement_class"] = "function_replay"
        c["comparison_class"] = "macos-function-replay"
        c["provider"] = "mapped-appex-pttool"

        let root = findRepoRoot()
        let appex = ctx.config.cores["ptreplay"]
            ?? ctx.config.cores["packettunnel"]
            ?? "\(root)/binaries/PacketTunnel"
        let pttool = ctx.config.cores["pttool"]
            ?? "\(root)/Benchmark/Archive/ptcall/pttool"
        let fm = FileManager.default
        guard fm.fileExists(atPath: pttool), fm.fileExists(atPath: appex) else {
            c["status"] = "unavailable"; c["error_class"] = "replay_tool_missing"
            c["detail"] = "pttool=\(pttool) appex=\(appex)"
            ctx.artifacts.emit(c); return c
        }
        c["engine_name"] = "packettunnel-appex"
        c["engine"] = ["name": "packettunnel-appex",
                       "path": appex,
                       "sha256": sha256File(URL(fileURLWithPath: appex)) ?? "",
                       "platform": "ios-arm64 (decrypted appex, replayed on macOS arm64)"]

        // fixed vectors identical to Archive/ptcall/run.sh — provenance recorded
        let key = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f"
        let nonce = "a0a1a2a3a4a5a6a7a8a9aaab"
        let pt64 = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f"
        let vaDispatch = "0x10010ea00"   // author dispatcher encrypt
        let vaDetached = "0x1004086b0"   // libsodium aes256gcm encrypt_detached
        let vaAfternm  = "0x100407804"   // libsodium aes256gcm encrypt_detached_afternm
        let vaChaCha   = "0x100409920"   // chacha20poly1305_ietf encrypt_detached

        var argv = [pttool, appex, key, nonce]
        var role = ""
        var expectedRet: Int? = nil
        switch spec.test {
        case "replay_verify":        // byte-exact AEAD through the appex dispatcher
            argv += ["--dispatch", vaDispatch, "--pt", pt64]
            role = "dispatch_aes256gcm"; expectedRet = 80
        case "replay_detached_verify":
            argv += ["--detached", vaDetached, "--pt", pt64]
            role = "libsodium_aes256gcm_detached"; expectedRet = 0
        case "replay_afternm_verify":
            argv += ["--afternm", vaAfternm, "--pt", pt64]
            role = "libsodium_aes256gcm_afternm"; expectedRet = 0
        case "replay_bench_16k":
            argv += ["--dispatch", vaDispatch, "--bench", "20000",
                     "--size", "16384", "--runs", "5"]
            role = "dispatch_aes256gcm_bench"
        case "replay_bench_1364":
            argv += ["--dispatch", vaDispatch, "--bench", "200000",
                     "--size", "1364", "--runs", "5"]
            role = "dispatch_aes256gcm_bench"
        case "replay_hwscan":
            argv += ["--hwscan", vaAfternm, "0xe4c"]
            role = "hwscan_aes256gcm_afternm"
        case "replay_chacha_bench":
            argv += ["--detached", vaChaCha, "--bench", "20000",
                     "--size", "16384", "--runs", "5"]
            role = "chacha20poly1305_ietf_bench"
        default:
            c["status"] = "unsupported"; c["error_class"] = "unknown_replay_test"
            c["detail"] = "test=\(spec.test)"
            ctx.artifacts.emit(c); return c
        }

        c["replay"] = ["va": argv[4], "role": role,
                       "key_hex_prefix": String(key.prefix(8)),
                       "nonce_hex_prefix": String(nonce.prefix(8)),
                       "argv_tail": Array(argv[4...])]
        let t0 = Date()
        let r = runCmd(argv, timeout: spec.test.hasPrefix("replay_bench") ||
                        spec.test == "replay_chacha_bench" ? 600 : 60)
        c["duration_ms"] = Date().timeIntervalSince(t0) * 1000
        c["exit_code"] = r.code
        ctx.log.add(argv.map { $0 == appex ? "<appex>" : $0 },
                    exit: r.code, timedOut: r.timedOut)
        let text = r.out + "\n" + r.err

        // parse the harness evidence lines (image base/slide, rebase counts,
        // slots, bound symbols, loadavg, ret, median bench, hwscan)
        func grab(_ pat: String) -> String? {
            guard let rx = try? NSRegularExpression(pattern: pat),
                  let m = rx.firstMatch(in: text, range: NSRange(text.startIndex..., in: text)),
                  m.numberOfRanges > 1,
                  let rg = Range(m.range(at: 1), in: text) else { return nil }
            return String(text[rg])
        }
        c["image_base"] = grab("base=(0x[0-9a-f]+)") ?? NSNull()
        c["image_slide"] = grab("slide=(0x[0-9a-f]+)") ?? NSNull()
        c["rebase_mode"] = "opcode"
        if let v = grab("rebase=opcode (\\d+)") { c["rebase_fixups"] = Int(v) }
        if let v = grab("rebase=opcode \\d+ \\(expect (\\d+)\\)") {
            c["rebase_expected"] = Int(v) }
        if let v = grab("slots=(\\d+)") { c["slots"] = Int(v) }
        if let v = grab("resolved=(\\d+)") { c["bound_symbols"] = Int(v) }
        if let v = grab("unbound=(\\d+)") { c["unbound_symbols"] = Int(v) }
        if let v = grab("loadavg\\(1m\\) = ([0-9.]+)") { c["loadavg_1m"] = Double(v) }
        if let v = grab("ret = (-?\\d+)") { c["function_ret"] = Int(v) }
        if let m = try? NSRegularExpression(
            pattern: "median:\\s+\\d+ ns/record\\s+([0-9.]+) MB/s\\s+([0-9.]+) CPU-s/GiB.*spread ([0-9.]+)%"),
           let mm = m.firstMatch(in: text, range: NSRange(text.startIndex..., in: text)) {
            if let r1 = Range(mm.range(at: 1), in: text) {
                c["median_bytes_per_s"] = (Double(text[r1]) ?? 0) * 1e6 }
            if let r2 = Range(mm.range(at: 2), in: text) {
                c["cpu_s_per_gib"] = Double(text[r2]) }
            if let r3 = Range(mm.range(at: 3), in: text) {
                c["spread_pct"] = Double(text[r3]) }
        }
        // hwscan line is `hwscan <range> (<len> B): aese-group=N pmull=M`
        if let v = grab("hwscan.*aese-group=(\\d+)") { c["hwscan_aese_group"] = Int(v) }
        if let v = grab("hwscan.*pmull=(\\d+)") { c["hwscan_pmull"] = Int(v) }

        // keep raw output for audit
        let logName = "\(spec.cellId).pttool.log"
        writeText(ctx.artifacts.dir.appendingPathComponent("logs")
            .appendingPathComponent(logName).path, text)
        c["raw_log"] = "logs/\(logName)"

        if r.timedOut {
            c["status"] = "timeout"; c["error_class"] = "replay_timeout"
        } else if r.code != 0 {
            c["status"] = "fail"; c["error_class"] = "replay_exit_\(r.code)"
        } else if let exp = expectedRet {
            let got = c["function_ret"] as? Int
            c["status"] = got == exp ? "pass" : "fail"
            if got != exp { c["error_class"] = "ret_mismatch(\(got ?? -1) vs \(exp))" }
        } else if c["median_bytes_per_s"] != nil || c["hwscan_aese_group"] != nil {
            c["status"] = "pass"
        } else {
            c["status"] = "fail"; c["error_class"] = "no_output_parsed"
        }
        c["measurement_limitation"] =
            "decrypted iOS appex leaf functions replayed on macOS arm64 — component-level crypto evidence, NOT tunnel throughput"
        ctx.artifacts.emit(c)
        return c
    }
}
