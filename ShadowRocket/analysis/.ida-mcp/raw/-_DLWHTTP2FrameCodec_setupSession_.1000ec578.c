// -[DLWHTTP2FrameCodec setupSession] @ 0x1000ec578 size=0xb8
void __cdecl -[DLWHTTP2FrameCodec setupSession](DLWHTTP2FrameCodec *self, SEL a2)
{
  nghttp2_session **p_session; // x0
  void *v4; // [xsp+8h] [xbp-18h] BYREF

  nghttp2_session_callbacks_new(&v4, a2);
  nghttp2_session_callbacks_set_send_callback(v4, sub_1000EC630);
  nghttp2_session_callbacks_set_on_frame_recv_callback(v4, sub_1000EC6D4);
  nghttp2_session_callbacks_set_on_data_chunk_recv_callback(v4, sub_1000EC7B8);
  nghttp2_session_callbacks_set_on_stream_close_callback(v4, sub_1000EC8A4);
  nghttp2_session_callbacks_set_on_begin_headers_callback(v4, sub_1000ECA44);
  nghttp2_session_callbacks_set_on_header_callback(v4, sub_1000ECAE8);
  p_session = &self->_session;
  if ( self->_isServer )
    nghttp2_session_server_new(p_session, v4, self);
  else
    nghttp2_session_client_new(p_session, v4, self);
  nghttp2_session_callbacks_del(v4);
}