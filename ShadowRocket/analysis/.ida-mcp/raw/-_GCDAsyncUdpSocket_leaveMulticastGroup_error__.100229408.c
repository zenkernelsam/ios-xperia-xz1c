// -[GCDAsyncUdpSocket leaveMulticastGroup:error:] @ 0x100229408
bool __cdecl -[GCDAsyncUdpSocket leaveMulticastGroup:error:](GCDAsyncUdpSocket *self, SEL a2, id a3, id *a4)
{
  return -[GCDAsyncUdpSocket leaveMulticastGroup:onInterface:error:](
           self,
           "leaveMulticastGroup:onInterface:error:",
           a3,
           0,
           a4);
}
