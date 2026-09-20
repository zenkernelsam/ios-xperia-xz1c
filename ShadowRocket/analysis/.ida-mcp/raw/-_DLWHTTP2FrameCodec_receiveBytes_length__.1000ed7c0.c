// -[DLWHTTP2FrameCodec receiveBytes:length:] @ 0x1000ed7c0
bool __cdecl -[DLWHTTP2FrameCodec receiveBytes:length:](
        DLWHTTP2FrameCodec *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4)
{
  __int64 v5; // x20

  v5 = nghttp2_session_mem_recv2((__int64)self->_session, (char *)a3, a4);
  if ( (v5 & 0x8000000000000000LL) == 0 )
    -[DLWHTTP2FrameCodec sendSession](self, "sendSession");
  return v5 >= 0;
}
