// -[DLWHTTP2Session muxSessionDidHandshake] @ 0x1000fe850 size=0x154
void __cdecl -[DLWHTTP2Session muxSessionDidHandshake](DLWHTTP2Session *self, SEL a2)
{
  __int64 v3; // x1
  DLWMuxSessionDelegate *v4; // x20
  void *v5; // [xsp+8h] [xbp-48h] BYREF
  _OWORD v6[2]; // [xsp+10h] [xbp-40h] BYREF

  -[DLWMuxSession setConnected:](self, "setConnected:", 1);
  nghttp2_session_callbacks_new(&v5, v3);
  nghttp2_session_callbacks_set_on_header_callback(v5, sub_1000FE9A4);
  nghttp2_session_callbacks_set_on_data_chunk_recv_callback(v5, sub_1000FEC00);
  nghttp2_session_callbacks_set_on_stream_close_callback(v5, sub_1000FED00);
  nghttp2_session_callbacks_set_send_callback(v5, sub_1000FEE50);
  nghttp2_session_callbacks_set_send_data_callback(v5, sub_1000FEED8);
  nghttp2_session_callbacks_set_error_callback2(v5, sub_1000FF2F0);
  nghttp2_session_client_new(&self->session, v5, self);
  nghttp2_session_callbacks_del(v5);
  v6[0] = xmmword_10055F470;
  v6[1] = xmmword_10055F480;
  nghttp2_submit_settings(self->session, 0, v6, 4);
  nghttp2_submit_window_update(self->session, 0, 0, 0x400000);
  -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
  -[DLWHTTP2Session startPingTimer](self, "startPingTimer");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  -[DLWMuxSessionDelegate muxSessionDidHandshake:](v4, "muxSessionDidHandshake:", self);
  objc_release(v4);
}