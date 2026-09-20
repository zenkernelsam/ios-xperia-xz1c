// -[DLWOpenConnectSocket udpSocketDidClose:] @ 0x1001242f8
void __cdecl -[DLWOpenConnectSocket udpSocketDidClose:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  DLWUdpSocket *v4; // x20
  DLWUdpSocket *v5; // x21
  DLWLogger *v6; // x20
  NSString *v7; // x21
  DLWUdpSocket *v8; // x20

  v4 = (DLWUdpSocket *)objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsSocket](self, "dtlsSocket"));
  objc_release(v4);
  objc_release(v5);
  if ( v5 == v4 )
  {
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
      -[DLWLogger log:format:](v6, "log:format:", 2, CFSTR("openconnect <%@> DTLS udp socket closed"), v7);
      objc_release(v7);
      objc_release(v6);
    }
    -[DLWOpenConnectSocket setDtlsConnected:](self, "setDtlsConnected:", 0);
    -[DLWOpenConnectSocket setDtlsHandshaked:](self, "setDtlsHandshaked:", 0);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsSocket](self, "dtlsSocket"));
    -[DLWUdpSocket synchronouslySetDelegate:](v8, "synchronouslySetDelegate:", 0);
    objc_release(v8);
    -[DLWOpenConnectSocket setDtlsSocket:](self, "setDtlsSocket:", 0);
  }
}
