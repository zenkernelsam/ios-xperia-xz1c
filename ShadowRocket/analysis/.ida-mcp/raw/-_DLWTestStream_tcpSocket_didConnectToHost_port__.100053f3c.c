// -[DLWTestStream tcpSocket:didConnectToHost:port:] @ 0x100053f3c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTestStream tcpSocket:didConnectToHost:port:](
        DLWTestStream *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x22
  id v8; // x19
  id v9; // x20
  DLWLogger *v10; // x23
  NSString *v11; // x24
  DLWServer *v12; // x22
  unsigned int v13; // w23
  DLWBackend *v14; // x22
  DLWBackend *v15; // x23
  unsigned int v16; // w24
  DLWLogger *v17; // x22
  NSString *v18; // x23
  DLWBackend *v19; // x24
  DLWServer *v20; // x25
  id v21; // x26
  DLWChainSocket *v22; // x21
  DLWBackend *v23; // x0
  DLWBackend *v24; // x22
  DLWBackend *v25; // x23
  unsigned int v26; // w24
  DLWServer *v27; // x22

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
    -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("%@ did connect => %@:%hu"), v11, v9, v5);
    objc_release(v11);
    objc_release(v10);
  }
  -[DLWTestStream elapsedTime](self, "elapsedTime");
  -[DLWTestStream setConnectTime:](self, "setConnectTime:");
  v12 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
  v13 = -[DLWServer supportsL3](v12, "supportsL3");
  objc_release(v12);
  if ( v13 )
    -[DLWTestStream setConnectTime:](self, "setConnectTime:", 0.0);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  if ( v14 && ((unsigned int)objc_msgSend(v8, "supportsHTTP2") & 1) != 0 )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    v16 = -[DLWBackend canSwitchToHTTP2](v15, "canSwitchToHTTP2");
    objc_release(v15);
    objc_release(v14);
    if ( v16 )
    {
      if ( byte_100804E10 == 1 )
      {
        v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v18 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
        v19 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
        v20 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v19, "server"));
        v21 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v20, "localizedDescription"));
        -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("%@ socket switch to http2 => %@"), v18, v21);
        objc_release(v21);
        objc_release(v20);
        objc_release(v19);
        objc_release(v18);
        objc_release(v17);
      }
      v22 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      -[DLWChainSocket switchToHTTP2](v22, "switchToHTTP2");
      objc_release(v22);
      goto LABEL_17;
    }
  }
  else
  {
    objc_release(v14);
  }
  v23 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  if ( !v23
    || (v24 = v23,
        v25 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend")),
        v26 = (unsigned int)-[DLWBackend backendHandshake](v25, "backendHandshake"),
        objc_release(v25),
        objc_release(v24),
        v26) )
  {
    v27 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
    -[DLWServer setFails:](v27, "setFails:", 0);
    objc_release(v27);
    if ( !-[DLWTestStream peeked](self, "peeked") )
      -[DLWTestStream sendRequestData](self, "sendRequestData");
  }
  -[DLWTestStream readRemoteData](self, "readRemoteData");
LABEL_17:
  objc_release(v9);
  objc_release(v8);
}
