import Foundation

// MARK: - ResourceSampler — samples a target process (extension or core) via
// proc_pidinfo/proc_pid_rusage. Polls at a fixed interval, keeps raw samples
// (not just aggregates) and computes idle/steady/peak RSS, cpu ms, threads.

struct ProcSample: Codable {
    var ts_ms: Double              // ms since sampling started
    var rss_bytes: UInt64
    var phys_footprint: UInt64
    var peak_footprint: UInt64
    var cpu_user_ns: UInt64
    var cpu_sys_ns: UInt64
    var threads: Int32
    var alive: Bool
    var comm: String
}

final class ResourceSampler {
    let pid: Int32
    let intervalMs: Double
    private var running = false
    private var thread: Thread?
    private(set) var samples = [ProcSample]()
    private let lock = NSLock()
    private let t0 = Date()
    private(set) var limitations = [String]()

    init(pid: Int32, intervalMs: Double = 150) {
        self.pid = pid
        self.intervalMs = intervalMs
    }

    func start() {
        running = true
        thread = Thread { [weak self] in self?.loop() }
        thread?.start()
    }

    func stop() {
        running = false
        thread?.cancel()
        thread = nil
    }

    private func loop() {
        while running && !Thread.current.isCancelled {
            take()
            Thread.sleep(forTimeInterval: intervalMs / 1000.0)
        }
    }

    func take() {
        var ti = cb_taskinfo_t()
        var peak: UInt64 = 0, foot: UInt64 = 0
        let ok = cb_task_info(pid, &ti)
        _ = cb_rusage_peak(pid, &peak, &foot)
        var comm = [CChar](repeating: 0, count: 64)
        _ = cb_pid_comm(pid, &comm, 64)
        let s = ProcSample(
            ts_ms: Date().timeIntervalSince(t0) * 1000,
            rss_bytes: ok == 0 ? ti.resident_size : 0,
            phys_footprint: foot,
            peak_footprint: peak,
            cpu_user_ns: ok == 0 ? ti.total_user_ns : 0,
            cpu_sys_ns: ok == 0 ? ti.total_system_ns : 0,
            threads: ok == 0 ? ti.threads_current : 0,
            alive: ok == 0,
            comm: String(cString: comm))
        lock.lock(); samples.append(s); lock.unlock()
    }

    /// Snapshot once without starting the loop (for `stats` command).
    static func once(pid: Int32) -> ProcSample {
        let s = ResourceSampler(pid: pid)
        s.take()
        return s.samples.first!
    }

    struct Summary {
        var cpu_ms: Double?
        var idle_rss: UInt64?
        var steady_rss: UInt64?
        var peak_rss: UInt64?
        var peak_footprint: UInt64?
        var threads: Int32?
        var raw: [ProcSample]
    }

    /// idle = mean of first-2 samples; steady = mean of middle band;
    /// peak = max. cpu = delta of monotonic counters across the window.
    func summarize(phase: (start: Date, end: Date)? = nil) -> Summary {
        lock.lock(); let ss = samples; lock.unlock()
        let windowStartMs = phase.map { $0.start.timeIntervalSince(t0) * 1000 } ?? 0
        let windowEndMs = phase.map { $0.end.timeIntervalSince(t0) * 1000 } ?? .infinity
        let inWindow = ss.filter { $0.ts_ms >= windowStartMs && $0.ts_ms <= windowEndMs }
        let use = inWindow.isEmpty ? ss : inWindow
        var out = Summary(raw: ss)
        guard !use.isEmpty else {
            limitations.append("no_samples")
            return out
        }
        let alive = use.filter { $0.alive }
        guard let first = use.first, let last = use.last else { return out }
        if last.alive {
            let dns = Double(last.cpu_user_ns + last.cpu_sys_ns) -
                      Double(first.cpu_user_ns + first.cpu_sys_ns)
            out.cpu_ms = max(0, dns / 1e6)
        }
        let rss = alive.map { $0.rss_bytes }
        if !rss.isEmpty {
            out.idle_rss = rss.prefix(2).reduce(0,+) / UInt64(min(2, rss.count))
            let mid = rss.dropFirst(rss.count/4).dropLast(rss.count/4)
            out.steady_rss = mid.isEmpty ? out.idle_rss : mid.reduce(0,+) / UInt64(mid.count)
            out.peak_rss = rss.max()
        }
        out.peak_footprint = alive.map { $0.peak_footprint }.max()
        out.threads = alive.map { $0.threads }.max()
        return out
    }
}

// MARK: - interface byte counters + route table inspection

func ifBytes(_ ifname: String) -> (ibytes: UInt64, obytes: UInt64)? {
    var i: UInt64 = 0, o: UInt64 = 0
    return cb_if_bytes(ifname, &i, &o) == 0 ? (i, o) : nil
}

func routeInterface(for ip: String, log: CommandLog?) -> String? {
    let r = runCmd(["/sbin/route", "-n", "get", ip])
    log?.add(["/sbin/route", "-n", "get", ip], exit: r.code, timedOut: r.timedOut)
    for line in r.out.split(separator: "\n") {
        let t = line.trimmingCharacters(in: .whitespaces)
        if t.hasPrefix("interface:") {
            return String(t.dropFirst("interface:".count)).trimmingCharacters(in: .whitespaces)
        }
    }
    return nil
}

func utunInterfaces(log: CommandLog?) -> [String] {
    let r = runCmd(["/sbin/ifconfig", "-l"])
    log?.add(["/sbin/ifconfig", "-l"], exit: r.code, timedOut: r.timedOut)
    return r.out.split(separator: " ")
        .map { $0.trimmingCharacters(in: .whitespacesAndNewlines) }
        .filter { $0.hasPrefix("utun") }
}

/// Find a PID whose executable path contains the given marker
/// (e.g. "BenchTunnel.appex"). Real extension PID discovery, no guessing.
func findPidByPath(_ marker: String) -> Int32? {
    var pids = [Int32](repeating: 0, count: 4096)
    let n = Int(cb_list_all_pids(&pids, 4096))
    var buf = [CChar](repeating: 0, count: 4096)
    for i in 0..<n {
        let pid = pids[i]
        if pid <= 0 { continue }
        if cb_pid_path(pid, &buf, Int32(buf.count)) == 0 {
            let p = String(cString: buf)
            if p.contains(marker) { return pid }
        }
        buf[0] = 0
    }
    return nil
}
