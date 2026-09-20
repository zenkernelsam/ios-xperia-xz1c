// -[DLWV2raySession initWithDelegate:address:server:queue:sessionId:] @ 0x10014064c size=0x794
DLWV2raySession *__cdecl -[DLWV2raySession initWithDelegate:address:server:queue:sessionId:](
        DLWV2raySession *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  id v12; // x19
  id v13; // x20
  id v14; // x21
  DLWV2raySession *v15; // x22
  void *v16; // x23
  void *v17; // x24
  unsigned int v18; // w25
  id v19; // x24
  void *v20; // x23
  void *v21; // x23
  unsigned int v22; // w25
  void *v23; // x25
  DLWLogger *v24; // x23
  void *v25; // x25
  __int64 v26; // x1
  void *v27; // x25
  void *v28; // x23
  unsigned int v29; // w25
  DLWQuicSocket *v30; // x23
  OS_dispatch_queue *v31; // x24
  OS_dispatch_queue *v32; // x25
  DLWQuicSocket *v33; // x23
  DLWQuicSocket *v34; // x23
  DLWMkcpConfig *v35; // x24
  DLWLogger *v36; // x25
  void *v37; // x23
  void *v38; // x0
  DLWMkcpConnection *v39; // x25
  OS_dispatch_queue *v40; // x26
  DLWMkcpConnection *v41; // x25
  DLWMkcpConnection *v42; // x25
  NSString *v43; // x26
  void *v44; // x23
  void *v45; // x26
  DLWWSBackend *v46; // x23
  DLWServer *v47; // x23
  DLWChainSocket *v48; // x23
  void *v49; // x23
  void *v50; // x24
  void *v51; // x25
  DLWChainSocket *v52; // x26
  DLWChainSocket *v53; // x23
  DLWServer *v54; // x24
  objc_super v56; // [xsp+40h] [xbp-60h] BYREF

  v12 = objc_retain(a4);
  v13 = objc_retain(a5);
  v14 = objc_retain(a6);
  v56.receiver = self;
  v56.super_class = (Class)&OBJC_CLASS___DLWV2raySession;
  v15 = -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:](
          &v56,
          "initWithDelegate:address:server:queue:sessionId:",
          a3,
          v12,
          v13,
          v14,
          a7);
  if ( !v15 )
    goto LABEL_24;
  v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "type"));
  if ( (unsigned int)objc_msgSend(v16, "isEqualToString:", CFSTR("Vmess")) )
  {
    objc_release(v16);
  }
  else
  {
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "type"));
    v18 = (unsigned int)objc_msgSend(v17, "isEqualToString:", CFSTR("VLESS"));
    objc_release(v17);
    objc_release(v16);
    if ( !v18 )
    {
      v37 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "pluginParam"));
      v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v37, "objectForKeyedSubscript:", CFSTR("mode")));
      objc_release(v37);
      LOBYTE(v37) = (unsigned __int8)objc_msgSend(v19, "isEqualToString:", CFSTR("mkcp"));
      v38 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "pluginParam"));
      v27 = v38;
      if ( ((unsigned __int8)v37 & 1) != 0 )
      {
        if ( !v38 )
          v38 = (void *)__NSDictionary0__;
        v24 = objc_retain(v38);
        goto LABEL_15;
      }
      v44 = objc_retainAutoreleasedReturnValue(objc_msgSend(v38, "objectForKeyedSubscript:", CFSTR("tls")));
      v45 = objc_msgSend(v44, "boolValue");
      objc_release(v44);
      objc_release(v27);
      v46 = -[DLWWSBackend initWithServer:delegate:usingTLS:](
              objc_alloc(&OBJC_CLASS___DLWWSBackend),
              "initWithServer:delegate:usingTLS:",
              v13,
              v15,
              v45);
      -[DLWV2raySession setBackend:](v15, "setBackend:", v46);
      objc_release(v46);
      -[DLWV2raySession setWebsocket:](v15, "setWebsocket:", 1);
      objc_release(v19);
LABEL_20:
      v47 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](v15, "server"));
      -[DLWV2raySession setXudp:](v15, "setXudp:", -[DLWServer supportsXudp](v47, "supportsXudp"));
      objc_release(v47);
      v48 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
              objc_alloc(&OBJC_CLASS___DLWChainSocket),
              "initWithDelegate:delegateQueue:socketQueue:",
              v15,
              v14,
              v14);
      -[DLWV2raySession setSocket:](v15, "setSocket:", v48);
      objc_release(v48);
      v49 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "pluginParam"));
      v50 = objc_retainAutoreleasedReturnValue(objc_msgSend(v49, "objectForKeyedSubscript:", CFSTR("tfo")));
      v51 = objc_msgSend(v50, "boolValue");
      v52 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession socket](v15, "socket"));
      -[DLWChainSocket setFastOpenEnabled:](v52, "setFastOpenEnabled:", v51);
      objc_release(v52);
      objc_release(v50);
      objc_release(v49);
      v53 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession socket](v15, "socket"));
      v54 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](v15, "server"));
      -[DLWChainSocket connectToAddress:server:withTimeout:error:](
        v53,
        "connectToAddress:server:withTimeout:error:",
        v12,
        v54,
        0,
        5.0);
      objc_release(v54);
      objc_release(v53);
      if ( byte_100804E10 == 1 )
      {
        v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v35 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](v15, "sessionId"));
        v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "localizedDescription"));
        -[DLWLogger log:format:](v24, "log:format:", 3, CFSTR("v2ray session <%@> init => %@"), v35, v36);
        goto LABEL_22;
      }
      goto LABEL_24;
    }
  }
  v19 = objc_retainAutoreleasedReturnValue(
          +[DLWVmessBackend sessionWithServer:delegate:](
            &OBJC_CLASS___DLWVmessBackend,
            "sessionWithServer:delegate:",
            v13,
            v15));
  v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "host"));
  objc_msgSend(v19, "backendConnectWithHost:onPort:isConnect:", v20, objc_msgSend(v13, "finalPort"), 1);
  objc_release(v20);
  -[DLWV2raySession setBackend:](v15, "setBackend:", v19);
  v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "obfs"));
  v22 = (unsigned int)objc_msgSend(v21, "isEqualToString:", CFSTR("mkcp"));
  objc_release(v21);
  if ( v22 )
  {
    v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "obfsParams"));
    v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v23, "options"));
    objc_release(v23);
    if ( !(unsigned int)objc_msgSend(v13, "tls") )
      goto LABEL_16;
    -[DLWV2raySession setTls:](v15, "setTls:", objc_msgSend(v13, "tls"));
    v25 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    -[DLWV2raySession setKcpSSLData:](v15, "setKcpSSLData:", v25);
    objc_release(v25);
    v27 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v26);
    -[DLWV2raySession setPendingIds:](v15, "setPendingIds:", v27);
LABEL_15:
    objc_release(v27);
LABEL_16:
    objc_release(v19);
    if ( v24 )
    {
      -[DLWV2raySession setReading:](v15, "setReading:", 1);
      v35 = -[DLWMkcpConfig initWithJSON:](objc_alloc(&OBJC_CLASS___DLWMkcpConfig), "initWithJSON:", v24);
      v39 = objc_alloc(&OBJC_CLASS___DLWMkcpConnection);
      v40 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](v15, "queue"));
      v41 = -[DLWMkcpConnection initWithConfig:delegate:queue:](v39, "initWithConfig:delegate:queue:", v35, v15, v40);
      -[DLWV2raySession setKcp:](v15, "setKcp:", v41);
      objc_release(v41);
      objc_release(v40);
      v42 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcp](v15, "kcp"));
      -[DLWMkcpConnection connectWithAddress:withTimeout:](v42, "connectWithAddress:withTimeout:", v12, 3.0);
      objc_release(v42);
      if ( byte_100804E10 != 1 )
      {
LABEL_23:
        objc_release(v35);
        objc_release(v24);
        goto LABEL_24;
      }
      v36 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v43 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](v15, "sessionId"));
      -[DLWLogger log:format:](
        v36,
        "log:format:",
        3,
        CFSTR("v2ray session <%@> mkcp config => m:%d/c:%d/u:%d/d:%d/c:%d"),
        v43,
        -[DLWMkcpConfig mtu](v35, "mtu"),
        -[DLWMkcpConfig tti](v35, "tti"),
        -[DLWMkcpConfig uplinkCapacity](v35, "uplinkCapacity"),
        -[DLWMkcpConfig downlinkCapacity](v35, "downlinkCapacity"),
        -[DLWMkcpConfig congestion](v35, "congestion"));
      objc_release(v43);
LABEL_22:
      objc_release(v36);
      goto LABEL_23;
    }
    goto LABEL_20;
  }
  v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "obfs"));
  v29 = (unsigned int)objc_msgSend(v28, "isEqualToString:", CFSTR("quic"));
  objc_release(v28);
  objc_release(v19);
  if ( !v29 )
    goto LABEL_20;
  v30 = objc_alloc(&OBJC_CLASS___DLWQuicSocket);
  v31 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](v15, "queue"));
  v32 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](v15, "queue"));
  v33 = -[DLWQuicSocket initWithDelegate:delegateQueue:socketQueue:](
          v30,
          "initWithDelegate:delegateQueue:socketQueue:",
          v15,
          v31,
          v32);
  -[DLWV2raySession setQuic:](v15, "setQuic:", v33);
  objc_release(v33);
  objc_release(v32);
  objc_release(v31);
  v34 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession quic](v15, "quic"));
  -[DLWQuicSocket connectToAddress:withTimeout:error:](v34, "connectToAddress:withTimeout:error:", v12, 0, 3.0);
  objc_release(v34);
  if ( byte_100804E10 == 1 )
  {
    v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v35 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](v15, "sessionId"));
    v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "localizedDescription"));
    -[DLWLogger log:format:](v24, "log:format:", 3, CFSTR("v2ray session <%@> quic init => %@"), v35, v36);
    goto LABEL_22;
  }
LABEL_24:
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  return v15;
}