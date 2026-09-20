// -[DLWOpenConnectSocket cleanup] @ 0x10011f510
void __cdecl -[DLWOpenConnectSocket cleanup](DLWOpenConnectSocket *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  DLWDispatchTimer *v4; // x20
  DLWDispatchTimer *v5; // x20
  DLWDispatchTimer *v6; // x20
  DLWUdpSocket *v7; // x20
  DLWUdpSocket *v8; // x20
  DLWUdpSocket *v9; // x20
  DLWChainSocket *v10; // x20
  __int64 v11; // x1
  DLWChainSocket *v12; // x20
  DLWChainSocket *v13; // x20
  ssl_st *dtls_ssl; // x0
  ssl_ctx_st *dtls_ctx; // x0
  NSMutableDictionary *v16; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsDpdTimer](self, "dtlsDpdTimer"));
  -[DLWDispatchTimer stop](v3, "stop");
  objc_release(v3);
  -[DLWOpenConnectSocket setDtlsDpdTimer:](self, "setDtlsDpdTimer:", 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsKeepaliveTimer](self, "dtlsKeepaliveTimer"));
  -[DLWDispatchTimer stop](v4, "stop");
  objc_release(v4);
  -[DLWOpenConnectSocket setDtlsKeepaliveTimer:](self, "setDtlsKeepaliveTimer:", 0);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket keepaliveTimer](self, "keepaliveTimer"));
  -[DLWDispatchTimer stop](v5, "stop");
  objc_release(v5);
  -[DLWOpenConnectSocket setKeepaliveTimer:](self, "setKeepaliveTimer:", 0);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dpdTimer](self, "dpdTimer"));
  -[DLWDispatchTimer stop](v6, "stop");
  objc_release(v6);
  -[DLWOpenConnectSocket setDpdTimer:](self, "setDpdTimer:", 0);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsSocket](self, "dtlsSocket"));
  objc_release(v7);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsSocket](self, "dtlsSocket"));
    -[DLWUdpSocket setDelegate:](v8, "setDelegate:", 0);
    objc_release(v8);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsSocket](self, "dtlsSocket"));
    -[DLWUdpSocket disconnect](v9, "disconnect");
    objc_release(v9);
    -[DLWOpenConnectSocket setDtlsSocket:](self, "setDtlsSocket:", 0);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
  objc_release(v10);
  if ( v10 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
    -[DLWChainSocket setDelegate:](v12, "setDelegate:", 0);
    objc_release(v12);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
    -[DLWChainSocket disconnect](v13, "disconnect");
    objc_release(v13);
    -[DLWOpenConnectSocket setSocket:](self, "setSocket:", 0);
  }
  dtls_ssl = self->_dtls_ssl;
  if ( dtls_ssl )
  {
    sub_10035B800(dtls_ssl);
    self->_dtls_ssl = 0;
  }
  dtls_ctx = self->_dtls_ctx;
  if ( dtls_ctx )
  {
    sub_10035A4A0(dtls_ctx, v11);
    self->_dtls_ctx = 0;
  }
  self->_dtls_rbio = 0;
  self->_dtls_wbio = 0;
  -[DLWOpenConnectSocket setDtlsConnected:](self, "setDtlsConnected:", 0);
  -[DLWOpenConnectSocket setDtlsHandshaked:](self, "setDtlsHandshaked:", 0);
  -[DLWOpenConnectSocket setDtlsMasterSecret:](self, "setDtlsMasterSecret:", 0);
  -[DLWOpenConnectSocket setDtlsSessionID:](self, "setDtlsSessionID:", 0);
  -[DLWOpenConnectSocket setCipherSuite:](self, "setCipherSuite:", 0);
  -[DLWOpenConnectSocket setDtlsPort:](self, "setDtlsPort:", 0);
  -[DLWOpenConnectSocket setDtlsDPD:](self, "setDtlsDPD:", 0);
  -[DLWOpenConnectSocket setDtlsKeepalive:](self, "setDtlsKeepalive:", 0);
  -[DLWOpenConnectSocket setCstpKeepalive:](self, "setCstpKeepalive:", 30);
  -[DLWOpenConnectSocket setCstpDPD:](self, "setCstpDPD:", 30);
  -[DLWOpenConnectSocket setReading:](self, "setReading:", 0);
  -[NSMutableData setLength:](self->readBuffer, "setLength:", 0);
  -[DLWOpenConnectSocket setHttpResponse:](self, "setHttpResponse:", 0);
  -[DLWOpenConnectSocket setSessionToken:](self, "setSessionToken:", 0);
  -[DLWOpenConnectSocket setTunnelGroup:](self, "setTunnelGroup:", 0);
  -[DLWOpenConnectSocket setGroupAlias:](self, "setGroupAlias:", 0);
  -[DLWOpenConnectSocket setConfigHash:](self, "setConfigHash:", 0);
  -[DLWOpenConnectSocket setAuthPath:](self, "setAuthPath:", CFSTR("/"));
  v16 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket authCookies](self, "authCookies"));
  -[NSMutableDictionary removeAllObjects](v16, "removeAllObjects");
  objc_release(v16);
}
