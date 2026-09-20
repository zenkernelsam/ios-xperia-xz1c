// -[DLWHTTP2FrameCodec sendSession] @ 0x1000ed754 size=0x8
void __cdecl -[DLWHTTP2FrameCodec sendSession](DLWHTTP2FrameCodec *self, SEL a2)
{
  nghttp2_session_send(self->_session, a2);
}