// -[DLWStreamRelaySocket tcpSocketDidDisconnect:withError:] @ 0x1000fb5f4
void __cdecl -[DLWStreamRelaySocket tcpSocketDidDisconnect:withError:](
        DLWStreamRelaySocket *self,
        SEL a2,
        id a3,
        id a4)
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
  DLWBackend *v16; // x22
  unsigned __int8 v17; // w23
  DLWChainSocket *v18; // x22
  DLWChainSocket *v19; // x22
  DLWChainSocket *v20; // x22
  DLWBackend *v21; // x22
  DLWBackend *v22; // x22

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
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        0,
        CFSTR("stream relay socket <%@> disconnect reason => %@"),
        v10,
        v11);
      objc_release(v11);
    }
    else
    {
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        0,
        CFSTR("stream relay socket <%@> disconnect reason => %@"),
        v9,
        CFSTR("none"));
    }
    objc_release(v10);
    objc_release(v8);
  }
  -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose");
  if ( v7 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
    objc_release(v12);
    if ( v12 )
    {
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "domain"));
      v14 = (unsigned __int8)objc_msgSend(v13, "isEqualToString:", CFSTR("GCDAsyncSocketErrorDomain"));
      objc_release(v13);
      if ( (v14 & 1) == 0 )
        goto LABEL_14;
      if ( objc_msgSend(v7, "code") == (void *)7 )
      {
        v15 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
        if ( -[DLWChainSocket supportsMux](v15, "supportsMux") )
        {
          objc_release(v15);
        }
        else
        {
          v17 = -[DLWStreamRelaySocket handshaked](self, "handshaked");
          objc_release(v15);
          if ( (v17 & 1) == 0 )
            goto LABEL_18;
        }
        v16 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
        -[DLWBackend success](v16, "success");
        goto LABEL_17;
      }
      if ( objc_msgSend(v7, "code") == (void *)3 || (unsigned int)objc_msgSend(v6, "isDisconnected") )
      {
LABEL_14:
        v16 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
        -[DLWBackend fallback](v16, "fallback");
LABEL_17:
        objc_release(v16);
      }
    }
  }
LABEL_18:
  v18 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
  objc_release(v18);
  if ( v18 )
  {
    v19 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
    -[DLWChainSocket setDelegate:](v19, "setDelegate:", 0);
    objc_release(v19);
    v20 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
    -[DLWChainSocket removeSocket:](v20, "removeSocket:", v6);
    objc_release(v20);
    -[DLWStreamRelaySocket setSocket:](self, "setSocket:", 0);
  }
  v21 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
  objc_release(v21);
  if ( v21 )
  {
    v22 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
    -[DLWBackend setDelegate:](v22, "setDelegate:", 0);
    objc_release(v22);
    -[DLWStreamRelaySocket setBackend:](self, "setBackend:", 0);
  }
  objc_release(v7);
  objc_release(v6);
}
