// _SSLSetEnabledCiphers @ 0x10052cc30
// attributes: thunk
OSStatus __cdecl SSLSetEnabledCiphers(SSLContextRef context, const SSLCipherSuite *ciphers, size_t numCiphers)
{
  return _SSLSetEnabledCiphers(context, ciphers, numCiphers);
}
