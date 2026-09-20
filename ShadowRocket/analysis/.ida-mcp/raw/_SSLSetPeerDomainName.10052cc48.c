// _SSLSetPeerDomainName @ 0x10052cc48
// attributes: thunk
OSStatus __cdecl SSLSetPeerDomainName(SSLContextRef context, const char *peerName, size_t peerNameLen)
{
  return _SSLSetPeerDomainName(context, peerName, peerNameLen);
}
