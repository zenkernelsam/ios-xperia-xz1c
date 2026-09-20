// -[DLWHTTP2UpstreamConnection disconnect] @ 0x1000fbee4
void __cdecl -[DLWHTTP2UpstreamConnection disconnect](DLWHTTP2UpstreamConnection *self, SEL a2)
{
  DLWHTTP2H1Simulator *h1Simulator; // x0
  DLWHTTP2H1Simulator *v4; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  -[DLWHTTP2UpstreamConnection setState:](self, "setState:", 5);
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWHTTP2UpstreamConnection;
  -[DLWHTTP2UpstreamBase disconnect](&v5, "disconnect");
  h1Simulator = self->_h1Simulator;
  if ( h1Simulator )
  {
    -[DLWHTTP2H1Simulator setDelegate:](h1Simulator, "setDelegate:", 0);
    -[DLWHTTP2H1Simulator disconnect](self->_h1Simulator, "disconnect");
    v4 = self->_h1Simulator;
    self->_h1Simulator = 0;
    objc_release(v4);
  }
}
