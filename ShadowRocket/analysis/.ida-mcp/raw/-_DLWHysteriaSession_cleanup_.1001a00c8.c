// -[DLWHysteriaSession cleanup] @ 0x1001a00c8 size=0x584
void __cdecl -[DLWHysteriaSession cleanup](DLWHysteriaSession *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21
  GCDAsyncSocketPreBuffer *readBuffer; // x0
  DLWDispatchTimer *v6; // x20
  DLWDispatchTimer *v7; // x20
  DLWDispatchTimer *v8; // x20
  DLWDispatchTimer *v9; // x20
  NSData *pendingDatagram; // x0
  ssl_st *ssl; // x0
  DLWHysteriaWritePacket *currentWrite; // x8
  __int64 streamId; // x2
  DLWLogger *v14; // x20
  NSString *v15; // x21
  NSMutableDictionary *v16; // x20
  void *v17; // x0
  void *v18; // x21
  __int64 v19; // x25
  void *i; // x24
  void *v21; // x0
  NSMutableArray *v22; // x20
  void *v23; // x0
  void *v24; // x21
  __int64 v25; // x24
  void *j; // x26
  __int64 v27; // x2
  DLWHysteriaWritePacket *v28; // x0
  NSMutableDictionary *v29; // x20
  NSMutableDictionary *v30; // x20
  DLWLogger *v31; // x20
  NSString *v32; // x19
  objc_super v33; // [xsp+20h] [xbp-210h] BYREF
  __int128 v34; // [xsp+30h] [xbp-200h] BYREF
  __int128 v35; // [xsp+40h] [xbp-1F0h]
  __int128 v36; // [xsp+50h] [xbp-1E0h]
  __int128 v37; // [xsp+60h] [xbp-1D0h]
  objc_super v38; // [xsp+70h] [xbp-1C0h] BYREF
  __int128 v39; // [xsp+80h] [xbp-1B0h] BYREF
  __int128 v40; // [xsp+90h] [xbp-1A0h]
  __int128 v41; // [xsp+A0h] [xbp-190h]
  __int128 v42; // [xsp+B0h] [xbp-180h]
  objc_super v43; // [xsp+C0h] [xbp-170h] BYREF
  _BYTE v44[128]; // [xsp+D0h] [xbp-160h] BYREF
  _BYTE v45[128]; // [xsp+150h] [xbp-E0h] BYREF

  if ( (self->flags & 0x80000) == 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v3,
        "log:format:",
        3,
        CFSTR("hysteria session <%@> cleanup stream count <%ld>"),
        v4,
        -[NSMutableArray count](self->writeQueue, "count"));
      objc_release(v4);
      objc_release(v3);
    }
    readBuffer = self->readBuffer;
    if ( readBuffer )
      -[GCDAsyncSocketPreBuffer reset](readBuffer, "reset");
    self->acked.offset = 0;
    self->acked.sent = 0;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession flushTimer](self, "flushTimer"));
    -[DLWDispatchTimer stop](v6, "stop");
    objc_release(v6);
    -[DLWHysteriaSession setFlushTimer:](self, "setFlushTimer:", 0);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession adjustTimer](self, "adjustTimer"));
    -[DLWDispatchTimer stop](v7, "stop");
    objc_release(v7);
    -[DLWHysteriaSession setAdjustTimer:](self, "setAdjustTimer:", 0);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession hopTimer](self, "hopTimer"));
    -[DLWDispatchTimer stop](v8, "stop");
    objc_release(v8);
    -[DLWHysteriaSession setHopTimer:](self, "setHopTimer:", 0);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession handshakeTimer](self, "handshakeTimer"));
    -[DLWDispatchTimer stop](v9, "stop");
    objc_release(v9);
    -[DLWHysteriaSession setHandshakeTimer:](self, "setHandshakeTimer:", 0);
    if ( self->h3conn )
    {
      nghttp3_conn_del();
      self->h3conn = 0;
    }
    if ( self->conn )
    {
      -[DLWHysteriaSession sendCloseFrame](self, "sendCloseFrame");
      ngtcp2_conn_del(self->conn);
      self->conn = 0;
    }
    pendingDatagram = self->pendingDatagram;
    self->pendingDatagram = 0;
    objc_release(pendingDatagram);
    -[NSMutableIndexSet removeAllIndexes](self->deferredCloseStreamIds, "removeAllIndexes");
    -[DLWHysteriaSession setSocket:](self, "setSocket:", 0);
    -[DLWHysteriaSession setPrevSocket:](self, "setPrevSocket:", 0);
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
    currentWrite = self->currentWrite;
    if ( currentWrite )
    {
      streamId = currentWrite->streamId;
      v43.receiver = self;
      v43.super_class = (Class)&OBJC_CLASS___DLWHysteriaSession;
      -[DLWMuxWindowSession notifyDidCloseWithStreamId:](&v43, "notifyDidCloseWithStreamId:", streamId);
      if ( byte_100804E10 == 1 )
      {
        v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v14,
          "log:format:",
          3,
          CFSTR("hysteria session <%@> cleanup current stream <%d>"),
          v15,
          self->currentWrite->streamId);
        objc_release(v15);
        objc_release(v14);
      }
    }
    v41 = 0u;
    v42 = 0u;
    v39 = 0u;
    v40 = 0u;
    v16 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession map](self, "map"));
    v17 = -[NSMutableDictionary countByEnumeratingWithState:objects:count:](
            v16,
            "countByEnumeratingWithState:objects:count:",
            &v39,
            v45,
            16);
    if ( v17 )
    {
      v18 = v17;
      v19 = *(_QWORD *)v40;
      do
      {
        for ( i = 0; i != v18; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v40 != v19 )
            objc_enumerationMutation(v16);
          v21 = objc_msgSend(*(id *)(*((_QWORD *)&v39 + 1) + 8LL * (_QWORD)i), "unsignedIntValue");
          v38.receiver = self;
          v38.super_class = (Class)&OBJC_CLASS___DLWHysteriaSession;
          -[DLWMuxWindowSession notifyDidCloseWithStreamId:](&v38, "notifyDidCloseWithStreamId:", v21);
        }
        v18 = -[NSMutableDictionary countByEnumeratingWithState:objects:count:](
                v16,
                "countByEnumeratingWithState:objects:count:",
                &v39,
                v45,
                16);
      }
      while ( v18 );
    }
    objc_release(v16);
    if ( (self->flags & 0x100020) != 0 )
    {
      v36 = 0u;
      v37 = 0u;
      v34 = 0u;
      v35 = 0u;
      v22 = objc_retain(self->writeQueue);
      v23 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
              v22,
              "countByEnumeratingWithState:objects:count:",
              &v34,
              v44,
              16);
      if ( v23 )
      {
        v24 = v23;
        v25 = *(_QWORD *)v35;
        do
        {
          for ( j = 0; j != v24; j = (char *)j + 1 )
          {
            if ( *(_QWORD *)v35 != v25 )
              objc_enumerationMutation(v22);
            v27 = *(unsigned int *)(*(_QWORD *)(*((_QWORD *)&v34 + 1) + 8LL * (_QWORD)j) + 24LL);
            v33.receiver = self;
            v33.super_class = (Class)&OBJC_CLASS___DLWHysteriaSession;
            -[DLWMuxWindowSession notifyDidCloseWithStreamId:](&v33, "notifyDidCloseWithStreamId:", v27);
          }
          v24 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
                  v22,
                  "countByEnumeratingWithState:objects:count:",
                  &v34,
                  v44,
                  16);
        }
        while ( v24 );
      }
      objc_release(v22);
      -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
    }
    -[NSMutableArray removeAllObjects](self->ackQueue, "removeAllObjects");
    v28 = self->currentWrite;
    self->currentWrite = 0;
    objc_release(v28);
    v29 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession map](self, "map"));
    -[NSMutableDictionary removeAllObjects](v29, "removeAllObjects");
    objc_release(v29);
    v30 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession smap](self, "smap"));
    -[NSMutableDictionary removeAllObjects](v30, "removeAllObjects");
    objc_release(v30);
    self->flags &= 0x650u;
    -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 0);
    self->flags |= 0x80000u;
    if ( byte_100804E10 == 1 )
    {
      v31 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v32 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v31, "log:format:", 3, CFSTR("hysteria session <%@> cleanup done"), v32);
      objc_release(v32);
      objc_release(v31);
    }
  }
}