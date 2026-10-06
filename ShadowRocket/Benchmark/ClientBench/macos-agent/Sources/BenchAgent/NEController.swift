import Foundation
import NetworkExtension

// MARK: - NEController — real NETunnelProviderManager lifecycle.
// Completion handlers arrive on the caller's run loop, so every wait is a
// runloop spin with a deadline — never a semaphore that would deadlock it.

final class NEController {
    struct Outcome {
        var ok = false
        var errorClass: String?      // e.g. permission_denied, missing_entitlement, timeout, provider_not_found
        var detail: String?
        var exitCode: Int32 = 0      // semantic code for the artifact
    }

    private(set) var manager: NETunnelProviderManager?
    let providerBundleId: String
    let configName: String

    init(providerBundleId: String, configName: String) {
        self.providerBundleId = providerBundleId
        self.configName = configName
    }

    /// Spin the current run loop until `done` or timeout. Returns true if done.
    private func waitRL(_ deadline: Date, _ done: () -> Bool) -> Bool {
        while !done() && Date() < deadline {
            RunLoop.current.run(mode: .default, before: Date().addingTimeInterval(0.05))
        }
        return done()
    }

    /// loadAll → find ours → set protocol → saveToPreferences.
    /// `save` may trigger the macOS "add VPN configuration" consent UI.
    func prepareManager(providerConfig: [String: Any], serverAddr: String,
                        timeout: Double = 60) -> Outcome {
        var out = Outcome()
        var done = false
        var loadErr: Error? = nil
        var mgrs: [NETunnelProviderManager] = []
        NETunnelProviderManager.loadAllFromPreferences { m, e in
            mgrs = m ?? []; loadErr = e; done = true
        }
        guard waitRL(Date().addingTimeInterval(timeout), { done }) else {
            out.errorClass = "timeout"; out.detail = "loadAllFromPreferences"; out.exitCode = 3
            return out
        }
        if let e = loadErr {
            out.errorClass = "load_failed"; out.detail = "\(e)"; out.exitCode = 2
            return out
        }
        let mgr = mgrs.first { $0.localizedDescription == configName } ?? NETunnelProviderManager()
        manager = mgr
        mgr.localizedDescription = configName
        let proto = NETunnelProviderProtocol()
        proto.providerBundleIdentifier = providerBundleId
        proto.serverAddress = serverAddr
        proto.providerConfiguration = providerConfig
        mgr.protocolConfiguration = proto
        mgr.isEnabled = true

        var saveErr: Error? = nil
        var saveDone = false
        mgr.saveToPreferences { e in saveErr = e; saveDone = true }
        guard waitRL(Date().addingTimeInterval(timeout), { saveDone }) else {
            out.errorClass = "timeout"; out.detail = "saveToPreferences"; out.exitCode = 3
            return out
        }
        if let e = saveErr as NSError? {
            out.errorClass = classify(e)
            out.detail = "domain=\(e.domain) code=\(e.code) \(e.localizedDescription)"
            out.exitCode = 2
            return out
        }
        out.ok = true
        return out
    }

    /// removeFromPreferences — teardown of the VPN config itself.
    func removeManager(timeout: Double = 30) -> Outcome {
        var out = Outcome()
        var done = false
        var loadErr: Error?
        var mgrs: [NETunnelProviderManager] = []
        NETunnelProviderManager.loadAllFromPreferences { m, e in
            mgrs = m ?? []; loadErr = e; done = true
        }
        guard waitRL(Date().addingTimeInterval(timeout), { done }) else {
            out.errorClass = "timeout"; out.detail = "loadAll"; out.exitCode = 3; return out
        }
        if loadErr != nil { out.errorClass = "load_failed"; out.detail = "\(loadErr!)"; out.exitCode = 2; return out }
        guard let mgr = mgrs.first(where: { $0.localizedDescription == configName }) else {
            out.ok = true; out.detail = "config_absent"; return out
        }
        manager = mgr
        var remDone = false; var remErr: Error?
        mgr.removeFromPreferences { e in remErr = e; remDone = true }
        guard waitRL(Date().addingTimeInterval(timeout), { remDone }) else {
            out.errorClass = "timeout"; out.detail = "removeFromPreferences"; out.exitCode = 3; return out
        }
        if let e = remErr as NSError? {
            out.errorClass = classify(e); out.detail = "\(e)"; out.exitCode = 2; return out
        }
        out.ok = true; out.detail = "removed"; return out
    }

    func startTunnel(timeout: Double = 45) -> Outcome {
        var out = Outcome()
        guard let mgr = manager else {
            out.errorClass = "no_manager"; out.exitCode = 2; return out
        }
        // refresh from prefs first so the session object is current
        var loadDone = false; var loadErr: Error?
        mgr.loadFromPreferences { e in loadErr = e; loadDone = true }
        _ = waitRL(Date().addingTimeInterval(15), { loadDone })
        if let e = loadErr { out.errorClass = "load_failed"; out.detail = "\(e)"; out.exitCode = 2; return out }
        do {
            try mgr.connection.startVPNTunnel()
        } catch let e as NSError {
            out.errorClass = classify(e); out.detail = "\(e)"; out.exitCode = 2
            return out
        }
        // wait for .connected (or terminal failure) by polling status
        let deadline = Date().addingTimeInterval(timeout)
        var last = mgr.connection.status
        while Date() < deadline {
            RunLoop.current.run(mode: .default, before: Date().addingTimeInterval(0.1))
            last = mgr.connection.status
            if last == .connected { out.ok = true; out.detail = "connected"; return out }
            if last == .invalid || last == .disconnected {
                // give it a moment: connecting may bounce through disconnected
            }
        }
        out.errorClass = "connect_timeout"; out.detail = "last_status=\(statusName(last))"
        out.exitCode = 3
        return out
    }

    func stopTunnel(timeout: Double = 20) -> Outcome {
        var out = Outcome()
        guard let mgr = manager else { out.errorClass = "no_manager"; out.exitCode = 2; return out }
        mgr.connection.stopVPNTunnel()
        let deadline = Date().addingTimeInterval(timeout)
        while Date() < deadline {
            RunLoop.current.run(mode: .default, before: Date().addingTimeInterval(0.1))
            if mgr.connection.status == .disconnected || mgr.connection.status == .invalid {
                out.ok = true; out.detail = "disconnected"; return out
            }
        }
        out.errorClass = "stop_timeout"
        out.detail = "status=\(statusName(mgr.connection.status))"
        out.exitCode = 3
        return out
    }

    /// Ask the provider for its counters (NE app↔provider message).
    func providerMessage(_ payload: [String: Any], timeout: Double = 8) -> (Outcome, Data?) {
        var out = Outcome()
        guard let session = manager?.connection as? NETunnelProviderSession else {
            out.errorClass = "no_session"; out.exitCode = 2; return (out, nil)
        }
        var done = false; var resp: Data?
        do {
            try session.sendProviderMessage(jsonData(payload)) { d in resp = d; done = true }
        } catch {
            out.errorClass = "send_failed"; out.detail = "\(error)"; out.exitCode = 2
            return (out, nil)
        }
        guard waitRL(Date().addingTimeInterval(timeout), { done }) else {
            out.errorClass = "timeout"; out.exitCode = 3; return (out, nil)
        }
        out.ok = true
        return (out, resp)
    }

    func status() -> String {
        manager.map { statusName($0.connection.status) } ?? "no_manager"
    }

    private func classify(_ e: NSError) -> String {
        if e.domain == "NEVPNErrorDomain" {
            switch e.code {
            case 1: return "config_invalid"
            case 2: return "config_disabled"
            case 3: return "connection_failed"
            case 4: return "configuration_not_found"   // best-effort mapping
            case 5: return "permission_denied"
            default: return "nevpn_error_\(e.code)"
            }
        }
        if e.domain.contains("NetworkExtension") || e.domain.contains("NE") {
            return "ne_error_\(e.code)"
        }
        return "error_\(e.domain)_\(e.code)"
    }
}

func statusName(_ s: NEVPNStatus) -> String {
    switch s {
    case .invalid: return "invalid"
    case .disconnected: return "disconnected"
    case .connecting: return "connecting"
    case .connected: return "connected"
    case .reasserting: return "reasserting"
    case .disconnecting: return "disconnecting"
    @unknown default: return "unknown"
    }
}
