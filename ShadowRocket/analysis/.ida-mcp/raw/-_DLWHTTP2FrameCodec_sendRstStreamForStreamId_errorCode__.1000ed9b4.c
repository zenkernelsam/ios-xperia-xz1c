// -[DLWHTTP2FrameCodec sendRstStreamForStreamId:errorCode:] @ 0x1000ed9b4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2FrameCodec sendRstStreamForStreamId:errorCode:](
        DLWHTTP2FrameCodec *self,
        SEL a2,
        int a3,
        unsigned int a4)
{
  nghttp2_submit_rst_stream(self->_session, 0, *(_QWORD *)&a3, *(_QWORD *)&a4);
  -[DLWHTTP2FrameCodec sendSession](self, "sendSession");
}
