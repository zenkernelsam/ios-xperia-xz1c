// -[DLWDoqSocket setupHTTP3] @ 0x1001cbaf4 size=0x22c
bool __cdecl -[DLWDoqSocket setupHTTP3](DLWDoqSocket *self, SEL a2)
{
  __int64 v3; // x0
  __int64 v4; // x0
  __int64 v5; // x0
  __int64 v6; // x20
  DLWLogger *v7; // x19
  __int64 v8; // x0
  __int64 v9; // x20
  __int64 v10; // x0
  __int64 v11; // x20
  __int64 v13; // x0
  __int64 v14; // x20
  __int64 v15; // [xsp+10h] [xbp-80h] BYREF
  __int64 v16; // [xsp+18h] [xbp-78h] BYREF
  __int64 v17; // [xsp+20h] [xbp-70h] BYREF
  _BYTE v18[8]; // [xsp+28h] [xbp-68h] BYREF
  __int64 v19; // [xsp+30h] [xbp-60h]
  __int64 v20; // [xsp+40h] [xbp-50h]

  if ( (unsigned __int64)ngtcp2_conn_get_streams_uni_left(self->conn, a2) < 3 )
    return 0;
  v3 = nghttp3_settings_default_versioned(4, v18);
  v19 = 4096;
  v20 = 100;
  v4 = nghttp3_mem_default(v3);
  v5 = nghttp3_conn_client_new_versioned(&self->h3conn, 4, &off_1007E8CE8, 4, v18, v4, self);
  if ( (_DWORD)v5 )
  {
    if ( byte_100804E10 == 1 )
    {
      v6 = v5;
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        3,
        CFSTR("dns over quic nghttp3_conn_client_new: %s"),
        nghttp3_strerror(v6));
LABEL_11:
      objc_release(v7);
    }
  }
  else
  {
    v8 = ngtcp2_conn_open_uni_stream(self->conn, &v17, 0);
    if ( !(_DWORD)v8 )
    {
      v10 = nghttp3_conn_bind_control_stream(self->h3conn, v17);
      if ( (_DWORD)v10 )
      {
        if ( byte_100804E10 == 1 )
        {
          v11 = v10;
          v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](
            v7,
            "log:format:",
            3,
            CFSTR("dns over quic nghttp3_conn_bind_control_stream: %s"),
            nghttp3_strerror(v11));
          goto LABEL_11;
        }
        return 0;
      }
      v8 = ngtcp2_conn_open_uni_stream(self->conn, &v16, 0);
      if ( !(_DWORD)v8 )
      {
        v8 = ngtcp2_conn_open_uni_stream(self->conn, &v15, 0);
        if ( !(_DWORD)v8 )
        {
          v13 = nghttp3_conn_bind_qpack_streams(self->h3conn, v16, v15);
          if ( !(_DWORD)v13 )
            return 1;
          if ( byte_100804E10 == 1 )
          {
            v14 = v13;
            v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            -[DLWLogger log:format:](
              v7,
              "log:format:",
              3,
              CFSTR("dns over quic nghttp3_conn_bind_qpack_streams: %s"),
              nghttp3_strerror(v14));
            goto LABEL_11;
          }
          return 0;
        }
      }
    }
    if ( byte_100804E10 == 1 )
    {
      v9 = v8;
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        3,
        CFSTR("dns over quic ngtcp2_conn_open_uni_stream: %s"),
        ngtcp2_strerror(v9));
      goto LABEL_11;
    }
  }
  return 0;
}