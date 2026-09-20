//! Wintun's public C ABI. The DLL is optional and loaded beside the executable
//! (or from an explicit absolute path), so SOCKS mode has no driver dependency.

use super::{TunDevice, MAX_PACKET};
use std::ffi::{c_void, OsStr};
use std::io;
use std::os::windows::ffi::OsStrExt;
use std::path::PathBuf;
use std::ptr;
use windows_sys::Win32::Foundation::{
    ERROR_BUFFER_OVERFLOW, ERROR_NO_MORE_ITEMS, FreeLibrary, HANDLE, HMODULE,
    WAIT_OBJECT_0,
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
            return Err(io::Error::new(io::ErrorKind::InvalidInput, "SHADOWCORE_WINTUN_DLL must be an absolute path"));
        }
        let path_wide = wide(path.as_os_str());
        let module = unsafe {
            LoadLibraryExW(path_wide.as_ptr(), ptr::null_mut(), LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32)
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
                    Some(proc) => unsafe { std::mem::transmute::<unsafe extern "system" fn() -> isize, $ty>(proc) },
                    None => {
                        let err = io::Error::last_os_error();
                        unsafe { FreeLibrary(module); }
                        return Err(io::Error::new(err.kind(), concat!("missing Wintun export: ", $name)));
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
        unsafe { FreeLibrary(self.module); }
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
        let api = Api::load()?;
        let name = if unit == 0 { "ShadowCore".to_owned() } else { format!("ShadowCore{unit}") };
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
            unsafe { (api.close)(adapter); }
            return Err(err);
        }
        let event = unsafe { (api.read_event)(session) };
        if event.is_null() {
            let err = io::Error::last_os_error();
            unsafe { (api.end)(session); (api.close)(adapter); }
            return Err(err);
        }
        Ok(Self { api, adapter, session, event, held: ptr::null_mut(), name, nonblocking: false })
    }

    fn release_held(&mut self) {
        if !self.held.is_null() {
            unsafe { (self.api.release)(self.session, self.held); }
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
    fn name(&self) -> &str { &self.name }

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
        unsafe { ptr::copy_nonoverlapping(packet, dst.as_mut_ptr(), len); }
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
            return Err(if err.raw_os_error() == Some(ERROR_BUFFER_OVERFLOW as i32) {
                // TunLink retains this packet and retries; no silent drop.
                io::ErrorKind::WouldBlock.into()
            } else { err });
        }
        unsafe {
            ptr::copy_nonoverlapping(packet.as_ptr(), dst, packet.len());
            (self.api.send)(self.session, dst);
        }
        Ok(())
    }

    fn read_event(&self) -> Option<std::os::windows::io::RawHandle> { Some(self.event) }
    fn set_nonblocking(&mut self, on: bool) -> io::Result<()> {
        self.nonblocking = on;
        Ok(())
    }
}

impl Drop for Wintun {
    fn drop(&mut self) {
        self.release_held();
        unsafe { (self.api.end)(self.session); (self.api.close)(self.adapter); }
        // Api unloads the DLL only after its sessions and adapters are closed.
    }
}
