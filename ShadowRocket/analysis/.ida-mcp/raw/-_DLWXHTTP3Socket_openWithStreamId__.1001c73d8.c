// -[DLWXHTTP3Socket openWithStreamId:] @ 0x1001c73d8
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWXHTTP3Socket openWithStreamId:](DLWXHTTP3Socket *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x21
  DLWXHTTPMapEntry *v5; // x19
  DLWXHTTPConfig *v6; // x22
  id v7; // x23
  NSMutableDictionary *v8; // x22
  NSNumber *v9; // x23
  DLWXHTTPConfig *v10; // x22
  __int64 v11; // x0
  DLWXHTTPConfig *v12; // x24
  id v13; // x21
  DLWXHTTP3Socket *v14; // x0
  DLWXHTTP3Socket *v15; // x21
  DLWXHTTP3Socket *v16; // x20
  unsigned __int8 v17; // w23
  NSString *p_isa; // x0
  __int64 v19; // x24
  NSString *v20; // x21
  NSString *v21; // x25
  DLWXHTTPConfig *v22; // x24
  NSString *v23; // x26
  const char *v24; // x25
  void *v25; // x24
  const char *v26; // x26
  void *v27; // x24
  __int64 v28; // x19
  _BYTE *v29; // x24
  void *v30; // x28
  void *v31; // x0
  size_t v32; // x0
  size_t v33; // x0
  void *v34; // x25
  void *v35; // x0
  void *v36; // x27
  __int64 v37; // x22
  __int64 v38; // x26
  void *v39; // x20
  _QWORD *v40; // x19
  void *v41; // x28
  void *v42; // x23
  void *v43; // x23
  void *v44; // x23
  void *v45; // x23
  DLWXHTTP3Socket *v46; // x20
  __int64 v47; // x0
  DLWXHTTPSession *v48; // x24
  DLWMuxSessionDelegate *v49; // x25
  DLWXHTTPSession *v50; // x20
  __int64 v51; // x25
  _BYTE v53[12]; // [xsp+10h] [xbp-170h] BYREF
  unsigned int v54; // [xsp+1Ch] [xbp-164h]
  _BYTE *v55; // [xsp+20h] [xbp-160h]
  __int64 v56; // [xsp+28h] [xbp-158h]
  NSString *v57; // [xsp+30h] [xbp-150h]
  DLWXHTTP3Socket *v58; // [xsp+38h] [xbp-148h]
  DLWXHTTPMapEntry *v59; // [xsp+40h] [xbp-140h]
  __int64 (__fastcall *v60)(int, int, int, int, int, id); // [xsp+48h] [xbp-138h]
  __int128 v61; // [xsp+50h] [xbp-130h] BYREF
  __int128 v62; // [xsp+60h] [xbp-120h]
  __int128 v63; // [xsp+70h] [xbp-110h]
  __int128 v64; // [xsp+80h] [xbp-100h]
  __int64 v65; // [xsp+98h] [xbp-E8h] BYREF
  _BYTE v66[124]; // [xsp+A0h] [xbp-E0h] BYREF

  v3 = *(_QWORD *)&a3;
  -[DLWXHTTPSocket setReuseTimes:](self, "setReuseTimes:", -[DLWXHTTPSocket reuseTimes](self, "reuseTimes") + 1);
  v5 = -[DLWXHTTPMapEntry initWithStreamId:](objc_alloc(&OBJC_CLASS___DLWXHTTPMapEntry), "initWithStreamId:", v3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig generateSessionId](v6, "generateSessionId"));
  -[DLWXHTTPMapEntry setUuid:](v5, "setUuid:", v7);
  objc_release(v7);
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket map](self, "map"));
  v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v3));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v8, "setObject:forKeyedSubscript:", v5, v9);
  objc_release(v9);
  objc_release(v8);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  LOBYTE(v9) = -[DLWXHTTPConfig isStreamOne](v10, "isStreamOne");
  objc_release(v10);
  if ( ((unsigned __int8)v9 & 1) != 0 )
  {
    v65 = -1;
    v11 = ngtcp2_conn_open_bidi_stream(self->conn, &v65, (unsigned int)v3);
    if ( (v11 & 0x80000000) != 0 )
    {
      v19 = v11;
      v20 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
      -[DLWXHTTPSocket closeWithReason:](
        self,
        "closeWithReason:",
        CFSTR("xhttp h3 session <%@> submit headers error: %s"),
        v20,
        ngtcp2_strerror(v19));
      v17 = 0;
    }
    else
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v59 = v5;
      v54 = v3;
      v56 = (unsigned int)v3;
      if ( -[DLWXHTTPConfig isStreamOne](v12, "isStreamOne") )
      {
        v13 = objc_retainAutoreleasedReturnValue(
                -[DLWXHTTPSocket requestWithMethod:sessionId:sequence:body:grpcHeader:](
                  self,
                  "requestWithMethod:sessionId:sequence:body:grpcHeader:",
                  CFSTR("POST"),
                  0,
                  0,
                  0,
                  1));
      }
      else
      {
        v21 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPMapEntry uuid](v5, "uuid"));
        v13 = objc_retainAutoreleasedReturnValue(
                -[DLWXHTTPSocket requestWithMethod:sessionId:sequence:body:grpcHeader:](
                  self,
                  "requestWithMethod:sessionId:sequence:body:grpcHeader:",
                  CFSTR("POST"),
                  v21,
                  0,
                  0,
                  1));
        objc_release(v21);
      }
      objc_release(v12);
      v58 = self;
      v22 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v23 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig authority](v22, "authority"));
      v24 = -[NSString UTF8String](objc_retainAutorelease(v23), "UTF8String");
      objc_release(v23);
      objc_release(v22);
      v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "path"));
      v26 = (const char *)objc_msgSend(objc_retainAutorelease(v25), "UTF8String");
      objc_release(v25);
      v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "headers"));
      v28 = 40LL * (_QWORD)objc_msgSend(v27, "count");
      objc_release(v27);
      v55 = v53;
      v29 = &v53[-((v28 + 175) & 0xFFFFFFFFFFFFFFF0LL)];
      v30 = objc_msgSend(CFSTR("POST"), "UTF8String");
      v31 = objc_msgSend(CFSTR("POST"), "length");
      *(_QWORD *)v29 = ":method";
      *((_QWORD *)v29 + 1) = v30;
      *((_QWORD *)v29 + 2) = 7;
      *((_QWORD *)v29 + 3) = v31;
      v29[32] = 2;
      *((_QWORD *)v29 + 5) = ":scheme";
      *((_QWORD *)v29 + 6) = "https";
      *(_OWORD *)(v29 + 56) = xmmword_10055F4A0;
      v29[72] = 6;
      v32 = strlen(v24);
      *((_QWORD *)v29 + 10) = ":authority";
      *((_QWORD *)v29 + 11) = v24;
      *((_QWORD *)v29 + 12) = 10;
      *((_QWORD *)v29 + 13) = v32;
      v29[112] = 2;
      v33 = strlen(v26);
      *((_QWORD *)v29 + 15) = ":path";
      *((_QWORD *)v29 + 16) = v26;
      *((_QWORD *)v29 + 17) = 5;
      *((_QWORD *)v29 + 18) = v33;
      v29[152] = 2;
      v61 = 0u;
      v62 = 0u;
      v63 = 0u;
      v64 = 0u;
      v57 = (NSString *)v13;
      v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "headers"));
      v35 = objc_msgSend(v34, "countByEnumeratingWithState:objects:count:", &v61, v66, 16);
      if ( v35 )
      {
        v36 = v35;
        v37 = *(_QWORD *)v62;
        v38 = 4;
        do
        {
          v39 = 0;
          v40 = &v29[40 * v38 + 16];
          v38 += (__int64)v36;
          do
          {
            if ( *(_QWORD *)v62 != v37 )
              objc_enumerationMutation(v34);
            v41 = *(void **)(*((_QWORD *)&v61 + 1) + 8LL * (_QWORD)v39);
            v42 = objc_retainAutoreleasedReturnValue(objc_msgSend(v41, "name"));
            *(v40 - 2) = objc_msgSend(objc_retainAutorelease(v42), "bytes");
            objc_release(v42);
            v43 = objc_retainAutoreleasedReturnValue(objc_msgSend(v41, "name"));
            *v40 = objc_msgSend(v43, "length");
            objc_release(v43);
            v44 = objc_retainAutoreleasedReturnValue(objc_msgSend(v41, "value"));
            *(v40 - 1) = objc_msgSend(objc_retainAutorelease(v44), "bytes");
            objc_release(v44);
            v45 = objc_retainAutoreleasedReturnValue(objc_msgSend(v41, "value"));
            v40[1] = objc_msgSend(v45, "length");
            objc_release(v45);
            v39 = (char *)v39 + 1;
            v40 += 5;
          }
          while ( v36 != v39 );
          v36 = objc_msgSend(v34, "countByEnumeratingWithState:objects:count:", &v61, v66, 16);
        }
        while ( v36 );
      }
      objc_release(v34);
      v60 = sub_1001C7AAC;
      v46 = v58;
      v47 = nghttp3_conn_submit_request(v58->h3conn);
      v17 = (int)v47 >= 0;
      if ( (v47 & 0x80000000) != 0 )
      {
        v51 = v47;
        v48 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](v46, "sessionId"));
        -[DLWXHTTPSocket closeWithReason:](
          v46,
          "closeWithReason:",
          CFSTR("xhttp h3 session <%@> submit headers error: %s"),
          v48,
          nghttp3_strerror(v51));
        v5 = v59;
      }
      else
      {
        v5 = v59;
        -[DLWXHTTPMapEntry setDownloadId:](v59, "setDownloadId:", v65);
        -[DLWXHTTPMapEntry setUploadId:](v5, "setUploadId:", v65);
        -[DLWXHTTP3Socket flushEgress](v46, "flushEgress");
        v48 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](v46, "session"));
        v49 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](v48, "delegate"));
        v50 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](v46, "session"));
        -[DLWMuxSessionDelegate muxSession:didHandshakeWithStreamId:](
          v49,
          "muxSession:didHandshakeWithStreamId:",
          v50,
          v54);
        objc_release(v50);
        objc_release(v49);
      }
      v20 = v57;
      objc_release(v48);
    }
    p_isa = v20;
  }
  else
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket downloadSocket](self, "downloadSocket"));
    v15 = v14;
    if ( !v14 )
      v14 = self;
    v16 = objc_retain(v14);
    objc_release(v15);
    v17 = -[DLWXHTTP3Socket submitDownloadRequestForEntry:](v16, "submitDownloadRequestForEntry:", v5);
    p_isa = (NSString *)&v16->super.super.isa;
  }
  objc_release(p_isa);
  objc_release(v5);
  return v17;
}
