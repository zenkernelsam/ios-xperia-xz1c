// _SSLCreateContext @ 0x10052cbc4
// attributes: thunk
SSLContextRef __cdecl SSLCreateContext(
        CFAllocatorRef alloc,
        SSLProtocolSide protocolSide,
        SSLConnectionType connectionType)
{
  return _SSLCreateContext(alloc, protocolSide, connectionType);
}
