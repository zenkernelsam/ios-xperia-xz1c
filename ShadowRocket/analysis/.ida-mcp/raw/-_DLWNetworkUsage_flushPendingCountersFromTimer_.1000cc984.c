// -[DLWNetworkUsage flushPendingCountersFromTimer] @ 0x1000cc984
void __cdecl -[DLWNetworkUsage flushPendingCountersFromTimer](DLWNetworkUsage *self, SEL a2)
{
  -[DLWNetworkUsage flushPendingCounters](self, "flushPendingCounters");
  atomic_store(0, (unsigned __int8 *)&self->flushScheduled);
  if ( -[DLWNetworkUsage hasPendingCounters](self, "hasPendingCounters") )
    -[DLWNetworkUsage scheduleFlushIfNeeded](self, "scheduleFlushIfNeeded");
}
