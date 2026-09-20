// -[DLWHTTP2FrameCodec sendServerSettingsWithMaxStreams:initialWindowSize:] @ 0x1000eda0c
void __cdecl -[DLWHTTP2FrameCodec sendServerSettingsWithMaxStreams:initialWindowSize:](
        DLWHTTP2FrameCodec *self,
        SEL a2,
        unsigned __int64 a3,
        int a4)
{
  _DWORD v5[4]; // [xsp+8h] [xbp-28h] BYREF

  v5[0] = 3;
  v5[1] = a3;
  v5[2] = 4;
  v5[3] = a4;
  nghttp2_submit_settings(self->_session, 0, v5, 2);
  -[DLWHTTP2FrameCodec sendSession](self, "sendSession");
}
