// _CFStreamCreatePairWithSocket @ 0x10052c990
// attributes: thunk
void __cdecl CFStreamCreatePairWithSocket(
        CFAllocatorRef alloc,
        CFSocketNativeHandle sock,
        CFReadStreamRef *readStream,
        CFWriteStreamRef *writeStream)
{
  _CFStreamCreatePairWithSocket(alloc, sock, readStream, writeStream);
}
