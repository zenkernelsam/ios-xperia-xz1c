// -[DLWServerNotify notifyIfNeeded] @ 0x1001005f4
void __cdecl -[DLWServerNotify notifyIfNeeded](DLWServerNotify *self, SEL a2)
{
  if ( -[DLWNetworkUsageMonitor isRunning]_0((DLWNetworkUsageMonitor *)self, a2) )
    -[DLWServerNotify notify](self, "notify");
}
