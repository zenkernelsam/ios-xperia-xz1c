// -[DLWChainSocket switchToHTTP2] @ 0x100082800 size=0x570
void __cdecl -[DLWChainSocket switchToHTTP2](DLWChainSocket *self, SEL a2)
{
  DLWTcpSocket *v3; // x19
  id v4; // x20
  DLWTcpSocket *v5; // x21
  NSString *v6; // x19
  id v7; // x21
  NSString *v8; // x23
  DLWTcpSocket *v9; // x19
  DLWTcpSocket *v10; // x23
  OS_dispatch_queue *v11; // x21
  DLWChainSocket *v12; // x23
  DLWTcpSocket *v13; // x24
  DLWTcpSocket *v14; // x24
  __int64 v15; // x1
  void *v16; // x24
  DLWTcpSocket *v17; // x24
  NSMutableDictionary *v18; // x25
  DLWTcpSocketDelegate *v19; // x24
  OS_dispatch_queue *v20; // x24
  DLWServer *v21; // x24
  DLWTcpSocket *v22; // x24
  DLWTcpSocket *v23; // x26
  DLWTcpSocketDelegate *v24; // x27
  OS_dispatch_queue *v25; // x0
  OS_dispatch_queue *v26; // x28
  OS_dispatch_queue *v27; // x4
  DLWTcpSocket *v28; // x25
  DLWServer *v29; // x24
  NSMutableDictionary *v30; // x26
  void *v31; // x24
  NSMutableDictionary *v32; // x26
  DLWTcpSocket *v33; // x22
  DLWMuxManager *v34; // x25
  id v35; // x20
  _QWORD v36[4]; // [xsp+18h] [xbp-C8h] BYREF
  id v37; // [xsp+38h] [xbp-A8h]
  _QWORD *v38; // [xsp+40h] [xbp-A0h]
  id v39; // [xsp+48h] [xbp-98h] BYREF
  _QWORD v40[5]; // [xsp+50h] [xbp-90h] BYREF
  id v41; // [xsp+78h] [xbp-68h]
  id location; // [xsp+80h] [xbp-60h] BYREF
  id v43; // [xsp+88h] [xbp-58h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket connectedAddress](v3, "connectedAddress"));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v6 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWTcpSocket userData](v5, "userData"));
  objc_release(v5);
  if ( !-[NSString length](v6, "length") )
  {
    v43 = 0;
    +[GCDAsyncSocket getHost:port:fromAddress:](
      &OBJC_CLASS___GCDAsyncSocket,
      "getHost:port:fromAddress:",
      &v43,
      v40,
      v4);
    v7 = objc_retain(v43);
    v8 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("%@:%hu"),
             v7,
             LOWORD(v40[0])));
    objc_release(v6);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocket setUserData:](v9, "setUserData:", v8);
    objc_release(v9);
    objc_release(v7);
    v6 = v8;
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](v10, "delegateQueue"));
  objc_release(v10);
  v12 = objc_alloc_init(&OBJC_CLASS___DLWChainSocket);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  -[DLWTcpSocket setIsDatagram:](v13, "setIsDatagram:", 0);
  objc_release(v13);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  -[DLWChainSocket setSocket:](v12, "setSocket:", v14);
  objc_release(v14);
  v16 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v15);
  -[DLWChainSocket setSockets:](v12, "setSockets:", v16);
  objc_release(v16);
  v17 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v18 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](v12, "sockets"));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v18, "setObject:forKeyedSubscript:", v17, v6);
  objc_release(v18);
  objc_release(v17);
  -[DLWChainSocket setType:](v12, "setType:", -[DLWChainSocket type](self, "type"));
  -[DLWChainSocket setPreferOpenSSL:](v12, "setPreferOpenSSL:", -[DLWChainSocket preferOpenSSL](self, "preferOpenSSL"));
  v19 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](self, "lastDelegate"));
  -[DLWChainSocket setLastDelegate:](v12, "setLastDelegate:", v19);
  objc_release(v19);
  v20 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket releaseQueue](self, "releaseQueue"));
  -[DLWChainSocket setReleaseQueue:](v12, "setReleaseQueue:", v20);
  objc_release(v20);
  v21 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket server](self, "server"));
  -[DLWChainSocket setServer:](v12, "setServer:", v21);
  objc_release(v21);
  -[DLWChainSocket setSupportsChain:](v12, "setSupportsChain:", -[DLWChainSocket supportsChain](self, "supportsChain"));
  -[DLWChainSocket setType:](self, "setType:", 2);
  v22 = objc_alloc(&OBJC_CLASS___DLWTcpSocket);
  v23 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v24 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](v23, "delegate"));
  v25 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket releaseQueue](self, "releaseQueue"));
  v26 = v25;
  if ( v25 )
    v27 = v25;
  else
    v27 = v11;
  v28 = -[DLWTcpSocket initWithDelegate:delegateQueue:socketQueue:](
          v22,
          "initWithDelegate:delegateQueue:socketQueue:",
          v24,
          v11,
          v27);
  objc_release(v26);
  objc_release(v24);
  objc_release(v23);
  -[DLWTcpSocket setPreferOpenSSL:](v28, "setPreferOpenSSL:", -[DLWChainSocket preferOpenSSL](self, "preferOpenSSL"));
  -[DLWTcpSocket setUserData:](v28, "setUserData:", v6);
  -[DLWTcpSocket setFastOpenEnabled:](
    v28,
    "setFastOpenEnabled:",
    -[DLWChainSocket fastOpenEnabled](self, "fastOpenEnabled"));
  v29 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket server](self, "server"));
  -[DLWTcpSocket setServer:](v28, "setServer:", v29);
  objc_release(v29);
  -[DLWTcpSocket setType:](v28, "setType:", -[DLWChainSocket type](self, "type"));
  -[DLWTcpSocket setIsDatagram:](v28, "setIsDatagram:", -[DLWChainSocket isDatagram](self, "isDatagram"));
  v30 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
  v31 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v30, "objectForKeyedSubscript:", v6));
  objc_release(v30);
  if ( v31 )
    objc_msgSend(v31, "invalidateForFinalRelease");
  v32 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v32, "setObject:forKeyedSubscript:", v28, v6);
  objc_release(v32);
  -[DLWChainSocket setSocket:](self, "setSocket:", v28);
  objc_initWeak(&location, self);
  v40[0] = 0;
  v40[1] = v40;
  v40[2] = 0x3032000000LL;
  v40[3] = sub_100082DA0;
  v40[4] = sub_100082DB0;
  v33 = objc_retain(v28);
  v41 = v33;
  v34 = objc_retainAutoreleasedReturnValue(+[DLWMuxManager sharedInstance](&OBJC_CLASS___DLWMuxManager, "sharedInstance"));
  v36[0] = _NSConcreteStackBlock;
  v36[1] = 3254779904LL;
  v36[2] = sub_100082DB8;
  v36[3] = &unk_10071A028;
  objc_copyWeak(&v39, &location);
  v38 = v40;
  v35 = objc_retain(v4);
  v37 = v35;
  -[DLWMuxManager addHTTP2SessionWithSocket:queue:completion:](
    v34,
    "addHTTP2SessionWithSocket:queue:completion:",
    v12,
    v11,
    v36);
  objc_release(v34);
  objc_release(v37);
  objc_destroyWeak(&v39);
  _Block_object_dispose(v40, 8);
  objc_release(v41);
  objc_destroyWeak(&location);
  objc_release(v31);
  objc_release(v33);
  objc_release(v12);
  objc_release(v11);
  objc_release(v6);
  objc_release(v35);
}