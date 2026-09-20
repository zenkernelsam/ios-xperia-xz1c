// -[GCDAsyncUdpSocket createSockets:] @ 0x100225e7c
bool __cdecl -[GCDAsyncUdpSocket createSockets:](GCDAsyncUdpSocket *self, SEL a2, id *a3)
{
  return -[GCDAsyncUdpSocket createSocket4:socket6:error:](
           self,
           "createSocket4:socket6:error:",
           -[GCDAsyncUdpSocket isIPv4Enabled](self, "isIPv4Enabled"),
           -[GCDAsyncUdpSocket isIPv6Enabled](self, "isIPv6Enabled"),
           a3);
}
