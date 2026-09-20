// -[DLWLowSocket handleIncomingIPPacketWithBytes:length:] @ 0x1000261bc size=0x38
bool __cdecl -[DLWLowSocket handleIncomingIPPacketWithBytes:length:](
        DLWLowSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  int v4; // w8

  if ( a3 && a4 && ((v4 = *(unsigned __int8 *)a3 >> 4, v4 == 4) || v4 == 6) )
    return -[DLWLowSocket handleIncomingIPPacketWithBytes:length:isIPv6:](
             self,
             "handleIncomingIPPacketWithBytes:length:isIPv6:");
  else
    return 0;
}