// -[DLWHTTP2UpstreamConnection dealloc] @ 0x1000fbbd8
void __cdecl -[DLWHTTP2UpstreamConnection dealloc](DLWHTTP2UpstreamConnection *self, SEL a2)
{
  DLWHTTP2FrameCodec *codec; // x0
  DLWHTTP2H1Simulator *h1Simulator; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  codec = self->_codec;
  if ( codec )
    -[DLWHTTP2FrameCodec setDelegate:](codec, "setDelegate:", 0);
  h1Simulator = self->_h1Simulator;
  if ( h1Simulator )
    -[DLWHTTP2H1Simulator setDelegate:](h1Simulator, "setDelegate:", 0);
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWHTTP2UpstreamConnection;
  -[DLWHTTP2UpstreamBase dealloc](&v5, "dealloc");
}
