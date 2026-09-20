// -[DLWHTTP2Session submitPayload:withStreamId:] @ 0x1000fd9e0 size=0x3d4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2Session submitPayload:withStreamId:](DLWHTTP2Session *self, SEL a2, id a3, unsigned int a4)
{
  __int64 v4; // x21
  id v6; // x19
  NSMutableDictionary *v7; // x23
  NSNumber *v8; // x21
  void *v9; // x24
  void *v10; // x22
  __int64 stream_user_data; // x0
  __int64 v12; // x23
  h2_buf_t *v13; // x21
  unsigned int v14; // w8
  char *v15; // x24
  uint32_t v16; // w25
  char *v17; // x23
  char *v18; // x0
  _BYTE *v19; // x26
  unsigned int v20; // w24
  unsigned __int64 v21; // x0
  __int64 v22; // x26
  size_t v23; // x1
  char *v24; // x24
  __int64 v25; // x25
  char *v26; // x1
  char *v27; // x23
  h2_buf_t *bufferList; // x8
  h2_buf_t *v29; // x8
  __int64 v30; // x0
  h2_buf_t *v31; // x9
  h2_buf_t *var1; // x8
  __int64 v33; // x22
  h2_buf_t *var0; // x10
  h2_buf_t *v35; // x9
  DLWLogger *v36; // x21
  NSString *v37; // x20
  __int64 v38; // x0
  h2_buf_t *v39; // [xsp+10h] [xbp-60h] BYREF
  __int64 (__fastcall *v40)(int, int, int, int, int, int, id); // [xsp+18h] [xbp-58h]

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  if ( !self->session )
    goto LABEL_33;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTPSession map](self, "map"));
  v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v4));
  v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v8));
  v10 = objc_msgSend(v9, "intValue");
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
  stream_user_data = nghttp2_session_get_stream_user_data(self->session, v10);
  if ( !stream_user_data )
    goto LABEL_33;
  v12 = stream_user_data;
  v13 = (h2_buf_t *)calloc(1u, 0x40u);
  if ( -[DLWHTTPSession padding](self, "padding") )
  {
    v14 = *(unsigned __int8 *)(v12 + 30);
    if ( v14 <= 7 )
    {
      *(_BYTE *)(v12 + 30) = v14 + 1;
      v15 = (char *)objc_msgSend(v6, "length");
      v16 = arc4random_uniform(0x100u);
      v17 = &v15[v16 + 3];
      v13->var6 = (unsigned __int64)(v17 + 9);
      v13->var4 = (unsigned __int64)(v17 + 9);
      v18 = (char *)calloc(1u, (size_t)(v17 + 9));
      v13->var2 = v18;
      v18[9] = BYTE1(v15);
      v18[10] = (char)v15;
      v18[11] = v16;
      v19 = v18 + 12;
      memcpy(v18 + 12, objc_msgSend(objc_retainAutorelease(v6), "bytes"), (size_t)v15);
      arc4random_buf(&v15[(_QWORD)v19], v16);
LABEL_12:
      v25 = 9;
      goto LABEL_17;
    }
    v17 = (char *)objc_msgSend(v6, "length");
    v23 = (size_t)(v17 + 9);
LABEL_11:
    v13->var6 = v23;
    v13->var4 = v23;
    v24 = (char *)calloc(1u, v23);
    v13->var2 = v24;
    memcpy(v24 + 9, objc_msgSend(objc_retainAutorelease(v6), "bytes"), (size_t)objc_msgSend(v6, "length"));
    goto LABEL_12;
  }
  v20 = -[DLWHTTPSession grpc](self, "grpc");
  v21 = (unsigned __int64)objc_msgSend(v6, "length");
  v17 = (char *)v21;
  if ( !v20 )
  {
    v23 = v21 + 9;
    goto LABEL_11;
  }
  if ( v21 >> 14 )
  {
    v22 = 9;
  }
  else if ( (unsigned __int64)objc_msgSend(v6, "length") <= 0x7F )
  {
    v22 = 7;
  }
  else
  {
    v22 = 8;
  }
  v13->var3 = v22;
  v25 = v22 + 9;
  v26 = (char *)objc_msgSend(v6, "length") + v22 + 9;
  v13->var6 = (unsigned __int64)v26;
  v27 = (char *)calloc(1u, (size_t)v26);
  v13->var2 = v27;
  memcpy(&v27[v22 + 9], objc_msgSend(objc_retainAutorelease(v6), "bytes"), (size_t)objc_msgSend(v6, "length"));
  v13->var5 = v22;
  v17 = (char *)objc_msgSend(v6, "length");
LABEL_17:
  v13->var4 = (unsigned __int64)v17;
  v13->var5 = v25;
  v39 = v13;
  v40 = sub_1000FDDB4;
  bufferList = self->bufferList;
  if ( bufferList )
  {
    v13->var1 = bufferList->var1;
    bufferList->var1->var0 = v13;
    v29 = self->bufferList;
  }
  else
  {
    self->bufferList = v13;
    v29 = v13;
  }
  v29->var1 = v13;
  v13->var0 = 0;
  v30 = nghttp2_submit_data(self->session, 0, v10, &v39);
  if ( (_DWORD)v30 )
  {
    v31 = self->bufferList;
    if ( !v31 )
      sub_100521590();
    var1 = v13->var1;
    if ( !var1 )
      sub_100521568();
    v33 = v30;
    if ( var1 == v13 )
    {
      self->bufferList = 0;
    }
    else
    {
      var0 = v13->var0;
      if ( v13 == v31 )
      {
        var0->var1 = var1;
        self->bufferList = var0;
      }
      else
      {
        var1->var0 = var0;
        v35 = v13->var0;
        if ( !v13->var0 )
          v35 = self->bufferList;
        v35->var1 = var1;
      }
    }
    free(v13->var2);
    free(v13);
    if ( byte_100804E10 == 1 )
    {
      v36 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v37 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      v38 = nghttp2_strerror(v33);
      -[DLWLogger log:format:](v36, "log:format:", 0, CFSTR("http2 session <%@> send error: %s"), v37, v38, v39, v40);
      objc_release(v37);
      objc_release(v36);
    }
  }
  else
  {
    -[DLWHTTP2Session flushEgress](self, "flushEgress");
  }
LABEL_33:
  objc_release(v6);
}