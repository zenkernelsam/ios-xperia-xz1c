import Foundation
import NetworkExtension

// MARK: - Agent — command dispatcher. CLI invocations (each is a fresh
// process; NE state is rehydrated via loadAllFromPreferences):
//   prepare | start | health | run | stop | stats | artifact | relaytest
// Every command prints a JSON result to stdout — the machine interface the
// Windows ClientBench side consumes over ssh.

struct AgentOutcome {
    var ok = false
    var command = ""
    var errorClass: String?
    var detail: String?
    var exitCode: Int32 = 0
    var data = [String: Any]()
    func json() -> String {
        var o: [String: Any] = [
            "ok": ok, "command": command, "exit_code": exitCode,
            "platform": "macos", "ts": utcNow(),
        ]
        if let e = errorClass { o["error_class"] = e }
        if let d = detail { o["detail"] = d }
        for (k, v) in data { o[k] = v }
        return jsonString(o)
    }
}

final class Agent {
    let config: AgentConfig
    let log = CommandLog()
    let mocks = MockSet()

    init(config: AgentConfig) { self.config = config }

    // -- gates shared by prepare/run --------------------------------------
    func preflight() -> (gates: [GateResult], blocker: GateResult?) {
        let pf = Preflight(log: log, appexPath: config.appexPath,
                           expectedBundleId: config.providerBundleId)
        return pf.run()
    }

    // ---------------------------------------------------------------- cmd
    func cmdPrepare() -> AgentOutcome {
        var out = AgentOutcome(); out.command = "prepare"
        let (gates, blocker) = preflight()
        out.data["gates"] = gates.map {
            ["name": $0.name, "pass": $0.pass, "required": $0.required,
             "detail": $0.detail, "command": $0.command ?? NSNull(),
             "exit_code": $0.exitCode ?? NSNull()] as [String: Any]
        }
        out.data["machine"] = machineInfo()
        if let b = blocker {
            out.ok = false; out.exitCode = 2
            out.errorClass = "preflight_blocked"
            out.detail = "first failing gate: \(b.name) — \(b.detail)"
        } else {
            // structural gates passed: attempt the NE save (consent prompt may appear)
            let ctl = NEController(providerBundleId: config.providerBundleId,
                                   configName: config.vpnConfigName)
            let r = ctl.prepareManager(providerConfig: [:], serverAddr: "127.0.0.1")
            out.data["save_to_preferences"] = [
                "ok": r.ok, "exit_code": r.exitCode,
                "error_class": r.errorClass ?? NSNull(), "detail": r.detail ?? NSNull(),
            ]
            out.ok = r.ok
            if !r.ok {
                out.exitCode = r.exitCode
                out.errorClass = r.errorClass
                out.detail = r.detail
            }
        }
        out.data["command_log"] = log.entries.map {
            ["ts": $0.ts, "argv": $0.argv, "exit": $0.exit, "timed_out": $0.timed_out] as [String: Any]
        }
        return out
    }

    func cmdStart() -> AgentOutcome {
        var out = AgentOutcome(); out.command = "start"
        let ctl = NEController(providerBundleId: config.providerBundleId,
                               configName: config.vpnConfigName)
        let prep = ctl.prepareManager(providerConfig: defaultProviderConfig(), serverAddr: "127.0.0.1")
        guard prep.ok else {
            out.errorClass = prep.errorClass; out.detail = prep.detail
            out.exitCode = prep.exitCode; return out
        }
        let st = ctl.startTunnel()
        out.data["prepare_exit_code"] = prep.exitCode
        out.data["start_exit_code"] = st.exitCode
        if st.ok {
            var extPid: Int32? = nil
            for _ in 0..<40 {
                if let p = findPidByPath("BenchTunnel.appex") { extPid = p; break }
                usleep(100_000)
            }
            out.ok = true
            out.data["status"] = ctl.status()
            out.data["extension_pid"] = extPid ?? NSNull()
            out.data["utun_new"] = Array(Set(utunInterfaces(log: log)))
        } else {
            out.errorClass = st.errorClass; out.detail = st.detail; out.exitCode = st.exitCode
        }
        return out
    }

    func cmdHealth() -> AgentOutcome {
        var out = AgentOutcome(); out.command = "health"
        let ctl = NEController(providerBundleId: config.providerBundleId,
                               configName: config.vpnConfigName)
        var done = false; var mgrs: [NETunnelProviderManager] = []
        NETunnelProviderManager.loadAllFromPreferences { m, _ in mgrs = m ?? []; done = true }
        let dl = Date().addingTimeInterval(20)
        while !done && Date() < dl {
            RunLoop.current.run(mode: .default, before: Date().addingTimeInterval(0.05))
        }
        if let mgr = mgrs.first(where: { $0.localizedDescription == config.vpnConfigName }) {
            out.data["status"] = statusName(mgr.connection.status)
            out.data["enabled"] = mgr.isEnabled
        } else {
            out.data["status"] = "no_config"
        }
        if let p = findPidByPath("BenchTunnel.appex") {
            let s = ResourceSampler.once(pid: p)
            out.data["extension_pid"] = p
            out.data["extension_alive"] = s.alive
            out.data["extension_rss_bytes"] = s.rss_bytes
            out.data["extension_threads"] = s.threads
            out.data["extension_comm"] = s.comm
        } else {
            out.data["extension_pid"] = NSNull()
        }
        out.ok = true
        return out
    }

    func cmdStop() -> AgentOutcome {
        var out = AgentOutcome(); out.command = "stop"
        let ctl = NEController(providerBundleId: config.providerBundleId,
                               configName: config.vpnConfigName)
        // rehydrate manager from preferences
        var done = false; var mgrs: [NETunnelProviderManager] = []
        NETunnelProviderManager.loadAllFromPreferences { m, _ in mgrs = m ?? []; done = true }
        let dl = Date().addingTimeInterval(20)
        while !done && Date() < dl {
            RunLoop.current.run(mode: .default, before: Date().addingTimeInterval(0.05))
        }
        if let mgr = mgrs.first(where: { $0.localizedDescription == config.vpnConfigName }) {
            if mgr.connection.status == .connected || mgr.connection.status == .connecting {
                mgr.connection.stopVPNTunnel()
                // wait for disconnect
                let dl2 = Date().addingTimeInterval(15)
                while Date() < dl2 {
                    RunLoop.current.run(mode: .default,
                                        before: Date().addingTimeInterval(0.1))
                    if mgr.connection.status == .disconnected ||
                       mgr.connection.status == .invalid { break }
                }
            }
            let r = ctl.removeManager()
            out.ok = r.ok
            out.data["config_removed"] = r.ok
            out.data["remove_exit_code"] = r.exitCode
            out.data["status_after"] = statusName(mgr.connection.status)
            if !r.ok { out.errorClass = r.errorClass; out.exitCode = r.exitCode }
            return out
        }
        out.ok = true
        out.data["status_after"] = "no_config"
        return out
    }

    func cmdStats() -> AgentOutcome {
        var out = AgentOutcome(); out.command = "stats"
        out.ok = true
        out.data["machine"] = machineInfo()
        if let p = findPidByPath("BenchTunnel.appex") {
            let s = ResourceSampler.once(pid: p)
            out.data["extension"] = [
                "pid": p, "alive": s.alive, "rss_bytes": s.rss_bytes,
                "phys_footprint": s.phys_footprint, "threads": s.threads,
                "cpu_user_ns": s.cpu_user_ns, "cpu_sys_ns": s.cpu_sys_ns,
            ]
        }
        out.data["utun_interfaces"] = utunInterfaces(log: log)
        out.data["mocks"] = mocks.hits()
        return out
    }

    // ------------------------------------------------------------- run ---
    /// plan JSON: {"run_id","cores":[...],"tests":[...],"warmups":N,
    ///             "attempts":N,"socks_port":P,"configs":{core:path}}
    func cmdRun(planPath: String) -> AgentOutcome {
        var out = AgentOutcome(); out.command = "run"
        guard let planObj = readJSONFile(planPath) as? [String: Any] else {
            out.errorClass = "bad_plan"; out.detail = "cannot parse \(planPath)"
            out.exitCode = 2; return out
        }
        let runId = planObj["run_id"] as? String
            ?? "run-\(Int(Date().timeIntervalSince1970))"
        let tests = planObj["tests"] as? [String] ?? ["http_fetch"]
        let cores = planObj["cores"] as? [String] ?? []
        let warmups = planObj["warmups"] as? Int ?? config.warmupAttempts
        let attempts = planObj["attempts"] as? Int ?? config.timedAttempts
        let cfgPaths = planObj["configs"] as? [String: String] ?? [:]
        var socksPorts = config.socksPorts
        if let pm = planObj["socks_ports"] as? [String: Int] {
            for (k, v) in pm { socksPorts[k] = UInt16(v) }
        }

        let artifacts = ArtifactWriter(root: config.artifactsRoot, runId: runId)
        guard artifacts.writable else {
            var out = AgentOutcome(); out.command = "run"
            out.errorClass = "artifact_dir_unwritable"; out.exitCode = 2
            out.detail = artifacts.dir.path
            return out
        }
        artifacts.openCells()
        mocks.start()
        defer { mocks.stop() }

        let (gates, blocker) = preflight()
        artifacts.writeManifest([
            "run_id": runId, "platform": "macos", "host": machineInfo(),
            "plan": planObj, "preflight": gates.map {
                ["name": $0.name, "pass": $0.pass, "required": $0.required,
                 "detail": $0.detail, "exit_code": $0.exitCode ?? NSNull()] as [String: Any]
            },
            "agent_command_log": [],   // filled at end via finalize extra
        ])

        // default relay endpoint map (tunnel vIP -> loopback mock)
        var runConfig = config
        if runConfig.relayMapPath.isEmpty {
            let mp = artifacts.dir.appendingPathComponent("work/relay-map.json").path
            writeText(mp, jsonString([
                "tcp": ["203.0.113.80:80": "127.0.0.1:18080",
                        "203.0.113.81:18081": "127.0.0.1:18081"],
                "udp": ["203.0.113.82:18082": "127.0.0.1:18082"],
            ]))
            runConfig.relayMapPath = mp
        }
        let ctx = CellContext(artifacts: artifacts, log: log,
                              mocks: mocks, config: runConfig)
        let runner = CellRunner(ctx: ctx)
        var cellNo = 0
        let specs: [(CellSpec, String?)] = {
            var l = [(CellSpec, String?)]()
            for core in cores {
                for test in tests {
                    for w in 0..<(warmups + attempts) {
                        cellNo += 1
                        var s = CellSpec()
                        s.runId = runId
                        s.cellId = String(format: "c%04d", cellNo)
                        s.core = core; s.test = test
                        s.attempt = w < warmups ? w + 1 : w - warmups + 1
                        s.warmup = w < warmups
                        s.socksPort = socksPorts[core] ?? config.socksPort
                        switch core {
                        case "benchtunnel":
                            s.measurementClass = "native_packet_tunnel"
                            s.comparisonClass = "macos-ne-packet-tunnel"
                        case "utunrelay":
                            s.measurementClass = "native_utun"
                            s.comparisonClass = "macos-utun-relay"
                        case let e where e.hasSuffix("-tun"):
                            s.measurementClass = "native_utun_engine"
                            s.comparisonClass = "macos-utun-engine"
                        case "ptreplay", "packettunnel-replay":
                            s.measurementClass = "function_replay"
                            s.comparisonClass = "macos-function-replay"
                        case "relay-harness":
                            s.measurementClass = "relay_loopback"
                            s.comparisonClass = "macos-relay-selftest"
                        default:
                            s.measurementClass = "socks_core"
                            s.comparisonClass = "macos-socks-core"
                        }
                        l.append((s, cfgPaths[core]))
                    }
                }
            }
            return l
        }()

        // dedicated relay engine for relay-harness cells (shared across cells)
        let relay = PacketRelay()
        relay.configure(map: [
            "tcp": ["203.0.113.80:80": "127.0.0.1:18080",
                    "203.0.113.81:18081": "127.0.0.1:18081"],
            "udp": ["203.0.113.82:18082": "127.0.0.1:18082"],
        ])
        relay.start()
        defer { relay.stop() }

        for (spec, cfgPath) in specs {
            switch spec.measurementClass {
            case "native_packet_tunnel":
                if let b = blocker {
                    runner.emitBlocked(
                        spec, status: "unavailable", errorClass: "preflight_blocked",
                        detail: "gate \(b.name): \(b.detail)",
                        limitation: "native PacketTunnel not runnable: \(b.name) failed",
                        gates: gates)
                } else {
                    _ = runner.runTunnelCell(spec)
                }
            case "native_utun":
                let bin = config.cores["utunrelay"]
                    ?? "\(FileManager.default.currentDirectoryPath)/build/benchrelay"
                _ = runner.runUtunCell(spec, relayBin: bin,
                                       statsPort: runConfig.relayStatsPort,
                                       mapPath: runConfig.relayMapPath)
            case "native_utun_engine":
                _ = runner.runUtunEngineCell(spec, engine: spec.core,
                                             mapperPort: config.mapperPort)
            case "function_replay":
                _ = runner.runReplayCell(spec)
            case "socks_core":
                _ = runner.runSocksCell(spec, configPath: cfgPath ?? "")
            case "relay_loopback":
                _ = runner.runRelayCell(spec, relay: relay)
            default:
                runner.emitBlocked(spec, status: "unsupported",
                                   errorClass: "unknown_measurement_class",
                                   detail: spec.measurementClass,
                                   limitation: "no runner for this class")
            }
        }

        let leaks = artifacts.scanForLeaks()
        artifacts.finalize(extra: [
            "secret_leak_scan": leaks.isEmpty ? "clean" : leaks,
            "agent_command_log": log.entries.map {
                ["ts": $0.ts, "argv": $0.argv, "exit": $0.exit, "timed_out": $0.timed_out] as [String: Any]
            },
        ])
        out.ok = true
        out.data["run_id"] = runId
        out.data["artifact_dir"] = artifacts.dir.path
        out.data["leak_scan"] = leaks.isEmpty ? "clean" : leaks
        out.exitCode = 0
        return out
    }

    func cmdArtifact(runId: String) -> AgentOutcome {
        var out = AgentOutcome(); out.command = "artifact"
        let d = URL(fileURLWithPath: config.artifactsRoot).appendingPathComponent(runId)
        let fm = FileManager.default
        guard fm.fileExists(atPath: d.path) else {
            out.errorClass = "run_not_found"; out.exitCode = 2
            out.detail = d.path; return out
        }
        var files = [String: String]()   // rel -> sha256
        if let en = fm.enumerator(atPath: d.path) {
            while let rel = en.nextObject() as? String {
                let p = d.appendingPathComponent(rel)
                var isDir: ObjCBool = false
                if fm.fileExists(atPath: p.path, isDirectory: &isDir), !isDir.boolValue,
                   let h = sha256File(p) {
                    files[rel] = h
                }
            }
        }
        out.ok = true
        out.data["artifact_dir"] = d.path
        out.data["files"] = files
        return out
    }

    func cmdRelayTest() -> AgentOutcome {
        var out = AgentOutcome(); out.command = "relaytest"
        mocks.start()
        let relay = PacketRelay()
        relay.configure(map: [
            "tcp": ["203.0.113.80:80": "127.0.0.1:18080",
                    "203.0.113.81:18081": "127.0.0.1:18081"],
            "udp": ["203.0.113.82:18082": "127.0.0.1:18082"],
        ])
        relay.start()
        var inbox = [Data](); let lock = NSLock()
        relay.emit = { pkt in lock.lock(); inbox.append(pkt); lock.unlock() }

        // UDP echo through the relay into the real mock
        let payload = Data("relaytest-udp-\(Int.random(in: 0...9999))".utf8)
        let dgram = UDPDatagram(sport: 50000, dport: 18082, payload: payload).serialize()
        let pkt = IPv4Packet(src: v4("192.0.2.2"), dst: v4("203.0.113.82"),
                             proto: IPProto.udp.rawValue, payload: dgram).serialize()
        relay.handlePacketAsync(pkt)
        var echoed = false
        let dl = Date().addingTimeInterval(8)
        while Date() < dl && !echoed {
            lock.lock(); let pkts = inbox; inbox.removeAll(); lock.unlock()
            for p in pkts {
                if let rip = IPv4Packet.parse(p), let ru = UDPDatagram.parse(rip.payload),
                   ru.payload == payload { echoed = true }
            }
            if !echoed { usleep(20_000) }
        }
        let snap = relay.snapshot()
        relay.stop(); mocks.stop()
        out.ok = echoed
        out.exitCode = echoed ? 0 : 1
        out.data["udp_echo_roundtrip"] = echoed
        out.data["mock_udp_dgrams"] = mocks.udpEcho.count()
        out.data["relay_stats"] = [
            "packets_in": snap.packets_in, "packets_out": snap.packets_out,
            "udp_dgrams": snap.udp_dgrams, "icmp_echo": snap.icmp_echo,
        ]
        if !echoed { out.errorClass = "relay_no_reply" }
        return out
    }

    private func defaultProviderConfig() -> [String: Any] {
        [
            "map": ["tcp": ["203.0.113.80:80": "127.0.0.1:18080",
                            "203.0.113.81:18081": "127.0.0.1:18081"],
                    "udp": ["203.0.113.82:18082": "127.0.0.1:18082"]],
            "remote": "192.0.2.1", "tun_addr": "192.0.2.2",
            "tun_mask": "255.255.255.0", "routes": ["203.0.113.0/24"],
        ]
    }
}
