// -[DLWHTTP2Session openUDPStream] @ 0x1000ffa58 size=0x294
void __cdecl -[DLWHTTP2Session openUDPStream](DLWHTTP2Session *self, SEL a2)
{
  DLWServer *v3; // x20
  __int64 v4; // x21
  NSString *v5; // x20
  __int64 v6; // x22
  h2_stream_ctx_t *v7; // x0
  h2_stream_ctx_t *v8; // x21
  h2_stream_ctx_t *contextList; // x8
  h2_stream_ctx_t *var1; // x8
  h2_stream_ctx_t *v11; // x8
  __int64 v12; // x22
  h2_stream_ctx_t *v13; // x9
  h2_stream_ctx_t *v14; // x8
  h2_stream_ctx_t *var0; // x10
  h2_stream_ctx_t *v16; // x9
  DLWLogger *v17; // x21
  NSString *v18; // x19
  _OWORD v19[10]; // [xsp+10h] [xbp-130h] BYREF
  __int128 v20; // [xsp+B0h] [xbp-90h]
  __int128 v21; // [xsp+C0h] [xbp-80h]
  __int128 v22; // [xsp+D0h] [xbp-70h]
  __int128 v23; // [xsp+E0h] [xbp-60h]
  __int128 v24; // [xsp+F0h] [xbp-50h]

  v22 = xmmword_10071B960;
  v23 = xmmword_10071B970;
  v24 = xmmword_10071B980;
  v19[8] = *(_OWORD *)&off_10071B920;
  v19[9] = xmmword_10071B930;
  v20 = xmmword_10071B940;
  v21 = xmmword_10071B950;
  v19[4] = xmmword_10071B8E0;
  v19[5] = *(_OWORD *)off_10071B8F0;
  v19[6] = xmmword_10071B900;
  v19[7] = unk_10071B910;
  v19[0] = *(_OWORD *)off_10071B8A0;
  v19[1] = xmmword_10071B8B0;
  v19[2] = unk_10071B8C0;
  v19[3] = *(_OWORD *)&off_10071B8D0;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v4 = *(_QWORD *)-[DLWServer settings](v3, "settings");
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("Basic %s"), v4));
    *(_QWORD *)&v20 = "proxy-authorization";
    *((_QWORD *)&v20 + 1) = -[NSString UTF8String](objc_retainAutorelease(v5), "UTF8String");
    *(_QWORD *)&v21 = 19;
    *((_QWORD *)&v21 + 1) = strlen(*((const char **)&v20 + 1));
    LOBYTE(v22) = 2;
    v6 = 5;
  }
  else
  {
    v5 = 0;
    v6 = 4;
  }
  v7 = (h2_stream_ctx_t *)calloc(1u, 0x20u);
  v8 = v7;
  BYTE5(v7->var3) = 1;
  contextList = self->contextList;
  if ( contextList )
  {
    var1 = contextList->var1;
    v7->var1 = var1;
    var1->var0 = v7;
    v11 = self->contextList;
  }
  else
  {
    self->contextList = v7;
    v11 = v7;
  }
  v11->var1 = v7;
  v7->var0 = 0;
  v12 = nghttp2_submit_headers(self->session, 0, 0xFFFFFFFFLL, 0, v19, v6, v7);
  if ( (v12 & 0x80000000) != 0 )
  {
    v13 = self->contextList;
    if ( !v13 )
      sub_100521810();
    v14 = v8->var1;
    if ( !v14 )
      sub_1005217E8();
    if ( v14 == v8 )
    {
      self->contextList = 0;
    }
    else
    {
      var0 = v8->var0;
      if ( v8 == v13 )
      {
        var0->var1 = v14;
        self->contextList = var0;
      }
      else
      {
        v14->var0 = var0;
        v16 = v8->var0;
        if ( !v8->var0 )
          v16 = self->contextList;
        v16->var1 = v14;
      }
    }
    free(v8);
    if ( byte_100804E10 == 1 )
    {
      v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v17,
        "log:format:",
        0,
        CFSTR("http2 session <%@> submit headers error: %s"),
        v18,
        nghttp2_strerror(v12));
      objc_release(v18);
      objc_release(v17);
    }
  }
  else
  {
    -[DLWHTTPSession setUdpStreamId:](self, "setUdpStreamId:", v12);
    -[DLWHTTP2Session flushEgress](self, "flushEgress");
  }
  objc_release(v5);
}