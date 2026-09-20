// -[DLWHTTP2Session submitEndStreamWithStreamId:] @ 0x1000fdef4 size=0x228
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2Session submitEndStreamWithStreamId:](DLWHTTP2Session *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x20
  NSMutableDictionary *v5; // x22
  NSNumber *v6; // x20
  void *v7; // x23
  void *v8; // x21
  h2_buf_t *v9; // x20
  h2_buf_t *bufferList; // x8
  h2_buf_t *v11; // x8
  __int64 v12; // x0
  h2_buf_t *v13; // x9
  h2_buf_t *var1; // x8
  __int64 v15; // x21
  h2_buf_t *var0; // x10
  h2_buf_t *v17; // x9
  DLWLogger *v18; // x20
  NSString *v19; // x19
  __int64 v20; // x0
  h2_buf_t *v21; // [xsp+10h] [xbp-40h] BYREF
  __int64 (__fastcall *v22)(int, int, int, int, int, int, id); // [xsp+18h] [xbp-38h]

  if ( self->session )
  {
    v3 = *(_QWORD *)&a3;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTPSession map](self, "map"));
    v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v3));
    v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v6));
    v8 = objc_msgSend(v7, "intValue");
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
    if ( nghttp2_session_get_stream_user_data(self->session, v8) )
    {
      v9 = (h2_buf_t *)calloc(1u, 0x40u);
      v9->var2 = (char *)calloc(1u, 9u);
      *(int64x2_t *)&v9->var5 = vdupq_n_s64(9u);
      v21 = v9;
      v22 = sub_1000FDDB4;
      bufferList = self->bufferList;
      if ( bufferList )
      {
        v9->var1 = bufferList->var1;
        bufferList->var1->var0 = v9;
        v11 = self->bufferList;
      }
      else
      {
        self->bufferList = v9;
        v11 = v9;
      }
      v11->var1 = v9;
      v9->var0 = 0;
      v12 = nghttp2_submit_data(self->session, 1, v8, &v21);
      if ( (_DWORD)v12 )
      {
        v13 = self->bufferList;
        if ( !v13 )
          sub_1005215E0();
        var1 = v9->var1;
        if ( !var1 )
          sub_1005215B8();
        v15 = v12;
        if ( var1 == v9 )
        {
          self->bufferList = 0;
        }
        else
        {
          var0 = v9->var0;
          if ( v9 == v13 )
          {
            var0->var1 = var1;
            self->bufferList = var0;
          }
          else
          {
            var1->var0 = var0;
            v17 = v9->var0;
            if ( !v9->var0 )
              v17 = self->bufferList;
            v17->var1 = var1;
          }
        }
        free(v9->var2);
        free(v9);
        if ( byte_100804E10 == 1 )
        {
          v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v19 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          v20 = nghttp2_strerror(v15);
          -[DLWLogger log:format:](
            v18,
            "log:format:",
            0,
            CFSTR("http2 session <%@> end stream error: %s"),
            v19,
            v20,
            v21,
            v22);
          objc_release(v19);
          objc_release(v18);
        }
      }
      else
      {
        -[DLWHTTP2Session flushEgress](self, "flushEgress");
      }
    }
  }
}