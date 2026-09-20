// -[DLWXHTTP2Socket submitPacket:withStreamId:] @ 0x1000c04b4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWXHTTP2Socket submitPacket:withStreamId:](DLWXHTTP2Socket *self, SEL a2, id a3, unsigned int a4)
{
  __int64 v4; // x21
  id v6; // x20
  NSMutableDictionary *v7; // x22
  NSNumber *v8; // x23
  void *v9; // x21
  DLWXHTTPConfig *v10; // x22
  NSString *v11; // x23
  const char *v12; // x28
  void *v13; // x23
  NSNumber *v14; // x22
  NSString *v15; // x19
  DLWXHTTPConfig *v16; // x22
  NSString *v17; // x23
  void *v18; // x25
  id v19; // x21
  void *v20; // x0
  void *v21; // x22
  NSData *v22; // x0
  NSData *v23; // x20
  void *v24; // x23
  const char *v25; // x22
  void *v26; // x23
  __int64 v27; // x19
  char *v28; // x27
  NSString *v29; // x26
  DLWXHTTPConfig *v30; // x23
  NSString *v31; // x25
  const char *v32; // x20
  size_t v33; // x0
  size_t v34; // x0
  size_t v35; // x0
  __int64 v36; // x28
  const char *v37; // x20
  NSUInteger v38; // x0
  void *v39; // x23
  void *v40; // x0
  void *v41; // x22
  __int64 v42; // x26
  char *v43; // x19
  void *v44; // x21
  char *v45; // x27
  void *v46; // x20
  void *v47; // x25
  void *v48; // x25
  void *v49; // x25
  void *v50; // x20
  __int64 v51; // x23
  NSData *v52; // x24
  NSUInteger v53; // x0
  DLWXHTTP2Socket *v54; // x21
  __int64 v55; // x1
  __int64 v56; // x0
  __int64 v57; // x22
  id v58; // x19
  NSString *v59; // x20
  DLWXHTTPSession *v60; // x20
  DLWMuxSessionDelegate *v61; // x22
  DLWXHTTPSession *v62; // x21
  __int64 v63; // [xsp+10h] [xbp-180h] BYREF
  NSString *v64; // [xsp+18h] [xbp-178h]
  __int64 *v65; // [xsp+20h] [xbp-170h]
  NSData *v66; // [xsp+28h] [xbp-168h]
  __int64 v67; // [xsp+30h] [xbp-160h]
  id v68; // [xsp+38h] [xbp-158h]
  NSString *v69; // [xsp+40h] [xbp-150h]
  unsigned int v70; // [xsp+4Ch] [xbp-144h]
  DLWXHTTP2Socket *v71; // [xsp+50h] [xbp-140h]
  id v72; // [xsp+58h] [xbp-138h]
  id v73; // [xsp+60h] [xbp-130h]
  char *v74; // [xsp+68h] [xbp-128h]
  __int128 v75; // [xsp+70h] [xbp-120h] BYREF
  __int128 v76; // [xsp+80h] [xbp-110h]
  __int128 v77; // [xsp+90h] [xbp-100h]
  __int128 v78; // [xsp+A0h] [xbp-F0h]
  _BYTE v79[104]; // [xsp+B0h] [xbp-E0h] BYREF

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  if ( self->h2session && !-[DLWXHTTPSocket closed](self, "closed") )
  {
    v67 = 112;
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket map](self, "map"));
    v70 = v4;
    v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v4));
    v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v8));
    objc_release(v8);
    objc_release(v7);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig authority](v10, "authority"));
    v12 = -[NSString UTF8String](objc_retainAutorelease(v11), "UTF8String");
    objc_release(v11);
    objc_release(v10);
    v13 = objc_msgSend(v9, "sequence");
    objc_msgSend(v9, "setSequence:", (unsigned int)((_DWORD)v13 + 1));
    v14 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v13));
    v15 = objc_retainAutoreleasedReturnValue(-[NSNumber stringValue](v14, "stringValue"));
    objc_release(v14);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkHTTPMethod](v16, "uplinkHTTPMethod"));
    v72 = v9;
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "uuid"));
    v69 = v15;
    v19 = objc_retainAutoreleasedReturnValue(
            -[DLWXHTTPSocket requestWithMethod:sessionId:sequence:body:grpcHeader:](
              self,
              "requestWithMethod:sessionId:sequence:body:grpcHeader:",
              v17,
              v18,
              v15,
              v6,
              0));
    objc_release(v18);
    objc_release(v17);
    objc_release(v16);
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "body"));
    v21 = v20;
    v73 = v6;
    if ( v20 )
      v22 = objc_retain(v20);
    else
      v22 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
    v23 = v22;
    objc_release(v21);
    v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "path"));
    v25 = (const char *)objc_msgSend(objc_retainAutorelease(v24), "UTF8String");
    objc_release(v24);
    v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "headers"));
    v27 = 40LL * (_QWORD)objc_msgSend(v26, "count");
    objc_release(v26);
    v65 = &v63;
    v28 = (char *)&v63 - ((v27 + 215) & 0xFFFFFFFFFFFFFFF0LL);
    v66 = v23;
    v29 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("%zu"),
              -[NSData length](v23, "length")));
    v71 = self;
    v30 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v31 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkHTTPMethod](v30, "uplinkHTTPMethod"));
    v32 = -[NSString UTF8String](objc_retainAutorelease(v31), "UTF8String");
    objc_release(v31);
    objc_release(v30);
    v33 = strlen(v32);
    *(_QWORD *)v28 = ":method";
    *((_QWORD *)v28 + 1) = v32;
    *((_QWORD *)v28 + 2) = 7;
    *((_QWORD *)v28 + 3) = v33;
    v28[32] = 2;
    *((_QWORD *)v28 + 5) = ":scheme";
    *((_QWORD *)v28 + 6) = "https";
    *(_OWORD *)(v28 + 56) = xmmword_10055F4A0;
    v28[72] = 6;
    v34 = strlen(v12);
    *((_QWORD *)v28 + 10) = ":authority";
    *((_QWORD *)v28 + 11) = v12;
    *((_QWORD *)v28 + 12) = 10;
    *((_QWORD *)v28 + 13) = v34;
    v28[112] = 2;
    v35 = strlen(v25);
    *((_QWORD *)v28 + 15) = ":path";
    *((_QWORD *)v28 + 16) = v25;
    v36 = 5;
    *((_QWORD *)v28 + 17) = 5;
    *((_QWORD *)v28 + 18) = v35;
    v28[152] = 2;
    v37 = -[NSString UTF8String](objc_retainAutorelease(v29), "UTF8String");
    v64 = v29;
    v38 = -[NSString length](v29, "length");
    *((_QWORD *)v28 + 20) = "content-length";
    *((_QWORD *)v28 + 21) = v37;
    *((_QWORD *)v28 + 22) = 14;
    *((_QWORD *)v28 + 23) = v38;
    v74 = v28;
    v28[192] = 2;
    v75 = 0u;
    v76 = 0u;
    v77 = 0u;
    v78 = 0u;
    v68 = v19;
    v39 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "headers"));
    v40 = objc_msgSend(v39, "countByEnumeratingWithState:objects:count:", &v75, v79, 16);
    if ( v40 )
    {
      v41 = v40;
      v42 = *(_QWORD *)v76;
      v43 = v74 + 16;
      v36 = 5;
      do
      {
        v44 = 0;
        v45 = &v43[40 * v36];
        v36 += (__int64)v41;
        do
        {
          if ( *(_QWORD *)v76 != v42 )
            objc_enumerationMutation(v39);
          v46 = *(void **)(*((_QWORD *)&v75 + 1) + 8LL * (_QWORD)v44);
          v47 = objc_retainAutoreleasedReturnValue(objc_msgSend(v46, "name"));
          *((_QWORD *)v45 - 2) = objc_msgSend(objc_retainAutorelease(v47), "bytes");
          objc_release(v47);
          v48 = objc_retainAutoreleasedReturnValue(objc_msgSend(v46, "name"));
          *(_QWORD *)v45 = objc_msgSend(v48, "length");
          objc_release(v48);
          v49 = objc_retainAutoreleasedReturnValue(objc_msgSend(v46, "value"));
          *((_QWORD *)v45 - 1) = objc_msgSend(objc_retainAutorelease(v49), "bytes");
          objc_release(v49);
          v50 = objc_retainAutoreleasedReturnValue(objc_msgSend(v46, "value"));
          *((_QWORD *)v45 + 1) = objc_msgSend(v50, "length");
          objc_release(v50);
          v45[16] = 6;
          v44 = (char *)v44 + 1;
          v45 += 40;
        }
        while ( v41 != v44 );
        v41 = objc_msgSend(v39, "countByEnumeratingWithState:objects:count:", &v75, v79, 16);
      }
      while ( v41 );
    }
    objc_release(v39);
    v51 = v70;
    v52 = v66;
    v53 = -[NSData length](v66, "length");
    v54 = v71;
    if ( v53 )
      v55 = 4;
    else
      v55 = 5;
    v56 = nghttp2_submit_headers(
            *(Class *)((char *)&v71->super.super.isa + v67),
            v55,
            0xFFFFFFFFLL,
            0,
            v74,
            v36,
            (unsigned int)v51);
    v57 = v56;
    if ( (v56 & 0x80000000) != 0 )
    {
      v59 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](v54, "sessionId"));
      -[DLWXHTTPSocket closeWithReason:](
        v54,
        "closeWithReason:",
        CFSTR("xhttp h2 session <%@> submit headers error: %s"),
        v59,
        nghttp2_strerror(v57));
      objc_release(v59);
      v58 = v72;
    }
    else
    {
      v58 = v72;
      objc_msgSend(v72, "setUploadId:", (unsigned int)v56);
      objc_msgSend(v58, "setUploadCount:", (char *)objc_msgSend(v58, "uploadCount") + 1);
      -[DLWXHTTP2Socket flushEgress](v54, "flushEgress");
      if ( -[NSData length](v52, "length") )
      {
        -[DLWXHTTP2Socket submitPayload:withStreamId:](v54, "submitPayload:withStreamId:", v52, v51);
      }
      else
      {
        v60 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](v54, "session"));
        v61 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](v60, "delegate"));
        v62 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](v54, "session"));
        -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](
          v61,
          "muxSession:didWriteDataWithStreamId:",
          v62,
          v51);
        objc_release(v62);
        objc_release(v61);
        objc_release(v60);
      }
    }
    objc_release(v64);
    objc_release(v52);
    objc_release(v68);
    objc_release(v69);
    objc_release(v58);
    v6 = v73;
  }
  objc_release(v6);
}
