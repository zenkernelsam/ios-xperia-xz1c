// -[DLWXHTTP2Socket submitPayload:withStreamId:flags:] @ 0x1000c0c04
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWXHTTP2Socket submitPayload:withStreamId:flags:](
        DLWXHTTP2Socket *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int8 a5)
{
  __int64 v5; // x22
  __int64 v6; // x21
  id v8; // x19
  NSMutableDictionary *v9; // x23
  NSNumber *v10; // x24
  void *v11; // x21
  xhttp_h2_buf_t *v12; // x23
  void *v13; // x24
  char *v14; // x25
  xhttp_h2_buf_t *bufferList; // x8
  xhttp_h2_buf_t *v16; // x8
  __int64 v17; // x0
  xhttp_h2_buf_t *v18; // x9
  xhttp_h2_buf_t *var1; // x8
  __int64 v20; // x22
  xhttp_h2_buf_t *var0; // x10
  xhttp_h2_buf_t *v22; // x9
  NSString *v23; // x23
  __int64 v24; // x0
  xhttp_h2_buf_t *v25; // [xsp+10h] [xbp-60h] BYREF
  __int64 (__fastcall *v26)(); // [xsp+18h] [xbp-58h]

  v5 = a5;
  v6 = *(_QWORD *)&a4;
  v8 = objc_retain(a3);
  if ( self->h2session && !-[DLWXHTTPSocket closed](self, "closed") )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket map](self, "map"));
    v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v6));
    v11 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", v10));
    objc_release(v10);
    objc_release(v9);
    v12 = (xhttp_h2_buf_t *)calloc(1u, 0x30u);
    v13 = objc_msgSend(v8, "length");
    v12->var5 = (unsigned __int64)v13 + 9;
    v12->var3 = (unsigned __int64)v13 + 9;
    v14 = (char *)calloc(1u, (size_t)v13 + 9);
    v12->var2 = v14;
    memcpy(v14 + 9, objc_msgSend(objc_retainAutorelease(v8), "bytes"), (size_t)objc_msgSend(v8, "length"));
    v12->var3 = (unsigned __int64)v13;
    v12->var4 = 9;
    v25 = v12;
    v26 = sub_1000C0E5C;
    bufferList = self->bufferList;
    if ( bufferList )
    {
      v12->var1 = bufferList->var1;
      bufferList->var1->var0 = v12;
      v16 = self->bufferList;
    }
    else
    {
      self->bufferList = v12;
      v16 = v12;
    }
    v16->var1 = v12;
    v12->var0 = 0;
    v17 = nghttp2_submit_data(self->h2session, v5, objc_msgSend(v11, "uploadId"), &v25);
    if ( (_DWORD)v17 )
    {
      v18 = self->bufferList;
      if ( !v18 )
        sub_100521310();
      var1 = v12->var1;
      if ( !var1 )
        sub_1005212E8();
      v20 = v17;
      if ( var1 == v12 )
      {
        self->bufferList = 0;
      }
      else
      {
        var0 = v12->var0;
        if ( v12 == v18 )
        {
          var0->var1 = var1;
          self->bufferList = var0;
        }
        else
        {
          var1->var0 = var0;
          v22 = v12->var0;
          if ( !v12->var0 )
            v22 = self->bufferList;
          v22->var1 = var1;
        }
      }
      free(v12->var2);
      free(v12);
      v23 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
      v24 = nghttp2_strerror(v20);
      -[DLWXHTTPSocket closeWithReason:](
        self,
        "closeWithReason:",
        CFSTR("xhttp h2 session <%@> send error: %s"),
        v23,
        v24,
        v25,
        v26);
      objc_release(v23);
    }
    else
    {
      -[DLWXHTTP2Socket flushEgress](self, "flushEgress");
    }
    objc_release(v11);
  }
  objc_release(v8);
}
