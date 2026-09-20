// -[DLWTailscaleSocket setupHTTP2Session] @ 0x1001337c4 size=0x1f0
bool __cdecl -[DLWTailscaleSocket setupHTTP2Session](DLWTailscaleSocket *self, SEL a2)
{
  _BOOL4 v2; // w20
  const __CFString *v4; // x2
  __int64 v5; // x20
  DLWLogger *v6; // x21
  __int64 v8; // x0
  __int64 v9; // x21
  DLWLogger *v10; // x22
  void *v11; // [xsp+8h] [xbp-38h] BYREF
  __int64 v12; // [xsp+10h] [xbp-30h] BYREF

  if ( self->_h2Session )
  {
    LOBYTE(v2) = 1;
    return v2;
  }
  v11 = 0;
  if ( (unsigned int)nghttp2_session_callbacks_new(&v11, a2) )
  {
    v4 = CFSTR("nghttp2 callbacks allocation failed");
LABEL_9:
    -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", v4);
    LOBYTE(v2) = 0;
    return v2;
  }
  nghttp2_session_callbacks_set_on_header_callback(v11, sub_1001339B4);
  nghttp2_session_callbacks_set_on_data_chunk_recv_callback(v11, sub_100133ABC);
  nghttp2_session_callbacks_set_on_stream_close_callback(v11, sub_100133B64);
  v5 = nghttp2_session_client_new(&self->_h2Session, v11, self);
  nghttp2_session_callbacks_del(v11);
  if ( (_DWORD)v5 )
  {
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v6,
        "log:format:",
        0,
        CFSTR("tailscale: nghttp2_session_client_new failed: %s"),
        nghttp2_strerror(v5));
      objc_release(v6);
    }
    v4 = CFSTR("nghttp2 session allocation failed");
    goto LABEL_9;
  }
  v12 = 2;
  v8 = nghttp2_submit_settings(self->_h2Session, 0, &v12, 1);
  v2 = v8 == 0;
  if ( (_DWORD)v8 )
  {
    if ( byte_100804E10 == 1 )
    {
      v9 = v8;
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v10,
        "log:format:",
        0,
        CFSTR("tailscale: nghttp2_submit_settings failed: %s"),
        nghttp2_strerror(v9));
      objc_release(v10);
    }
    -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("nghttp2 settings failed"));
  }
  else
  {
    self->_h2Started = 1;
  }
  return v2;
}