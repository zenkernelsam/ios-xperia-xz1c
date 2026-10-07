import Foundation

// BenchAgent — macOS PacketTunnel benchmark agent CLI.
// Usage:
//   benchagent <command> [options]
// Commands: prepare | start | health | run | stop | stats | artifact | relaytest
// Options:  --appex <path>          BenchTunnel.appex bundle path
//           --provider-id <bundleid>
//           --vpn-name <name>
//           --artifacts <dir>       artifact root (default: ./artifacts)
//           --plan <file>           run plan JSON (for `run`)
//           --run-id <id>           (for `artifact`)
//           --core name=<path>      register a socks-core binary
//           --core-config-dir <dir> workdir for spawned cores
//           --socks-port <p>
//           --payload-size <n> --warmups <n> --attempts <n> --concurrency <n>
// All output: single JSON object per command on stdout.

var config = AgentConfig()
var args = Array(CommandLine.arguments.dropFirst())
guard let cmd = args.first else {
    FileHandle.standardError.write(Data("usage: benchagent <command> [options]\n".utf8))
    exit(64)
}
args.removeFirst()

var planPath = ""
var runId = ""

var it = args.makeIterator()
while let a = it.next() {
    switch a {
    case "--appex": config.appexPath = it.next() ?? ""
    case "--provider-id": config.providerBundleId = it.next() ?? config.providerBundleId
    case "--vpn-name": config.vpnConfigName = it.next() ?? config.vpnConfigName
    case "--artifacts": config.artifactsRoot = it.next() ?? "./artifacts"
    case "--plan": planPath = it.next() ?? ""
    case "--run-id": runId = it.next() ?? ""
    case "--core":
        if let kv = it.next(), let eq = kv.firstIndex(of: "=") {
            config.cores[String(kv[..<eq])] = String(kv[kv.index(after: eq)...])
        }
    case "--core-socks":
        if let kv = it.next(), let eq = kv.firstIndex(of: "="),
           let p = UInt16(kv[kv.index(after: eq)...]) {
            config.socksPorts[String(kv[..<eq])] = p
        }
    case "--core-config-dir": config.coreConfigDir = it.next() ?? "."
    case "--socks-port": config.socksPort = UInt16(it.next() ?? "") ?? config.socksPort
    case "--relay-map": config.relayMapPath = it.next() ?? ""
    case "--relay-stats-port":
        config.relayStatsPort = UInt16(it.next() ?? "") ?? config.relayStatsPort
    case "--mapper-port":
        config.mapperPort = UInt16(it.next() ?? "") ?? config.mapperPort
    case "--payload-size": config.payloadSize = Int(it.next() ?? "") ?? config.payloadSize
    case "--warmups": config.warmupAttempts = Int(it.next() ?? "") ?? config.warmupAttempts
    case "--attempts": config.timedAttempts = Int(it.next() ?? "") ?? config.timedAttempts
    case "--concurrency": config.concurrency = Int(it.next() ?? "") ?? config.concurrency
    default:
        FileHandle.standardError.write(Data("unknown option: \(a)\n".utf8))
        exit(64)
    }
}
if config.appexPath.isEmpty {
    config.appexPath = "\(FileManager.default.currentDirectoryPath)/build/BenchAgent.app/Contents/PlugIns/BenchTunnel.appex"
}
if config.artifactsRoot.isEmpty { config.artifactsRoot = "./artifacts" }
if config.coreConfigDir.isEmpty { config.coreConfigDir = FileManager.default.currentDirectoryPath }

let agent = Agent(config: config)
let outcome: AgentOutcome
switch cmd {
case "prepare":   outcome = agent.cmdPrepare()
case "start":     outcome = agent.cmdStart()
case "health":    outcome = agent.cmdHealth()
case "run":       outcome = agent.cmdRun(planPath: planPath)
case "stop":      outcome = agent.cmdStop()
case "stats":     outcome = agent.cmdStats()
case "artifact":  outcome = agent.cmdArtifact(runId: runId)
case "relaytest": outcome = agent.cmdRelayTest()
default:
    var o = AgentOutcome(); o.command = cmd
    o.errorClass = "unknown_command"; o.exitCode = 64
    outcome = o
}
print(outcome.json())
exit(outcome.exitCode)
