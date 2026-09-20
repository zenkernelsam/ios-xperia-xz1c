// -[DLWV2raySession quicSocketDidConnect:address:] @ 0x1001430fc size=0x16c
void __cdecl -[DLWV2raySession quicSocketDidConnect:address:](DLWV2raySession *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  DLWLogger *v8; // x22
  NSString *v9; // x23
  id v10; // x0
  void *v11; // x22
  id v12; // x23
  unsigned int v13; // w24
  DLWServer *v14; // x22
  DLWMuxSessionDelegate *v15; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("v2ray session <%@> quic session did connect"), v9);
    objc_release(v9);
    objc_release(v8);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
  if ( !v10
    || (v11 = v10,
        v12 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend")),
        v13 = (unsigned int)objc_msgSend(v12, "backendHandshake"),
        objc_release(v12),
        objc_release(v11),
        v13) )
  {
    -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
    -[DLWMuxSession setConnected:](self, "setConnected:", 1);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    -[DLWServer setFails:](v14, "setFails:", 0);
    objc_release(v14);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSessionDidHandshake:](v15, "muxSessionDidHandshake:", self);
    objc_release(v15);
  }
  objc_release(v7);
  objc_release(v6);
}