// -[DLWChainSocket connectToAddress:withTimeout:error:] @ 0x100084120 size=0x780
bool __cdecl -[DLWChainSocket connectToAddress:withTimeout:error:](
        DLWChainSocket *self,
        SEL a2,
        id a3,
        double a4,
        id *a5)
{
  id v8; // x19
  id v9; // x20
  DLWChainServer *v10; // x23
  unsigned int v11; // w24
  DLWTcpSocket *v12; // x23
  DLWTcpSocketDelegate *v13; // x24
  DLWTcpSocket *v14; // x23
  DLWTcpSocket *v15; // x23
  DLWTcpSocket *v16; // x23
  DLWChainServer *v17; // x24
  NSString *v18; // x23
  DLWChainServer *v19; // x24
  void *v20; // x25
  DLWLogger *v21; // x24
  id v22; // x26
  DLWTcpSocket *v23; // x24
  unsigned __int8 v24; // w0
  NSMutableDictionary *v25; // x24
  void *v26; // x25
  DLWLogger *v27; // x22
  id v28; // x24
  bool v29; // w22
  NSMutableDictionary *v30; // x24
  void *v31; // x25
  DLWTcpSocketDelegate *v32; // x25
  DLWTcpSocket *v33; // x21
  DLWTcpSocket *v34; // x24
  __int64 v35; // x25
  DLWTcpSocket *v36; // x24
  NSMutableDictionary *v37; // x25
  DLWLogger *v38; // x24
  id v39; // x25
  DLWTcpSocket *v40; // x25
  DLWTcpSocket *v41; // x25
  DLWTcpSocket *v42; // x26
  DLWTcpSocketDelegate *v43; // x27
  OS_dispatch_queue *v44; // x0
  OS_dispatch_queue *v45; // x28
  void *v46; // x4
  NSMutableDictionary *v47; // x27
  void *v48; // x26
  NSMutableDictionary *v49; // x27
  _BOOL8 v50; // x24
  DLWTcpSocket *v51; // x25
  _BOOL8 v52; // x24
  DLWTcpSocket *v53; // x25
  DLWTcpSocket *v54; // x24
  DLWServer *v55; // x24
  DLWTcpSocket *v56; // x25
  __int64 v57; // x24
  DLWTcpSocket *v58; // x25
  _BOOL8 v59; // x24
  DLWTcpSocket *v60; // x25
  id v62; // [xsp+30h] [xbp-70h] BYREF
  unsigned __int16 v63; // [xsp+3Eh] [xbp-62h] BYREF

  v8 = objc_retain(a3);
  v62 = 0;
  +[GCDAsyncSocket getHost:port:fromAddress:](&OBJC_CLASS___GCDAsyncSocket, "getHost:port:fromAddress:", &v62, &v63, v8);
  v9 = objc_retain(v62);
  if ( -[DLWChainSocket type](self, "type") != 2 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWChainServer sharedInstance](&OBJC_CLASS___DLWChainServer, "sharedInstance"));
    v11 = -[DLWChainServer enabled](v10, "enabled");
    objc_release(v10);
    if ( v11 )
    {
      -[DLWChainSocket setLastRemoteAddress:](self, "setLastRemoteAddress:", v8);
      v12 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](v12, "delegate"));
      -[DLWChainSocket setLastDelegate:](self, "setLastDelegate:", v13);
      objc_release(v13);
      objc_release(v12);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      -[DLWTcpSocket synchronouslySetDelegate:](v14, "synchronouslySetDelegate:", self);
      objc_release(v14);
      -[DLWChainSocket setSupportsChain:](self, "setSupportsChain:", 1);
      v15 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      -[DLWTcpSocket setType:](v15, "setType:", 0);
      objc_release(v15);
      v16 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      -[DLWTcpSocket setFastOpenEnabled:](v16, "setFastOpenEnabled:", 0);
      objc_release(v16);
      -[DLWChainSocket setLastRemoteHost:](self, "setLastRemoteHost:", v9);
      -[DLWChainSocket setLastRemotePort:](self, "setLastRemotePort:", v63);
      v17 = objc_retainAutoreleasedReturnValue(+[DLWChainServer sharedInstance](&OBJC_CLASS___DLWChainServer, "sharedInstance"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWChainServer host](v17, "host"));
      objc_release(v17);
      v19 = objc_retainAutoreleasedReturnValue(+[DLWChainServer sharedInstance](&OBJC_CLASS___DLWChainServer, "sharedInstance"));
      v20 = (void *)-[DLWChainServer port](v19, "port");
      objc_release(v19);
      if ( byte_100804E10 == 1 )
      {
        v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v22 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](
          v21,
          "log:format:",
          3,
          CFSTR("chain socket <%@> chain proxy %@:%hu => %@:%hu"),
          v22,
          v9,
          v63,
          v18,
          v20);
        objc_release(v22);
        objc_release(v21);
      }
      v23 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v24 = -[DLWTcpSocket connectToHost:onPort:withTimeout:error:](
              v23,
              "connectToHost:onPort:withTimeout:error:",
              v18,
              v20,
              a5,
              a4);
LABEL_21:
      v29 = v24;
      goto LABEL_22;
    }
  }
  v18 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%hu"), v9, v63));
  -[DLWChainSocket setUnderlying:](self, "setUnderlying:", 0);
  v25 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
  v26 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v25, "objectForKeyedSubscript:", v18));
  objc_release(v26);
  objc_release(v25);
  if ( !v26 )
  {
    v34 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    v35 = -[DLWTcpSocket isDisconnected](v34, "isDisconnected");
    objc_release(v34);
    if ( (v35 & 1) != 0 )
    {
      v36 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v37 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v37, "setObject:forKeyedSubscript:", v36, v18);
    }
    else
    {
      if ( byte_100804E10 == 1 )
      {
        v38 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v39 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](v38, "log:format:", 3, CFSTR("chain socket <%@> new child => %@"), v39, v18);
        objc_release(v39);
        objc_release(v38);
      }
      v40 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v36 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](v40, "delegateQueue"));
      objc_release(v40);
      v41 = objc_alloc(&OBJC_CLASS___DLWTcpSocket);
      v42 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v43 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](v42, "delegate"));
      v44 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket releaseQueue](self, "releaseQueue"));
      v45 = v44;
      if ( v44 )
        v46 = v44;
      else
        v46 = v36;
      v37 = -[DLWTcpSocket initWithDelegate:delegateQueue:socketQueue:](
              v41,
              "initWithDelegate:delegateQueue:socketQueue:",
              v43,
              v36,
              v46);
      objc_release(v45);
      objc_release(v43);
      objc_release(v42);
      v47 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
      v48 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v47, "objectForKeyedSubscript:", v18));
      objc_release(v47);
      if ( v48 )
        objc_msgSend(v48, "invalidateForFinalRelease");
      v49 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v49, "setObject:forKeyedSubscript:", v37, v18);
      objc_release(v49);
      -[DLWChainSocket setSocket:](self, "setSocket:", v37);
      objc_release(v48);
    }
    objc_release(v37);
    objc_release(v36);
    v50 = -[DLWChainSocket preferOpenSSL](self, "preferOpenSSL");
    v51 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocket setPreferOpenSSL:](v51, "setPreferOpenSSL:", v50);
    objc_release(v51);
    v52 = -[DLWChainSocket fastOpenEnabled](self, "fastOpenEnabled");
    v53 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocket setFastOpenEnabled:](v53, "setFastOpenEnabled:", v52);
    objc_release(v53);
    v54 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocket setUserData:](v54, "setUserData:", v18);
    objc_release(v54);
    v55 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket server](self, "server"));
    v56 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocket setServer:](v56, "setServer:", v55);
    objc_release(v56);
    objc_release(v55);
    v57 = -[DLWChainSocket type](self, "type");
    v58 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocket setType:](v58, "setType:", v57);
    objc_release(v58);
    v59 = -[DLWChainSocket isDatagram](self, "isDatagram");
    v60 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocket setIsDatagram:](v60, "setIsDatagram:", v59);
    objc_release(v60);
    v23 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    v24 = -[DLWTcpSocket connectToAddress:withTimeout:error:](v23, "connectToAddress:withTimeout:error:", v8, a5, a4);
    goto LABEL_21;
  }
  if ( byte_100804E10 == 1 )
  {
    v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v28 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket uuid](self, "uuid"));
    -[DLWLogger log:format:](v27, "log:format:", 3, CFSTR("chain socket <%@> underlying child => %@"), v28, v18);
    objc_release(v28);
    objc_release(v27);
  }
  v29 = 1;
  -[DLWChainSocket setUnderlying:](self, "setUnderlying:", 1);
  v30 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
  v31 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v30, "objectForKeyedSubscript:", v18));
  -[DLWChainSocket setSocket:](self, "setSocket:", v31);
  objc_release(v31);
  objc_release(v30);
  v23 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v32 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](v23, "delegate"));
  v33 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  -[DLWTcpSocketDelegate tcpSocket:didConnectToHost:port:](v32, "tcpSocket:didConnectToHost:port:", v33, v9, v63);
  objc_release(v33);
  objc_release(v32);
LABEL_22:
  objc_release(v23);
  objc_release(v18);
  objc_release(v9);
  objc_release(v8);
  return v29;
}