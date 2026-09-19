//! F2: TUN device abstraction (Linux /dev/net/tun, Android VpnService fd,
//! macOS utun). Placeholder for the foundation; platform impls arrive in F2.

/// A raw L3 packet device. Implementations are platform-specific.
pub trait TunDevice: Send {
    /// Read one IP packet into `buf`; returns its length.
    fn read_packet(&mut self, buf: &mut [u8]) -> std::io::Result<usize>;
    /// Write one IP packet.
    fn write_packet(&mut self, pkt: &[u8]) -> std::io::Result<()>;
}

/// Stub used until F2 lands.
pub struct NullTun;

impl TunDevice for NullTun {
    fn read_packet(&mut self, _buf: &mut [u8]) -> std::io::Result<usize> {
        Err(std::io::Error::new(
            std::io::ErrorKind::Unsupported,
            "F2: TUN not implemented yet",
        ))
    }
    fn write_packet(&mut self, _pkt: &[u8]) -> std::io::Result<()> {
        Err(std::io::Error::new(
            std::io::ErrorKind::Unsupported,
            "F2: TUN not implemented yet",
        ))
    }
}
