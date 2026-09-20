// -[DLWChainTransport initWithAddress:server:forward:chainSocket:] @ 0x10002b464 size=0x36c
DLWChainTransport *__cdecl -[DLWChainTransport initWithAddress:server:forward:chainSocket:](
        DLWChainTransport *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v10; // x19
  id v11; // x20
  id v12; // x21
  id v13; // x22
  DLWChainTransport *v14; // x23
  void *v15; // x24
  id v16; // x25
  id v17; // x25
  id v18; // x25
  char v19; // w26
  id v20; // x25
  id v21; // x26
  void *v22; // x27
  DLWBackend *v23; // x25
  void *v24; // x25
  DLWBackend *v25; // x26
  DLWBackend *v26; // x25
  DLWLogger *v27; // x25
  id v28; // x26
  id v29; // x22
  id v30; // x21
  id v31; // x20
  __int64 v32; // x19
  DLWServer *v33; // x27
  id v34; // x28
  __int64 v36; // [xsp+10h] [xbp-90h]
  id v37; // [xsp+28h] [xbp-78h]
  id v38; // [xsp+30h] [xbp-70h] BYREF
  unsigned __int16 v39; // [xsp+3Eh] [xbp-62h] BYREF
  objc_super v40; // [xsp+40h] [xbp-60h] BYREF

  v10 = objc_retain(a3);
  v11 = objc_retain(a4);
  v12 = objc_retain(a5);
  v13 = objc_retain(a6);
  v40.receiver = self;
  v40.super_class = (Class)&OBJC_CLASS___DLWChainTransport;
  v14 = -[DLWChainTransport init](&v40, "init");
  if ( v14 )
  {
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "finalHost"));
    v39 = (unsigned __int16)objc_msgSend(v11, "finalPort");
    if ( !objc_msgSend(v15, "length") )
    {
      v38 = v15;
      +[GCDAsyncSocket getHost:port:fromAddress:](
        &OBJC_CLASS___GCDAsyncSocket,
        "getHost:port:fromAddress:",
        &v38,
        &v39,
        v10);
      v16 = objc_retain(v38);
      objc_release(v15);
      v15 = v16;
    }
    -[DLWChainTransport resetStateWithChainSocket:](v14, "resetStateWithChainSocket:", v13);
    -[DLWChainTransport setRemoteHost:](v14, "setRemoteHost:", v15);
    -[DLWChainTransport setRemotePort:](v14, "setRemotePort:", v39);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport muxLastForwardServer:](v14, "muxLastForwardServer:", v12));
    -[DLWChainTransport setServer:](v14, "setServer:", v17);
    objc_release(v17);
    v18 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socketDelegate](v14, "socketDelegate"));
    v19 = objc_opt_respondsToSelector(v18, "tlsSettingsForTcpSocket:");
    objc_release(v18);
    if ( (v19 & 1) != 0 )
    {
      v20 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socketDelegate](v14, "socketDelegate"));
      v21 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport callbackTcpSocket](v14, "callbackTcpSocket"));
      v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "tlsSettingsForTcpSocket:", v21));
      -[DLWChainTransport setTargetTLSSettings:](v14, "setTargetTLSSettings:", v22);
      objc_release(v22);
      objc_release(v21);
      objc_release(v20);
    }
    v23 = objc_retainAutoreleasedReturnValue(
            +[DLWBackend backendWithServer:group:delegate:](
              &OBJC_CLASS___DLWBackend,
              "backendWithServer:group:delegate:",
              v12,
              0,
              v14));
    -[DLWChainTransport setBackend:](v14, "setBackend:", v23);
    objc_release(v23);
    v24 = objc_msgSend(v13, "isDatagram");
    v25 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](v14, "backend"));
    -[DLWBackend setIsDatagram:](v25, "setIsDatagram:", v24);
    objc_release(v25);
    v26 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](v14, "backend"));
    -[DLWBackend backendConnectWithHost:onPort:isConnect:](v26, "backendConnectWithHost:onPort:isConnect:", v15, v39, 1);
    objc_release(v26);
    if ( byte_100804E10 == 1 )
    {
      v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v28 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport uuid](v14, "uuid"));
      v37 = v13;
      v29 = v12;
      v30 = v11;
      v31 = v10;
      v32 = v39;
      v33 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport server](v14, "server"));
      v34 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v33, "localizedDescription"));
      v36 = v32;
      v10 = v31;
      v11 = v30;
      v12 = v29;
      v13 = v37;
      -[DLWLogger log:format:](
        v27,
        "log:format:",
        3,
        CFSTR("chain socket <%@> proxy pass %@:%hu via %@"),
        v28,
        v15,
        v36,
        v34);
      objc_release(v34);
      objc_release(v33);
      objc_release(v28);
      objc_release(v27);
    }
    objc_release(v15);
  }
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  return v14;
}