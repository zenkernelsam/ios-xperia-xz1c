// -[DLWChainSocket connectToHost:onPort:withTimeout:error:] @ 0x100083b78 size=0x5a8
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWChainSocket connectToHost:onPort:withTimeout:error:](
        DLWChainSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        double a5,
        id *a6)
{
  __int64 v8; // x20
  id v10; // x19
  DLWChainServer *v11; // x22
  unsigned int v12; // w24
  unsigned __int8 v13; // w23
  NSString *v14; // x22
  NSMutableDictionary *v15; // x24
  void *v16; // x25
  DLWLogger *v17; // x23
  id v18; // x24
  NSMutableDictionary *v19; // x24
  void *v20; // x25
  DLWTcpSocket *v21; // x24
  DLWTcpSocketDelegate *v22; // x25
  DLWTcpSocket *v23; // x21
  DLWTcpSocket *v24; // x24
  __int64 v25; // x25
  DLWTcpSocket *v26; // x24
  NSMutableDictionary *v27; // x25
  DLWLogger *v28; // x24
  id v29; // x25
  DLWTcpSocket *v30; // x25
  DLWTcpSocket *v31; // x25
  DLWTcpSocket *v32; // x26
  DLWTcpSocketDelegate *v33; // x27
  OS_dispatch_queue *v34; // x0
  OS_dispatch_queue *v35; // x28
  void *v36; // x4
  NSMutableDictionary *v37; // x27
  void *v38; // x26
  NSMutableDictionary *v39; // x27
  _BOOL8 v40; // x24
  DLWTcpSocket *v41; // x25
  DLWTcpSocket *v42; // x24
  _BOOL8 v43; // x24
  DLWTcpSocket *v44; // x25
  DLWServer *v45; // x24
  DLWTcpSocket *v46; // x25
  __int64 v47; // x24
  DLWTcpSocket *v48; // x25
  _BOOL8 v49; // x24
  DLWTcpSocket *v50; // x25

  v8 = a4;
  v10 = objc_retain(a3);
  if ( (unsigned int)-[DLWChainSocket type](self, "type") <= 1
    && (v11 = objc_retainAutoreleasedReturnValue(+[DLWChainServer sharedInstance](&OBJC_CLASS___DLWChainServer, "sharedInstance")),
        v12 = -[DLWChainServer enabled](v11, "enabled"),
        objc_release(v11),
        v12) )
  {
    v13 = -[DLWChainSocket chainConnectToHost:onPort:withTimeout:error:](
            self,
            "chainConnectToHost:onPort:withTimeout:error:",
            v10,
            v8,
            a6,
            a5);
  }
  else
  {
    v14 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%hu"), v10, v8));
    -[DLWChainSocket setUnderlying:](self, "setUnderlying:", 0);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
    v16 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v15, "objectForKeyedSubscript:", v14));
    objc_release(v16);
    objc_release(v15);
    if ( v16 )
    {
      if ( byte_100804E10 == 1 )
      {
        v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v18 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("chain socket <%@> underlying child => %@"), v18, v14);
        objc_release(v18);
        objc_release(v17);
      }
      v13 = 1;
      -[DLWChainSocket setUnderlying:](self, "setUnderlying:", 1);
      v19 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
      v20 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v19, "objectForKeyedSubscript:", v14));
      -[DLWChainSocket setSocket:](self, "setSocket:", v20);
      objc_release(v20);
      objc_release(v19);
      v21 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v22 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](v21, "delegate"));
      v23 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      -[DLWTcpSocketDelegate tcpSocket:didConnectToHost:port:](v22, "tcpSocket:didConnectToHost:port:", v23, v10, v8);
      objc_release(v23);
      objc_release(v22);
    }
    else
    {
      v24 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v25 = -[DLWTcpSocket isDisconnected](v24, "isDisconnected");
      objc_release(v24);
      if ( (v25 & 1) != 0 )
      {
        v26 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
        v27 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
        -[NSMutableDictionary setObject:forKeyedSubscript:](v27, "setObject:forKeyedSubscript:", v26, v14);
      }
      else
      {
        if ( byte_100804E10 == 1 )
        {
          v28 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v29 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket uuid](self, "uuid"));
          -[DLWLogger log:format:](v28, "log:format:", 3, CFSTR("chain socket <%@> new child => %@"), v29, v14);
          objc_release(v29);
          objc_release(v28);
        }
        v30 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
        v26 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](v30, "delegateQueue"));
        objc_release(v30);
        v31 = objc_alloc(&OBJC_CLASS___DLWTcpSocket);
        v32 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
        v33 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](v32, "delegate"));
        v34 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket releaseQueue](self, "releaseQueue"));
        v35 = v34;
        if ( v34 )
          v36 = v34;
        else
          v36 = v26;
        v27 = -[DLWTcpSocket initWithDelegate:delegateQueue:socketQueue:](
                v31,
                "initWithDelegate:delegateQueue:socketQueue:",
                v33,
                v26,
                v36);
        objc_release(v35);
        objc_release(v33);
        objc_release(v32);
        v37 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
        v38 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v37, "objectForKeyedSubscript:", v14));
        objc_release(v37);
        if ( v38 )
          objc_msgSend(v38, "invalidateForFinalRelease");
        v39 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
        -[NSMutableDictionary setObject:forKeyedSubscript:](v39, "setObject:forKeyedSubscript:", v27, v14);
        objc_release(v39);
        -[DLWChainSocket setSocket:](self, "setSocket:", v27);
        objc_release(v38);
      }
      objc_release(v27);
      objc_release(v26);
      v40 = -[DLWChainSocket preferOpenSSL](self, "preferOpenSSL");
      v41 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      -[DLWTcpSocket setPreferOpenSSL:](v41, "setPreferOpenSSL:", v40);
      objc_release(v41);
      v42 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      -[DLWTcpSocket setUserData:](v42, "setUserData:", v14);
      objc_release(v42);
      v43 = -[DLWChainSocket fastOpenEnabled](self, "fastOpenEnabled");
      v44 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      -[DLWTcpSocket setFastOpenEnabled:](v44, "setFastOpenEnabled:", v43);
      objc_release(v44);
      v45 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket server](self, "server"));
      v46 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      -[DLWTcpSocket setServer:](v46, "setServer:", v45);
      objc_release(v46);
      objc_release(v45);
      v47 = -[DLWChainSocket type](self, "type");
      v48 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      -[DLWTcpSocket setType:](v48, "setType:", v47);
      objc_release(v48);
      v49 = -[DLWChainSocket isDatagram](self, "isDatagram");
      v50 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      -[DLWTcpSocket setIsDatagram:](v50, "setIsDatagram:", v49);
      objc_release(v50);
      v21 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v13 = -[DLWTcpSocket connectToHost:onPort:withTimeout:error:](
              v21,
              "connectToHost:onPort:withTimeout:error:",
              v10,
              v8,
              a6,
              a5);
    }
    objc_release(v21);
    objc_release(v14);
  }
  objc_release(v10);
  return v13;
}