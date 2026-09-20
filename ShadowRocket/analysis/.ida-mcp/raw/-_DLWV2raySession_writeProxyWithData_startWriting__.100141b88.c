// -[DLWV2raySession writeProxyWithData:startWriting:] @ 0x100141b88 size=0x180
void __cdecl -[DLWV2raySession writeProxyWithData:startWriting:](DLWV2raySession *self, SEL a2, id a3, bool a4)
{
  id v5; // x19
  DLWMkcpConnection *v6; // x22
  __int64 v7; // x21
  DLWQuicSocket *v8; // x23
  DLWMkcpConnection *v9; // x22
  DLWQuicSocket *v10; // x22
  DLWQuicSocket *v11; // x0
  DLWMkcpConnection *v12; // x20
  DLWNetworkUsage *v13; // x20

  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcp](self, "kcp"));
  if ( v6 )
  {
    v7 = 0;
  }
  else
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession quic](self, "quic"));
    if ( v8 )
      v7 = 0;
    else
      v7 = (__int64)((_QWORD)-[DLWV2raySession sessionCloseWritePending](self, "sessionCloseWritePending") << 63) >> 63;
    objc_release(v8);
  }
  objc_release(v6);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcp](self, "kcp"));
  objc_release(v9);
  if ( !v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession quic](self, "quic"));
    objc_release(v10);
    if ( v10 )
      v11 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession quic](self, "quic"));
    else
      v11 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession socket](self, "socket"));
    v12 = (DLWMkcpConnection *)v11;
    -[DLWQuicSocket writeData:withTimeout:tag:](v11, "writeData:withTimeout:tag:", v5, v7, -1.0);
    goto LABEL_15;
  }
  if ( !-[DLWV2raySession tls](self, "tls") )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcp](self, "kcp"));
    -[DLWMkcpConnection writeData:withStreamId:](v12, "writeData:withStreamId:", v5, 0);
LABEL_15:
    objc_release(v12);
    goto LABEL_16;
  }
  -[DLWV2raySession kcpSSLWriteData:streamId:](self, "kcpSSLWriteData:streamId:", v5, 0);
LABEL_16:
  v13 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyOutBytes:](v13, "proxyOutBytes:", objc_msgSend(v5, "length"));
  objc_release(v13);
  objc_release(v5);
}