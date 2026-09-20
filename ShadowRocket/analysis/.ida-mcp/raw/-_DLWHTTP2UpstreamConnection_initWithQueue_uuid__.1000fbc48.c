// -[DLWHTTP2UpstreamConnection initWithQueue:uuid:] @ 0x1000fbc48
DLWHTTP2UpstreamConnection *__cdecl -[DLWHTTP2UpstreamConnection initWithQueue:uuid:](
        DLWHTTP2UpstreamConnection *self,
        SEL a2,
        id a3,
        id a4)
{
  DLWHTTP2UpstreamConnection *v4; // x19
  DLWHTTP2FrameCodec *v5; // x0
  DLWHTTP2FrameCodec *codec; // x8
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWHTTP2UpstreamConnection;
  v4 = -[DLWHTTP2UpstreamBase initWithQueue:uuid:](&v8, "initWithQueue:uuid:", a3, a4);
  if ( v4 )
  {
    v5 = -[DLWHTTP2FrameCodec initWithIsServer:delegate:](
           objc_alloc(&OBJC_CLASS___DLWHTTP2FrameCodec),
           "initWithIsServer:delegate:",
           0,
           v4);
    codec = v4->_codec;
    v4->_codec = v5;
    objc_release(codec);
    v4->_state = 0;
    v4->_protocolType = 0;
    v4->_nextStreamId = 1;
    v4->_needsConnectionPreface = 1;
  }
  return v4;
}
