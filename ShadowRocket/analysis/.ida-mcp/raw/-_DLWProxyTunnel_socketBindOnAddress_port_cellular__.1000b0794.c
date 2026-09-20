// -[DLWProxyTunnel socketBindOnAddress:port:cellular:] @ 0x1000b0794 size=0x3f0
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWProxyTunnel socketBindOnAddress:port:cellular:](
        DLWProxyTunnel *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x22
  __int64 v6; // x25
  id v8; // x19
  NSString *v9; // x20
  NSMutableDictionary *v10; // x23
  GCDAsyncSocket *v11; // x21
  GCDAsyncSocket *v12; // x21
  OS_dispatch_queue *v13; // x23
  OS_dispatch_queue *v14; // x26
  NSMutableDictionary *v15; // x23
  void *v16; // x26
  unsigned int v17; // w22
  id v18; // x23
  NSNumber *v19; // x24
  DLWLogger *v20; // x24
  NSMutableDictionary *v21; // x26
  DLWLogger *v22; // x26
  void *v23; // x27
  DLWLogger *v24; // x25
  NSBundle *v25; // x25
  NSBundle *v26; // x25
  NSString *v27; // x26
  DLWPacketTunnelProvider *v28; // x25
  id v30; // [xsp+18h] [xbp-58h] BYREF

  v5 = a5;
  v6 = a4;
  v8 = objc_retain(a3);
  v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%hu"), v8, v6));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel sockets](self, "sockets"));
  v11 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v10, "objectForKeyedSubscript:", v9));
  objc_release(v10);
  if ( !v11 )
  {
    v12 = objc_alloc(&OBJC_CLASS___GCDAsyncSocket);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel queue](self, "queue"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel queue](self, "queue"));
    v11 = -[GCDAsyncSocket initWithDelegate:delegateQueue:socketQueue:](
            v12,
            "initWithDelegate:delegateQueue:socketQueue:",
            self,
            v13,
            v14);
    objc_release(v14);
    objc_release(v13);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel sockets](self, "sockets"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v15, "setObject:forKeyedSubscript:", v11, v9);
    objc_release(v15);
  }
  if ( !-[GCDAsyncSocket isDisconnected](v11, "isDisconnected") )
  {
    v18 = 0;
LABEL_8:
    LOBYTE(v17) = 1;
    goto LABEL_18;
  }
  v16 = objc_msgSend(v8, "isEqualToString:", CFSTR("localhost"));
  v30 = 0;
  v17 = -[GCDAsyncSocket acceptOnInterface:port:backlog:cellular:error:](
          v11,
          "acceptOnInterface:port:backlog:cellular:error:",
          v8,
          v6,
          64,
          v5,
          &v30);
  v18 = objc_retain(v30);
  if ( v17 )
  {
    v19 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", v16));
    -[GCDAsyncSocket setUserData:](v11, "setUserData:", v19);
    objc_release(v19);
    if ( byte_100804E10 == 1 )
    {
      v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v20, "log:format:", 3, CFSTR("proxy tunnel start %@:%hu"), v8, v6);
LABEL_17:
      objc_release(v20);
      goto LABEL_18;
    }
    goto LABEL_8;
  }
  v21 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel sockets](self, "sockets"));
  -[NSMutableDictionary removeObjectForKey:](v21, "removeObjectForKey:", v9);
  objc_release(v21);
  if ( byte_100804E10 == 1 )
  {
    v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "localizedDescription"));
    -[DLWLogger log:format:](v22, "log:format:", 3, CFSTR("proxy tunnel %@:%hu error => %@"), v8, v6, v23);
    objc_release(v23);
    objc_release(v22);
  }
  if ( objc_msgSend(v18, "code") == (void *)48 )
  {
    if ( byte_100804E10 == 1 )
    {
      v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v24,
        "log:format:",
        3,
        CFSTR("Please goto [Settings] - [Proxy] - [Proxy Port] - change it in 1-65535 range or go to [Settings] - [Reset] - [Reset User Setttings]"));
      objc_release(v24);
    }
    if ( !-[DLWProxyTunnel invalidProxyPort](self, "invalidProxyPort") )
    {
      -[DLWProxyTunnel setInvalidProxyPort:](self, "setInvalidProxyPort:", 1);
      v25 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
      v20 = objc_retainAutoreleasedReturnValue(
              -[NSBundle localizedStringForKey:value:table:](
                v25,
                "localizedStringForKey:value:table:",
                CFSTR("Invalid Proxy Port"),
                &stru_100735290,
                0));
      objc_release(v25);
      v26 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
      v27 = objc_retainAutoreleasedReturnValue(
              -[NSBundle localizedStringForKey:value:table:](
                v26,
                "localizedStringForKey:value:table:",
                CFSTR("Please go to Shadowrocket > Settings > Proxy and set it between 1 and 65535"),
                &stru_100735290,
                0));
      objc_release(v26);
      v28 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
      -[DLWPacketTunnelProvider showTitle:message:completionHandler:](
        v28,
        "showTitle:message:completionHandler:",
        v20,
        v27,
        0);
      objc_release(v28);
      objc_release(v27);
      goto LABEL_17;
    }
  }
  LOBYTE(v17) = 0;
LABEL_18:
  objc_release(v11);
  objc_release(v9);
  objc_release(v18);
  objc_release(v8);
  return v17;
}