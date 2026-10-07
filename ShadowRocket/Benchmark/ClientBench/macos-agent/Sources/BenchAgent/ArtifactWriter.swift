import Foundation

// MARK: - ArtifactWriter — ClientBench-compatible run artifacts:
//   <run_id>/manifest.json  cells.jsonl  summary.json  summary.csv
//   failures.json  logs/  processes/  work/
// Cells carry the same field names as clientbench cells plus the required
// platform=macos / measurement_class tags.

final class ArtifactWriter {
    let dir: URL
    let runId: String
    let redactor = Redactor()
    private(set) var writable = true
    private var cells = [[String: Any]]()
    private var failureBuckets = [String: [String: Any]]()
    private var cellsFile: FileHandle?

    init(root: String, runId: String) {
        self.runId = runId
        self.dir = URL(fileURLWithPath: root).appendingPathComponent(runId)
        for sub in ["configs-redacted", "logs", "processes", "work"] {
            do {
                try FileManager.default.createDirectory(
                    at: dir.appendingPathComponent(sub), withIntermediateDirectories: true)
            } catch { writable = false }
        }
        if !FileManager.default.fileExists(atPath: dir.path) { writable = false }
    }

    func openCells() {
        let p = dir.appendingPathComponent("cells.jsonl").path
        FileManager.default.createFile(atPath: p, contents: nil)
        cellsFile = FileHandle(forWritingAtPath: p)
    }

    func emit(_ cell: [String: Any]) {
        let c = redactor.redactObj(cell) as! [String: Any]
        cells.append(c)
        if let f = cellsFile {
            f.write(jsonData(c)); f.write(Data("\n".utf8))
        }
        if let st = c["status"] as? String, st != "pass" {
            let key = ["core", "node_id", "test", "status", "error_class"]
                .map { "\(c[$0] ?? NSNull())" }.joined(separator: "|")
            var b = failureBuckets[key] ?? [
                "core": c["core"] ?? NSNull(), "node_id": c["node_id"] ?? NSNull(),
                "node_protocol": c["node_protocol"] ?? NSNull(), "test": c["test"] ?? NSNull(),
                "status": c["status"] ?? NSNull(), "error_class": c["error_class"] ?? NSNull(),
                "count": 0, "examples": [[String: Any]](),
            ]
            b["count"] = (b["count"] as? Int ?? 0) + 1
            var ex = b["examples"] as? [[String: Any]] ?? []
            if ex.count < 3 {
                ex.append(["attempt": c["attempt"] ?? NSNull(),
                           "detail": c["detail"] ?? NSNull(),
                           "started_at": c["started_at"] ?? NSNull()])
            }
            b["examples"] = ex
            failureBuckets[key] = b
        }
    }

    func writeManifest(_ manifest: [String: Any]) {
        var m = manifest
        m["schema_version"] = 1
        m["tool_version"] = "0.1.0-macos"
        writeJSON("manifest.json", redactor.redactObj(m))
    }

    func writeNodes(_ nodes: [[String: Any]]) {
        writeJSON("nodes.json", redactor.redactObj(nodes))
    }

    func writeProcessRecord(_ cellId: String, _ rec: [String: Any]) {
        writeJSON("processes/\(cellId).json", rec)
    }

    func writeLog(_ name: String, _ text: String) {
        writeText(dir.appendingPathComponent("logs/\(name).log").path, redactor.redact(text))
    }

    private let csvColumns = [
        "run_id", "node_id", "node_protocol", "core", "test", "attempt",
        "status", "error_class", "http_status", "connect_ms", "tls_ms",
        "ttfb_ms", "duration_ms", "bytes", "throughput_mbps",
        "spawn_ms", "startup_ms", "socks_ready_ms", "teardown_ms",
        "total_cpu_ms", "peak_rss_bytes", "steady_rss_bytes", "idle_rss_bytes",
        "thread_count", "handle_count", "connection_count",
        "orphan_process_count", "all_descendants_exited",
        "socks_method", "socks_reply", "exit_code", "comparison_class",
        "measurement_limitation", "detail",
    ]

    func finalize(extra: [String: Any] = [:]) {
        cellsFile?.closeFile()
        // summary.csv
        var csv = csvColumns.joined(separator: ",") + "\n"
        for c in cells {
            let row = csvColumns.map { k -> String in
                let v = c[k]
                if v == nil || v is NSNull { return "" }
                if let b = v as? Bool { return b ? "1" : "0" }
                if let f = v as? Double { return String(format: "%.3f", f) }
                let s = "\(v!)"
                if s.contains(",") || s.contains("\"") || s.contains("\n") {
                    return "\"" + s.replacingOccurrences(of: "\"", with: "\"\"") + "\""
                }
                return s
            }
            csv += row.joined(separator: ",") + "\n"
        }
        writeText(dir.appendingPathComponent("summary.csv").path, csv)

        // summary.json — grouped per (core, protocol, test), same as clientbench
        let statuses = ["pass", "fail", "timeout", "unsupported", "unavailable",
                        "not_proxy_confirmed"]
        var groups = [String: [String: Any]]()
        var perCore = [String: [String: Int]]()
        var statusCounts = [String: Int]()
        for c in cells {
            let key = "\(c["core"] ?? NSNull())|\(c["node_protocol"] ?? NSNull())|\(c["test"] ?? NSNull())"
            var g = groups[key] ?? {
                var gg: [String: Any] = ["core": c["core"] ?? NSNull(),
                                         "node_protocol": c["node_protocol"] ?? NSNull(),
                                         "test": c["test"] ?? NSNull(), "cells": 0]
                for s in statuses { gg[s] = 0 }
                gg["_connect_ms"] = [Double](); gg["_ttfb_ms"] = [Double]()
                gg["_cpu"] = [Double](); gg["_rss"] = [Double]()
                return gg
            }()
            g["cells"] = (g["cells"] as? Int ?? 0) + 1
            if let st = c["status"] as? String, statuses.contains(st) {
                g[st] = (g[st] as? Int ?? 0) + 1
            }
            for (src, dst) in [("connect_ms", "_connect_ms"), ("ttfb_ms", "_ttfb_ms"),
                               ("total_cpu_ms", "_cpu"), ("peak_rss_bytes", "_rss")] {
                if let v = c[src] as? Double {
                    var a = g[dst] as? [Double] ?? []; a.append(v); g[dst] = a
                } else if let v = c[src] as? Int {
                    var a = g[dst] as? [Double] ?? []; a.append(Double(v)); g[dst] = a
                } else if let v = c[src] as? UInt64 {
                    var a = g[dst] as? [Double] ?? []; a.append(Double(v)); g[dst] = a
                }
            }
            groups[key] = g
            let ck = "\(c["core"] ?? NSNull())"
            var pc = perCore[ck] ?? Dictionary(uniqueKeysWithValues: statuses.map { ($0, 0) })
            if let st = c["status"] as? String, pc[st] != nil { pc[st]! += 1 }
            perCore[ck] = pc
            let st = (c["status"] as? String) ?? "other"
            statusCounts[statuses.contains(st) ? st : "other", default: 0] += 1
        }
        var groupList = [[String: Any]]()
        for (_, var g) in groups {
            for (k, name) in [("_connect_ms", "connect_ms"), ("_ttfb_ms", "ttfb_ms"),
                              ("_cpu", "total_cpu_ms"), ("_rss", "peak_rss_bytes")] {
                if var vals = g[k] as? [Double] {
                    vals.sort()
                    if !vals.isEmpty {
                        g[name + "_median"] = vals[vals.count / 2]
                        g[name + "_p95"] = vals[min(vals.count - 1,
                            Int(Double(vals.count) * 0.95 + 0.999) - 1)]
                        g[name + "_min"] = vals.first!
                        g[name + "_max"] = vals.last!
                        g[name + "_n"] = vals.count
                    }
                    g.removeValue(forKey: k)
                }
            }
            groupList.append(g)
        }
        var summary: [String: Any] = [
            "run_id": runId,
            "generated_at": utcNow(),
            "cell_count": cells.count,
            "status_counts": statusCounts,
            "per_core_status": perCore,
            "groups": groupList.sorted {
                "\($0["core"] ?? "")\($0["test"] ?? "")" < "\($1["core"] ?? "")\($1["test"] ?? "")"
            },
        ]
        for (k, v) in extra { summary[k] = v }
        writeJSON("summary.json", summary)
        writeJSON("failures.json", failureBuckets.values.sorted {
            ($0["count"] as? Int ?? 0) > ($1["count"] as? Int ?? 0)
        })
    }

    private func writeJSON(_ rel: String, _ obj: Any) {
        if let d = try? JSONSerialization.data(
            withJSONObject: obj, options: [.prettyPrinted, .sortedKeys]) {
            try? d.write(to: dir.appendingPathComponent(rel))
        }
    }

    /// final sweep — verify no registered secret text survives in artifacts
    func scanForLeaks() -> [String] {
        var leaks = [String]()
        let fm = FileManager.default
        guard let en = fm.enumerator(atPath: dir.path) else { return leaks }
        while let rel = en.nextObject() as? String {
            if rel.hasPrefix("work/") { continue }
            let p = dir.appendingPathComponent(rel).path
            guard let d = fm.contents(atPath: p),
                  let t = String(data: d, encoding: .utf8) else { continue }
            if redactor.redact(t) != t { leaks.append(rel) }
        }
        return leaks
    }
}
