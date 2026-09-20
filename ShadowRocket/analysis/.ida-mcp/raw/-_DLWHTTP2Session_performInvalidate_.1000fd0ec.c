// -[DLWHTTP2Session performInvalidate] @ 0x1000fd0ec size=0x160
void __cdecl -[DLWHTTP2Session performInvalidate](DLWHTTP2Session *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  DLWChainSocket *v4; // x20
  DLWChainSocket *v5; // x20
  __int64 v6; // x1
  h2_buf_t *bufferList; // x20
  h2_buf_t *var0; // x22
  char *var2; // x0
  h2_stream_ctx_t *contextList; // x0
  h2_stream_ctx_t *v11; // x21
  objc_super v12; // [xsp+0h] [xbp-30h] BYREF

  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWHTTP2Session;
  -[DLWMuxSession performInvalidate](&v12, "performInvalidate");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Session pingTimer](self, "pingTimer"));
  -[DLWDispatchTimer stop](v3, "stop");
  objc_release(v3);
  -[DLWHTTP2Session setPingTimer:](self, "setPingTimer:", 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Session socket](self, "socket"));
  objc_release(v4);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Session socket](self, "socket"));
    -[DLWHTTP2Session setSocket:](self, "setSocket:", 0);
    -[DLWChainSocket setDelegate:](v5, "setDelegate:", 0);
    -[DLWChainSocket teardown](v5, "teardown");
    objc_release(v5);
  }
  if ( self->session )
  {
    -[DLWHTTPSession setClosed:](self, "setClosed:", 1);
    nghttp2_session_terminate_session((int)self->session, -534);
    nghttp2_session_send(self->session, v6);
    nghttp2_session_del(self->session);
    self->session = 0;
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
  contextList = self->contextList;
  if ( contextList )
  {
    do
    {
      v11 = contextList->var0;
      free(contextList);
      contextList = v11;
    }
    while ( v11 );
    self->contextList = 0;
  }
}