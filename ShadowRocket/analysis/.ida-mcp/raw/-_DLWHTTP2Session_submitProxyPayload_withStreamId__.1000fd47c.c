// -[DLWHTTP2Session submitProxyPayload:withStreamId:] @ 0x1000fd47c size=0x564
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2Session submitProxyPayload:withStreamId:](DLWHTTP2Session *self, SEL a2, id a3, unsigned int a4)
{
  __int64 v4; // x21
  id v6; // x19
  char *v7; // x22
  unsigned __int64 v8; // x23
  void *v9; // x0
  unsigned int v10; // w8
  int v11; // w8
  void *v12; // x0
  __int64 v13; // x24
  __int64 v14; // x9
  char *v15; // x28
  __int64 v16; // x25
  uint32_t v17; // w0
  __int64 v18; // x8
  unsigned __int64 v19; // x9
  DLWMuxSessionDelegate *v20; // x22
  DLWLogger *v21; // x22
  NSString *v22; // x20
  DLWLogger *v23; // x0
  __int128 *v24; // x27
  const char *v25; // x22
  id v26; // x23
  __int64 v27; // x22
  size_t v28; // x1
  h2_stream_ctx_t *v29; // x0
  h2_stream_ctx_t *v30; // x23
  h2_stream_ctx_t *contextList; // x8
  h2_stream_ctx_t *var1; // x8
  h2_stream_ctx_t *v33; // x8
  __int64 v34; // x22
  NSNumber *v35; // x22
  NSMutableDictionary *v36; // x23
  NSNumber *v37; // x21
  h2_stream_ctx_t *v38; // x9
  h2_stream_ctx_t *v39; // x8
  h2_stream_ctx_t *var0; // x10
  h2_stream_ctx_t *v41; // x9
  DLWLogger *v42; // x21
  NSString *v43; // x20
  unsigned __int16 v44; // [xsp+1Ch] [xbp-174h] BYREF
  unsigned __int16 v45; // [xsp+1Eh] [xbp-172h] BYREF
  _QWORD v46[2]; // [xsp+20h] [xbp-170h] BYREF
  int64x2_t v47; // [xsp+30h] [xbp-160h]
  char v48; // [xsp+40h] [xbp-150h]
  const char *v49; // [xsp+48h] [xbp-148h]
  char *v50; // [xsp+50h] [xbp-140h]
  __int64 v51; // [xsp+58h] [xbp-138h]
  __int64 v52; // [xsp+60h] [xbp-130h]
  char v53; // [xsp+68h] [xbp-128h]
  const char *v54; // [xsp+70h] [xbp-120h]
  const char *v55; // [xsp+78h] [xbp-118h]
  __int128 v56; // [xsp+80h] [xbp-110h]
  char v57; // [xsp+90h] [xbp-100h]
  const char *v58; // [xsp+98h] [xbp-F8h]
  const char *v59; // [xsp+A0h] [xbp-F0h]
  __int64 v60; // [xsp+A8h] [xbp-E8h]
  size_t v61; // [xsp+B0h] [xbp-E0h]
  char v62; // [xsp+B8h] [xbp-D8h]
  __int128 v63; // [xsp+C0h] [xbp-D0h] BYREF
  __int128 v64; // [xsp+D0h] [xbp-C0h]
  _BYTE v65[48]; // [xsp+E0h] [xbp-B0h] BYREF
  _BYTE v66[16]; // [xsp+110h] [xbp-80h] BYREF
  __int64 v67; // [xsp+120h] [xbp-70h] BYREF

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  v45 = 0;
  objc_msgSend(v6, "getBytes:length:", &v45, 2);
  v45 = bswap32(v45) >> 16;
  v7 = (char *)objc_msgSend(objc_retainAutorelease(v6), "bytes");
  v44 = 0;
  v8 = v45 + 2LL;
  v9 = objc_msgSend(v6, "length");
  v10 = v45;
  if ( (unsigned __int64)v9 <= v8 )
  {
    v14 = 0;
    v13 = 0;
  }
  else
  {
    objc_msgSend(v6, "getBytes:range:", &v44, v45 + 2LL, 2);
    v11 = v44;
    v44 = __rev16(v44);
    if ( v11 )
    {
      v12 = objc_msgSend(objc_retainAutorelease(v6), "bytes");
      v10 = v45;
      v13 = (__int64)v12 + v45 + 4;
      v14 = v44;
    }
    else
    {
      v14 = 0;
      v13 = 0;
      v10 = v45;
    }
  }
  if ( (void *)(v14 + v10 + 4) == objc_msgSend(v6, "length") )
  {
    v15 = v7 + 2;
    if ( -[DLWHTTPSession padding](self, "padding") )
    {
      v16 = arc4random_uniform(0x10u) + 16;
      v17 = arc4random();
      v18 = 0;
      v19 = v17;
      do
      {
        v66[v18] = asc_100680DB9[v19 & 0xF];
        v19 >>= 4;
        ++v18;
      }
      while ( v18 != 16 );
      __memset_chk(&v67, 126, v16 - 16, 16);
    }
    else
    {
      v16 = 0;
    }
    v24 = &v63;
    if ( -[DLWHTTPSession isTrustTunnel](self, "isTrustTunnel") )
    {
      v25 = "TrustTunnel/1.0";
    }
    else
    {
      v26 = objc_retainAutoreleasedReturnValue(+[NSURLSession browserUserAgent](&OBJC_CLASS___NSURLSession, "browserUserAgent"));
      v25 = (const char *)objc_msgSend(objc_retainAutorelease(v26), "UTF8String");
      objc_release(v26);
    }
    v46[0] = ":method";
    v46[1] = "CONNECT";
    v47 = vdupq_n_s64(7u);
    v48 = 6;
    v49 = ":authority";
    v50 = v15;
    v51 = 10;
    v52 = v45;
    v53 = 2;
    v54 = "accept-encoding";
    v55 = "identity";
    v56 = xmmword_10055F0F0;
    v57 = 6;
    v58 = "user-agent";
    v59 = v25;
    v60 = 10;
    v61 = strlen(v25);
    v62 = 2;
    v63 = 0u;
    v64 = 0u;
    memset(v65, 0, sizeof(v65));
    if ( v44 )
    {
      v24 = (__int128 *)&v65[8];
      *(_QWORD *)&v63 = "proxy-authorization";
      *((_QWORD *)&v63 + 1) = v13;
      *(_QWORD *)&v64 = 19;
      *((_QWORD *)&v64 + 1) = v44;
      v65[0] = 2;
      v27 = 5;
      if ( !v16 )
        goto LABEL_20;
    }
    else
    {
      v27 = 4;
      if ( !v16 )
      {
LABEL_20:
        if ( -[DLWHTTPSession padding](self, "padding") )
          v28 = 40;
        else
          v28 = 32;
        v29 = (h2_stream_ctx_t *)calloc(1u, v28);
        v30 = v29;
        v29->var2.var0 = v4;
        contextList = self->contextList;
        if ( contextList )
        {
          var1 = contextList->var1;
          v29->var1 = var1;
          var1->var0 = v29;
          v33 = self->contextList;
        }
        else
        {
          self->contextList = v29;
          v33 = v29;
        }
        v33->var1 = v29;
        v29->var0 = 0;
        v34 = nghttp2_submit_headers(self->session, 0, 0xFFFFFFFFLL, 0, v46, v27, v29);
        if ( (v34 & 0x80000000) == 0 )
        {
          v35 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v34));
          v36 = objc_retainAutoreleasedReturnValue(-[DLWHTTPSession map](self, "map"));
          v37 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v4));
          -[NSMutableDictionary setObject:forKeyedSubscript:](v36, "setObject:forKeyedSubscript:", v35, v37);
          objc_release(v37);
          objc_release(v36);
          objc_release(v35);
          -[DLWHTTP2Session flushEgress](self, "flushEgress");
          goto LABEL_42;
        }
        v38 = self->contextList;
        if ( !v38 )
          sub_100521540();
        v39 = v30->var1;
        if ( !v39 )
          sub_100521518();
        if ( v39 == v30 )
        {
          self->contextList = 0;
        }
        else
        {
          var0 = v30->var0;
          if ( v30 == v38 )
          {
            var0->var1 = v39;
            self->contextList = var0;
          }
          else
          {
            v39->var0 = var0;
            v41 = v30->var0;
            if ( !v30->var0 )
              v41 = self->contextList;
            v41->var1 = v39;
          }
        }
        free(v30);
        if ( byte_100804E10 == 1 )
        {
          v42 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v43 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          -[DLWLogger log:format:](
            v42,
            "log:format:",
            0,
            CFSTR("http2 session <%@> submit headers error: %s"),
            v43,
            nghttp2_strerror(v34));
          objc_release(v43);
          v23 = v42;
          goto LABEL_41;
        }
        goto LABEL_42;
      }
    }
    ++v27;
    *(_QWORD *)v24 = "padding";
    *((_QWORD *)v24 + 1) = v66;
    *((_QWORD *)v24 + 2) = 7;
    *((_QWORD *)v24 + 3) = v16;
    *((_BYTE *)v24 + 32) = 2;
    goto LABEL_20;
  }
  v20 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](v20, "muxSession:didDisconnectWithStreamId:", self, v4);
  objc_release(v20);
  if ( byte_100804E10 == 1 )
  {
    v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v21,
      "log:format:",
      0,
      CFSTR("http2 session <%@> submit invalid header stream id => %u"),
      v22,
      v4);
    objc_release(v22);
    v23 = v21;
LABEL_41:
    objc_release(v23);
  }
LABEL_42:
  objc_release(v6);
}