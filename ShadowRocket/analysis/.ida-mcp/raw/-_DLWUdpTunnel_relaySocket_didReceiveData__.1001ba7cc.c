// -[DLWUdpTunnel relaySocket:didReceiveData:] @ 0x1001ba7cc size=0x128
void __cdecl -[DLWUdpTunnel relaySocket:didReceiveData:](DLWUdpTunnel *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x20
  void *v7; // x21
  DLWLogger *v8; // x22
  DLWPacketTunnelProvider *v9; // x23

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "udpPacketHeader"));
  if ( v7 )
  {
    v8 = (DLWLogger *)objc_retainAutoreleasedReturnValue(
                        +[DLWUdpSocket packetWithHeader:data:](
                          &OBJC_CLASS___DLWUdpSocket,
                          "packetWithHeader:data:",
                          v7,
                          v6));
    if ( !v8 )
    {
LABEL_7:
      objc_release(v8);
      goto LABEL_8;
    }
    v9 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
    -[DLWPacketTunnelProvider writePacket:](v9, "writePacket:", v8);
LABEL_6:
    objc_release(v9);
    goto LABEL_7;
  }
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "socketId"));
    -[DLWLogger log:format:](v8, "log:format:", 0, CFSTR("udp tunnel header is missing => %@"), v9);
    goto LABEL_6;
  }
LABEL_8:
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
}