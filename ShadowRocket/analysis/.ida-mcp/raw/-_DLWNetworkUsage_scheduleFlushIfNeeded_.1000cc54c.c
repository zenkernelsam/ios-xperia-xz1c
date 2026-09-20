// -[DLWNetworkUsage scheduleFlushIfNeeded] @ 0x1000cc54c
void __cdecl -[DLWNetworkUsage scheduleFlushIfNeeded](DLWNetworkUsage *self, SEL a2)
{
  bool *p_flushScheduled; // x8
  unsigned __int8 v3; // w9

  p_flushScheduled = &self->flushScheduled;
  v3 = atomic_load((unsigned __int8 *)&self->flushScheduled);
  if ( (v3 & 1) == 0 )
  {
    while ( !__ldaxr((unsigned __int8 *)p_flushScheduled) )
    {
      if ( !__stlxr(1u, (unsigned __int8 *)p_flushScheduled) )
      {
        -[DLWNetworkUsage armFlushTimer](self, "armFlushTimer");
        return;
      }
    }
    __clrex();
  }
}
