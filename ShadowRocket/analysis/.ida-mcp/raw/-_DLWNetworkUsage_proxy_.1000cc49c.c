// -[DLWNetworkUsage proxy] @ 0x1000cc49c
void __cdecl -[DLWNetworkUsage proxy](DLWNetworkUsage *self, SEL a2)
{
  signed __int64 *p_pendingProxyReqs; // x8
  unsigned __int64 v3; // x9

  p_pendingProxyReqs = &self->pendingProxyReqs;
  do
    v3 = __ldxr((unsigned __int64 *)p_pendingProxyReqs);
  while ( __stxr(v3 + 1, (unsigned __int64 *)p_pendingProxyReqs) );
  -[DLWNetworkUsage scheduleFlushIfNeeded](self, "scheduleFlushIfNeeded");
}
