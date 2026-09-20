// -[DLWHysteriaSession setupHTTP3] @ 0x10019d4ec size=0x374
bool __cdecl -[DLWHysteriaSession setupHTTP3](DLWHysteriaSession *self, SEL a2)
{
  ngtcp2_conn *conn; // x0
  DLWLogger *v4; // x20
  NSString *v5; // x19
  DLWLogger *v6; // x0
  __int64 v7; // x0
  __int64 v8; // x0
  __int64 v9; // x0
  __int64 v10; // x20
  DLWLogger *v11; // x21
  NSString *v12; // x19
  __int64 v13; // x0
  __int64 v14; // x20
  __int64 v15; // x0
  __int64 v16; // x20
  __int64 v18; // x0
  __int64 v19; // x20
  DLWLogger *v20; // x20
  NSString *v21; // x21
  __int64 v22; // [xsp+20h] [xbp-80h] BYREF
  __int64 v23; // [xsp+28h] [xbp-78h] BYREF
  __int64 v24; // [xsp+30h] [xbp-70h] BYREF
  _BYTE v25[8]; // [xsp+38h] [xbp-68h] BYREF
  __int64 v26; // [xsp+40h] [xbp-60h]
  __int64 v27; // [xsp+50h] [xbp-50h]

  conn = self->conn;
  if ( !conn || (unsigned __int64)ngtcp2_conn_get_streams_uni_left(conn, a2) <= 2 )
  {
    if ( byte_100804E10 == 1 )
    {
      v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v4,
        "log:format:",
        3,
        CFSTR("hysteria session <%@> ngtcp2_conn_get_streams_uni_left < 3"),
        v5);
      objc_release(v5);
      v6 = v4;
LABEL_17:
      objc_release(v6);
    }
    return 0;
  }
  if ( self->h3conn )
  {
    nghttp3_conn_del();
    self->h3conn = 0;
  }
  v7 = nghttp3_settings_default_versioned(4, v25);
  v26 = 4096;
  v27 = 100;
  v8 = nghttp3_mem_default(v7);
  v9 = nghttp3_conn_client_new_versioned(&self->h3conn, 4, off_1007E86C8, 4, v25, v8, self);
  if ( (_DWORD)v9 )
  {
    if ( byte_100804E10 != 1 )
      return 0;
    v10 = v9;
    v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v11,
      "log:format:",
      3,
      CFSTR("hysteria session <%@> nghttp3_conn_client_new: %s"),
      v12,
      nghttp3_strerror(v10));
LABEL_16:
    objc_release(v12);
    v6 = v11;
    goto LABEL_17;
  }
  v13 = ngtcp2_conn_open_uni_stream(self->conn, &v24, 0);
  if ( (_DWORD)v13 )
    goto LABEL_11;
  v15 = nghttp3_conn_bind_control_stream(self->h3conn, v24);
  if ( (_DWORD)v15 )
  {
    if ( byte_100804E10 != 1 )
      return 0;
    v16 = v15;
    v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v11,
      "log:format:",
      3,
      CFSTR("hysteria session <%@> nghttp3_conn_bind_control_stream: %s"),
      v12,
      nghttp3_strerror(v16));
    goto LABEL_16;
  }
  v13 = ngtcp2_conn_open_uni_stream(self->conn, &v23, 0);
  if ( (_DWORD)v13 || (v13 = ngtcp2_conn_open_uni_stream(self->conn, &v22, 0), (_DWORD)v13) )
  {
LABEL_11:
    if ( byte_100804E10 != 1 )
      return 0;
    v14 = v13;
    v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v11,
      "log:format:",
      3,
      CFSTR("hysteria session <%@> ngtcp2_conn_open_uni_stream: %s"),
      v12,
      ngtcp2_strerror(v14));
    goto LABEL_16;
  }
  v18 = nghttp3_conn_bind_qpack_streams(self->h3conn, v23, v22);
  if ( (_DWORD)v18 )
  {
    if ( !byte_100804E10 )
      return 0;
    v19 = v18;
    v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v11,
      "log:format:",
      3,
      CFSTR("hysteria session <%@> nghttp3_conn_bind_qpack_streams: %s"),
      v12,
      nghttp3_strerror(v19));
    goto LABEL_16;
  }
  if ( byte_100804E10 )
  {
    v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v21 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v20,
      "log:format:",
      3,
      CFSTR("hysteria session <%@> h3 conn ctrl_stream_id => %lld qpack_enc_stream_id => %lld qpack_dec_stream_id => %lld"),
      v21,
      v24,
      v23,
      v22);
    objc_release(v21);
    objc_release(v20);
  }
  self->flags |= 0x1000u;
  return 1;
}