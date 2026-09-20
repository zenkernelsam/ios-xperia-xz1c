// -[DLWXHTTP2Socket cleanup] @ 0x1000bdbf0
void __cdecl -[DLWXHTTP2Socket cleanup](DLWXHTTP2Socket *self, SEL a2)
{
  DLWXHTTP2Socket *v3; // x20
  DLWXHTTP2Socket *v4; // x20
  DLWDispatchTimer *v5; // x20
  DLWChainSocket *v6; // x20
  DLWChainSocket *v7; // x20
  nghttp2_session *h2session; // x0
  xhttp_h2_buf_t *bufferList; // x20
  xhttp_h2_buf_t *var0; // x22
  char *var2; // x0
  objc_super v12; // [xsp+0h] [xbp-30h] BYREF

  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWXHTTP2Socket;
  -[DLWXHTTPSocket cleanup](&v12, "cleanup");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket downloadSocket](self, "downloadSocket"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket downloadSocket](self, "downloadSocket"));
    -[DLWXHTTP2Socket setParentSocket:](v4, "setParentSocket:", 0);
    -[DLWXHTTP2Socket setDownloadSocket:](self, "setDownloadSocket:", 0);
    -[DLWXHTTP2Socket cleanup](v4, "cleanup");
    objc_release(v4);
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket pingTimer](self, "pingTimer"));
  -[DLWDispatchTimer stop](v5, "stop");
  objc_release(v5);
  -[DLWXHTTP2Socket setPingTimer:](self, "setPingTimer:", 0);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket socket](self, "socket"));
  objc_release(v6);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket socket](self, "socket"));
    -[DLWXHTTP2Socket setSocket:](self, "setSocket:", 0);
    -[DLWChainSocket setDelegate:](v7, "setDelegate:", 0);
    -[DLWChainSocket teardown](v7, "teardown");
    objc_release(v7);
  }
  h2session = self->h2session;
  if ( h2session )
  {
    nghttp2_session_terminate_session((__int64)h2session, -534);
    nghttp2_session_send(self->h2session);
    nghttp2_session_del((__int64)self->h2session);
    self->h2session = 0;
  }
  bufferList = self->bufferList;
  if ( bufferList )
  {
    do
    {
      var0 = bufferList->var0;
      var2 = bufferList->var2;
      if ( var2 )
        free(var2);
      free(bufferList);
      bufferList = var0;
    }
    while ( var0 );
    self->bufferList = 0;
  }
}
