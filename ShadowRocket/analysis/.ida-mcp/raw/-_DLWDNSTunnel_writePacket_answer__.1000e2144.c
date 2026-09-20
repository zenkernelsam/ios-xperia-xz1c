// -[DLWDNSTunnel writePacket:answer:] @ 0x1000e2144 size=0xac
void __cdecl -[DLWDNSTunnel writePacket:answer:](DLWDNSTunnel *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x20
  id v7; // x21
  DLWPacketTunnelProvider *v8; // x22

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  if ( objc_msgSend(v5, "length") )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWUdpSocket packetWithHeader:data:](&OBJC_CLASS___DLWUdpSocket, "packetWithHeader:data:", v5, v6));
    if ( objc_msgSend(v7, "length") )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
      -[DLWPacketTunnelProvider writePacket:](v8, "writePacket:", v7);
      objc_release(v8);
    }
    objc_release(v7);
  }
  objc_release(v6);
  objc_release(v5);
}