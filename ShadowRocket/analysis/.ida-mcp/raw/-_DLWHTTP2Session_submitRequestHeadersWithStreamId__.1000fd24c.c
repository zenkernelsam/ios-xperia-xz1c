// -[DLWHTTP2Session submitRequestHeadersWithStreamId:] @ 0x1000fd24c size=0x230
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2Session submitRequestHeadersWithStreamId:](DLWHTTP2Session *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x21
  size_t v5; // x1
  h2_stream_ctx_t *v6; // x20
  __int64 v7; // x0
  __int64 v8; // x22
  h2_stream_ctx_t *contextList; // x8
  h2_stream_ctx_t *v10; // x8
  NSNumber *v11; // x20
  NSMutableDictionary *v12; // x22
  NSNumber *v13; // x21
  DLWLogger *v14; // x21
  NSString *v15; // x23
  h2_stream_ctx_t *v16; // x9
  h2_stream_ctx_t *var1; // x8
  h2_stream_ctx_t *var0; // x10
  h2_stream_ctx_t *v19; // x9

  v3 = *(_QWORD *)&a3;
  if ( -[DLWHTTPSession grpc](self, "grpc") )
    v5 = 40;
  else
    v5 = 32;
  v6 = (h2_stream_ctx_t *)calloc(1u, v5);
  v6->var2.var0 = v3;
  v7 = nghttp2_submit_headers(
         self->session,
         0,
         0xFFFFFFFFLL,
         0,
         -[DLWHTTPSession cachedHeaders](self, "cachedHeaders"),
         -[DLWHTTPSession cachedHeadersCount](self, "cachedHeadersCount"),
         v6);
  v8 = v7;
  contextList = self->contextList;
  if ( contextList )
  {
    v6->var1 = contextList->var1;
    contextList->var1->var0 = v6;
    v10 = self->contextList;
  }
  else
  {
    self->contextList = v6;
    v10 = v6;
  }
  v10->var1 = v6;
  v6->var0 = 0;
  if ( (v7 & 0x80000000) != 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v14,
        "log:format:",
        0,
        CFSTR("http2 session <%@> submit headers error: %s"),
        v15,
        nghttp2_strerror(v8));
      objc_release(v15);
      objc_release(v14);
    }
    v16 = self->contextList;
    if ( !v16 )
      sub_1005214F0();
    var1 = v6->var1;
    if ( !var1 )
      sub_1005214C8();
    if ( var1 == v6 )
    {
      self->contextList = 0;
    }
    else
    {
      var0 = v6->var0;
      if ( v6 == v16 )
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
  }
  else
  {
    v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v7));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTPSession map](self, "map"));
    v13 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v3));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v12, "setObject:forKeyedSubscript:", v11, v13);
    objc_release(v13);
    objc_release(v12);
    objc_release(v11);
    -[DLWHTTP2Session flushEgress](self, "flushEgress");
  }
}