// -[DLWXHTTP2Socket submitDownloadRequestForEntry:] @ 0x1000bf700
bool __cdecl -[DLWXHTTP2Socket submitDownloadRequestForEntry:](DLWXHTTP2Socket *self, SEL a2, id a3)
{
  id v4; // x19
  bool v5; // w22
  DLWXHTTPConfig *v6; // x21
  NSString *v7; // x22
  const char *v8; // x24
  void *v9; // x23
  id v10; // x20
  void *v11; // x23
  const char *v12; // x25
  void *v13; // x23
  __int64 v14; // x19
  char *v15; // x23
  size_t v16; // x0
  size_t v17; // x0
  void *v18; // x24
  void *v19; // x0
  void *v20; // x26
  __int64 v21; // x21
  char *v22; // x19
  __int64 v23; // x25
  void *v24; // x20
  char *v25; // x23
  void *v26; // x27
  void *v27; // x28
  void *v28; // x28
  void *v29; // x28
  void *v30; // x27
  DLWXHTTP2Socket *v31; // x20
  __int64 v32; // x0
  __int64 v33; // x23
  NSString *v34; // x24
  __int64 v36; // [xsp+10h] [xbp-160h] BYREF
  char *v37; // [xsp+18h] [xbp-158h]
  __int64 *v38; // [xsp+20h] [xbp-150h]
  __int64 v39; // [xsp+28h] [xbp-148h]
  id v40; // [xsp+30h] [xbp-140h]
  __int64 v41; // [xsp+38h] [xbp-138h]
  DLWXHTTP2Socket *v42; // [xsp+40h] [xbp-130h]
  id v43; // [xsp+48h] [xbp-128h]
  __int128 v44; // [xsp+50h] [xbp-120h] BYREF
  __int128 v45; // [xsp+60h] [xbp-110h]
  __int128 v46; // [xsp+70h] [xbp-100h]
  __int128 v47; // [xsp+80h] [xbp-F0h]
  _BYTE v48[128]; // [xsp+90h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  if ( self->h2session && !-[DLWXHTTPSocket closed](self, "closed") )
  {
    v41 = 112;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadAuthority](v6, "downloadAuthority"));
    v8 = -[NSString UTF8String](objc_retainAutorelease(v7), "UTF8String");
    objc_release(v7);
    objc_release(v6);
    v39 = (unsigned int)objc_msgSend(v4, "streamId");
    v43 = v4;
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
    v42 = self;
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
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "path"));
    v12 = (const char *)objc_msgSend(objc_retainAutorelease(v11), "UTF8String");
    objc_release(v11);
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "headers"));
    v14 = 40LL * (_QWORD)objc_msgSend(v13, "count");
    objc_release(v13);
    v38 = &v36;
    v15 = (char *)&v36 - ((v14 + 175) & 0xFFFFFFFFFFFFFFF0LL);
    *(_QWORD *)v15 = ":method";
    *((_QWORD *)v15 + 1) = "GET";
    *((_OWORD *)v15 + 1) = xmmword_10055F490;
    v15[32] = 6;
    *((_QWORD *)v15 + 5) = ":scheme";
    *((_QWORD *)v15 + 6) = "https";
    *(_OWORD *)(v15 + 56) = xmmword_10055F4A0;
    v15[72] = 6;
    v16 = strlen(v8);
    *((_QWORD *)v15 + 10) = ":authority";
    *((_QWORD *)v15 + 11) = v8;
    *((_QWORD *)v15 + 12) = 10;
    *((_QWORD *)v15 + 13) = v16;
    v15[112] = 2;
    v17 = strlen(v12);
    *((_QWORD *)v15 + 15) = ":path";
    *((_QWORD *)v15 + 16) = v12;
    *((_QWORD *)v15 + 17) = 5;
    *((_QWORD *)v15 + 18) = v17;
    v15[152] = 2;
    v44 = 0u;
    v45 = 0u;
    v46 = 0u;
    v47 = 0u;
    v40 = v10;
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "headers"));
    v19 = objc_msgSend(v18, "countByEnumeratingWithState:objects:count:", &v44, v48, 16);
    v37 = v15;
    if ( v19 )
    {
      v20 = v19;
      v21 = *(_QWORD *)v45;
      v22 = v15 + 16;
      v23 = 4;
      do
      {
        v24 = 0;
        v25 = &v22[40 * v23];
        v23 += (__int64)v20;
        do
        {
          if ( *(_QWORD *)v45 != v21 )
            objc_enumerationMutation(v18);
          v26 = *(void **)(*((_QWORD *)&v44 + 1) + 8LL * (_QWORD)v24);
          v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "name"));
          *((_QWORD *)v25 - 2) = objc_msgSend(objc_retainAutorelease(v27), "bytes");
          objc_release(v27);
          v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "name"));
          *(_QWORD *)v25 = objc_msgSend(v28, "length");
          objc_release(v28);
          v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "value"));
          *((_QWORD *)v25 - 1) = objc_msgSend(objc_retainAutorelease(v29), "bytes");
          objc_release(v29);
          v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "value"));
          *((_QWORD *)v25 + 1) = objc_msgSend(v30, "length");
          objc_release(v30);
          v25[16] = 6;
          v24 = (char *)v24 + 1;
          v25 += 40;
        }
        while ( v20 != v24 );
        v20 = objc_msgSend(v18, "countByEnumeratingWithState:objects:count:", &v44, v48, 16);
      }
      while ( v20 );
    }
    else
    {
      v23 = 4;
    }
    objc_release(v18);
    v31 = v42;
    v32 = nghttp2_submit_headers(*(Class *)((char *)&v42->super.super.isa + v41), 5, 0xFFFFFFFFLL, 0, v37, v23, v39);
    v33 = v32;
    v5 = (int)v32 >= 0;
    if ( (v32 & 0x80000000) != 0 )
    {
      v34 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](v31, "sessionId"));
      -[DLWXHTTPSocket closeWithReason:](
        v31,
        "closeWithReason:",
        CFSTR("xhttp h2 session <%@> submit headers error: %s"),
        v34,
        nghttp2_strerror(v33));
      objc_release(v34);
      v4 = v43;
    }
    else
    {
      v4 = v43;
      objc_msgSend(v43, "setDownloadId:", (unsigned int)v32);
      -[DLWXHTTP2Socket flushEgress](v31, "flushEgress");
    }
    objc_release(v40);
  }
  else
  {
    v5 = 0;
  }
  objc_release(v4);
  return v5;
}
