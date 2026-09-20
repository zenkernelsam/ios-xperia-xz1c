// -[DLWTUICSession cleanup] @ 0x100098bb0 size=0x2a0
void __cdecl -[DLWTUICSession cleanup](DLWTUICSession *self, SEL a2)
{
  GCDAsyncSocketPreBuffer *readBuffer; // x0
  DLWDispatchTimer *v4; // x20
  DLWDispatchTimer *v5; // x20
  DLWDispatchTimer *v6; // x20
  DLWDispatchTimer *v7; // x20
  ssl_st *ssl; // x0
  tuic_stream_ctx_t *head; // x20
  tuic_stream_ctx_t *var0; // x25
  __int64 var2; // x2
  NSMutableArray *writeQueue; // x0
  DLWTUICWritePacket *currentWrite; // x0
  NSMutableDictionary *v14; // x20
  NSMutableDictionary *v15; // x20
  objc_super v16; // [xsp+0h] [xbp-50h] BYREF

  if ( (self->flags & 0x1000) == 0 )
  {
    readBuffer = self->readBuffer;
    if ( readBuffer )
      -[GCDAsyncSocketPreBuffer reset](readBuffer, "reset");
    if ( self->conn )
    {
      -[DLWTUICSession sendCloseFrame](self, "sendCloseFrame");
      ngtcp2_conn_del(self->conn);
      self->conn = 0;
    }
    -[DLWTUICSession setSocket:](self, "setSocket:", 0);
    -[DLWTUICSession setPreSocket:](self, "setPreSocket:", 0);
    -[DLWTUICSession setAuthenticateStreamId:](self, "setAuthenticateStreamId:", -1);
    self->acked.offset = 0;
    self->acked.sent = 0;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession flushTimer](self, "flushTimer"));
    -[DLWDispatchTimer stop](v4, "stop");
    objc_release(v4);
    -[DLWTUICSession setFlushTimer:](self, "setFlushTimer:", 0);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession adjustTimer](self, "adjustTimer"));
    -[DLWDispatchTimer stop](v5, "stop");
    objc_release(v5);
    -[DLWTUICSession setAdjustTimer:](self, "setAdjustTimer:", 0);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession hopTimer](self, "hopTimer"));
    -[DLWDispatchTimer stop](v6, "stop");
    objc_release(v6);
    -[DLWTUICSession setHopTimer:](self, "setHopTimer:", 0);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession heartbeatTimer](self, "heartbeatTimer"));
    -[DLWDispatchTimer stop](v7, "stop");
    objc_release(v7);
    -[DLWTUICSession setHeartbeatTimer:](self, "setHeartbeatTimer:", 0);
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
    head = self->head;
    if ( head )
    {
      do
      {
        var0 = head->var0;
        var2 = head->var2;
        v16.receiver = self;
        v16.super_class = (Class)&OBJC_CLASS___DLWTUICSession;
        -[DLWMuxWindowSession notifyDidCloseWithStreamId:](&v16, "notifyDidCloseWithStreamId:", var2);
        free(head);
        head = var0;
      }
      while ( var0 );
      self->head = 0;
    }
    writeQueue = self->writeQueue;
    if ( (self->flags & 0x2800) != 0 )
    {
      -[NSMutableArray removeAllObjects](writeQueue, "removeAllObjects");
    }
    else if ( -[NSMutableArray count](writeQueue, "count") )
    {
      -[NSMutableArray removeObjectsUsingBlock:](self->writeQueue, "removeObjectsUsingBlock:", &stru_10071A5C0);
    }
    -[NSMutableArray removeAllObjects](self->ackQueue, "removeAllObjects");
    currentWrite = self->currentWrite;
    self->currentWrite = 0;
    objc_release(currentWrite);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession map](self, "map"));
    -[NSMutableDictionary removeAllObjects](v14, "removeAllObjects");
    objc_release(v14);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession smap](self, "smap"));
    -[NSMutableDictionary removeAllObjects](v15, "removeAllObjects");
    objc_release(v15);
    self->flags = 4096;
    -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 0);
  }
}