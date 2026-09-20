// -[DLWLowSocket handleIncomingIPPacketWithBytes:length:isIPv6:] @ 0x1000261f4 size=0x1c
bool __cdecl -[DLWLowSocket handleIncomingIPPacketWithBytes:length:isIPv6:](
        DLWLowSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4,
        bool a5)
{
  if ( !a3 || !a4 )
    return 0;
  if ( a5 )
    return -[DLWLowSocket handleIncomingIPv6PacketWithBytes:length:](self, "handleIncomingIPv6PacketWithBytes:length:");
  return -[DLWLowSocket handleIncomingIPv4PacketWithBytes:length:](self, "handleIncomingIPv4PacketWithBytes:length:");
}