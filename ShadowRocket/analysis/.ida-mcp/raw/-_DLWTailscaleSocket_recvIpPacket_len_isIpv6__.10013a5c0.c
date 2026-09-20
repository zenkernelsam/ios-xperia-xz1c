// -[DLWTailscaleSocket recvIpPacket:len:isIpv6:] @ 0x10013a5c0
// local variable allocation has failed, the output may be wrong!
int __cdecl -[DLWTailscaleSocket recvIpPacket:len:isIpv6:](
        DLWTailscaleSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4,
        bool a5)
{
  _BOOL8 v5; // x19

  v5 = a5;
  -[DLWTailscaleSocket noteDemandTunnelTrafficActivity](self, "noteDemandTunnelTrafficActivity");
  -[DLWLowSocket handleIncomingIPPacketWithBytes:length:isIPv6:](
    self,
    "handleIncomingIPPacketWithBytes:length:isIPv6:",
    a3,
    a4,
    v5);
  return 0;
}
