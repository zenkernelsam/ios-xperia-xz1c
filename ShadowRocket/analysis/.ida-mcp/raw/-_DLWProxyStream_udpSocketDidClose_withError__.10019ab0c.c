// -[DLWProxyStream udpSocketDidClose:withError:] @ 0x10019ab0c
void __cdecl -[DLWProxyStream udpSocketDidClose:withError:](DLWProxyStream *self, SEL a2, id a3, id a4)
{
  id v5; // x21
  DLWLogger *v6; // x20
  NSNumber *v7; // x22
  GCDAsyncUdpSocket *v8; // x20

  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retain(a4);
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](v6, "log:format:", 3, CFSTR("proxy stream <%@> socks5 local did close => %@"), v7, v5);
    objc_release(v5);
    objc_release(v7);
    objc_release(v6);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream udpSocket](self, "udpSocket"));
  -[GCDAsyncUdpSocket setDelegate:](v8, "setDelegate:", 0);
  objc_release(v8);
  -[DLWProxyStream setUdpSocket:](self, "setUdpSocket:", 0);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFF7FFFF);
  -[DLWProxyStream close](self, "close");
}
