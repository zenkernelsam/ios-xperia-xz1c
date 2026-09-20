// -[DLWXHTTP3Socket submitDownloadRequestForEntry:] @ 0x1001c6e68
bool __cdecl -[DLWXHTTP3Socket submitDownloadRequestForEntry:](DLWXHTTP3Socket *self, SEL a2, id a3)
{
  id v4; // x21
  bool v5; // w22
  __int64 v7; // x24
  __int64 v8; // x0
  void *v9; // x23
  id v10; // x21
  DLWXHTTPConfig *v11; // x23
  NSString *v12; // x25
  const char *v13; // x24
  void *v14; // x23
  const char *v15; // x25
  void *v16; // x23
  __int64 v17; // x19
  char *v18; // x23
  size_t v19; // x0
  size_t v20; // x0
  void *v21; // x24
  void *v22; // x0
  void *v23; // x26
  __int64 v24; // x21
  __int64 v25; // x25
  void *v26; // x19
  char *v27; // x20
  void *v28; // x27
  void *v29; // x28
  void *v30; // x28
  void *v31; // x28
  void *v32; // x27
  __int64 v33; // x23
  NSString *v34; // x19
  DLWXHTTP3Socket *v35; // x19
  __int64 v36; // x0
  DLWXHTTPSession *v37; // x23
  DLWMuxSessionDelegate *v38; // x24
  DLWXHTTPSession *v39; // x20
  __int64 v40; // x24
  _QWORD v41[2]; // [xsp+10h] [xbp-160h] BYREF
  __int64 v42; // [xsp+20h] [xbp-150h]
  NSString *v43; // [xsp+28h] [xbp-148h]
  DLWXHTTP3Socket *v44; // [xsp+30h] [xbp-140h]
  id v45; // [xsp+38h] [xbp-138h]
  __int128 v46; // [xsp+40h] [xbp-130h] BYREF
  __int128 v47; // [xsp+50h] [xbp-120h]
  __int128 v48; // [xsp+60h] [xbp-110h]
  __int128 v49; // [xsp+70h] [xbp-100h]
  __int64 v50; // [xsp+88h] [xbp-E8h] BYREF
  _BYTE v51[128]; // [xsp+90h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  if ( self->conn && self->h3conn && !-[DLWXHTTPSocket closed](self, "closed") )
  {
    v50 = -1;
    v7 = (unsigned int)objc_msgSend(v4, "streamId");
    v8 = ngtcp2_conn_open_bidi_stream(self->conn, &v50, v7);
    if ( (v8 & 0x80000000) != 0 )
    {
      v33 = v8;
      v34 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
      -[DLWXHTTPSocket closeWithReason:](
        self,
        "closeWithReason:",
        CFSTR("xhttp h3 session <%@> submit headers error: %s"),
        v34,
        ngtcp2_strerror(v33));
      v5 = 0;
    }
    else
    {
      v41[1] = v7;
      v42 = 120;
      v45 = v4;
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
      v10 = objc_retainAutoreleasedReturnValue(
              -[DLWXHTTPSocket requestWithMethod:sessionId:sequence:body:grpcHeader:](
                self,
                "requestWithMethod:sessionId:sequence:body:grpcHeader:",
                CFSTR("GET"),
                v9,
                0,
                0,
                0));
      objc_release(v9);
      v44 = self;
      v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadAuthority](v11, "downloadAuthority"));
      v13 = -[NSString UTF8String](objc_retainAutorelease(v12), "UTF8String");
      objc_release(v12);
      objc_release(v11);
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "path"));
      v15 = (const char *)objc_msgSend(objc_retainAutorelease(v14), "UTF8String");
      objc_release(v14);
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "headers"));
      v17 = 40LL * (_QWORD)objc_msgSend(v16, "count");
      objc_release(v16);
      v41[0] = v41;
      v18 = (char *)v41 - ((v17 + 175) & 0xFFFFFFFFFFFFFFF0LL);
      *(_QWORD *)v18 = ":method";
      *((_QWORD *)v18 + 1) = "GET";
      *((_OWORD *)v18 + 1) = xmmword_10055F490;
      v18[32] = 6;
      *((_QWORD *)v18 + 5) = ":scheme";
      *((_QWORD *)v18 + 6) = "https";
      *(_OWORD *)(v18 + 56) = xmmword_10055F4A0;
      v18[72] = 6;
      v19 = strlen(v13);
      *((_QWORD *)v18 + 10) = ":authority";
      *((_QWORD *)v18 + 11) = v13;
      *((_QWORD *)v18 + 12) = 10;
      *((_QWORD *)v18 + 13) = v19;
      v18[112] = 2;
      v20 = strlen(v15);
      *((_QWORD *)v18 + 15) = ":path";
      *((_QWORD *)v18 + 16) = v15;
      *((_QWORD *)v18 + 17) = 5;
      *((_QWORD *)v18 + 18) = v20;
      v18[152] = 2;
      v46 = 0u;
      v47 = 0u;
      v48 = 0u;
      v49 = 0u;
      v43 = (NSString *)v10;
      v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "headers", v41[0]));
      v22 = objc_msgSend(v21, "countByEnumeratingWithState:objects:count:", &v46, v51, 16);
      if ( v22 )
      {
        v23 = v22;
        v24 = *(_QWORD *)v47;
        v25 = 4;
        do
        {
          v26 = 0;
          v27 = &v18[40 * v25 + 16];
          v25 += (__int64)v23;
          do
          {
            if ( *(_QWORD *)v47 != v24 )
              objc_enumerationMutation(v21);
            v28 = *(void **)(*((_QWORD *)&v46 + 1) + 8LL * (_QWORD)v26);
            v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v28, "name"));
            *((_QWORD *)v27 - 2) = objc_msgSend(objc_retainAutorelease(v29), "bytes");
            objc_release(v29);
            v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v28, "name"));
            *(_QWORD *)v27 = objc_msgSend(v30, "length");
            objc_release(v30);
            v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v28, "value"));
            *((_QWORD *)v27 - 1) = objc_msgSend(objc_retainAutorelease(v31), "bytes");
            objc_release(v31);
            v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v28, "value"));
            *((_QWORD *)v27 + 1) = objc_msgSend(v32, "length");
            objc_release(v32);
            v26 = (char *)v26 + 1;
            v27 += 40;
          }
          while ( v23 != v26 );
          v23 = objc_msgSend(v21, "countByEnumeratingWithState:objects:count:", &v46, v51, 16);
        }
        while ( v23 );
      }
      objc_release(v21);
      v35 = v44;
      v36 = nghttp3_conn_submit_request(*(Class *)((char *)&v44->super.super.isa + v42));
      v5 = (int)v36 >= 0;
      if ( (v36 & 0x80000000) != 0 )
      {
        v40 = v36;
        v37 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](v35, "sessionId"));
        -[DLWXHTTPSocket closeWithReason:](
          v35,
          "closeWithReason:",
          CFSTR("xhttp h3 session <%@> submit headers error: %s"),
          v37,
          nghttp3_strerror(v40));
        v4 = v45;
      }
      else
      {
        v4 = v45;
        objc_msgSend(v45, "setDownloadId:", v50);
        -[DLWXHTTP3Socket flushEgress](v35, "flushEgress");
        v37 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](v35, "session"));
        v38 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](v37, "delegate"));
        v39 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](v35, "session"));
        -[DLWMuxSessionDelegate muxSession:didHandshakeWithStreamId:](
          v38,
          "muxSession:didHandshakeWithStreamId:",
          v39,
          objc_msgSend(v4, "streamId"));
        objc_release(v39);
        objc_release(v38);
      }
      objc_release(v37);
      v34 = v43;
    }
    objc_release(v34);
  }
  else
  {
    v5 = 0;
  }
  objc_release(v4);
  return v5;
}
