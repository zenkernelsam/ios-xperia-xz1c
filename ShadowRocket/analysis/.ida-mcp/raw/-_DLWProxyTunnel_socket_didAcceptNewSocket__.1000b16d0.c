// -[DLWProxyTunnel socket:didAcceptNewSocket:] @ 0x1000b16d0 size=0x550
void __cdecl -[DLWProxyTunnel socket:didAcceptNewSocket:](DLWProxyTunnel *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  void *v7; // x22
  unsigned int v8; // w21
  DLWInterfaceManager *v9; // x22
  unsigned __int8 v10; // w23
  NSMutableDictionary *v11; // x22
  void *v12; // x23
  __int64 config; // x21
  __int64 v14; // x24
  DLWProxyStream *v15; // x22
  OS_dispatch_queue *v16; // x23
  DLWProxyStream *v17; // x21
  NSMutableDictionary *v18; // x22
  NSNumber *v19; // x23
  DLWLogger *v20; // x22
  NSNumber *v21; // x23
  NSMutableDictionary *v22; // x20
  DLWLogger *v23; // x20
  unsigned int v24; // w23
  DLWLogger *v25; // x0
  _DWORD *v26; // x0
  bool v27; // zf
  int v28; // w27
  DLWLogger *v29; // x20
  NSMutableSet *v30; // x23
  unsigned __int8 v31; // w24
  NSMutableSet *v32; // x23
  NSBundle *v33; // x24
  NSString *v34; // x23
  NSBundle *v35; // x26
  NSString *v36; // x25
  NSString *v37; // x24
  DLWPacketTunnelProvider *v38; // x25
  __int64 v39; // [xsp+0h] [xbp-80h]
  __int64 v40; // [xsp+8h] [xbp-78h]
  id v41; // [xsp+20h] [xbp-60h] BYREF
  char v42; // [xsp+2Dh] [xbp-53h] BYREF
  unsigned __int16 v43; // [xsp+2Eh] [xbp-52h] BYREF

  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "userData"));
  v8 = (unsigned int)objc_msgSend(v7, "boolValue");
  objc_release(v7);
  if ( !v8
    || (v9 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance")),
        v10 = -[DLWInterfaceManager isAvailable](v9, "isAvailable"),
        objc_release(v9),
        (v10 & 1) != 0) )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel streams](self, "streams"));
    v12 = -[NSMutableDictionary count](v11, "count");
    objc_release(v11);
    if ( (unsigned __int64)v12 >= 0x200 )
    {
      objc_msgSend(v6, "disconnect");
      if ( v8 )
        -[DLWProxyTunnel scheduleStreamEviction](self, "scheduleStreamEviction");
      goto LABEL_28;
    }
    if ( v8 )
    {
      LODWORD(config) = self->config;
      goto LABEL_8;
    }
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "connectedAddress"));
    v43 = 0;
    v42 = 0;
    v41 = 0;
    v24 = +[GCDAsyncSocket getHost:port:family:fromAddress:](
            &OBJC_CLASS___GCDAsyncSocket,
            "getHost:port:family:fromAddress:",
            &v41,
            &v43,
            &v42,
            v17);
    v25 = (DLWLogger *)objc_retain(v41);
    v20 = v25;
    if ( !v24 || !-[DLWLogger length](v25, "length") )
    {
      if ( byte_100804E10 == 1 )
      {
        v29 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v29,
          "log:format:",
          3,
          CFSTR("proxy tunnel disconnect stream without valid remote address"),
          v39,
          v40);
LABEL_24:
        objc_release(v29);
      }
LABEL_25:
      objc_msgSend(v6, "disconnect");
      goto LABEL_26;
    }
    v26 = -[DLWProxyStream bytes](objc_retainAutorelease(v17), "bytes");
    if ( v42 == 30 )
    {
      if ( !v26[2] && !v26[3] && !v26[4] )
      {
        v27 = v26[5] == 0x1000000;
LABEL_19:
        v28 = v27;
LABEL_33:
        if ( (self->config & 0x18) != 0 )
        {
          v30 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel clients](self, "clients"));
          v31 = (unsigned __int8)-[NSMutableSet containsObject:](v30, "containsObject:", v20);
          objc_release(v30);
          if ( (v31 & 1) == 0 )
          {
            v32 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel clients](self, "clients"));
            -[NSMutableSet addObject:](v32, "addObject:", v20);
            objc_release(v32);
            v33 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
            v34 = objc_retainAutoreleasedReturnValue(
                    -[NSBundle localizedStringForKey:value:table:](
                      v33,
                      "localizedStringForKey:value:table:",
                      CFSTR("New LAN Proxy Client"),
                      &stru_100735290,
                      0));
            objc_release(v33);
            v35 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
            v36 = objc_retainAutoreleasedReturnValue(
                    -[NSBundle localizedStringForKey:value:table:](
                      v35,
                      "localizedStringForKey:value:table:",
                      CFSTR("Client IP address: %@"),
                      &stru_100735290,
                      0));
            v37 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", v36, v20));
            objc_release(v36);
            objc_release(v35);
            v38 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
            -[DLWPacketTunnelProvider showTitle:message:completionHandler:](
              v38,
              "showTitle:message:completionHandler:",
              v34,
              v37,
              0);
            objc_release(v38);
            objc_release(v37);
            objc_release(v34);
          }
          objc_release(v20);
          objc_release(v17);
          config = self->config;
          if ( !v28 )
          {
            if ( (config & 0x18) != 0 )
            {
              v14 = 0;
              if ( -[DLWProxyTunnel proxyShareAuthentication](self, "proxyShareAuthentication") )
                config = (unsigned int)config | 0x100;
              else
                config = (unsigned int)config;
            }
            else
            {
              v14 = 0;
            }
            goto LABEL_9;
          }
LABEL_8:
          config = (unsigned int)config | 6;
          v14 = 1;
LABEL_9:
          v15 = objc_alloc(&OBJC_CLASS___DLWProxyStream);
          v16 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel queue](self, "queue"));
          v17 = -[DLWProxyStream initWithDelegate:queue:local:features:](
                  v15,
                  "initWithDelegate:queue:local:features:",
                  self,
                  v16,
                  v6,
                  config);
          objc_release(v16);
          v18 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel streams](self, "streams"));
          v19 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](v17, "uuid"));
          -[NSMutableDictionary setObject:forKeyedSubscript:](v18, "setObject:forKeyedSubscript:", v17, v19);
          objc_release(v19);
          objc_release(v18);
          if ( byte_100804E10 != 1 )
          {
LABEL_27:
            objc_release(v17);
            goto LABEL_28;
          }
          v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v21 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](v17, "uuid"));
          v22 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel streams](self, "streams"));
          -[DLWLogger log:format:](
            v20,
            "log:format:",
            3,
            CFSTR("proxy stream <%@> loopback => %d total => %ld"),
            v21,
            v14,
            -[NSMutableDictionary count](v22, "count"));
          objc_release(v22);
          objc_release(v21);
LABEL_26:
          objc_release(v20);
          goto LABEL_27;
        }
        if ( byte_100804E10 == 1 )
        {
          v29 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v29, "log:format:", 3, CFSTR("proxy tunnel disconnect stream => %@:%hu"), v20, v43);
          goto LABEL_24;
        }
        goto LABEL_25;
      }
    }
    else if ( v42 == 2 )
    {
      v27 = *((_BYTE *)v26 + 4) == 127;
      goto LABEL_19;
    }
    v28 = 0;
    goto LABEL_33;
  }
  if ( byte_100804E10 == 1 )
  {
    v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v23,
      "log:format:",
      3,
      CFSTR("proxy tunnel reject loopback connection: network unavailable"));
    objc_release(v23);
  }
  objc_msgSend(v6, "disconnect");
LABEL_28:
  objc_release(v6);
}