// -[DLWNetworkUsageMonitor NEVPNStatusDidChangeNotification:] @ 0x1000ccc88
void __cdecl -[DLWNetworkUsageMonitor NEVPNStatusDidChangeNotification:](DLWNetworkUsageMonitor *self, SEL a2, id a3)
{
  void *v4; // x19

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "object"));
  if ( objc_msgSend(v4, "status") == (void *)3 || self->_checking )
    -[DLWNetworkUsageMonitor resume](self, "resume");
  else
    -[DLWNetworkUsageMonitor suspend](self, "suspend");
  objc_release(v4);
}
