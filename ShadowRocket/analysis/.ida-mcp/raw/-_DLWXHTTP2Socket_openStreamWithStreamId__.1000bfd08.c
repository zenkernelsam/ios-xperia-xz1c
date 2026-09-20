// -[DLWXHTTP2Socket openStreamWithStreamId:] @ 0x1000bfd08
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWXHTTP2Socket openStreamWithStreamId:](DLWXHTTP2Socket *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x21
  unsigned int v5; // w22
  DLWXHTTPMapEntry *v6; // x20
  DLWXHTTPConfig *v7; // x22
  id v8; // x23
  NSMutableDictionary *v9; // x22
  NSNumber *v10; // x23
  DLWXHTTPConfig *v11; // x22
  NSString *v12; // x23
  const char *v13; // x24
  DLWXHTTPConfig *v14; // x22
  DLWXHTTP2Socket *v15; // x0
  DLWXHTTP2Socket *v16; // x22
  DLWXHTTP2Socket *v17; // x23
  DLWXHTTPConfig *v18; // x23
  id v19; // x20
  NSString *v20; // x25
  void *v21; // x23
  const char *v22; // x25
  void *v23; // x23
  __int64 v24; // x19
  char *v25; // x23
  size_t v26; // x0
  size_t v27; // x0
  void *v28; // x24
  void *v29; // x0
  void *v30; // x26
  __int64 v31; // x21
  char *v32; // x20
  __int64 v33; // x25
  void *v34; // x19
  char *v35; // x23
  void *v36; // x27
  void *v37; // x28
  void *v38; // x28
  void *v39; // x28
  void *v40; // x27
  DLWXHTTP2Socket *v41; // x19
  __int64 v42; // x0
  __int64 v43; // x23
  unsigned int v44; // w23
  DLWXHTTPConfig *v45; // x24
  unsigned int v46; // w25
  NSString *v47; // x24
  __int64 v49; // [xsp+10h] [xbp-160h] BYREF
  char *v50; // [xsp+18h] [xbp-158h]
  __int64 *v51; // [xsp+20h] [xbp-150h]
  __int64 v52; // [xsp+28h] [xbp-148h]
  id v53; // [xsp+30h] [xbp-140h]
  __int64 v54; // [xsp+38h] [xbp-138h]
  DLWXHTTPMapEntry *v55; // [xsp+40h] [xbp-130h]
  DLWXHTTP2Socket *v56; // [xsp+48h] [xbp-128h]
  __int128 v57; // [xsp+50h] [xbp-120h] BYREF
  __int128 v58; // [xsp+60h] [xbp-110h]
  __int128 v59; // [xsp+70h] [xbp-100h]
  __int128 v60; // [xsp+80h] [xbp-F0h]
  _BYTE v61[128]; // [xsp+90h] [xbp-E0h] BYREF

  if ( self->h2session && (v3 = *(_QWORD *)&a3, !-[DLWXHTTPSocket closed](self, "closed")) )
  {
    -[DLWXHTTPSocket setReuseTimes:](self, "setReuseTimes:", -[DLWXHTTPSocket reuseTimes](self, "reuseTimes") + 1);
    v6 = -[DLWXHTTPMapEntry initWithStreamId:](objc_alloc(&OBJC_CLASS___DLWXHTTPMapEntry), "initWithStreamId:", v3);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig generateSessionId](v7, "generateSessionId"));
    -[DLWXHTTPMapEntry setUuid:](v6, "setUuid:", v8);
    objc_release(v8);
    objc_release(v7);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket map](self, "map"));
    v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v3));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v9, "setObject:forKeyedSubscript:", v6, v10);
    objc_release(v10);
    objc_release(v9);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig authority](v11, "authority"));
    v13 = -[NSString UTF8String](objc_retainAutorelease(v12), "UTF8String");
    objc_release(v12);
    objc_release(v11);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    LOBYTE(v12) = -[DLWXHTTPConfig isStreamOne](v14, "isStreamOne");
    objc_release(v14);
    if ( ((unsigned __int8)v12 & 1) != 0 )
      goto LABEL_8;
    v15 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket downloadSocket](self, "downloadSocket"));
    v16 = v15;
    if ( !v15 )
      v15 = self;
    v17 = objc_retain(v15);
    objc_release(v16);
    v5 = -[DLWXHTTP2Socket submitDownloadRequestForEntry:](v17, "submitDownloadRequestForEntry:", v6);
    objc_release(v17);
    if ( v5 )
    {
LABEL_8:
      v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v56 = self;
      v55 = v6;
      v54 = 112;
      v52 = (unsigned int)v3;
      if ( -[DLWXHTTPConfig isStreamOne](v18, "isStreamOne") )
      {
        v19 = objc_retainAutoreleasedReturnValue(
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
        v20 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPMapEntry uuid](v6, "uuid"));
        v19 = objc_retainAutoreleasedReturnValue(
                -[DLWXHTTPSocket requestWithMethod:sessionId:sequence:body:grpcHeader:](
                  self,
                  "requestWithMethod:sessionId:sequence:body:grpcHeader:",
                  CFSTR("POST"),
                  v20,
                  0,
                  0,
                  1));
        objc_release(v20);
      }
      objc_release(v18);
      v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "path"));
      v22 = (const char *)objc_msgSend(objc_retainAutorelease(v21), "UTF8String");
      objc_release(v21);
      v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "headers"));
      v24 = 40LL * (_QWORD)objc_msgSend(v23, "count");
      objc_release(v23);
      v51 = &v49;
      v25 = (char *)&v49 - ((v24 + 175) & 0xFFFFFFFFFFFFFFF0LL);
      *(_QWORD *)v25 = ":method";
      *((_QWORD *)v25 + 1) = "POST";
      *((_OWORD *)v25 + 1) = xmmword_10055F4B0;
      v25[32] = 6;
      *((_QWORD *)v25 + 5) = ":scheme";
      *((_QWORD *)v25 + 6) = "https";
      *(_OWORD *)(v25 + 56) = xmmword_10055F4A0;
      v25[72] = 6;
      v26 = strlen(v13);
      *((_QWORD *)v25 + 10) = ":authority";
      *((_QWORD *)v25 + 11) = v13;
      *((_QWORD *)v25 + 12) = 10;
      *((_QWORD *)v25 + 13) = v26;
      v25[112] = 2;
      v27 = strlen(v22);
      *((_QWORD *)v25 + 15) = ":path";
      *((_QWORD *)v25 + 16) = v22;
      *((_QWORD *)v25 + 17) = 5;
      *((_QWORD *)v25 + 18) = v27;
      v25[152] = 2;
      v57 = 0u;
      v58 = 0u;
      v59 = 0u;
      v60 = 0u;
      v53 = v19;
      v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "headers"));
      v29 = objc_msgSend(v28, "countByEnumeratingWithState:objects:count:", &v57, v61, 16);
      v50 = v25;
      if ( v29 )
      {
        v30 = v29;
        v31 = *(_QWORD *)v58;
        v32 = v25 + 16;
        v33 = 4;
        do
        {
          v34 = 0;
          v35 = &v32[40 * v33];
          v33 += (__int64)v30;
          do
          {
            if ( *(_QWORD *)v58 != v31 )
              objc_enumerationMutation(v28);
            v36 = *(void **)(*((_QWORD *)&v57 + 1) + 8LL * (_QWORD)v34);
            v37 = objc_retainAutoreleasedReturnValue(objc_msgSend(v36, "name"));
            *((_QWORD *)v35 - 2) = objc_msgSend(objc_retainAutorelease(v37), "bytes");
            objc_release(v37);
            v38 = objc_retainAutoreleasedReturnValue(objc_msgSend(v36, "name"));
            *(_QWORD *)v35 = objc_msgSend(v38, "length");
            objc_release(v38);
            v39 = objc_retainAutoreleasedReturnValue(objc_msgSend(v36, "value"));
            *((_QWORD *)v35 - 1) = objc_msgSend(objc_retainAutorelease(v39), "bytes");
            objc_release(v39);
            v40 = objc_retainAutoreleasedReturnValue(objc_msgSend(v36, "value"));
            *((_QWORD *)v35 + 1) = objc_msgSend(v40, "length");
            objc_release(v40);
            v35[16] = 6;
            v34 = (char *)v34 + 1;
            v35 += 40;
          }
          while ( v30 != v34 );
          v30 = objc_msgSend(v28, "countByEnumeratingWithState:objects:count:", &v57, v61, 16);
        }
        while ( v30 );
      }
      else
      {
        v33 = 4;
      }
      objc_release(v28);
      v41 = v56;
      v42 = nghttp2_submit_headers(*(Class *)((char *)&v56->super.super.isa + v54), 4, 0xFFFFFFFFLL, 0, v50, v33, v52);
      v43 = v42;
      LOBYTE(v5) = (int)v42 >= 0;
      if ( (v42 & 0x80000000) != 0 )
      {
        v47 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](v41, "sessionId"));
        -[DLWXHTTPSocket closeWithReason:](
          v41,
          "closeWithReason:",
          CFSTR("xhttp h2 session <%@> submit headers error: %s"),
          v47,
          nghttp2_strerror(v43));
        objc_release(v47);
        v6 = v55;
      }
      else
      {
        v44 = v42;
        v6 = v55;
        -[DLWXHTTPMapEntry setUploadId:](v55, "setUploadId:", (unsigned int)v42);
        v45 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](v41, "config"));
        v46 = -[DLWXHTTPConfig isStreamOne](v45, "isStreamOne");
        objc_release(v45);
        if ( v46 )
          -[DLWXHTTPMapEntry setDownloadId:](v6, "setDownloadId:", v44);
        -[DLWXHTTP2Socket flushEgress](v41, "flushEgress");
      }
      objc_release(v53);
    }
    objc_release(v6);
  }
  else
  {
    LOBYTE(v5) = 0;
  }
  return v5;
}
