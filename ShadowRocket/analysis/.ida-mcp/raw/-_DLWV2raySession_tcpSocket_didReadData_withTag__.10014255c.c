// -[DLWV2raySession tcpSocket:didReadData:withTag:] @ 0x10014255c size=0x3d4
void __cdecl -[DLWV2raySession tcpSocket:didReadData:withTag:](
        DLWV2raySession *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v6; // x20
  DLWNetworkUsage *v7; // x21
  id v8; // x21
  unsigned __int8 v9; // w22
  id v10; // x21
  unsigned int v11; // w22
  id v12; // x22
  void *v13; // x21
  id v14; // x20
  DLWLogger *v15; // x20
  NSString *v16; // x22
  DLWServer *v17; // x20
  DLWMuxSessionDelegate *v18; // x20
  DLWMuxSessionDelegate *v19; // x21
  id v20; // x21
  unsigned int v21; // w22
  DLWLogger *v22; // x21
  NSString *v23; // x22
  __int128 v24; // [xsp+10h] [xbp-50h] BYREF
  __int128 v25; // [xsp+20h] [xbp-40h]
  __int64 v26; // [xsp+30h] [xbp-30h]

  v6 = objc_retain(a4);
  -[DLWV2raySession setReading:](self, "setReading:", 0);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyInBytes:](v7, "proxyInBytes:", objc_msgSend(v6, "length"));
  objc_release(v7);
  if ( -[DLWV2raySession websocket](self, "websocket") )
  {
    v26 = 0;
    v24 = 0u;
    v25 = 0u;
    sub_1000C1680(&v24, objc_msgSend(objc_retainAutorelease(v6), "bytes"), objc_msgSend(v6, "length"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
    v9 = (unsigned __int8)objc_msgSend(v8, "websocketParse:", &v24);
    objc_release(v8);
    if ( (v9 & 1) != 0 )
    {
      if ( (_QWORD)v25 )
      {
        -[DLWV2raySession parseMuxBuffer:length:](self, "parseMuxBuffer:length:", v26);
        sub_1000C153C(&v24);
        v10 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
        v11 = (unsigned int)objc_msgSend(v10, "closed");
        objc_release(v10);
        if ( !v11 )
          goto LABEL_14;
      }
      else
      {
        sub_1000C153C(&v24);
        v20 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
        v21 = (unsigned int)objc_msgSend(v20, "closed");
        objc_release(v20);
        if ( !v21 )
        {
          if ( -[DLWMuxSession handshaked](self, "handshaked") )
            goto LABEL_14;
          if ( byte_100804E10 == 1 )
          {
            v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v23 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
            -[DLWLogger log:format:](v22, "log:format:", 3, CFSTR("v2ray session <%@> plugin handshaked"), v23);
            objc_release(v23);
            objc_release(v22);
          }
          -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
          v19 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
          -[DLWMuxSessionDelegate muxSessionDidHandshake:](v19, "muxSessionDidHandshake:", self);
LABEL_13:
          objc_release(v19);
LABEL_14:
          v13 = v6;
          goto LABEL_20;
        }
      }
    }
    else
    {
      sub_1000C153C(&v24);
    }
    -[DLWMuxSession setCloseWait:](self, "setCloseWait:", 0);
    v19 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession socket](self, "socket"));
    -[DLWMuxSessionDelegate disconnect](v19, "disconnect");
    goto LABEL_13;
  }
  *(_QWORD *)&v24 = 0;
  v12 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "backendReadData:state:", v6, &v24));
  objc_release(v6);
  objc_release(v12);
  if ( (_QWORD)v24 == 4 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
    objc_msgSend(v14, "backendHandshake");
    objc_release(v14);
    if ( !-[DLWMuxSession handshaked](self, "handshaked") )
    {
      if ( byte_100804E10 == 1 )
      {
        v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v15, "log:format:", 3, CFSTR("v2ray session <%@> handshaked"), v16);
        objc_release(v16);
        objc_release(v15);
      }
      -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
      v17 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      -[DLWServer setFails:](v17, "setFails:", 0);
      objc_release(v17);
      v18 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSessionDidHandshake:](v18, "muxSessionDidHandshake:", self);
      goto LABEL_19;
    }
  }
  else
  {
    if ( (v24 & 2) != 0 )
    {
      v18 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession socket](self, "socket"));
      -[DLWMuxSessionDelegate disconnect](v18, "disconnect");
LABEL_19:
      objc_release(v18);
      goto LABEL_20;
    }
    if ( objc_msgSend(v13, "length") )
      -[DLWV2raySession parseMuxBuffer:length:](
        self,
        "parseMuxBuffer:length:",
        objc_msgSend(objc_retainAutorelease(v13), "bytes"),
        objc_msgSend(v13, "length"));
  }
LABEL_20:
  -[DLWV2raySession continueRead](self, "continueRead");
  objc_release(v13);
}