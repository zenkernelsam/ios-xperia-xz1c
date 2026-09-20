// -[DLWTcpSocket tun_didLookupWithRemoteAddrress:] @ 0x10015f01c
void __cdecl -[DLWTcpSocket tun_didLookupWithRemoteAddrress:](DLWTcpSocket *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x21
  NSString *v6; // x22
  NWHostEndpoint *v7; // x23
  DLWPacketTunnelProvider *v8; // x24
  id v9; // x25
  NWTCPConnection *v10; // x24
  id v11; // [xsp+10h] [xbp-50h] BYREF
  unsigned __int16 v12; // [xsp+1Eh] [xbp-42h] BYREF

  v4 = objc_retain(a3);
  -[DLWTcpSocket endConnectTimeout](self, "endConnectTimeout");
  if ( v4 )
  {
    v11 = 0;
    +[GCDAsyncSocket getHost:port:fromAddress:](
      &OBJC_CLASS___GCDAsyncSocket,
      "getHost:port:fromAddress:",
      &v11,
      &v12,
      v4);
    v5 = objc_retain(v11);
    v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%hu"), v12));
    v7 = objc_retainAutoreleasedReturnValue(
           +[NWHostEndpoint endpointWithHostname:port:](
             &OBJC_CLASS___NWHostEndpoint,
             "endpointWithHostname:port:",
             v5,
             v6));
    v8 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(
           -[DLWPacketTunnelProvider createTCPConnectionThroughTunnelToEndpoint:enableTLS:TLSParameters:delegate:](
             v8,
             "createTCPConnectionThroughTunnelToEndpoint:enableTLS:TLSParameters:delegate:",
             v7,
             0,
             0,
             0));
    -[DLWTcpSocket setTun:](self, "setTun:", v9);
    objc_release(v9);
    objc_release(v8);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
    -[NWTCPConnection addObserver:forKeyPath:options:context:](
      v10,
      "addObserver:forKeyPath:options:context:",
      self,
      CFSTR("state"),
      4,
      off_1007E8490);
    objc_release(v5);
    objc_release(v10);
    objc_release(v7);
    objc_release(v6);
  }
  else
  {
    -[DLWTcpSocket tun_closeWithReason:](self, "tun_closeWithReason:", CFSTR("resolve fail"));
  }
  objc_release(v4);
}
