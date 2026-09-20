// -[DLWHTTP2FrameCodec sendWindowUpdateForStreamId:increment:] @ 0x1000ed9e0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2FrameCodec sendWindowUpdateForStreamId:increment:](
        DLWHTTP2FrameCodec *self,
        SEL a2,
        int a3,
        int a4)
{
  nghttp2_submit_window_update(self->_session, 0, *(_QWORD *)&a3, *(_QWORD *)&a4);
  -[DLWHTTP2FrameCodec sendSession](self, "sendSession");
}
