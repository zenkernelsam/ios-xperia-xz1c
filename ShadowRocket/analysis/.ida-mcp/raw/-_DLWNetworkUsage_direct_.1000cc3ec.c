// -[DLWNetworkUsage direct] @ 0x1000cc3ec
void __cdecl -[DLWNetworkUsage direct](DLWNetworkUsage *self, SEL a2)
{
  signed __int64 *p_pendingDirectReqs; // x8
  unsigned __int64 v3; // x9

  p_pendingDirectReqs = &self->pendingDirectReqs;
  do
    v3 = __ldxr((unsigned __int64 *)p_pendingDirectReqs);
  while ( __stxr(v3 + 1, (unsigned __int64 *)p_pendingDirectReqs) );
  -[DLWNetworkUsage scheduleFlushIfNeeded](self, "scheduleFlushIfNeeded");
}
