// -[DLWHTTP3Session submitProxyPayload:withStreamId:] @ 0x100057958 size=0x600
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP3Session submitProxyPayload:withStreamId:](DLWHTTP3Session *self, SEL a2, id a3, unsigned int a4)
{
  __int64 v4; // x24
  id v6; // x19
  _WORD *v7; // x0
  _WORD *v8; // x22
  __int64 v9; // x27
  unsigned __int16 *v10; // x25
  unsigned __int16 *v11; // x25
  unsigned int v12; // w28
  unsigned int v13; // t1
  __int64 v14; // x26
  __int64 v15; // x21
  uint32_t v16; // w0
  __int64 v17; // x8
  unsigned __int64 v18; // x9
  DLWMuxSessionDelegate *v19; // x22
  DLWMuxSessionDelegate *v20; // x22
  DLWLogger *v21; // x22
  NSString *v22; // x20
  DLWLogger *v23; // x0
  __int128 *v24; // x21
  const char *v25; // x23
  __int64 v26; // x19
  __int64 v27; // x26
  id v28; // x24
  void *v29; // x0
  size_t v30; // x1
  h2_stream_ctx_t *v31; // x23
  __int64 v32; // x0
  h2_stream_ctx_t *contextList; // x8
  h2_stream_ctx_t *v34; // x8
  __int64 v35; // x24
  DLWLogger *v36; // x21
  NSString *v37; // x20
  __int64 v38; // x0
  h2_stream_ctx_t *v39; // x9
  h2_stream_ctx_t *var1; // x8
  __int64 v41; // x22
  h2_stream_ctx_t *var0; // x10
  h2_stream_ctx_t *v43; // x9
  NSNumber *v44; // x22
  NSMutableDictionary *v45; // x23
  NSNumber *v46; // x21
  id v47; // [xsp+10h] [xbp-190h]
  __int64 v48; // [xsp+18h] [xbp-188h]
  _QWORD v49[3]; // [xsp+28h] [xbp-178h] BYREF
  int64x2_t v50; // [xsp+40h] [xbp-160h]
  char v51; // [xsp+50h] [xbp-150h]
  const char *v52; // [xsp+58h] [xbp-148h]
  _WORD *v53; // [xsp+60h] [xbp-140h]
  __int64 v54; // [xsp+68h] [xbp-138h]
  __int64 v55; // [xsp+70h] [xbp-130h]
  char v56; // [xsp+78h] [xbp-128h]
  const char *v57; // [xsp+80h] [xbp-120h]
  const char *v58; // [xsp+88h] [xbp-118h]
  __int128 v59; // [xsp+90h] [xbp-110h]
  char v60; // [xsp+A0h] [xbp-100h]
  const char *v61; // [xsp+A8h] [xbp-F8h]
  const char *v62; // [xsp+B0h] [xbp-F0h]
  __int64 v63; // [xsp+B8h] [xbp-E8h]
  size_t v64; // [xsp+C0h] [xbp-E0h]
  char v65; // [xsp+C8h] [xbp-D8h]
  __int128 v66; // [xsp+D0h] [xbp-D0h] BYREF
  __int128 v67; // [xsp+E0h] [xbp-C0h]
  _BYTE v68[48]; // [xsp+F0h] [xbp-B0h] BYREF
  _BYTE v69[16]; // [xsp+120h] [xbp-80h] BYREF
  __int64 v70; // [xsp+130h] [xbp-70h] BYREF

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  v7 = objc_msgSend(objc_retainAutorelease(v6), "bytes");
  v8 = v7 + 1;
  v9 = __rev16((unsigned __int16)*v7);
  v10 = (_WORD *)((char *)v7 + v9 + 2);
  v13 = *v10;
  v11 = v10 + 1;
  v12 = v13;
  if ( !*v7 )
  {
    v19 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
      v19,
      "muxSession:didDisconnectWithStreamId:",
      self,
      v4);
    objc_release(v19);
    if ( byte_100804E10 != 1 )
      goto LABEL_43;
LABEL_10:
    v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v21,
      "log:format:",
      0,
      CFSTR("http3 session <%@> submit invalid header stream id => %u"),
      v22,
      v4);
    objc_release(v22);
    v23 = v21;
LABEL_42:
    objc_release(v23);
    goto LABEL_43;
  }
  v14 = __rev16(v12);
  if ( (void *)(v9 + v14 + 4) != objc_msgSend(v6, "length") )
  {
    v20 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
      v20,
      "muxSession:didDisconnectWithStreamId:",
      self,
      v4);
    objc_release(v20);
    if ( byte_100804E10 != 1 )
      goto LABEL_43;
    goto LABEL_10;
  }
  if ( -[DLWHTTPSession padding](self, "padding") )
  {
    v15 = arc4random_uniform(0x10u) + 16;
    v16 = arc4random();
    v17 = 0;
    v18 = v16;
    do
    {
      v69[v17] = asc_100680DB9[v18 & 0xF];
      v18 >>= 4;
      ++v17;
    }
    while ( v17 != 16 );
    __memset_chk(&v70, 126, v15 - 16, 16);
  }
  else
  {
    v15 = 0;
  }
  v48 = v15;
  v24 = &v66;
  if ( -[DLWHTTPSession isTrustTunnel](self, "isTrustTunnel") )
  {
    v25 = "TrustTunnel/1.0";
  }
  else
  {
    v47 = v6;
    v26 = v14;
    v27 = v4;
    v28 = objc_retainAutoreleasedReturnValue(+[NSURLSession browserUserAgent](&OBJC_CLASS___NSURLSession, "browserUserAgent"));
    v25 = (const char *)objc_msgSend(objc_retainAutorelease(v28), "UTF8String");
    v29 = v28;
    v4 = v27;
    v14 = v26;
    v6 = v47;
    objc_release(v29);
  }
  v49[1] = ":method";
  v49[2] = "CONNECT";
  v50 = vdupq_n_s64(7u);
  v51 = 6;
  v52 = ":authority";
  v53 = v8;
  v54 = 10;
  v55 = v9;
  v56 = 2;
  v57 = "accept-encoding";
  v58 = "identity";
  v59 = xmmword_10055F0F0;
  v60 = 6;
  v61 = "user-agent";
  v62 = v25;
  v63 = 10;
  v64 = strlen(v25);
  v65 = 2;
  v66 = 0u;
  v67 = 0u;
  memset(v68, 0, sizeof(v68));
  if ( v12 )
  {
    v24 = (__int128 *)&v68[8];
    *(_QWORD *)&v66 = "proxy-authorization";
    *((_QWORD *)&v66 + 1) = v11;
    *(_QWORD *)&v67 = 19;
    *((_QWORD *)&v67 + 1) = v14;
    v68[0] = 2;
  }
  if ( v48 )
  {
    *(_QWORD *)v24 = "padding";
    *((_QWORD *)v24 + 1) = v69;
    *((_QWORD *)v24 + 2) = 7;
    *((_QWORD *)v24 + 3) = v48;
    *((_BYTE *)v24 + 32) = 2;
  }
  if ( -[DLWHTTPSession padding](self, "padding") )
    v30 = 40;
  else
    v30 = 32;
  v31 = (h2_stream_ctx_t *)calloc(1u, v30);
  v31->var2.var0 = v4;
  v49[0] = -1;
  v32 = ngtcp2_conn_open_bidi_stream(self->conn, v49, v31);
  if ( (v32 & 0x80000000) != 0 )
  {
    v35 = v32;
    free(v31);
    if ( byte_100804E10 == 1 )
    {
      v36 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v37 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v36, "log:format:", 0, CFSTR("http3 session <%@> open stream error: %d"), v37, v35);
LABEL_41:
      objc_release(v37);
      v23 = v36;
      goto LABEL_42;
    }
  }
  else
  {
    *(_QWORD *)(&v31->var2 + 1) = v49[0];
    contextList = self->contextList;
    if ( contextList )
    {
      v31->var1 = contextList->var1;
      contextList->var1->var0 = v31;
      v34 = self->contextList;
    }
    else
    {
      self->contextList = v31;
      v34 = v31;
    }
    v34->var1 = v31;
    v31->var0 = 0;
    v38 = nghttp3_conn_submit_request(self->h3conn);
    if ( (_DWORD)v38 )
    {
      v39 = self->contextList;
      if ( !v39 )
        sub_100520FC8();
      var1 = v31->var1;
      if ( !var1 )
        sub_100520FA0();
      v41 = v38;
      if ( var1 == v31 )
      {
        self->contextList = 0;
      }
      else
      {
        var0 = v31->var0;
        if ( v31 == v39 )
        {
          var0->var1 = var1;
          self->contextList = var0;
        }
        else
        {
          var1->var0 = var0;
          v43 = v31->var0;
          if ( !v31->var0 )
            v43 = self->contextList;
          v43->var1 = var1;
        }
      }
      free(v31);
      if ( byte_100804E10 == 1 )
      {
        v36 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v37 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v36,
          "log:format:",
          0,
          CFSTR("http3 session <%@> submit connect error: %s"),
          v37,
          nghttp3_strerror(v41));
        goto LABEL_41;
      }
    }
    else
    {
      v44 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithLongLong:](&OBJC_CLASS___NSNumber, "numberWithLongLong:", v49[0]));
      v45 = objc_retainAutoreleasedReturnValue(-[DLWHTTPSession map](self, "map"));
      v46 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v4));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v45, "setObject:forKeyedSubscript:", v44, v46);
      objc_release(v46);
      objc_release(v45);
      objc_release(v44);
      -[DLWHTTP3Session flushEgress](self, "flushEgress");
    }
  }
LABEL_43:
  objc_release(v6);
}