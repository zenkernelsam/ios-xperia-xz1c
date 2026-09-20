// -[DLWOpenConnectSocket connect] @ 0x10011f9d8
void __cdecl -[DLWOpenConnectSocket connect](DLWOpenConnectSocket *self, SEL a2)
{
  DLWServer *v3; // x20
  NSString *v4; // x21
  DLWServer *v5; // x20
  DLWServer *v6; // x21
  id v7; // x20
  DLWLogger *v8; // x21
  NSString *v9; // x22
  void *v10; // x23
  void *v11; // x24
  DLWChainSocket *v12; // x21
  OS_dispatch_queue *v13; // x22
  OS_dispatch_queue *v14; // x23
  DLWChainSocket *v15; // x21
  DLWChainSocket *v16; // x21
  DLWServer *v17; // x22
  NSString *v18; // x22
  DLWSocketAddress *v19; // x21
  DLWChainSocket *v20; // x0
  DLWChainSocket *v21; // x22
  id v22; // x23
  NSString *v23; // x24
  void *v24; // x24
  NSString *v25; // x22
  id v26; // [xsp+20h] [xbp-40h] BYREF
  id v27; // [xsp+28h] [xbp-38h] BYREF

  -[DLWOpenConnectSocket setSessionState:](self, "setSessionState:", 1);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v3, "host"));
  -[DLWOpenConnectSocket setHost:](self, "setHost:", v4);
  objc_release(v4);
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  -[DLWOpenConnectSocket setPort:](self, "setPort:", -[DLWServer finalPort](v5, "finalPort"));
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer rawForward](v6, "rawForward"));
  objc_release(v6);
  if ( v7 && byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "type"));
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedDescription"));
    -[DLWLogger log:format:](
      v8,
      "log:format:",
      3,
      CFSTR("openconnect <%@> proxy pass type => %@ server => %@"),
      v9,
      v10,
      v11);
    objc_release(v11);
    objc_release(v10);
    objc_release(v9);
    objc_release(v8);
  }
  v12 = objc_alloc(&OBJC_CLASS___DLWChainSocket);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  v14 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  v15 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
          v12,
          "initWithDelegate:delegateQueue:socketQueue:",
          self,
          v13,
          v14);
  -[DLWOpenConnectSocket setSocket:](self, "setSocket:", v15);
  objc_release(v15);
  objc_release(v14);
  objc_release(v13);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
  v17 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  -[DLWChainSocket setServerOnly:](v16, "setServerOnly:", v17);
  objc_release(v17);
  objc_release(v16);
  v18 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket host](self, "host"));
  v19 = objc_retainAutoreleasedReturnValue(
          +[DLWSocketAddress addressWithHost:port:](
            &OBJC_CLASS___DLWSocketAddress,
            "addressWithHost:port:",
            v18,
            -[DLWOpenConnectSocket port](self, "port")));
  objc_release(v18);
  v20 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
  v21 = v20;
  if ( v19 )
  {
    v27 = 0;
    -[DLWChainSocket connectToAddress:withTimeout:error:](v20, "connectToAddress:withTimeout:error:", v19, &v27, 5.0);
    v22 = objc_retain(v27);
  }
  else
  {
    v23 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket host](self, "host"));
    v26 = 0;
    -[DLWChainSocket connectToHost:onPort:withTimeout:error:](
      v21,
      "connectToHost:onPort:withTimeout:error:",
      v23,
      -[DLWOpenConnectSocket port](self, "port"),
      &v26,
      5.0);
    v22 = objc_retain(v26);
    objc_release(v23);
  }
  objc_release(v21);
  if ( v22 )
  {
    v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v22, "localizedDescription"));
    v25 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("connect error: %@"), v24));
    -[DLWOpenConnectSocket closeWithReason:](self, "closeWithReason:", v25);
    objc_release(v25);
    objc_release(v24);
  }
  objc_release(v22);
  objc_release(v19);
  objc_release(v7);
}
