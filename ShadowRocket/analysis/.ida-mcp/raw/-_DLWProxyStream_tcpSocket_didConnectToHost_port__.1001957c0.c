// -[DLWProxyStream tcpSocket:didConnectToHost:port:] @ 0x1001957c0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWProxyStream tcpSocket:didConnectToHost:port:](
        DLWProxyStream *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x22
  id v8; // x19
  id v9; // x20
  DLWLogger *v10; // x23
  NSNumber *v11; // x24
  NSString *v12; // x25
  __int64 v13; // x26
  void *v14; // x27
  __int64 v15; // d0
  DLWBackend *v16; // x22
  DLWBackend *v17; // x23
  unsigned int v18; // w24
  DLWLogger *v19; // x22
  NSNumber *v20; // x23
  DLWBackend *v21; // x24
  DLWServer *v22; // x25
  id v23; // x26
  DLWChainSocket *v24; // x21
  DLWBackend *v25; // x0
  DLWBackend *v26; // x22
  DLWBackend *v27; // x23
  unsigned int v28; // w24

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    v13 = -[DLWScriptStream port](self, "port");
    v14 = objc_msgSend(v8, "isFastOpenEnabled");
    -[DLWScriptStream establishTime](self, "establishTime");
    -[DLWLogger log:format:](
      v10,
      "log:format:",
      3,
      CFSTR("proxy stream <%@> did connect to host => %@:%hu > %@:%hu fastopen => %d cost => %f ms"),
      v11,
      v12,
      v13,
      v9,
      v5,
      v14,
      v15);
    objc_release(v12);
    objc_release(v11);
    objc_release(v10);
  }
  v16 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  if ( v16 && ((unsigned int)objc_msgSend(v8, "supportsHTTP2") & 1) != 0 )
  {
    v17 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    v18 = -[DLWBackend canSwitchToHTTP2](v17, "canSwitchToHTTP2");
    objc_release(v17);
    objc_release(v16);
    if ( v18 )
    {
      if ( byte_100804E10 == 1 )
      {
        v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        v21 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
        v22 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v21, "server"));
        v23 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v22, "localizedDescription"));
        -[DLWLogger log:format:](
          v19,
          "log:format:",
          3,
          CFSTR("proxy stream <%@> socket switch to http2 => %@"),
          v20,
          v23);
        objc_release(v23);
        objc_release(v22);
        objc_release(v21);
        objc_release(v20);
        objc_release(v19);
      }
      v24 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      -[DLWChainSocket switchToHTTP2](v24, "switchToHTTP2");
      objc_release(v24);
      goto LABEL_15;
    }
  }
  else
  {
    objc_release(v16);
  }
  if ( (-[DLWBaseStream flags](self, "flags") & 0x1800) != 0 )
    -[DLWScriptStream startScriptStream](self, "startScriptStream");
  v25 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  if ( !v25
    || (v26 = v25,
        v27 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend")),
        v28 = (unsigned int)-[DLWBackend backendHandshake](v27, "backendHandshake"),
        objc_release(v27),
        objc_release(v26),
        v28) )
  {
    -[DLWProxyStream socketDidHandshake](self, "socketDidHandshake");
  }
LABEL_15:
  objc_release(v9);
  objc_release(v8);
}
