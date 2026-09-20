// -[DLWHTTP2FrameCodec dealloc] @ 0x1000ec518
void __cdecl -[DLWHTTP2FrameCodec dealloc](DLWHTTP2FrameCodec *self, SEL a2)
{
  nghttp2_session *session; // x0
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  session = self->_session;
  if ( session )
  {
    nghttp2_session_del((__int64)session);
    self->_session = 0;
  }
  -[NSMutableDictionary removeAllObjects](self->_pendingHeaders, "removeAllObjects");
  -[NSMutableDictionary removeAllObjects](self->_pendingDataFrames, "removeAllObjects");
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWHTTP2FrameCodec;
  -[DLWHTTP2FrameCodec dealloc](&v4, "dealloc");
}
