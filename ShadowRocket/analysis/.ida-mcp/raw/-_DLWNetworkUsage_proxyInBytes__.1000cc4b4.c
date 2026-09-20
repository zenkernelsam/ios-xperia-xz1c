// -[DLWNetworkUsage proxyInBytes:] @ 0x1000cc4b4
void __cdecl -[DLWNetworkUsage proxyInBytes:](DLWNetworkUsage *self, SEL a2, signed __int64 a3)
{
  signed __int64 *p_pendingProxyInBytes; // x8
  unsigned __int64 v4; // x9
  __int64 v5; // x8
  unsigned __int64 *v6; // x8
  unsigned __int64 v7; // x9

  if ( a3 >= 1 )
  {
    p_pendingProxyInBytes = &self->pendingProxyInBytes;
    do
      v4 = __ldxr((unsigned __int64 *)p_pendingProxyInBytes);
    while ( __stxr(v4 + a3, (unsigned __int64 *)p_pendingProxyInBytes) );
    v5 = 72;
    if ( self->cellular )
      v5 = 88;
    v6 = (unsigned __int64 *)((char *)self + v5);
    do
      v7 = __ldxr(v6);
    while ( __stxr(v7 + a3, v6) );
    -[DLWNetworkUsage scheduleFlushIfNeeded](self, "scheduleFlushIfNeeded");
  }
}
