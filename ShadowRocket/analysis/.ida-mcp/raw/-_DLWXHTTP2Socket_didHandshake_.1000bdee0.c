// -[DLWXHTTP2Socket didHandshake] @ 0x1000bdee0
void __cdecl -[DLWXHTTP2Socket didHandshake](DLWXHTTP2Socket *self, SEL a2)
{
  DLWXHTTP2Socket *v3; // x19
  void *v4; // [xsp+8h] [xbp-48h] BYREF
  _OWORD v5[2]; // [xsp+10h] [xbp-40h] BYREF

  nghttp2_session_callbacks_new(&v4);
  nghttp2_session_callbacks_set_on_header_callback((__int64)v4, (__int64)sub_1000BD598);
  nghttp2_session_callbacks_set_on_data_chunk_recv_callback((__int64)v4, (__int64)sub_1000BD7A8);
  nghttp2_session_callbacks_set_on_stream_close_callback((__int64)v4, (__int64)sub_1000BD95C);
  nghttp2_session_callbacks_set_send_callback(v4, (__int64)sub_1000BE06C);
  nghttp2_session_callbacks_set_send_data_callback((__int64)v4, (__int64)sub_1000BE0EC);
  nghttp2_session_callbacks_set_on_frame_send_callback((__int64)v4, (__int64)sub_1000BE490);
  nghttp2_session_callbacks_set_error_callback2((__int64)v4, (__int64)sub_1000BE58C);
  nghttp2_session_client_new(&self->h2session, (__int64)v4, (__int64)self);
  nghttp2_session_callbacks_del(v4);
  v5[0] = xmmword_10055F470;
  v5[1] = xmmword_10055F480;
  nghttp2_submit_settings(self->h2session, 0, v5, 4);
  nghttp2_submit_window_update(self->h2session, 0, 0, 0x400000);
  -[DLWXHTTP2Socket setH2Ready:](self, "setH2Ready:", 1);
  -[DLWXHTTP2Socket startPingTimer](self, "startPingTimer");
  -[DLWXHTTP2Socket flushEgress](self, "flushEgress");
  -[DLWXHTTP2Socket continueRead](self, "continueRead");
  if ( -[DLWXHTTP2Socket downloadSide](self, "downloadSide") )
  {
    -[DLWXHTTPSocket setHandshaked:](self, "setHandshaked:", 1);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket parentSocket](self, "parentSocket"));
    -[DLWXHTTP2Socket maybeHandshakeQueueStreams](v3, "maybeHandshakeQueueStreams");
    objc_release(v3);
  }
  else
  {
    -[DLWXHTTP2Socket maybeHandshakeQueueStreams](self, "maybeHandshakeQueueStreams");
  }
}
