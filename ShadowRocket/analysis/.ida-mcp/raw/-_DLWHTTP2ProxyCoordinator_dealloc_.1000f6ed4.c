// -[DLWHTTP2ProxyCoordinator dealloc] @ 0x1000f6ed4
void __cdecl -[DLWHTTP2ProxyCoordinator dealloc](DLWHTTP2ProxyCoordinator *self, SEL a2)
{
  DLWHTTP2UpstreamConnection *upstreamConnection; // x0
  DLWHTTP2UpstreamConnection *v4; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  upstreamConnection = self->_upstreamConnection;
  if ( upstreamConnection )
  {
    -[DLWHTTP2UpstreamConnection setDelegate:](upstreamConnection, "setDelegate:", 0);
    -[DLWHTTP2UpstreamConnection disconnect](self->_upstreamConnection, "disconnect");
    v4 = self->_upstreamConnection;
    self->_upstreamConnection = 0;
    objc_release(v4);
  }
  -[DLWHTTP2ProxyCoordinator setIsConnected:](self, "setIsConnected:", 0);
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWHTTP2ProxyCoordinator;
  -[DLWHTTP2ProxyCoordinator dealloc](&v5, "dealloc");
}
