// -[DLWV2raySession backendReadData:] @ 0x100142ad8 size=0x23c
void __cdecl -[DLWV2raySession backendReadData:](DLWV2raySession *self, SEL a2, id a3)
{
  id v4; // x21
  id v5; // x22
  void *v6; // x19
  id v7; // x21
  DLWLogger *v8; // x21
  NSString *v9; // x22
  DLWServer *v10; // x21
  DLWMuxSessionDelegate *v11; // x21
  DLWLogger *v12; // x21
  NSString *v13; // x22
  __int64 v14; // [xsp+8h] [xbp-28h] BYREF

  v14 = 0;
  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "backendReadData:state:", v4, &v14));
  objc_release(v4);
  objc_release(v5);
  if ( v14 == 4 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
    objc_msgSend(v7, "backendHandshake");
    objc_release(v7);
    if ( !-[DLWMuxSession handshaked](self, "handshaked") )
    {
      if ( byte_100804E10 == 1 )
      {
        v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("v2ray session <%@> handshaked"), v9);
        objc_release(v9);
        objc_release(v8);
      }
      -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
      v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      -[DLWServer setFails:](v10, "setFails:", 0);
      objc_release(v10);
      v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSessionDidHandshake:](v11, "muxSessionDidHandshake:", self);
LABEL_12:
      objc_release(v11);
    }
  }
  else
  {
    if ( (v14 & 2) != 0 )
    {
      if ( byte_100804E10 == 1 )
      {
        v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v12, "log:format:", 3, CFSTR("v2ray session <%@> handshake error"), v13);
        objc_release(v13);
        objc_release(v12);
      }
      v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v11, "muxSessionDidDisconnect:withError:", self, 0);
      goto LABEL_12;
    }
    if ( objc_msgSend(v6, "length") )
      -[DLWV2raySession parseMuxBuffer:length:](
        self,
        "parseMuxBuffer:length:",
        objc_msgSend(objc_retainAutorelease(v6), "bytes"),
        objc_msgSend(v6, "length"));
  }
  objc_release(v6);
}