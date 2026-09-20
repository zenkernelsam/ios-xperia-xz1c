// -[DLWHTTP3Session submitRequestHeadersWithStreamId:] @ 0x1000575b0 size=0x300
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP3Session submitRequestHeadersWithStreamId:](DLWHTTP3Session *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x20
  size_t v5; // x1
  h2_stream_ctx_t *v6; // x21
  __int64 v7; // x0
  h2_stream_ctx_t *contextList; // x8
  h2_stream_ctx_t *v9; // x8
  __int64 v10; // x22
  DLWLogger *v11; // x23
  NSString *v12; // x24
  nghttp3_conn *h3conn; // x23
  __int64 v14; // x0
  h2_stream_ctx_t *v15; // x9
  h2_stream_ctx_t *var1; // x8
  __int64 v17; // x22
  h2_stream_ctx_t *var0; // x10
  h2_stream_ctx_t *v19; // x9
  NSNumber *v20; // x21
  NSMutableDictionary *v21; // x22
  NSNumber *v22; // x20
  DLWLogger *v23; // x21
  NSString *v24; // x23
  DLWMuxSessionDelegate *v25; // x21
  __int64 v26; // [xsp+18h] [xbp-48h] BYREF

  v3 = *(_QWORD *)&a3;
  if ( -[DLWHTTPSession grpc](self, "grpc") )
    v5 = 40;
  else
    v5 = 32;
  v6 = (h2_stream_ctx_t *)calloc(1u, v5);
  v6->var2.var0 = v3;
  v26 = -1;
  v7 = ngtcp2_conn_open_bidi_stream(self->conn, &v26, v6);
  if ( (v7 & 0x80000000) != 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v10 = v7;
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v11, "log:format:", 0, CFSTR("http3 session <%@> open stream error: %d"), v12, v10);
      objc_release(v12);
      objc_release(v11);
    }
    free(v6);
  }
  else
  {
    *(_QWORD *)(&v6->var2 + 1) = v26;
    contextList = self->contextList;
    if ( contextList )
    {
      v6->var1 = contextList->var1;
      contextList->var1->var0 = v6;
      v9 = self->contextList;
    }
    else
    {
      self->contextList = v6;
      v9 = v6;
    }
    v9->var1 = v6;
    v6->var0 = 0;
    h3conn = self->h3conn;
    -[DLWHTTPSession cachedHeaders](self, "cachedHeaders");
    -[DLWHTTPSession cachedHeadersCount](self, "cachedHeadersCount");
    v14 = nghttp3_conn_submit_request(h3conn);
    if ( !(_DWORD)v14 )
    {
      v20 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithLongLong:](&OBJC_CLASS___NSNumber, "numberWithLongLong:", v26));
      v21 = objc_retainAutoreleasedReturnValue(-[DLWHTTPSession map](self, "map"));
      v22 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v3));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v21, "setObject:forKeyedSubscript:", v20, v22);
      objc_release(v22);
      objc_release(v21);
      objc_release(v20);
      -[DLWHTTP3Session flushEgress](self, "flushEgress");
      return;
    }
    v15 = self->contextList;
    if ( !v15 )
      sub_100520F78();
    var1 = v6->var1;
    if ( !var1 )
      sub_100520F50();
    v17 = v14;
    if ( var1 == v6 )
    {
      self->contextList = 0;
    }
    else
    {
      var0 = v6->var0;
      if ( v6 == v15 )
      {
        var0->var1 = var1;
        self->contextList = var0;
      }
      else
      {
        var1->var0 = var0;
        v19 = v6->var0;
        if ( !v6->var0 )
          v19 = self->contextList;
        v19->var1 = var1;
      }
    }
    free(v6);
    if ( byte_100804E10 == 1 )
    {
      v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v24 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v23,
        "log:format:",
        0,
        CFSTR("http3 session <%@> submit request error: %s"),
        v24,
        nghttp3_strerror(v17));
      objc_release(v24);
      objc_release(v23);
    }
  }
  v25 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](v25, "muxSession:didDisconnectWithStreamId:", self, v3);
  objc_release(v25);
}