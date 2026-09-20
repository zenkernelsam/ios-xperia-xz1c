// -[DLWDoqSocket cleanup] @ 0x1001ca964 size=0x2dc
void __cdecl -[DLWDoqSocket cleanup](DLWDoqSocket *self, SEL a2)
{
  DLWDoqWritePacket *currentWrite; // x0
  DLWDispatchTimer *v4; // x20
  DLWDispatchTimer *v5; // x20
  OS_dispatch_source *v6; // x20
  OS_dispatch_source *v7; // x20
  OS_dispatch_source *v8; // x20
  __int64 v9; // x1
  OS_dispatch_source *v10; // x20
  int socketFD; // w0
  ssl_st *ssl; // x0
  ssl_ctx_st *sslCtx; // x0
  h3_request_t *h3head; // x0
  h3_request_t *var0; // x21
  doq_request_s *doqhead; // x0
  doq_request_s *v17; // x21
  DLWRelaySocket *v18; // x20
  DLWRelaySocket *v19; // x20
  DLWRelaySocket *v20; // x20

  -[DLWDNSBaseSocket setConnected:](self, "setConnected:", 0);
  -[DLWDNSBaseSocket setPending:](self, "setPending:", 0);
  currentWrite = self->currentWrite;
  self->currentWrite = 0;
  objc_release(currentWrite);
  self->ack.offset = 0;
  self->ack.length = 0;
  self->lastError = 0;
  -[NSMutableArray removeAllObjects](self->pendings, "removeAllObjects");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket flushTimer](self, "flushTimer"));
  -[DLWDispatchTimer stop](v4, "stop");
  objc_release(v4);
  -[DLWDoqSocket setFlushTimer:](self, "setFlushTimer:", 0);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket handshakeTimer](self, "handshakeTimer"));
  -[DLWDispatchTimer stop](v5, "stop");
  objc_release(v5);
  -[DLWDoqSocket setHandshakeTimer:](self, "setHandshakeTimer:", 0);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket readSource](self, "readSource"));
  objc_release(v6);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket readSource](self, "readSource"));
    dispatch_source_cancel((dispatch_source_t)v7);
    objc_release(v7);
    -[DLWDoqSocket resumeReadSource](self, "resumeReadSource");
    -[DLWDoqSocket setReadSource:](self, "setReadSource:", 0);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket writeSource](self, "writeSource"));
  objc_release(v8);
  if ( v8 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket writeSource](self, "writeSource"));
    dispatch_source_cancel((dispatch_source_t)v10);
    objc_release(v10);
    -[DLWDoqSocket resumeWriteSource](self, "resumeWriteSource");
    -[DLWDoqSocket setWriteSource:](self, "setWriteSource:", 0);
  }
  if ( self->h3conn )
  {
    nghttp3_conn_del();
    self->h3conn = 0;
  }
  if ( self->conn )
  {
    -[DLWDoqSocket sendCloseFrame](self, "sendCloseFrame");
    ngtcp2_conn_del(self->conn);
    self->conn = 0;
  }
  socketFD = self->socketFD;
  if ( socketFD != -1 )
  {
    close(socketFD);
    self->socketFD = -1;
  }
  ssl = self->ssl;
  if ( ssl )
  {
    sub_10035B800(ssl);
    self->ssl = 0;
  }
  sslCtx = self->sslCtx;
  if ( sslCtx )
  {
    sub_10035A4A0(sslCtx, v9);
    self->sslCtx = 0;
  }
  h3head = self->h3head;
  if ( h3head )
  {
    do
    {
      var0 = h3head->var0;
      sub_1001CAC40(h3head);
      h3head = var0;
    }
    while ( var0 );
    self->h3head = 0;
  }
  doqhead = self->doqhead;
  if ( doqhead )
  {
    do
    {
      v17 = doqhead->var0;
      sub_1001CAC84(doqhead);
      doqhead = v17;
    }
    while ( v17 );
    self->doqhead = 0;
  }
  v18 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket relay](self, "relay"));
  objc_release(v18);
  if ( v18 )
  {
    v19 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket relay](self, "relay"));
    -[DLWRelaySocket setDelegate:](v19, "setDelegate:", 0);
    objc_release(v19);
    v20 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket relay](self, "relay"));
    -[DLWRelaySocket close](v20, "close");
    objc_release(v20);
    -[DLWDoqSocket setRelay:](self, "setRelay:", 0);
  }
  ++self->stateIndex;
  self->flags &= 0x2C0u;
}