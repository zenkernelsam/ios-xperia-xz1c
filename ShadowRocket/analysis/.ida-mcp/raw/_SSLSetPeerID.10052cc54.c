// _SSLSetPeerID @ 0x10052cc54
// attributes: thunk
OSStatus __cdecl SSLSetPeerID(SSLContextRef context, const void *peerID, size_t peerIDLen)
{
  return _SSLSetPeerID(context, peerID, peerIDLen);
}
