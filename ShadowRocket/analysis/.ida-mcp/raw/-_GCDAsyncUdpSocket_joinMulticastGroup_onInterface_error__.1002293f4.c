// -[GCDAsyncUdpSocket joinMulticastGroup:onInterface:error:] @ 0x1002293f4
bool __cdecl -[GCDAsyncUdpSocket joinMulticastGroup:onInterface:error:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        id a3,
        id a4,
        id *a5)
{
  return -[GCDAsyncUdpSocket performMulticastRequest:forGroup:onInterface:error:](
           self,
           "performMulticastRequest:forGroup:onInterface:error:",
           12,
           a3,
           a4,
           a5);
}
