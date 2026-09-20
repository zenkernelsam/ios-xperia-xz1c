// -[GCDAsyncUdpSocket joinMulticastGroup:error:] @ 0x1002293e8
bool __cdecl -[GCDAsyncUdpSocket joinMulticastGroup:error:](GCDAsyncUdpSocket *self, SEL a2, id a3, id *a4)
{
  return -[GCDAsyncUdpSocket joinMulticastGroup:onInterface:error:](
           self,
           "joinMulticastGroup:onInterface:error:",
           a3,
           0,
           a4);
}
