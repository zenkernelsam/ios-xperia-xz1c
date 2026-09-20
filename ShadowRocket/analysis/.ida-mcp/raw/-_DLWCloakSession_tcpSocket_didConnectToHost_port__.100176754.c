// -[DLWCloakSession tcpSocket:didConnectToHost:port:] @ 0x100176754 size=0x454
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWCloakSession tcpSocket:didConnectToHost:port:](
        DLWCloakSession *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x22
  id v8; // x19
  id v9; // x20
  DLWLogger *v10; // x23
  NSString *v11; // x24
  DLWCloakObfs *v12; // x23
  unsigned int v13; // w24
  DLWCloakTLS *v14; // x22
  DLWCloakObfs *v15; // x23
  DLWCloakTLS *v16; // x22
  id v17; // x23
  DLWChainSocket *v18; // x21
  NSData *v19; // x0
  NSData *v20; // x23
  NSString *v21; // x24
  DLWCloakObfs *v22; // x25
  unsigned int v23; // w26
  DLWCloakObfs *v24; // x25
  unsigned int v25; // w27
  DLWServer *v26; // x27
  NSDictionary *v27; // x28
  NSString *v28; // x25
  DLWServer *v29; // x27
  NSString *v30; // x28
  int v31; // w8
  NSString *v32; // x22
  DLWCloakObfs *v33; // x26
  NSString *v34; // x27
  NSString *v35; // x22
  NSData *v36; // x26
  DLWChainSocket *v37; // x21
  _BYTE __buf[16]; // [xsp+18h] [xbp-68h] BYREF

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("cloak session <%@> connect to host => %@:%hu"), v11, v9, v5);
    objc_release(v11);
    objc_release(v10);
  }
  -[DLWMuxSession setConnected:](self, "setConnected:", 1);
  -[DLWCloakSession setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  -[DLWMuxSession setCloseWait:](self, "setCloseWait:", 1);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
  v13 = -[DLWCloakObfs hasRecordLayer](v12, "hasRecordLayer");
  objc_release(v12);
  if ( v13 )
  {
    v14 = objc_alloc(&OBJC_CLASS___DLWCloakTLS);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
    v16 = -[DLWCloakTLS initWithObfs:](v14, "initWithObfs:", v15);
    objc_release(v15);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWCloakTLS composeClientHello](v16, "composeClientHello"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession socket](self, "socket"));
    -[DLWChainSocket writeData:withTimeout:tag:](v18, "writeData:withTimeout:tag:", v17, -1, -1.0);
    objc_release(v18);
    objc_msgSend(v8, "readDataWithTimeout:tag:", 1, -1.0);
    objc_release(v17);
    v19 = (NSData *)v16;
  }
  else
  {
    arc4random_buf(__buf, 0x10u);
    v20 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", __buf, 16));
    v21 = objc_retainAutoreleasedReturnValue(-[NSData base64EncodedStringWithOptions:](v20, "base64EncodedStringWithOptions:", 0));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
    v23 = -[DLWCloakObfs hasTLSLayer](v22, "hasTLSLayer");
    objc_release(v22);
    v24 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
    v25 = -[DLWCloakObfs hasTLSLayer](v24, "hasTLSLayer");
    objc_release(v24);
    if ( v25 )
    {
      v26 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v27 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](v26, "pluginParam"));
      v28 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v27, "objectForKeyedSubscript:", CFSTR("address")));
      objc_release(v27);
    }
    else
    {
      v26 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
      v28 = objc_retainAutoreleasedReturnValue(-[DLWServer serverName](v26, "serverName"));
    }
    objc_release(v26);
    if ( !-[NSString length](v28, "length") )
    {
      v29 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v30 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v29, "host"));
      objc_release(v28);
      objc_release(v29);
      v28 = v30;
    }
    if ( v23 )
      v31 = 443;
    else
      v31 = 80;
    if ( v31 != (_DWORD)v5 )
    {
      v32 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%hu"), v28, v5));
      objc_release(v28);
      v28 = v32;
    }
    v33 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
    v34 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs fullRaw](v33, "fullRaw"));
    v35 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("GET / HTTP/1.1\r\nHost: %@\r\nUser-Agent: Mozilla/5.0\r\nSec-WebSocket-Key: %@\r\nSec-WebSocket-Version: 13\r\nConnection: Upgrade\r\nHidden: %@\r\nUpgrade: websocket\r\n\r\n"),
              v28,
              v21,
              v34));
    objc_release(v34);
    objc_release(v33);
    v36 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v35, "dataUsingEncoding:", 4));
    v37 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession socket](self, "socket"));
    -[DLWChainSocket writeData:withTimeout:tag:](v37, "writeData:withTimeout:tag:", v36, -1, -1.0);
    objc_release(v37);
    objc_msgSend(v8, "readDataWithTimeout:tag:", 5, -1.0);
    objc_release(v36);
    objc_release(v35);
    objc_release(v28);
    objc_release(v21);
    v19 = v20;
  }
  objc_release(v19);
  objc_release(v9);
  objc_release(v8);
}