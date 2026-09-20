// -[DLWNetworkUsageMonitor checkWithBlock:] @ 0x1000ccce8
void __cdecl -[DLWNetworkUsageMonitor checkWithBlock:](DLWNetworkUsageMonitor *self, SEL a2, id a3)
{
  if ( a3 )
    self->_checking = 1;
  else
    self->_checking = 0;
  -[DLWNetworkUsageMonitor readWithBlock:](self, "readWithBlock:");
}
