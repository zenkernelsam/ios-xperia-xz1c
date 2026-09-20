// -[DLWInterfaceManager stopMonitor] @ 0x100037578
void __cdecl -[DLWInterfaceManager stopMonitor](DLWInterfaceManager *self, SEL a2)
{
  nw_path_monitor_cancel((nw_path_monitor_t)self->_networkPathMonitor);
}
