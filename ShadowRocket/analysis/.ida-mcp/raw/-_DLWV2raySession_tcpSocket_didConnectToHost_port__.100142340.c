// -[DLWV2raySession tcpSocket:didConnectToHost:port:] @ 0x100142340 size=0x21c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWV2raySession tcpSocket:didConnectToHost:port:](
        DLWV2raySession *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x21
  id v7; // x19
  DLWLogger *v8; // x22
  NSString *v9; // x23
  id v10; // x21
  DLWLogger *v11; // x22
  NSString *v12; // x23
  id v13; // x21
  unsigned int v14; // w22
  DLWServer *v15; // x21
  DLWMuxSessionDelegate *v16; // x21
  DLWServer *v17; // x21
  NSString *v18; // x22

  v5 = a5;
  v7 = objc_retain(a4);
  -[DLWMuxSession setConnected:](self, "setConnected:", 1);
  if ( -[DLWV2raySession websocket](self, "websocket") )
  {
    if ( byte_100804E10 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        3,
        CFSTR("v2ray session <%@> plugin connect to host => %@:%hu"),
        v9,
        v7,
        v5);
      objc_release(v9);
      objc_release(v8);
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
    objc_msgSend(v10, "websocketWriteHandshake");
    objc_release(v10);
    -[DLWMuxSession setCloseWait:](self, "setCloseWait:", 1);
  }
  else
  {
    if ( byte_100804E10 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v11,
        "log:format:",
        3,
        CFSTR("v2ray session <%@> connect to host => %@:%hu"),
        v12,
        v7,
        v5);
      objc_release(v12);
      objc_release(v11);
    }
    v13 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
    v14 = (unsigned int)objc_msgSend(v13, "backendHandshake");
    objc_release(v13);
    if ( v14 )
    {
      -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
      v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      -[DLWServer setFails:](v15, "setFails:", 0);
      objc_release(v15);
      v16 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSessionDidHandshake:](v16, "muxSessionDidHandshake:", self);
      objc_release(v16);
    }
    v17 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v17, "obfs"));
    -[DLWMuxSession setCloseWait:](
      self,
      "setCloseWait:",
      -[NSString isEqualToString:](v18, "isEqualToString:", CFSTR("websocket")));
    objc_release(v18);
    objc_release(v17);
  }
  objc_release(v7);
}