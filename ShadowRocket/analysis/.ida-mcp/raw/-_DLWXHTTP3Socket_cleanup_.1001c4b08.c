// -[DLWXHTTP3Socket cleanup] @ 0x1001c4b08
void __cdecl -[DLWXHTTP3Socket cleanup](DLWXHTTP3Socket *self, SEL a2)
{
  DLWXHTTPWritePacket *currentWrite; // x0
  DLWDispatchTimer *v4; // x20
  DLWDispatchTimer *v5; // x20
  DLWDispatchUDPSocket *v6; // x20
  DLWDispatchUDPSocket *v7; // x20
  DLWXHTTP3Socket *v8; // x20
  __int64 v9; // x1
  DLWXHTTP3Socket *v10; // x20
  ssl_st *ssl; // x0
  ssl_ctx_st *sslCtx; // x0
  objc_super v13; // [xsp+0h] [xbp-20h] BYREF

  v13.receiver = self;
  v13.super_class = (Class)&OBJC_CLASS___DLWXHTTP3Socket;
  -[DLWXHTTPSocket cleanup](&v13, "cleanup");
  -[DLWXHTTPSocket setHandshaked:](self, "setHandshaked:", 0);
  -[DLWXHTTP3Socket setH3Ready:](self, "setH3Ready:", 0);
  currentWrite = self->currentWrite;
  self->currentWrite = 0;
  objc_release(currentWrite);
  self->ack.offset = 0;
  self->ack.length = 0;
  self->lastError = 0;
  -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
  -[NSMutableArray removeAllObjects](self->ackQueue, "removeAllObjects");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket flushTimer](self, "flushTimer"));
  -[DLWDispatchTimer stop](v4, "stop");
  objc_release(v4);
  -[DLWXHTTP3Socket setFlushTimer:](self, "setFlushTimer:", 0);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket adjustTimer](self, "adjustTimer"));
  -[DLWDispatchTimer stop](v5, "stop");
  objc_release(v5);
  -[DLWXHTTP3Socket setAdjustTimer:](self, "setAdjustTimer:", 0);
  if ( self->h3conn )
  {
    nghttp3_conn_del();
    self->h3conn = 0;
  }
  if ( self->conn )
  {
    -[DLWXHTTP3Socket sendCloseFrame](self, "sendCloseFrame");
    ngtcp2_conn_del(self->conn);
    self->conn = 0;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket"));
  objc_release(v6);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket"));
    -[DLWDispatchUDPSocket setDelegate:](v7, "setDelegate:", 0);
    objc_release(v7);
    -[DLWXHTTP3Socket setSocket:](self, "setSocket:", 0);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket downloadSocket](self, "downloadSocket"));
  objc_release(v8);
  if ( v8 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket downloadSocket](self, "downloadSocket"));
    -[DLWXHTTP3Socket setParentSocket:](v10, "setParentSocket:", 0);
    -[DLWXHTTP3Socket setDownloadSocket:](self, "setDownloadSocket:", 0);
    -[DLWXHTTP3Socket cleanup](v10, "cleanup");
    objc_release(v10);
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
  self->flags = 0;
}
