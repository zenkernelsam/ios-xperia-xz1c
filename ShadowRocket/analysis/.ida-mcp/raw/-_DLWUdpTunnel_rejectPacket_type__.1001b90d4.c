// -[DLWUdpTunnel rejectPacket:type:] @ 0x1001b90d4 size=0x74
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWUdpTunnel rejectPacket:type:](DLWUdpTunnel *self, SEL a2, id a3, unsigned __int8 a4)
{
  __int64 v4; // x20
  id v5; // x19
  unsigned int v6; // w22
  DLWPacketTunnelProvider *v7; // x0
  DLWPacketTunnelProvider *v8; // x21

  v4 = a4;
  v5 = objc_retain(a3);
  v6 = (unsigned int)objc_msgSend(v5, "isIPv6Packet");
  v7 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
  v8 = v7;
  if ( v6 )
    -[DLWPacketTunnelProvider rejectPacket6:type:](v7, "rejectPacket6:type:", v5, v4);
  else
    -[DLWPacketTunnelProvider rejectPacket4:type:](v7, "rejectPacket4:type:", v5, v4);
  objc_release(v5);
  objc_release(v8);
}