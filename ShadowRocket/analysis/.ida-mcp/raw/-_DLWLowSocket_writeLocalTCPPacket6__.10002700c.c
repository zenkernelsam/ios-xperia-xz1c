// -[DLWLowSocket writeLocalTCPPacket6:] @ 0x10002700c size=0x98
void __cdecl -[DLWLowSocket writeLocalTCPPacket6:](DLWLowSocket *self, SEL a2, id a3)
{
  id v5; // x0
  id v6; // x19
  _WORD *v7; // x21
  DLWPacketTunnelProvider *v8; // x20

  v5 = objc_retainAutorelease(a3);
  v6 = objc_retain(a3);
  v7 = objc_msgSend(v6, "mutableBytes");
  sub_100025524(v7 + 20, -[DLWLowSocket mtu](self, "mtu"), 40);
  v7[28] = 0;
  v7[28] = sub_100021188(v7);
  v8 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
  -[DLWPacketTunnelProvider writePacket:](v8, "writePacket:", v6);
  objc_release(v6);
  objc_release(v8);
}