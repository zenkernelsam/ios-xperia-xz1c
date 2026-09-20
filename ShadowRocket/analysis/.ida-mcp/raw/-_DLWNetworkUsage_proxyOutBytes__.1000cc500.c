// -[DLWNetworkUsage proxyOutBytes:] @ 0x1000cc500
void __cdecl -[DLWNetworkUsage proxyOutBytes:](DLWNetworkUsage *self, SEL a2, signed __int64 a3)
{
  signed __int64 *p_pendingProxyOutBytes; // x8
  unsigned __int64 v4; // x9
  __int64 v5; // x8
  unsigned __int64 *v6; // x8
  unsigned __int64 v7; // x9

  if ( a3 >= 1 )
  {
    p_pendingProxyOutBytes = &self->pendingProxyOutBytes;
    do
      v4 = __ldxr((unsigned __int64 *)p_pendingProxyOutBytes);
    while ( __stxr(v4 + a3, (unsigned __int64 *)p_pendingProxyOutBytes) );
    v5 = 80;
    if ( self->cellular )
      v5 = 96;
    v6 = (unsigned __int64 *)((char *)self + v5);
    do
      v7 = __ldxr(v6);
    while ( __stxr(v7 + a3, v6) );
    -[DLWNetworkUsage scheduleFlushIfNeeded](self, "scheduleFlushIfNeeded");
  }
}
