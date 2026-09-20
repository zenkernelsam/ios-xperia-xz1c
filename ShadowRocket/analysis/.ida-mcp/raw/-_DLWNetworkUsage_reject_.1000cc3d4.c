// -[DLWNetworkUsage reject] @ 0x1000cc3d4
void __cdecl -[DLWNetworkUsage reject](DLWNetworkUsage *self, SEL a2)
{
  signed __int64 *p_pendingRejectReqs; // x8
  unsigned __int64 v3; // x9

  p_pendingRejectReqs = &self->pendingRejectReqs;
  do
    v3 = __ldxr((unsigned __int64 *)p_pendingRejectReqs);
  while ( __stxr(v3 + 1, (unsigned __int64 *)p_pendingRejectReqs) );
  -[DLWNetworkUsage scheduleFlushIfNeeded](self, "scheduleFlushIfNeeded");
}
