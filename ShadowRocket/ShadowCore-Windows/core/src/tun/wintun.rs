//! Wintun's public C ABI. The DLL is optional and loaded beside the executable
//! (or from an explicit absolute path), so SOCKS mode has no driver dependency.

use super::{TunDevice, MAX_PACKET};
use std::ffi::{c_void, OsStr};
use std::io;
use std::os::windows::ffi::OsStrExt;
use std::path::PathBuf;
use std::ptr;
use windows_sys::Win32::Foundation::{
    FreeLibrary, ERROR_BUFFER_OVERFLOW, ERROR_NO_MORE_ITEMS, HANDLE, HMODULE, WAIT_OBJECT_0,
};
use windows_sys::Win32::System::LibraryLoader::{
    GetProcAddress, LoadLibraryExW, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR, LOAD_LIBRARY_SEARCH_SYSTEM32,
};
use windows_sys::Win32::System::Threading::{WaitForSingleObject, INFINITE};

type Adapter = *mut c_void;
type Session = *mut c_void;
type CreateAdapter = unsafe extern "system" fn(*const u16, *const u16, *const c_void) -> Adapter;
type OpenAdapter = unsafe extern "system" fn(*const u16) -> Adapter;
type CloseAdapter = unsafe extern "system" fn(Adapter);
type StartSession = unsafe extern "system" fn(Adapter, u32) -> Session;
type EndSession = unsafe extern "system" fn(Session);
type ReadEvent = unsafe extern "system" fn(Session) -> HANDLE;
type ReceivePacket = unsafe extern "system" fn(Session, *mut u32) -> *mut u8;
type ReleasePacket = unsafe extern "system" fn(Session, *const u8);
type AllocatePacket = unsafe extern "system" fn(Session, u32) -> *mut u8;
type SendPacket = unsafe extern "system" fn(Session, *const u8);

struct Api {
    module: HMODULE,
    create: CreateAdapter,
    open: OpenAdapter,
    close: CloseAdapter,
    start: StartSession,
    end: EndSession,
    read_event: ReadEvent,
    receive: ReceivePacket,
    release: ReleasePacket,
    allocate: AllocatePacket,
    send: SendPacket,
}

fn wide(text: &OsStr) -> Vec<u16> {
    text.encode_wide().chain(Some(0)).collect()
}

impl Api {
    fn load() -> io::Result<Self> {
        let path = match std::env::var_os("SHADOWCORE_WINTUN_DLL") {
            Some(path) => PathBuf::from(path),
            None => std::env::current_exe()?.with_file_name("wintun.dll"),
        };
        if !path.is_absolute() {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "SHADOWCORE_WINTUN_DLL must be an absolute path",
            ));
        }
        Self::load_path(&path)
    }

    /// Load `wintun.dll` from one explicit file. `LOAD_LIBRARY_SEARCH_*` scopes
    /// dependency resolution to the DLL's own directory and System32, so the
    /// working directory and PATH cannot hijack a load.
    fn load_path(path: &std::path::Path) -> io::Result<Self> {
        let path_wide = wide(path.as_os_str());
        let module = unsafe {
            LoadLibraryExW(
                path_wide.as_ptr(),
                ptr::null_mut(),
                LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32,
            )
        };
        if module.is_null() {
            let e = io::Error::last_os_error();
            return Err(io::Error::new(e.kind(), format!("load {}: {e}; place the matching Wintun DLL beside shadowcore.exe or set SHADOWCORE_WINTUN_DLL", path.display())));
        }
        // Each type below is the corresponding function declaration in wintun.h.
        // Missing exports release the DLL immediately; no half-built Api escapes.
        macro_rules! symbol {
            ($name:literal, $ty:ty) => {{
                match unsafe { GetProcAddress(module, concat!($name, "\0").as_ptr()) } {
                    Some(proc) => unsafe {
                        std::mem::transmute::<unsafe extern "system" fn() -> isize, $ty>(proc)
                    },
                    None => {
                        let err = io::Error::last_os_error();
                        unsafe {
                            FreeLibrary(module);
                        }
                        return Err(io::Error::new(
                            err.kind(),
                            concat!("missing Wintun export: ", $name),
                        ));
                    }
                }
            }};
        }
        Ok(Self {
            module,
            create: symbol!("WintunCreateAdapter", CreateAdapter),
            open: symbol!("WintunOpenAdapter", OpenAdapter),
            close: symbol!("WintunCloseAdapter", CloseAdapter),
            start: symbol!("WintunStartSession", StartSession),
            end: symbol!("WintunEndSession", EndSession),
            read_event: symbol!("WintunGetReadWaitEvent", ReadEvent),
            receive: symbol!("WintunReceivePacket", ReceivePacket),
            release: symbol!("WintunReleaseReceivePacket", ReleasePacket),
            allocate: symbol!("WintunAllocateSendPacket", AllocatePacket),
            send: symbol!("WintunSendPacket", SendPacket),
        })
    }
}

impl Drop for Api {
    fn drop(&mut self) {
        // Last step of the device's lifetime: Drop::drop has already ended the
        // session and closed the adapter before the fields unwind to here.
        #[cfg(test)]
        tests::note("FreeLibrary");
        if !self.module.is_null() {
            unsafe {
                FreeLibrary(self.module);
            }
        }
    }
}

pub struct Wintun {
    api: Api,
    adapter: Adapter,
    session: Session,
    event: HANDLE,
    held: *mut u8,
    name: String,
    nonblocking: bool,
}

// The public Wintun API permits calls from different threads. A device is moved
// as one owner; its packet borrow cannot outlive or race a mutable operation.
unsafe impl Send for Wintun {}

impl Wintun {
    pub fn open(unit: u32) -> io::Result<Self> {
        Self::open_with(Api::load()?, unit)
    }

    /// Everything after the DLL is loaded: open-or-create the adapter, start a
    /// session, grab the read event. Every failure unwinds what came before in
    /// the order the API requires - event-less session before adapter.
    fn open_with(api: Api, unit: u32) -> io::Result<Self> {
        let name = if unit == 0 {
            "ShadowCore".to_owned()
        } else {
            format!("ShadowCore{unit}")
        };
        let label = wide(OsStr::new(&name));
        let kind = wide(OsStr::new("ShadowCore"));
        let mut adapter = unsafe { (api.open)(label.as_ptr()) };
        if adapter.is_null() {
            adapter = unsafe { (api.create)(label.as_ptr(), kind.as_ptr(), ptr::null()) };
        }
        if adapter.is_null() {
            return Err(io::Error::last_os_error());
        }
        // One MiB per ring, bounded independently of connection count.
        let session = unsafe { (api.start)(adapter, 1024 * 1024) };
        if session.is_null() {
            let err = io::Error::last_os_error();
            unsafe {
                (api.close)(adapter);
            }
            return Err(err);
        }
        let event = unsafe { (api.read_event)(session) };
        if event.is_null() {
            let err = io::Error::last_os_error();
            unsafe {
                (api.end)(session);
                (api.close)(adapter);
            }
            return Err(err);
        }
        Ok(Self {
            api,
            adapter,
            session,
            event,
            held: ptr::null_mut(),
            name,
            nonblocking: false,
        })
    }

    fn release_held(&mut self) {
        if !self.held.is_null() {
            unsafe {
                (self.api.release)(self.session, self.held);
            }
            self.held = ptr::null_mut();
        }
    }

    fn receive(&mut self) -> io::Result<(*mut u8, usize)> {
        self.release_held();
        loop {
            let mut len = 0;
            let packet = unsafe { (self.api.receive)(self.session, &mut len) };
            if !packet.is_null() {
                self.held = packet;
                return Ok((packet, len as usize));
            }
            let err = io::Error::last_os_error();
            if err.raw_os_error() != Some(ERROR_NO_MORE_ITEMS as i32) {
                return Err(err);
            }
            if self.nonblocking {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            if unsafe { WaitForSingleObject(self.event, INFINITE) } != WAIT_OBJECT_0 {
                return Err(io::Error::last_os_error());
            }
        }
    }
}

impl TunDevice for Wintun {
    fn name(&self) -> &str {
        &self.name
    }

    fn recv(&mut self) -> io::Result<&[u8]> {
        let (packet, len) = self.receive()?;
        // Wintun owns this memory until release_held, called at the next receive
        // or on drop. Rust ties the returned borrow to this device.
        Ok(unsafe { std::slice::from_raw_parts(packet, len) })
    }

    fn recv_into(&mut self, dst: &mut [u8]) -> io::Result<usize> {
        let (packet, len) = self.receive()?;
        if len > dst.len() {
            self.release_held();
            return Err(io::ErrorKind::InvalidInput.into());
        }
        unsafe {
            ptr::copy_nonoverlapping(packet, dst.as_mut_ptr(), len);
        }
        self.release_held();
        Ok(len)
    }

    fn send(&mut self, packet: &[u8]) -> io::Result<()> {
        if packet.is_empty() || packet.len() > MAX_PACKET {
            return Err(io::ErrorKind::InvalidInput.into());
        }
        let dst = unsafe { (self.api.allocate)(self.session, packet.len() as u32) };
        if dst.is_null() {
            let err = io::Error::last_os_error();
            return Err(
                if err.raw_os_error() == Some(ERROR_BUFFER_OVERFLOW as i32) {
                    // TunLink retains this packet and retries; no silent drop.
                    io::ErrorKind::WouldBlock.into()
                } else {
                    err
                },
            );
        }
        unsafe {
            ptr::copy_nonoverlapping(packet.as_ptr(), dst, packet.len());
            (self.api.send)(self.session, dst);
        }
        Ok(())
    }

    fn read_event(&self) -> Option<std::os::windows::io::RawHandle> {
        Some(self.event)
    }
    fn set_nonblocking(&mut self, on: bool) -> io::Result<()> {
        self.nonblocking = on;
        Ok(())
    }
}

impl Drop for Wintun {
    fn drop(&mut self) {
        self.release_held();
        unsafe {
            (self.api.end)(self.session);
            (self.api.close)(self.adapter);
        }
        // Api unloads the DLL only after its sessions and adapters are closed.
    }
}

#[cfg(test)]
pub(crate) mod tests {
    //! A fake Wintun driver behind the real ABI: every exported entry point is
    //! an `extern "system"` fn recording into MOCK, so the tests below prove
    //! call order, packet ownership and error mapping without admin rights.

    use super::*;
    use std::collections::VecDeque;
    use std::net::UdpSocket;
    use std::process::Command;
    use std::sync::{Mutex, MutexGuard};
    use windows_sys::Win32::Foundation::{CloseHandle, SetLastError};
    use windows_sys::Win32::System::Threading::{CreateEventW, SetEvent};

    struct Mock {
        /// Every entry-point call, in order.
        calls: Vec<&'static str>,
        /// Packets the "OS" offers the device (host -> tunnel direction).
        inbound: VecDeque<Vec<u8>>,
        /// Packets the device handed the "OS" (tunnel -> host direction).
        outbound: Vec<Vec<u8>>,
        /// The outstanding WintunReceivePacket borrow: (ptr, len).
        borrow: Option<(usize, usize)>,
        /// Released receive pointers, with a count each: double-free shows up.
        released: Vec<(usize, usize)>,
        /// Outstanding WintunAllocateSendPacket buffer: (ptr, cap).
        alloc: Option<(usize, usize)>,
        /// Simulate a full send ring: allocate -> NULL + ERROR_BUFFER_OVERFLOW.
        send_full: bool,
        /// A real event object so blocking reads can genuinely wait.
        event: usize,
        /// Failure knobs for open_with's unwind paths.
        fail_create: bool,
        fail_start: bool,
        fail_event: bool,
    }

    static MOCK: Mutex<Option<Mock>> = Mutex::new(None);
    static LOG: Mutex<Vec<&'static str>> = Mutex::new(Vec::new());
    /// The mock is process-global state: tests using it run one at a time.
    static SERIAL: Mutex<()> = Mutex::new(());

    /// Api::drop's test hook: proves the module outlives session and adapter.
    pub(crate) fn note(tag: &'static str) {
        LOG.lock().unwrap().push(tag);
    }

    fn serial() -> MutexGuard<'static, ()> {
        SERIAL.lock().unwrap_or_else(|e| e.into_inner())
    }

    fn with<R>(f: impl FnOnce(&mut Mock) -> R) -> R {
        let mut g = MOCK.lock().unwrap_or_else(|e| e.into_inner());
        f(g.as_mut().expect("mock not installed"))
    }

    fn calls() -> Vec<&'static str> {
        with(|m| m.calls.clone())
    }

    fn install(fail_create: bool, fail_start: bool, fail_event: bool) {
        let event = unsafe { CreateEventW(ptr::null(), 1, 0, ptr::null()) };
        assert!(!event.is_null());
        *MOCK.lock().unwrap_or_else(|e| e.into_inner()) = Some(Mock {
            calls: Vec::new(),
            inbound: VecDeque::new(),
            outbound: Vec::new(),
            borrow: None,
            released: Vec::new(),
            alloc: None,
            send_full: false,
            event: event as usize,
            fail_create,
            fail_start,
            fail_event,
        });
        LOG.lock().unwrap_or_else(|e| e.into_inner()).clear();
    }

    fn uninstall() {
        let m = MOCK
            .lock()
            .unwrap_or_else(|e| e.into_inner())
            .take()
            .expect("mock not installed");
        unsafe {
            CloseHandle(m.event as HANDLE);
        }
    }

    /// Install a fresh mock and return the Wintun built on it.
    fn device() -> Wintun {
        install(false, false, false);
        Wintun::open_with(mock_api(), 0).expect("open")
    }

    fn offer(pkt: Vec<u8>) {
        with(|m| {
            m.inbound.push_back(pkt);
            unsafe {
                SetEvent(m.event as HANDLE);
            }
        });
    }

    unsafe extern "system" fn mock_create(
        _name: *const u16,
        _kind: *const u16,
        _guid: *const c_void,
    ) -> Adapter {
        with(|m| {
            m.calls.push("create");
            if m.fail_create {
                SetLastError(5); // ERROR_ACCESS_DENIED, e.g. no elevation
                ptr::null_mut()
            } else {
                0xAD_usize as Adapter
            }
        })
    }

    unsafe extern "system" fn mock_open(name: *const u16) -> Adapter {
        with(|m| {
            m.calls.push("open_adapter");
            // Only "ShadowCore7" exists in the mock's device list.
            let mut s = Vec::new();
            let mut p = name;
            while *p != 0 {
                s.push(*p);
                p = p.add(1);
            }
            if s == "ShadowCore7".encode_utf16().collect::<Vec<u16>>() {
                0xAD_usize as Adapter
            } else {
                ptr::null_mut()
            }
        })
    }

    unsafe extern "system" fn mock_close(_a: Adapter) {
        with(|m| m.calls.push("close_adapter"));
    }

    unsafe extern "system" fn mock_start(_a: Adapter, cap: u32) -> Session {
        with(|m| {
            m.calls.push("start_session");
            // The ABI contract: [WINTUN_MIN_RING_CAPACITY, WINTUN_MAX].
            assert!(
                (0x20000..=0x4000000).contains(&cap),
                "ring capacity {cap:#x} outside the documented range"
            );
            if m.fail_start {
                SetLastError(183); // ERROR_ALREADY_EXISTS
                ptr::null_mut()
            } else {
                0x5E_usize as Session
            }
        })
    }

    unsafe extern "system" fn mock_end(_s: Session) {
        with(|m| {
            m.calls.push("end_session");
            assert!(m.borrow.is_none(), "borrowed packet outlived the session");
        });
    }

    unsafe extern "system" fn mock_event(s: Session) -> HANDLE {
        with(|m| {
            m.calls.push("read_event");
            assert_eq!(s, 0x5E_usize as Session);
            if m.fail_event {
                SetLastError(6); // ERROR_INVALID_HANDLE
                ptr::null_mut()
            } else {
                m.event as HANDLE
            }
        })
    }

    unsafe extern "system" fn mock_receive(s: Session, len: *mut u32) -> *mut u8 {
        with(|m| {
            m.calls.push("receive");
            assert_eq!(s, 0x5E_usize as Session);
            assert!(m.borrow.is_none(), "two borrows without a release");
            match m.inbound.pop_front() {
                Some(pkt) => {
                    let n = pkt.len();
                    let p = pkt.leak().as_mut_ptr();
                    *len = n as u32;
                    m.borrow = Some((p as usize, n));
                    p
                }
                None => {
                    SetLastError(259); // ERROR_NO_MORE_ITEMS
                    ptr::null_mut()
                }
            }
        })
    }

    unsafe extern "system" fn mock_release(s: Session, pkt: *const u8) {
        with(|m| {
            m.calls.push("release");
            assert_eq!(s, 0x5E_usize as Session);
            let (p, n) = m.borrow.take().expect("release with no borrow");
            assert_eq!(pkt as usize, p, "foreign packet released");
            match m.released.iter_mut().find(|(q, _)| *q == p) {
                Some((_, c)) => *c += 1,
                None => m.released.push((p, 1)),
            }
            // Reclaim the memory the packet was boxed into.
            unsafe {
                drop(Vec::from_raw_parts(pkt as *mut u8, n, n));
            }
        })
    }

    unsafe extern "system" fn mock_allocate(s: Session, len: u32) -> *mut u8 {
        with(|m| {
            m.calls.push("allocate");
            assert_eq!(s, 0x5E_usize as Session);
            if m.send_full {
                SetLastError(111); // ERROR_BUFFER_OVERFLOW
                return ptr::null_mut();
            }
            assert!(m.alloc.is_none(), "two send buffers outstanding");
            let buf = vec![0u8; len as usize].leak();
            let p = buf.as_mut_ptr();
            m.alloc = Some((p as usize, len as usize));
            p
        })
    }

    unsafe extern "system" fn mock_send(s: Session, pkt: *const u8) {
        with(|m| {
            m.calls.push("send");
            assert_eq!(s, 0x5E_usize as Session);
            let (p, n) = m.alloc.take().expect("send without allocate");
            assert_eq!(pkt as usize, p, "send pointer is not the allocation");
            let bytes = unsafe { Vec::from_raw_parts(pkt as *mut u8, n, n) };
            m.outbound.push(bytes);
        });
    }

    fn mock_api() -> Api {
        Api {
            module: ptr::null_mut(),
            create: mock_create,
            open: mock_open,
            close: mock_close,
            start: mock_start,
            end: mock_end,
            read_event: mock_event,
            receive: mock_receive,
            release: mock_release,
            allocate: mock_allocate,
            send: mock_send,
        }
    }

    // ---- DLL loading: real failures, no driver needed --------------------

    #[test]
    fn a_missing_dll_reports_the_full_path() {
        let path = std::env::temp_dir().join("shadowcore-no-such-wintun.dll");
        let err = Api::load_path(&path).err().unwrap();
        let text = err.to_string();
        assert!(
            text.contains("no-such-wintun"),
            "the diagnostic names the file: {text}"
        );
    }

    #[test]
    fn a_wrong_arch_dll_is_rejected_at_load() {
        // SysWOW64 holds 32-bit images; loading one into a 64-bit process
        // fails with ERROR_BAD_EXE_FORMAT before any symbol lookup.
        let path = std::path::Path::new(r"C:\Windows\SysWOW64\kernel32.dll");
        if !path.exists() {
            return;
        }
        let err = Api::load_path(path).err().unwrap();
        assert!(
            err.to_string().contains("load"),
            "the diagnostic names the failing step: {err}"
        );
    }

    #[test]
    fn a_dll_without_the_wintun_exports_is_rejected_per_symbol() {
        let path = std::path::Path::new(r"C:\Windows\System32\kernel32.dll");
        if !path.exists() {
            return;
        }
        let err = Api::load_path(path).err().unwrap();
        assert_eq!(
            err.to_string(),
            "missing Wintun export: WintunCreateAdapter"
        );
    }

    #[test]
    fn a_real_wintun_dll_resolves_every_export() {
        // The vendored DLL runs LoadLibraryExW + GetProcAddress end to end:
        // all ten symbols resolve without adapter privileges (the admin gate
        // is WintunCreateAdapter, not the load itself).
        let path =
            std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("../.tools/wintun/wintun.dll");
        if !path.exists() {
            return;
        }
        let api = Api::load_path(&path.canonicalize().unwrap())
            .expect("the vendored wintun.dll resolves all ten exports");
        assert!(!api.module.is_null());
    }

    #[test]
    fn the_dll_override_must_be_absolute() {
        // A relative path would resolve against the working directory - the
        // classic DLL-search hijack - so it is refused before LoadLibrary.
        std::env::set_var("SHADOWCORE_WINTUN_DLL", "wintun.dll");
        let err = Api::load().err().unwrap();
        std::env::remove_var("SHADOWCORE_WINTUN_DLL");
        assert_eq!(err.kind(), io::ErrorKind::InvalidInput);
        assert!(err.to_string().contains("absolute"));
    }

    // ---- open/unwind order ------------------------------------------------

    #[test]
    fn open_failures_unwind_in_reverse_order() {
        let _s = serial();

        // Adapter creation refused (e.g. ERROR_ACCESS_DENIED unprivileged):
        // nothing was acquired, so nothing unwinds.
        install(true, false, false);
        let err = Wintun::open_with(mock_api(), 0).err().unwrap();
        assert_eq!(err.raw_os_error(), Some(5));
        assert_eq!(calls(), ["open_adapter", "create"]);
        uninstall();

        // Session start fails: the adapter is closed, EndSession never runs.
        install(false, true, false);
        let err = Wintun::open_with(mock_api(), 0).err().unwrap();
        assert_eq!(err.raw_os_error(), Some(183));
        assert_eq!(
            calls(),
            ["open_adapter", "create", "start_session", "close_adapter"]
        );
        uninstall();

        // Read-event fetch fails: session ends, adapter closes, in order.
        install(false, false, true);
        let err = Wintun::open_with(mock_api(), 0).err().unwrap();
        assert_eq!(err.raw_os_error(), Some(6));
        assert_eq!(
            calls(),
            [
                "open_adapter",
                "create",
                "start_session",
                "read_event",
                "end_session",
                "close_adapter"
            ]
        );
        uninstall();
    }

    // ---- receive-path ownership -------------------------------------------

    #[test]
    fn a_borrowed_packet_is_released_exactly_once_per_lifecycle_point() {
        let _s = serial();
        let mut dev = device();
        offer(vec![0x45; 60]);
        offer(vec![0x60; 40]);
        assert_eq!(dev.recv().unwrap().len(), 60);
        // The next receive() retires the previous borrow exactly once.
        assert_eq!(dev.recv().unwrap().len(), 40);
        // Drop retires the last borrow.
        drop(dev);
        let rel = with(|m| m.released.clone());
        assert_eq!(rel.len(), 2, "each packet released exactly once: {rel:?}");
        assert_ne!(rel[0].0, rel[1].0, "the two packets are different buffers");
        assert!(
            rel.iter().all(|&(_, n)| n == 1),
            "double release detected: {rel:?}"
        );
        uninstall();
    }

    #[test]
    fn drop_releases_everything_before_the_module() {
        let _s = serial();
        let mut dev = device();
        offer(vec![0x45; 20]);
        assert_eq!(dev.recv().unwrap().len(), 20);
        drop(dev);
        let mut order = calls();
        order.extend(LOG.lock().unwrap().iter().copied());
        assert_eq!(
            order,
            [
                "open_adapter",
                "create",
                "start_session",
                "read_event",
                "receive",
                "release",
                "end_session",
                "close_adapter",
                "FreeLibrary",
            ]
        );
        uninstall();
    }

    #[test]
    fn recv_into_releases_the_packet_on_every_outcome() {
        let _s = serial();
        let mut dev = device();
        offer(vec![0x45; 100]);
        // Buffer too small: InvalidInput AND the borrow is released.
        let mut tiny = [0u8; 10];
        let err = dev.recv_into(&mut tiny).unwrap_err();
        assert_eq!(err.kind(), io::ErrorKind::InvalidInput);
        with(|m| assert_eq!(m.borrow, None));
        // Exact fit: bytes copied, borrow released.
        offer(vec![0xAA; 64]);
        let mut dst = [0u8; 64];
        assert_eq!(dev.recv_into(&mut dst).unwrap(), 64);
        assert!(dst.iter().all(|b| *b == 0xAA));
        with(|m| assert_eq!(m.borrow, None));
        drop(dev);
        uninstall();
    }

    #[test]
    fn an_empty_ring_maps_to_wouldblock_or_the_event_wakes_the_wait() {
        let _s = serial();
        let mut dev = device();
        dev.set_nonblocking(true).unwrap();
        let err = dev.recv().unwrap_err();
        assert_eq!(err.kind(), io::ErrorKind::WouldBlock);
        dev.set_nonblocking(false).unwrap();
        // A blocking read genuinely parks on the driver event: push a packet
        // from another thread and the wait must end with that packet.
        let pusher = std::thread::spawn(|| {
            std::thread::sleep(std::time::Duration::from_millis(30));
            offer(vec![0x46; 28]);
        });
        let pkt = dev.recv().unwrap().to_vec();
        assert_eq!(pkt, vec![0x46; 28]);
        pusher.join().unwrap();
        drop(dev);
        uninstall();
    }

    // ---- send path ----------------------------------------------------------

    #[test]
    fn a_full_send_ring_maps_wouldblock_and_the_packet_is_not_consumed() {
        let _s = serial();
        let mut dev = device();
        let pkt = vec![0x45u8; 60];
        with(|m| m.send_full = true);
        let err = dev.send(&pkt).unwrap_err();
        assert_eq!(err.kind(), io::ErrorKind::WouldBlock);
        // The caller's buffer was never consumed: nothing reached the ring.
        with(|m| assert!(m.outbound.is_empty()));
        // Once the ring drains, the very same buffer sends intact.
        with(|m| m.send_full = false);
        dev.send(&pkt).unwrap();
        with(|m| assert_eq!(m.outbound, vec![pkt]));
        drop(dev);
        uninstall();
    }

    #[test]
    fn send_rejects_malformed_lengths_without_touching_the_driver() {
        let _s = serial();
        let mut dev = device();
        assert_eq!(
            dev.send(&[]).unwrap_err().kind(),
            io::ErrorKind::InvalidInput
        );
        assert_eq!(
            dev.send(&vec![0u8; MAX_PACKET + 1]).unwrap_err().kind(),
            io::ErrorKind::InvalidInput
        );
        with(|m| {
            assert!(
                !m.calls.contains(&"allocate"),
                "oversize reached the driver"
            )
        });
        // The upper bound itself is a legal single datagram.
        dev.send(&vec![0x45u8; MAX_PACKET]).unwrap();
        with(|m| assert_eq!(m.outbound[0].len(), MAX_PACKET));
        drop(dev);
        uninstall();
    }

    #[test]
    fn the_borrowed_read_event_is_never_owned() {
        let _s = serial();
        // read_event() hands out the session's own HANDLE; the device must not
        // CloseHandle it. Both borrows return the same handle, and the object
        // still accepts signals after the device is gone (the mock owns it).
        let raw = {
            let dev = device();
            let a = dev.read_event().unwrap();
            let b = dev.read_event().unwrap();
            assert_eq!(a, b);
            a
        };
        unsafe {
            assert_ne!(SetEvent(raw), 0);
        }
        uninstall();
    }

    /// A minimal IPv4+UDP probe packet. Total length always matches the real
    /// buffer; the per-packet identity lives in the IPv4 ID field (bytes 4..6)
    /// and the first payload byte, never in the length fields.
    fn udp_probe(
        src: [u8; 4],
        dst: [u8; 4],
        sport: u16,
        dport: u16,
        id: u16,
        payload: &[u8],
    ) -> Vec<u8> {
        let udp_len = 8 + payload.len();
        let total = 20 + udp_len;
        let mut pkt = vec![0u8; total];
        pkt[0] = 0x45;
        pkt[2..4].copy_from_slice(&(total as u16).to_be_bytes());
        pkt[4..6].copy_from_slice(&id.to_be_bytes());
        pkt[8] = 64;
        pkt[9] = 17;
        pkt[12..16].copy_from_slice(&src);
        pkt[16..20].copy_from_slice(&dst);
        let mut sum: u32 = 0;
        for w in pkt[..20].chunks_exact(2) {
            sum += u16::from_be_bytes([w[0], w[1]]) as u32;
        }
        while sum >> 16 != 0 {
            sum = (sum & 0xFFFF) + (sum >> 16);
        }
        pkt[10..12].copy_from_slice(&(!(sum as u16)).to_be_bytes());
        pkt[20..22].copy_from_slice(&sport.to_be_bytes());
        pkt[22..24].copy_from_slice(&dport.to_be_bytes());
        pkt[24..26].copy_from_slice(&(udp_len as u16).to_be_bytes());
        // UDP checksum stays 0, which IPv4 permits.
        pkt[28..].copy_from_slice(payload);
        pkt
    }

    #[test]
    fn the_udp_probe_builder_emits_valid_ipv4() {
        let payload = [0xABu8; 13];
        for id in 0..16u16 {
            let pkt = udp_probe([10, 99, 0, 2], [10, 99, 0, 1], 40000, 5555, id, &payload);
            assert_eq!(pkt[0], 0x45, "version/IHL");
            let total = u16::from_be_bytes([pkt[2], pkt[3]]) as usize;
            assert_eq!(total, pkt.len(), "total length must equal the buffer");
            let got_id = u16::from_be_bytes([pkt[4], pkt[5]]);
            assert_eq!(got_id, id, "identification field");
            assert_eq!(pkt[8], 64, "TTL");
            assert_eq!(pkt[9], 17, "UDP protocol");
            assert_eq!(&pkt[12..16], &[10, 99, 0, 2], "src");
            assert_eq!(&pkt[16..20], &[10, 99, 0, 1], "dst");
            // Header checksum: summing all ten words incl. the checksum field
            // must fold to 0xFFFF.
            let mut sum: u32 = 0;
            for w in pkt[..20].chunks_exact(2) {
                sum += u16::from_be_bytes([w[0], w[1]]) as u32;
            }
            while sum >> 16 != 0 {
                sum = (sum & 0xFFFF) + (sum >> 16);
            }
            assert_eq!(sum, 0xFFFF, "header checksum invalid");
            assert_eq!(u16::from_be_bytes([pkt[20], pkt[21]]), 40000, "udp sport");
            assert_eq!(u16::from_be_bytes([pkt[22], pkt[23]]), 5555, "udp dport");
            assert_eq!(
                u16::from_be_bytes([pkt[24], pkt[25]]) as usize,
                8 + payload.len(),
                "udp length"
            );
            assert_eq!(
                u16::from_be_bytes([pkt[26], pkt[27]]),
                0,
                "udp checksum off"
            );
            assert_eq!(&pkt[28..], &payload, "payload marker");
        }
    }

    /// W3 admin leg: exercises the real driver. Runs only from
    /// scripts/w3-admin-verify.ps1, which supplies elevation and the DLL.
    #[test]
    #[ignore = "w3-admin: needs elevation and wintun.dll; run scripts/w3-admin-verify.ps1"]
    fn a_real_wintun_adapter_round_trips_traffic() {
        let _dll = std::env::var("SHADOWCORE_WINTUN_DLL")
            .expect("set SHADOWCORE_WINTUN_DLL to the verified wintun.dll");
        let mut dev = Wintun::open(7).expect("create ShadowCore7 adapter");
        assert_eq!(dev.name(), "ShadowCore7");
        let (local, peer) = ("10.99.0.1", "10.99.0.2");
        assert!(
            crate::set_addr_verified("ShadowCore7", local, 30),
            "interface address assign failed"
        );

        // host -> TUN: one echo request must be readable on the device.
        let _ping = Command::new("ping")
            .args(["-n", "1", "-w", "3000", peer])
            .stdout(std::process::Stdio::null())
            .spawn();
        dev.set_nonblocking(true).unwrap();
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(6 as u64);
        // A fresh adapter also sources Windows traffic we did not ask for
        // (IPv6 router/neighbour solicitations, LLMNR, mDNS). Skip anything
        // that is not the v4 ICMP echo to the peer.
        let mut inbound = None;
        while std::time::Instant::now() < deadline {
            match dev.recv() {
                Ok(p) => {
                    let ours = p.len() >= 20
                        && p[0] >> 4 == 4
                        && p[9] == 1
                        && p[12..16] == [10, 99, 0, 1]
                        && p[16..20] == [10, 99, 0, 2];
                    if ours {
                        inbound = Some(p.to_vec());
                        break;
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("recv: {e}"),
            }
        }
        inbound.expect("host->TUN: no packet arrived");

        // TUN -> host: a socket bound on the interface address receives the
        // injected datagram only when Windows Firewall lets it through — a
        // fresh Wintun adapter lands on the Public profile where unsolicited
        // inbound is dropped. Sending the peer a datagram first opens the
        // stateful flow, so the injected reply counts as return traffic.
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(5 as u64);
        let listener = loop {
            match UdpSocket::bind((local, 0)) {
                Ok(s) => break s,
                Err(e) if std::time::Instant::now() < deadline => {
                    let _ = e;
                    std::thread::sleep(std::time::Duration::from_millis(100));
                }
                Err(e) => panic!("bind {local}: {e}"),
            }
        };
        listener
            .set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();
        let port = listener.local_addr().unwrap().port();
        listener.connect((peer, 40000)).unwrap();
        listener.send(b"shadowcore-w3-open").unwrap();
        // The solicitation egresses through the device - drain it (and any
        // residual stack noise) so the ring only holds what we inject next.
        let drain = std::time::Instant::now() + crate::testscale::dur_secs(2 as u64);
        while std::time::Instant::now() < drain {
            match dev.recv() {
                Ok(p) => {
                    let egress = p.len() >= 28
                        && p[9] == 17
                        && p[12..16] == [10, 99, 0, 1]
                        && p[16..20] == [10, 99, 0, 2]
                        && u16::from_be_bytes([p[20], p[21]]) == port
                        && u16::from_be_bytes([p[22], p[23]]) == 40000;
                    if egress {
                        break;
                    }
                }
                Err(_) => break,
            }
        }
        let payload = b"shadowcore-w3";
        let pkt = udp_probe([10, 99, 0, 2], [10, 99, 0, 1], 40000, port, 1, payload);
        dev.send(&pkt).unwrap();
        let mut buf = [0u8; 64];
        let n =
            match listener.recv(&mut buf) {
                Ok(n) => n,
                Err(e) => {
                    // Diagnostics over speculation: which profile the adapter is
                    // on decides whether the flow exemption even applies.
                    if let Ok(o) = Command::new("powershell")
                    .args([
                        "-NoProfile",
                        "-Command",
                        "(Get-NetConnectionProfile -InterfaceAlias ShadowCore7).NetworkCategory",
                    ])
                    .output()
                {
                    eprintln!("adapter profile: {}", String::from_utf8_lossy(&o.stdout).trim());
                }
                    panic!("TUN->host delivery: {e}");
                }
            };
        assert_eq!(&buf[..n], payload);

        // Multi-packet burst: 16 datagrams TUN->host all arrive. Each carries
        // a distinct IPv4 ID (bytes 4..6) and payload marker byte 0 = index.
        for i in 0..16u8 {
            let mut mark = *payload;
            mark[0] = i;
            let p = udp_probe([10, 99, 0, 2], [10, 99, 0, 1], 40000, port, i as u16, &mark);
            match dev.send(&p) {
                Ok(()) => {}
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    // Backpressure: the caller keeps the packet and retries.
                    std::thread::sleep(std::time::Duration::from_millis(1));
                    dev.send(&p).unwrap();
                }
                Err(e) => panic!("burst send {i}: {e}"),
            }
        }
        for got in 0..16u8 {
            let (n, _) = listener.recv_from(&mut buf).expect("burst datagram lost");
            assert_eq!(n, payload.len());
            assert_eq!(buf[0], got, "burst order corrupted");
        }

        // Maximum-size single datagram the ABI allows - built by the same
        // verified builder so the admin leg never emits an unchecked buffer.
        let max_payload = vec![0x5Au8; MAX_PACKET - 28];
        let max_pkt = udp_probe(
            [10, 99, 0, 2],
            [10, 99, 0, 1],
            40000,
            port,
            0xFFFF,
            &max_payload,
        );
        assert_eq!(max_pkt.len(), MAX_PACKET);
        dev.send(&max_pkt).unwrap();

        // Cleanup proof: closing removes the adapter we created, so the OS
        // no longer lists the interface once the handle is gone.
        drop(dev);
        let gone = Command::new("netsh")
            .args(["interface", "show", "interface", "name=ShadowCore7"])
            .output()
            .expect("netsh query");
        assert!(
            !gone.status.success() || gone.stdout.is_empty(),
            "ShadowCore7 still present after drop"
        );
    }

    /// W3 admin leg: `configure_tun_routes` (the `setupIPSettings` apply)
    /// lands the plan's routes on a real adapter, and they disappear with
    /// it. Runs only from scripts/w3-admin-verify.ps1.
    #[test]
    #[ignore = "w3-admin: needs elevation and wintun.dll; run scripts/w3-admin-verify.ps1"]
    fn a_real_wintun_adapter_installs_the_route_plan() {
        let _dll = std::env::var("SHADOWCORE_WINTUN_DLL")
            .expect("set SHADOWCORE_WINTUN_DLL to the verified wintun.dll");
        let dev = Wintun::open(0).expect("create ShadowCore adapter");
        assert_eq!(dev.name(), "ShadowCore");
        let rules = crate::rules::load(
            "[General]\n\
             tun-included-routes = 9.9.9.9/32, 2001:db8::/32\n\
             tun-excluded-routes = 8.8.4.4/32\n\
             ipv6-vif = always\n",
        )
        .unwrap();
        let pool: crate::udp_entry::SharedPool = std::sync::Arc::new(std::sync::Mutex::new(
            crate::fakeip::FakeIp::default_range().unwrap(),
        ));
        crate::configure_tun_routes("ShadowCore", Some(&rules), &pool);

        let show = Command::new("netsh")
            .args(["interface", "ipv4", "show", "route"])
            .output()
            .expect("netsh show route");
        let table = String::from_utf8_lossy(&show.stdout);
        assert!(
            table.contains("9.9.9.9/32"),
            "included route missing from the route table:\n{table}"
        );
        // The configured included list suppresses the synthetic default —
        // no fresh 0.0.0.0/0 should ride the tunnel adapter.
        let addr = Command::new("netsh")
            .args(["interface", "ipv4", "show", "addresses", "ShadowCore"])
            .output()
            .expect("netsh show addresses");
        let text = String::from_utf8_lossy(&addr.stdout);
        assert!(
            text.contains("198.18.0.1"),
            "pool +1 address missing on the adapter:\n{text}"
        );

        // Routes scoped to the adapter die when the adapter does.
        drop(dev);
        let gone = Command::new("netsh")
            .args(["interface", "ipv4", "show", "route", "9.9.9.9/32"])
            .output()
            .expect("netsh query");
        let text = String::from_utf8_lossy(&gone.stdout);
        assert!(
            !gone.status.success() || text.trim().is_empty() || !text.contains("9.9.9.9"),
            "route 9.9.9.9/32 survived adapter teardown"
        );
    }
}
