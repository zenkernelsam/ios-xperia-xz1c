import Foundation

// MARK: - ProcessRunner — spawn a benchmarked process (a proxy core binary),
// supervise it, sample it, and terminate the whole tree. Posix spawn +
// SIGKILL; exit code is always the real waitpid status, never assumed.

final class ManagedProcess {
    let label: String
    let argv: [String]
    let workdir: String
    private(set) var pid: Int32 = 0
    private(set) var exitStatus: Int32?
    private(set) var spawnMs: Double = 0
    private var outFd: Int32 = -1
    private var errFd: Int32 = -1
    private var monitor: DispatchSourceProcess?
    var onExit: (() -> Void)?

    init(label: String, argv: [String], workdir: String,
         stdoutPath: String, stderrPath: String) {
        self.label = label
        self.argv = argv
        self.workdir = workdir
        FileManager.default.createFile(atPath: stdoutPath, contents: nil)
        FileManager.default.createFile(atPath: stderrPath, contents: nil)
        outFd = open(stdoutPath, O_WRONLY | O_APPEND)
        errFd = open(stderrPath, O_WRONLY | O_APPEND)
    }

    @discardableResult
    func start() -> Bool {
        var fileActions: posix_spawn_file_actions_t?
        posix_spawn_file_actions_init(&fileActions)
        posix_spawn_file_actions_adddup2(&fileActions, outFd, STDOUT_FILENO)
        posix_spawn_file_actions_adddup2(&fileActions, errFd, STDERR_FILENO)
        posix_spawn_file_actions_addchdir_np(&fileActions, workdir)
        var pid: pid_t = 0
        let t0 = Date()
        var cArgv: [UnsafeMutablePointer<CChar>?] = argv.map { strdup($0) }
        cArgv.append(nil)
        var cEnv: [UnsafeMutablePointer<CChar>?] = []
        var i = 0
        while let e = environ[i] { cEnv.append(e); i += 1 }
        cEnv.append(nil)
        let rc = posix_spawn(&pid, argv[0], &fileActions, nil, &cArgv, &cEnv)
        posix_spawn_file_actions_destroy(&fileActions)
        for c in cArgv { free(c) }
        spawnMs = Date().timeIntervalSince(t0) * 1000
        guard rc == 0 else { return false }
        self.pid = pid
        monitor = DispatchSource.makeProcessSource(identifier: pid, eventMask: .exit,
                                                   queue: .global())
        monitor?.setEventHandler { [weak self] in
            var st: Int32 = 0
            if waitpid(pid, &st, 0) > 0 { self?.exitStatus = decodeWaitStatus(st) }
            self?.monitor?.cancel()
            self?.onExit?()
        }
        monitor?.resume()
        return true
    }

    var alive: Bool { pid > 0 && cb_pid_alive(pid) == 1 }

    func terminate(timeout: Double = 5) -> Int32 {
        guard pid > 0 else { return 0 }
        if alive { kill(pid, SIGTERM) }
        let deadline = Date().addingTimeInterval(timeout)
        while alive && Date() < deadline { usleep(50_000) }
        if alive { kill(pid, SIGKILL) }
        var st: Int32 = 0
        let wr = waitpid(pid, &st, 0)   // may fail ECHILD if monitor already reaped
        monitor?.cancel()
        if wr > 0 { exitStatus = decodeWaitStatus(st) }
        if outFd >= 0 { close(outFd); outFd = -1 }
        if errFd >= 0 { close(errFd); errFd = -1 }
        return exitStatus ?? -9
    }
}

/// Decode a waitpid status without the W* macros (unavailable in Swift):
/// exited: low 7 bits == 0, exit code in bits 8-15.
/// signaled: low 7 bits = signal number (core-dump bit 0x80 set if dumped).
func decodeWaitStatus(_ st: Int32) -> Int32 {
    if st & 0x7f == 0 { return (st >> 8) & 0xff }
    if st & 0x8000 == 0 { return -(st & 0x7f) }     // signaled
    return -1                                      // stopped/continued/other
}

/// Child-PID sweep: any process whose ppid chain reaches `pid`.
func descendantPids(of pid: Int32) -> [Int32] {
    var pids = [Int32](repeating: 0, count: 4096)
    let n = Int(cb_list_all_pids(&pids, 4096))
    var out = [Int32]()
    for i in 0..<n {
        let p = pids[i]
        guard p > 0, p != pid else { continue }
        var cur = cb_pid_ppid(p)
        var depth = 0
        while cur > 1 && depth < 8 {
            if cur == pid { out.append(p); break }
            cur = cb_pid_ppid(cur)
            depth += 1
        }
    }
    return out
}
