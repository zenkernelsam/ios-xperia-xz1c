// -[GCDAsyncSocket closeWithError:] @ 0x100215d20
void __cdecl -[GCDAsyncSocket closeWithError:](GCDAsyncSocket *self, SEL a2, id a3)
{
  id v4; // x19
  GCDSSLFragment *fragment; // x0
  GCDAsyncSocketPreBuffer *sslPreBuffer; // x0
  OS_dispatch_source *accept4Source; // x0
  OS_dispatch_source *v8; // x0
  OS_dispatch_source *accept6Source; // x0
  OS_dispatch_source *v10; // x0
  OS_dispatch_source *acceptUNSource; // x0
  OS_dispatch_source *v12; // x0
  OS_dispatch_source *readSource; // x0
  OS_dispatch_source *v14; // x0
  OS_dispatch_source *writeSource; // x0
  OS_dispatch_source *v16; // x0
  unsigned int flags; // w22
  id WeakRetained; // x21
  GCDAsyncSocket *v19; // x0
  GCDAsyncSocket *v20; // x22
  NSObject *delegateQueue; // x20
  int socket4FD; // w0
  int socket6FD; // w0
  int socketUN; // w0
  NSString *v25; // x21
  NSURL *socketUrl; // x0
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v28; // [xsp+28h] [xbp-38h]
  id v29; // [xsp+30h] [xbp-30h]
  id v30; // [xsp+38h] [xbp-28h]

  v4 = objc_retain(a3);
  -[GCDAsyncSocket endConnectTimeout](self, "endConnectTimeout");
  fragment = self->fragment;
  self->fragment = 0;
  objc_release(fragment);
  if ( self->currentRead )
    -[GCDAsyncSocket endCurrentRead](self, "endCurrentRead");
  if ( self->currentWrite )
    -[GCDAsyncSocket endCurrentWrite](self, "endCurrentWrite");
  -[NSMutableArray removeAllObjects](self->readQueue, "removeAllObjects");
  -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
  -[GCDAsyncSocketPreBuffer reset](self->preBuffer, "reset");
  sslPreBuffer = self->sslPreBuffer;
  if ( sslPreBuffer )
    -[GCDAsyncSocketPreBuffer reset](sslPreBuffer, "reset");
  *(_QWORD *)&self->sslErrCode = 0;
  -[GCDAsyncSocket ssl_close](self, "ssl_close");
  -[GCDAsyncSocket openssl_close](self, "openssl_close");
  accept4Source = self->accept4Source;
  if ( accept4Source )
  {
    dispatch_source_cancel((dispatch_source_t)accept4Source);
    v8 = self->accept4Source;
    self->accept4Source = 0;
    objc_release(v8);
    accept6Source = self->accept6Source;
    if ( !accept6Source )
      goto LABEL_12;
    goto LABEL_11;
  }
  accept6Source = self->accept6Source;
  if ( accept6Source )
  {
LABEL_11:
    dispatch_source_cancel((dispatch_source_t)accept6Source);
    v10 = self->accept6Source;
    self->accept6Source = 0;
    objc_release(v10);
LABEL_12:
    acceptUNSource = self->acceptUNSource;
    if ( acceptUNSource )
    {
      dispatch_source_cancel((dispatch_source_t)acceptUNSource);
      v12 = self->acceptUNSource;
      self->acceptUNSource = 0;
      objc_release(v12);
    }
    readSource = self->readSource;
    if ( readSource )
    {
      dispatch_source_cancel((dispatch_source_t)readSource);
      -[GCDAsyncSocket resumeReadSource](self, "resumeReadSource");
      v14 = self->readSource;
      self->readSource = 0;
      objc_release(v14);
    }
    writeSource = self->writeSource;
    if ( writeSource )
    {
      dispatch_source_cancel((dispatch_source_t)writeSource);
      -[GCDAsyncSocket resumeWriteSource](self, "resumeWriteSource");
      v16 = self->writeSource;
      self->writeSource = 0;
      objc_release(v16);
    }
    *(_QWORD *)&self->socket4FD = -1;
    self->socketUN = -1;
    goto LABEL_19;
  }
  if ( self->acceptUNSource || self->readSource || self->writeSource )
    goto LABEL_12;
  socket4FD = self->socket4FD;
  if ( socket4FD != -1 )
  {
    if ( (self->config & 0x10) != 0 )
    {
      disconnectx(socket4FD, 0, 0);
      socket4FD = self->socket4FD;
    }
    close(socket4FD);
    self->socket4FD = -1;
  }
  socket6FD = self->socket6FD;
  if ( socket6FD != -1 )
  {
    if ( (self->config & 0x10) != 0 )
    {
      disconnectx(socket6FD, 0, 0);
      socket6FD = self->socket6FD;
    }
    close(socket6FD);
    self->socket6FD = -1;
  }
  socketUN = self->socketUN;
  if ( socketUN != -1 )
  {
    close(socketUN);
    self->socketUN = -1;
    v25 = objc_retainAutoreleasedReturnValue(-[NSURL path](self->socketUrl, "path"));
    unlink(-[NSString fileSystemRepresentation](objc_retainAutorelease(v25), "fileSystemRepresentation"));
    objc_release(v25);
    socketUrl = self->socketUrl;
    self->socketUrl = 0;
    objc_release(socketUrl);
  }
LABEL_19:
  flags = self->flags;
  self->socketFDBytesAvailable = 0;
  self->flags = 0;
  self->sslWriteCachedLength = 0;
  if ( (flags & 1) != 0 )
  {
    WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
    if ( (flags & 0x10000) != 0 )
      v19 = 0;
    else
      v19 = self;
    v20 = objc_retain(v19);
    if ( self->delegateQueue
      && (unsigned int)objc_msgSend(WeakRetained, "respondsToSelector:", "socketDidDisconnect:withError:") )
    {
      delegateQueue = (NSObject *)self->delegateQueue;
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_10021600C;
      block[3] = &unk_100718890;
      v28 = objc_retain(WeakRetained);
      v29 = objc_retain(v20);
      v30 = objc_retain(v4);
      dispatch_async(delegateQueue, block);
      objc_release(v30);
      objc_release(v29);
      objc_release(v28);
    }
    objc_release(v20);
    objc_release(WeakRetained);
  }
  objc_release(v4);
}
