// -[DLWQuicSocket closeWithError:] @ 0x100040c08
void __cdecl -[DLWQuicSocket closeWithError:](DLWQuicSocket *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 v5; // x1
  OS_dispatch_source *quicTimer; // x0
  OS_dispatch_source *v7; // x0
  ssl_st *ssl; // x0
  ssl_ctx_st *sslCtx; // x0
  OS_dispatch_source *readSource; // x0
  OS_dispatch_source *v11; // x0
  OS_dispatch_source *writeSource; // x0
  OS_dispatch_source *v13; // x0
  unsigned int flags; // w22
  id WeakRetained; // x21
  DLWQuicSocket *v16; // x0
  DLWQuicSocket *v17; // x22
  NSObject *delegateQueue; // x20
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v20; // [xsp+28h] [xbp-38h]
  id v21; // [xsp+30h] [xbp-30h]
  id v22; // [xsp+38h] [xbp-28h]

  v4 = objc_retain(a3);
  -[DLWQuicSocket endConnectTimeout](self, "endConnectTimeout");
  if ( self->currentRead )
    -[DLWQuicSocket endCurrentRead](self, "endCurrentRead");
  if ( self->currentWrite )
    -[DLWQuicSocket endCurrentWrite](self, "endCurrentWrite");
  -[NSMutableArray removeAllObjects](self->readQueue, "removeAllObjects");
  -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
  -[GCDAsyncSocketPreBuffer reset](self->preBuffer, "reset");
  self->lastError = 0;
  self->sslError = 0;
  quicTimer = self->quicTimer;
  if ( quicTimer )
  {
    dispatch_source_cancel((dispatch_source_t)quicTimer);
    v7 = self->quicTimer;
    self->quicTimer = 0;
    objc_release(v7);
  }
  if ( self->conn )
  {
    -[DLWQuicSocket sendCloseFrame](self, "sendCloseFrame");
    ngtcp2_conn_del(self->conn);
    self->conn = 0;
  }
  if ( self->path.local.addrlen )
  {
    free(self->path.local.addr);
    self->path.local.addr = 0;
    self->path.local.addrlen = 0;
  }
  if ( self->path.remote.addrlen )
  {
    free(self->path.remote.addr);
    self->path.remote.addr = 0;
    self->path.remote.addrlen = 0;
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
    sub_10035A4A0(sslCtx, v5);
    self->sslCtx = 0;
  }
  readSource = self->readSource;
  if ( readSource )
  {
    dispatch_source_cancel((dispatch_source_t)readSource);
    -[DLWQuicSocket resumeReadSource](self, "resumeReadSource");
    v11 = self->readSource;
    self->readSource = 0;
    objc_release(v11);
  }
  writeSource = self->writeSource;
  if ( writeSource )
  {
    dispatch_source_cancel((dispatch_source_t)writeSource);
    -[DLWQuicSocket resumeWriteSource](self, "resumeWriteSource");
    v13 = self->writeSource;
    self->writeSource = 0;
    objc_release(v13);
  }
  *(_QWORD *)&self->socket4FD = -1;
  flags = self->flags;
  self->socketFDBytesAvailable = 0;
  self->flags = 0;
  if ( (flags & 1) != 0 )
  {
    WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
    if ( (flags & 0x10000) != 0 )
      v16 = 0;
    else
      v16 = self;
    v17 = objc_retain(v16);
    if ( self->delegateQueue
      && (objc_opt_respondsToSelector(WeakRetained, "quicSocketDidDisconnect:withError:") & 1) != 0 )
    {
      delegateQueue = (NSObject *)self->delegateQueue;
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_100040E2C;
      block[3] = &unk_100718890;
      v20 = objc_retain(WeakRetained);
      v21 = objc_retain(v17);
      v22 = objc_retain(v4);
      dispatch_async(delegateQueue, block);
      objc_release(v22);
      objc_release(v21);
      objc_release(v20);
    }
    objc_release(v17);
    objc_release(WeakRetained);
  }
  objc_release(v4);
}
