// -[DLWHTTP2UpstreamBase dealloc] @ 0x10007ff80
void __cdecl -[DLWHTTP2UpstreamBase dealloc](DLWHTTP2UpstreamBase *self, SEL a2)
{
  DLWChainSocket *socket; // x0
  DLWBackend *backend; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  socket = self->_socket;
  if ( socket )
    -[DLWChainSocket setDelegate:](socket, "setDelegate:", 0);
  backend = self->_backend;
  if ( backend )
    -[DLWBackend setDelegate:](backend, "setDelegate:", 0);
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWHTTP2UpstreamBase;
  -[DLWHTTP2UpstreamBase dealloc](&v5, "dealloc");
}
