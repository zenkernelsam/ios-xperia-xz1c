// -[DLWV2raySession writeData:withTimeout:streamId:] @ 0x100141600 size=0x280
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWV2raySession writeData:withTimeout:streamId:](
        DLWV2raySession *self,
        SEL a2,
        id a3,
        double a4,
        unsigned __int16 a5)
{
  __int64 v5; // x21
  id v8; // x19
  id v9; // x22
  id v10; // x23
  void *v11; // x22
  DLWMkcpConnection *v12; // x19
  DLWNetworkUsage *v13; // x21
  NSString *v14; // x20
  DLWQuicSocket *v15; // x22
  DLWQuicSocket *v16; // x20
  DLWQuicSocket *v17; // x23
  DLWQuicSocket *v18; // x0
  DLWQuicSocket *v19; // x20
  double v20; // d0
  void *v21; // x2
  DLWMkcpConnection *v22; // x19
  DLWMkcpConnection *v23; // x0

  v5 = a5;
  v8 = objc_retain(a3);
  if ( -[DLWMuxSession handshaked](self, "handshaked") )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
    objc_release(v9);
    if ( !v9 )
    {
      v15 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession quic](self, "quic"));
      objc_release(v15);
      if ( v15 )
      {
        v16 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession quic](self, "quic"));
        -[DLWQuicSocket writeData:withTimeout:tag:](v16, "writeData:withTimeout:tag:", v8, (unsigned int)v5, -1.0);
      }
      else
      {
        v16 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcp](self, "kcp"));
        -[DLWQuicSocket writeData:withStreamId:](v16, "writeData:withStreamId:", v8, v5);
      }
      objc_release(v16);
      goto LABEL_19;
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "backendWriteData:", v8));
    objc_release(v8);
    objc_release(v10);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcp](self, "kcp"));
    objc_release(v12);
    if ( v12 )
    {
      if ( -[DLWV2raySession tls](self, "tls") )
      {
        -[DLWV2raySession kcpSSLWriteData:streamId:](self, "kcpSSLWriteData:streamId:", v11, v5);
LABEL_18:
        v8 = v11;
LABEL_19:
        v13 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
        -[DLWNetworkUsage proxyOutBytes:](v13, "proxyOutBytes:", objc_msgSend(v8, "length"));
        goto LABEL_20;
      }
      v22 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcp](self, "kcp"));
      -[DLWMkcpConnection writeData:withStreamId:](v22, "writeData:withStreamId:", v11, v5);
      v23 = v22;
    }
    else
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession quic](self, "quic"));
      objc_release(v17);
      if ( v17 )
      {
        v18 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession quic](self, "quic"));
        v19 = v18;
        v20 = -1.0;
        v21 = v11;
      }
      else
      {
        v18 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession socket](self, "socket"));
        v19 = v18;
        v21 = v11;
        v20 = a4;
      }
      -[DLWQuicSocket writeData:withTimeout:tag:](v18, "writeData:withTimeout:tag:", v21, (unsigned int)v5, v20);
      v23 = (DLWMkcpConnection *)v19;
    }
    objc_release(v23);
    goto LABEL_18;
  }
  if ( byte_100804E10 == 1 )
  {
    v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWNetworkUsage log:format:](v13, "log:format:", 0, CFSTR("v2ray session <%@> websocket no handshake"), v14);
    objc_release(v14);
LABEL_20:
    objc_release(v13);
  }
  objc_release(v8);
}