// -[DLWPacketTunnelProvider rejectPacket:type:] @ 0x1001059dc size=0x64
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWPacketTunnelProvider rejectPacket:type:](
        DLWPacketTunnelProvider *self,
        SEL a2,
        id a3,
        unsigned __int8 a4)
{
  __int64 v4; // x19
  id v6; // x20

  v4 = a4;
  v6 = objc_retain(a3);
  if ( (unsigned int)objc_msgSend(v6, "isIPv6Packet") )
    -[DLWPacketTunnelProvider rejectPacket6:type:](self, "rejectPacket6:type:", v6, v4);
  else
    -[DLWPacketTunnelProvider rejectPacket4:type:](self, "rejectPacket4:type:", v6, v4);
  objc_release(v6);
}