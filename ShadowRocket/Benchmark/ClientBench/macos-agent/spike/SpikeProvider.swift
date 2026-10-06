import Foundation
import NetworkExtension

final class SpikeProvider: NEPacketTunnelProvider {
    override func startTunnel(options: [String: NSObject]?,
                            completionHandler: @escaping (Error?) -> Void) {
        NSLog("SpikeProvider: startTunnel options=%@", String(describing: options))
        let settings = NEPacketTunnelNetworkSettings(tunnelRemoteAddress: "192.0.2.1")
        let v4 = NEIPv4Settings(addresses: ["192.0.2.2"], subnetMasks: ["255.255.255.0"])
        v4.includedRoutes = [NEIPv4Route(destinationAddress: "203.0.113.0", subnetMask: "255.255.255.0")]
        settings.ipv4Settings = v4
        settings.mtu = 1500
        setTunnelNetworkSettings(settings) { err in
            NSLog("SpikeProvider: setTunnelNetworkSettings err=%@", String(describing: err))
            completionHandler(err)
        }
    }

    override func stopTunnel(with reason: NEProviderStopReason,
                             completionHandler: @escaping () -> Void) {
        NSLog("SpikeProvider: stopTunnel reason=%d", reason.rawValue)
        completionHandler()
    }

    override func handleAppMessage(_ messageData: Data,
                                   completionHandler: ((Data?) -> Void)? = nil) {
        completionHandler?(Data("pong".utf8))
    }
}

@_silgen_name("NSExtensionMain")
private func NSExtensionMain(_ argc: Int32,
                             _ argv: UnsafeMutablePointer<UnsafeMutablePointer<CChar>?>) -> Int32

exit(NSExtensionMain(CommandLine.argc, CommandLine.unsafeArgv))
