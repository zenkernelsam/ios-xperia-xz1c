// -[DLWTcpStream tcpSocket:didConnectToHost:port:] @ 0x100184dc8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpStream tcpSocket:didConnectToHost:port:](
        DLWTcpStream *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x24
  id v8; // x19
  id v9; // x26
  DLWLogger *v10; // x20
  NSNumber *v11; // x23
  NSString *v12; // x0
  NSString *v13; // x25
  id v14; // x22
  int v15; // w20
  NSString *v16; // x27
  NSString *v17; // x0
  __int64 v18; // x28
  void *v19; // x26
  __int64 v20; // d0
  DLWBackend *v21; // x22
  DLWBackend *v22; // x23
  unsigned int v23; // w24
  DLWLogger *v24; // x22
  NSNumber *v25; // x23
  DLWBackend *v26; // x24
  DLWServer *v27; // x25
  id v28; // x20
  id v29; // x26
  void *v30; // x0
  DLWChainSocket *v31; // x21
  void *v32; // [xsp+28h] [xbp-78h]
  NSString *v33; // [xsp+40h] [xbp-60h]
  DLWLogger *v34; // [xsp+48h] [xbp-58h]

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream domain](self, "domain"));
    v13 = v12;
    v34 = v10;
    if ( v12 )
    {
      v14 = v9;
      v15 = 0;
      v16 = v12;
    }
    else
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
      v14 = v9;
      if ( v17 )
      {
        v15 = 0;
        v33 = v17;
        v16 = v17;
      }
      else
      {
        v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
        v33 = 0;
        v15 = 1;
      }
    }
    v18 = -[DLWScriptStream port](self, "port");
    v19 = objc_msgSend(v8, "isFastOpenEnabled");
    -[DLWScriptStream establishTime](self, "establishTime");
    v32 = v19;
    v9 = v14;
    -[DLWLogger log:format:](
      v34,
      "log:format:",
      3,
      CFSTR("tcp stream <%@> connect to host => %@:%hu > %@:%hu, fastopen => %d, cost => %f ms"),
      v11,
      v16,
      v18,
      v14,
      v5,
      v32,
      v20);
    if ( v15 )
      objc_release(v16);
    if ( !v13 )
      objc_release(v33);
    objc_release(v13);
    objc_release(v11);
    objc_release(v34);
  }
  v21 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  if ( !v21 || ((unsigned int)objc_msgSend(v8, "supportsHTTP2") & 1) == 0 )
  {
    objc_release(v21);
    goto LABEL_19;
  }
  v22 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  v23 = -[DLWBackend canSwitchToHTTP2](v22, "canSwitchToHTTP2");
  objc_release(v22);
  objc_release(v21);
  if ( !v23 )
  {
LABEL_19:
    -[DLWTcpStream socketDidConnect](self, "socketDidConnect");
    goto LABEL_20;
  }
  if ( byte_100804E10 == 1 )
  {
    v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v25 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v26 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    v27 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v26, "server"));
    v28 = v9;
    v29 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v27, "localizedDescription"));
    -[DLWLogger log:format:](v24, "log:format:", 3, CFSTR("tcp stream <%@> socket switch to http2 => %@"), v25, v29);
    v30 = v29;
    v9 = v28;
    objc_release(v30);
    objc_release(v27);
    objc_release(v26);
    objc_release(v25);
    objc_release(v24);
  }
  v31 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  -[DLWChainSocket switchToHTTP2](v31, "switchToHTTP2");
  objc_release(v31);
LABEL_20:
  objc_release(v9);
  objc_release(v8);
}
