// -[DLWHTTP3Session cleanup] @ 0x1000552a0 size=0x1c8
void __cdecl -[DLWHTTP3Session cleanup](DLWHTTP3Session *self, SEL a2)
{
  DLWHTTP3WritePacket *currentWrite; // x0
  DLWDispatchTimer *v4; // x20
  DLWDispatchTimer *v5; // x20
  DLWDispatchUDPSocket *v6; // x20
  DLWDispatchUDPSocket *v7; // x20
  ssl_st *ssl; // x0
  h2_stream_ctx_t *contextList; // x0
  h2_stream_ctx_t *var0; // x21

  -[DLWHTTPSession setClosed:](self, "setClosed:", 1);
  -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 0);
  currentWrite = self->currentWrite;
  self->currentWrite = 0;
  objc_release(currentWrite);
  self->ack.offset = 0;
  self->ack.length = 0;
  self->lastError = 0;
  -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
  -[NSMutableArray removeAllObjects](self->ackQueue, "removeAllObjects");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session flushTimer](self, "flushTimer"));
  -[DLWDispatchTimer stop](v4, "stop");
  objc_release(v4);
  -[DLWHTTP3Session setFlushTimer:](self, "setFlushTimer:", 0);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session adjustTimer](self, "adjustTimer"));
  -[DLWDispatchTimer stop](v5, "stop");
  objc_release(v5);
  -[DLWHTTP3Session setAdjustTimer:](self, "setAdjustTimer:", 0);
  if ( self->h3conn )
  {
    nghttp3_conn_del();
    self->h3conn = 0;
  }
  if ( self->conn )
  {
    -[DLWHTTP3Session sendCloseFrame](self, "sendCloseFrame");
    ngtcp2_conn_del(self->conn);
    self->conn = 0;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session socket](self, "socket"));
  objc_release(v6);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session socket](self, "socket"));
    -[DLWDispatchUDPSocket setDelegate:](v7, "setDelegate:", 0);
    objc_release(v7);
    -[DLWHTTP3Session setSocket:](self, "setSocket:", 0);
  }
  ssl = self->ssl;
  if ( ssl )
  {
    sub_10035B800(ssl);
    self->ssl = 0;
  }
  if ( self->sslCtx )
  {
    sub_10035A4A0();
    self->sslCtx = 0;
  }
  contextList = self->contextList;
  if ( contextList )
  {
    do
    {
      var0 = contextList->var0;
      free(contextList);
      contextList = var0;
    }
    while ( var0 );
    self->contextList = 0;
  }
  self->flags = 0;
}