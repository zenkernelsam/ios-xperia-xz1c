// -[GCDAsyncUdpSocket leaveMulticastGroup:onInterface:error:] @ 0x100229414
bool __cdecl -[GCDAsyncUdpSocket leaveMulticastGroup:onInterface:error:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        id a3,
        id a4,
        id *a5)
{
  return -[GCDAsyncUdpSocket performMulticastRequest:forGroup:onInterface:error:](
           self,
           "performMulticastRequest:forGroup:onInterface:error:",
           13,
           a3,
           a4,
           a5);
}
