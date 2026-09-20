// -[DLWChainSocket tcpSocket:didConnectToHost:port:] @ 0x100084a84 size=0x2e8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWChainSocket tcpSocket:didConnectToHost:port:](
        DLWChainSocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  DLWChainTransport *v6; // x20
  unsigned int v7; // w21
  DLWChainTransport *v8; // x19
  DLWChainServer *v9; // x20
  unsigned int v10; // w21
  DLWChainServer *v11; // x20
  const char *v12; // x2
  NSData *v13; // x21
  DLWTcpSocket *v14; // x19
  NSString *v15; // x20
  NSData *v16; // x21
  NSData *v17; // x22
  NSString *v18; // x21
  NSString *v19; // x21
  DLWChainServer *v20; // x21
  __int64 v21; // x24
  id v22; // x23
  NSString *v23; // x22
  DLWTcpSocket *v24; // x23
  NSData *v25; // x24
  id v26; // [xsp+30h] [xbp-40h] BYREF
  unsigned __int16 v27; // [xsp+3Eh] [xbp-32h] BYREF

  v6 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport", a3, a4, a5));
  v7 = -[DLWChainTransport isActive](v6, "isActive");
  objc_release(v6);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
    -[DLWChainTransport socketDidConnectOrSecure](v8, "socketDidConnectOrSecure");
    objc_release(v8);
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWChainServer sharedInstance](&OBJC_CLASS___DLWChainServer, "sharedInstance"));
    v10 = -[DLWChainServer isSocks5](v9, "isSocks5");
    objc_release(v9);
    if ( v10 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWChainServer sharedInstance](&OBJC_CLASS___DLWChainServer, "sharedInstance"));
      if ( -[DLWChainServer hasAuth](v11, "hasAuth") )
        v12 = "\x05\x01\x02";
      else
        v12 = (const char *)&unk_10055F11C;
      v13 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v12, 3));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      -[DLWTcpSocket writeData:withTimeout:tag:](v14, "writeData:withTimeout:tag:", v13, -2, -1.0);
      objc_release(v14);
      objc_release(v13);
      objc_release(v11);
    }
    else
    {
      v15 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastRemoteHost](self, "lastRemoteHost"));
      v27 = -[DLWChainSocket lastRemotePort](self, "lastRemotePort");
      v16 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastRemoteAddress](self, "lastRemoteAddress"));
      objc_release(v16);
      if ( v16 )
      {
        v26 = v15;
        v17 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastRemoteAddress](self, "lastRemoteAddress"));
        +[GCDAsyncSocket getHost:port:fromAddress:](
          &OBJC_CLASS___GCDAsyncSocket,
          "getHost:port:fromAddress:",
          &v26,
          &v27,
          v17);
        v18 = (NSString *)objc_retain(v26);
        objc_release(v15);
        objc_release(v17);
        v15 = v18;
      }
      if ( -[NSString containsString:](v15, "containsString:", CFSTR(":")) )
      {
        v19 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]"), v15));
        objc_release(v15);
        v15 = v19;
      }
      v20 = objc_retainAutoreleasedReturnValue(+[DLWChainServer sharedInstance](&OBJC_CLASS___DLWChainServer, "sharedInstance"));
      v21 = v27;
      v22 = objc_retainAutoreleasedReturnValue(-[DLWChainServer auth](v20, "auth"));
      v23 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("CONNECT %@:%hu HTTP/1.1\r\nHost: %@:%hu\r\nUser-Agent: curl/7.51.0\r\nProxy-Authorization: Basic %@\r\nProxy-Connection: Keep-Alive\r\n\r\n"),
                v15,
                v21,
                v15,
                v21,
                v22));
      objc_release(v22);
      v24 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v25 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v23, "dataUsingEncoding:", 4));
      -[DLWTcpSocket writeData:withTimeout:tag:](v24, "writeData:withTimeout:tag:", v25, -1, -1.0);
      objc_release(v25);
      objc_release(v24);
      -[DLWChainSocket setLastRemoteAddress:](self, "setLastRemoteAddress:", 0);
      objc_release(v23);
      objc_release(v20);
      objc_release(v15);
    }
  }
}