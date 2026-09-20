// -[DLWTcpRelaySocket tcpSocketDidDisconnect:withError:] @ 0x1000b7060
void __cdecl -[DLWTcpRelaySocket tcpSocketDidDisconnect:withError:](DLWTcpRelaySocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  DLWLogger *v8; // x22
  NSString *v9; // x0
  NSString *v10; // x23
  void *v11; // x24
  DLWBackend *v12; // x22
  void *v13; // x22
  unsigned __int8 v14; // w23
  DLWChainSocket *v15; // x22
  unsigned int v16; // w23
  DLWBackend *v17; // x0
  DLWBackend *v18; // x22
  unsigned int v19; // w23
  DLWChainSocket *v20; // x22
  DLWChainSocket *v21; // x22
  DLWChainSocket *v22; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
    v10 = v9;
    if ( v7 )
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedDescription"));
      -[DLWLogger log:format:](v8, "log:format:", 0, CFSTR("relay socket <%@> disconnect reason => %@"), v10, v11);
      objc_release(v11);
    }
    else
    {
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        0,
        CFSTR("relay socket <%@> disconnect reason => %@"),
        v9,
        CFSTR("none"));
    }
    objc_release(v10);
    objc_release(v8);
  }
  -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose");
  if ( v7 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
    objc_release(v12);
    if ( v12 )
    {
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "domain"));
      v14 = (unsigned __int8)objc_msgSend(v13, "isEqualToString:", CFSTR("GCDAsyncSocketErrorDomain"));
      objc_release(v13);
      if ( (v14 & 1) == 0 )
        goto LABEL_16;
      if ( objc_msgSend(v7, "code") == (void *)7 )
      {
        v15 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
        v16 = -[DLWChainSocket supportsMux](v15, "supportsMux");
        objc_release(v15);
        v17 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
        v18 = v17;
        if ( v16 )
        {
LABEL_11:
          -[DLWBackend success](v17, "success");
LABEL_17:
          objc_release(v18);
          goto LABEL_18;
        }
        v19 = -[DLWBackend backendHasFailed](v17, "backendHasFailed");
        objc_release(v18);
        if ( v19 )
        {
LABEL_16:
          v18 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
          -[DLWBackend fallback](v18, "fallback");
          goto LABEL_17;
        }
        if ( -[DLWTcpRelaySocket handshaked](self, "handshaked") )
        {
          v17 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
          v18 = v17;
          goto LABEL_11;
        }
      }
      else if ( objc_msgSend(v7, "code") == (void *)3 || (unsigned int)objc_msgSend(v6, "isDisconnected") )
      {
        goto LABEL_16;
      }
    }
  }
LABEL_18:
  v20 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
  objc_release(v20);
  if ( v20 )
  {
    v21 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
    -[DLWChainSocket setDelegate:](v21, "setDelegate:", 0);
    objc_release(v21);
    v22 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
    -[DLWChainSocket removeSocket:](v22, "removeSocket:", v6);
    objc_release(v22);
    -[DLWTcpRelaySocket setSocket:](self, "setSocket:", 0);
  }
  -[DLWTcpRelaySocket closeUdpSocket](self, "closeUdpSocket");
  -[DLWTcpRelaySocket closeUdpRelaySocket](self, "closeUdpRelaySocket");
  objc_release(v7);
  objc_release(v6);
}
