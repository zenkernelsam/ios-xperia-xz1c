// -[DLWXHTTP3Socket doWriteData] @ 0x1001c8088
void __cdecl -[DLWXHTTP3Socket doWriteData](DLWXHTTP3Socket *self, SEL a2)
{
  __int64 streamId; // x25
  NSMutableDictionary *v4; // x21
  NSNumber *v5; // x22
  void *v6; // x24
  DLWXHTTPConfig *v7; // x21
  unsigned int v8; // w22
  nghttp3_conn *h3conn; // x21
  void *v10; // x0
  DLWXHTTPWritePacket *v11; // x0
  __int64 v12; // x0
  __int64 v13; // x21
  NSString *v14; // x22
  NSString *v15; // x0
  __int64 v16; // x0
  DLWXHTTPConfig *v17; // x22
  void *v18; // x25
  NSNumber *v19; // x21
  NSString *v20; // x19
  __int64 v21; // x21
  DLWXHTTPWritePacket *currentWrite; // x8
  NSData *buffer; // x0
  NSData *v24; // x22
  DLWXHTTPConfig *v25; // x21
  NSString *v26; // x25
  void *v27; // x26
  DLWXHTTPConfig *v28; // x27
  id v29; // x23
  DLWXHTTPConfig *v30; // x21
  NSString *v31; // x25
  const char *v32; // x26
  void *v33; // x21
  const char *v34; // x27
  void *v35; // x21
  __int64 v36; // x19
  char *v37; // x24
  DLWXHTTPConfig *v38; // x21
  NSString *v39; // x28
  const char *v40; // x22
  size_t v41; // x0
  size_t v42; // x0
  size_t v43; // x0
  void *v44; // x27
  void *v45; // x0
  void *v46; // x28
  __int64 v47; // x23
  char *v48; // x24
  __int64 v49; // x26
  void *v50; // x25
  char *v51; // x19
  void *v52; // x21
  void *v53; // x22
  void *v54; // x22
  void *v55; // x22
  void *v56; // x21
  id v57; // x28
  void *v58; // x21
  __int64 v59; // x23
  void *v60; // x21
  void *v61; // x19
  NSData *v62; // x28
  NSData *v63; // x21
  __int64 v64; // x0
  DLWXHTTPConfig *v65; // x21
  unsigned int v66; // w22
  void *v67; // x21
  NSString *v68; // x0
  __int64 v69; // x21
  NSString *v70; // x22
  __int64 v71; // x19
  unsigned int *v72; // x0
  __int64 v73; // x8
  __int64 v74; // x23
  DLWXHTTPSession *v75; // x21
  DLWMuxSessionDelegate *v76; // x22
  DLWXHTTPSession *v77; // x25
  _QWORD v78[4]; // [xsp+10h] [xbp-180h] BYREF
  NSData *v79; // [xsp+30h] [xbp-160h]
  NSString *v80; // [xsp+38h] [xbp-158h]
  __int64 v81; // [xsp+40h] [xbp-150h]
  void *v82; // [xsp+48h] [xbp-148h]
  id v83; // [xsp+50h] [xbp-140h]
  __int64 (__fastcall *v84)(int, int, int, int, int, id); // [xsp+58h] [xbp-138h]
  __int128 v85; // [xsp+60h] [xbp-130h] BYREF
  __int128 v86; // [xsp+70h] [xbp-120h]
  __int128 v87; // [xsp+80h] [xbp-110h]
  __int128 v88; // [xsp+90h] [xbp-100h]
  __int64 v89; // [xsp+A8h] [xbp-E8h] BYREF
  _BYTE v90[104]; // [xsp+B0h] [xbp-E0h] BYREF

  v89 = -1;
  streamId = self->currentWrite->streamId;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket map](self, "map"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", streamId));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", v5));
  objc_release(v5);
  objc_release(v4);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v8 = -[DLWXHTTPConfig isStreamOne](v7, "isStreamOne");
    objc_release(v7);
    if ( v8 )
    {
      h3conn = self->h3conn;
      v10 = objc_msgSend(v6, "downloadId");
LABEL_7:
      v12 = nghttp3_conn_resume_stream(h3conn, v10);
      if ( (v12 & 0x80000000) == 0 )
      {
        -[DLWXHTTP3Socket flushEgress](self, "flushEgress");
        goto LABEL_43;
      }
      v13 = v12;
      v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
      -[DLWXHTTPSocket closeWithReason:](
        self,
        "closeWithReason:",
        CFSTR("xhttp h3 session <%@> resume stream error: %s"),
        v14,
        ngtcp2_strerror(v13));
      goto LABEL_10;
    }
    if ( objc_msgSend(v6, "uploadId") != (void *)-1LL )
    {
      h3conn = self->h3conn;
      v10 = objc_msgSend(v6, "uploadId");
      goto LABEL_7;
    }
    v16 = ngtcp2_conn_open_bidi_stream(self->conn, &v89, streamId);
    if ( (v16 & 0x80000000) != 0 )
    {
      v21 = v16;
      if ( (_DWORD)v16 == -206 )
      {
        self->flags |= 0x100u;
        goto LABEL_43;
      }
      v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
      -[DLWXHTTPSocket closeWithReason:](
        self,
        "closeWithReason:",
        CFSTR("xhttp h3 session <%@> submit headers error: %s"),
        v14,
        ngtcp2_strerror(v21));
LABEL_10:
      v15 = v14;
LABEL_42:
      objc_release(v15);
      goto LABEL_43;
    }
    v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v78[3] = streamId;
    if ( -[DLWXHTTPConfig isPacketUp](v17, "isPacketUp") )
    {
      v18 = objc_msgSend(v6, "sequence");
      objc_msgSend(v6, "setSequence:", (unsigned int)((_DWORD)v18 + 1));
      v19 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v18));
      v20 = objc_retainAutoreleasedReturnValue(-[NSNumber stringValue](v19, "stringValue"));
      objc_release(v19);
    }
    else
    {
      v20 = 0;
    }
    objc_release(v17);
    currentWrite = self->currentWrite;
    if ( currentWrite )
      buffer = currentWrite->buffer;
    else
      buffer = 0;
    v81 = 152;
    v24 = objc_retain(buffer);
    v25 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v26 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkHTTPMethod](v25, "uplinkHTTPMethod"));
    v82 = v6;
    v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uuid"));
    v28 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v80 = v20;
    v79 = v24;
    v29 = objc_retainAutoreleasedReturnValue(
            -[DLWXHTTPSocket requestWithMethod:sessionId:sequence:body:grpcHeader:](
              self,
              "requestWithMethod:sessionId:sequence:body:grpcHeader:",
              v26,
              v27,
              v20,
              v24,
              (unsigned int)-[DLWXHTTPConfig isPacketUp](v28, "isPacketUp") ^ 1));
    objc_release(v28);
    objc_release(v27);
    objc_release(v26);
    objc_release(v25);
    v30 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v31 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig authority](v30, "authority"));
    v32 = -[NSString UTF8String](objc_retainAutorelease(v31), "UTF8String");
    objc_release(v31);
    objc_release(v30);
    v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v29, "path"));
    v34 = (const char *)objc_msgSend(objc_retainAutorelease(v33), "UTF8String");
    objc_release(v33);
    v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v29, "headers"));
    v36 = 40LL * (_QWORD)objc_msgSend(v35, "count");
    objc_release(v35);
    v78[2] = v78;
    v37 = (char *)v78 - ((v36 + 175) & 0xFFFFFFFFFFFFFFF0LL);
    v38 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v39 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkHTTPMethod](v38, "uplinkHTTPMethod"));
    v40 = -[NSString UTF8String](objc_retainAutorelease(v39), "UTF8String");
    objc_release(v39);
    objc_release(v38);
    v41 = strlen(v40);
    *(_QWORD *)v37 = ":method";
    *((_QWORD *)v37 + 1) = v40;
    *((_QWORD *)v37 + 2) = 7;
    *((_QWORD *)v37 + 3) = v41;
    v37[32] = 2;
    *((_QWORD *)v37 + 5) = ":scheme";
    *((_QWORD *)v37 + 6) = "https";
    *(_OWORD *)(v37 + 56) = xmmword_10055F4A0;
    v37[72] = 6;
    v42 = strlen(v32);
    *((_QWORD *)v37 + 10) = ":authority";
    *((_QWORD *)v37 + 11) = v32;
    *((_QWORD *)v37 + 12) = 10;
    *((_QWORD *)v37 + 13) = v42;
    v37[112] = 2;
    v43 = strlen(v34);
    *((_QWORD *)v37 + 15) = ":path";
    *((_QWORD *)v37 + 16) = v34;
    *((_QWORD *)v37 + 17) = 5;
    *((_QWORD *)v37 + 18) = v43;
    v37[152] = 2;
    v85 = 0u;
    v86 = 0u;
    v87 = 0u;
    v88 = 0u;
    v83 = v29;
    v44 = objc_retainAutoreleasedReturnValue(objc_msgSend(v29, "headers"));
    v45 = objc_msgSend(v44, "countByEnumeratingWithState:objects:count:", &v85, v90, 16);
    v78[1] = v37;
    if ( v45 )
    {
      v46 = v45;
      v47 = *(_QWORD *)v86;
      v48 = v37 + 16;
      v49 = 4;
      do
      {
        v50 = 0;
        v51 = &v48[40 * v49];
        v49 += (__int64)v46;
        do
        {
          if ( *(_QWORD *)v86 != v47 )
            objc_enumerationMutation(v44);
          v52 = *(void **)(*((_QWORD *)&v85 + 1) + 8LL * (_QWORD)v50);
          v53 = objc_retainAutoreleasedReturnValue(objc_msgSend(v52, "name"));
          *((_QWORD *)v51 - 2) = objc_msgSend(objc_retainAutorelease(v53), "bytes");
          objc_release(v53);
          v54 = objc_retainAutoreleasedReturnValue(objc_msgSend(v52, "name"));
          *(_QWORD *)v51 = objc_msgSend(v54, "length");
          objc_release(v54);
          v55 = objc_retainAutoreleasedReturnValue(objc_msgSend(v52, "value"));
          *((_QWORD *)v51 - 1) = objc_msgSend(objc_retainAutorelease(v55), "bytes");
          objc_release(v55);
          v56 = objc_retainAutoreleasedReturnValue(objc_msgSend(v52, "value"));
          *((_QWORD *)v51 + 1) = objc_msgSend(v56, "length");
          objc_release(v56);
          v50 = (char *)v50 + 1;
          v51 += 40;
        }
        while ( v46 != v50 );
        v46 = objc_msgSend(v44, "countByEnumeratingWithState:objects:count:", &v85, v90, 16);
      }
      while ( v46 );
    }
    objc_release(v44);
    v84 = sub_1001C7AAC;
    v57 = v83;
    v58 = objc_retainAutoreleasedReturnValue(objc_msgSend(v83, "body"));
    objc_msgSend(v58, "length");
    objc_release(v58);
    v59 = v81;
    v6 = v82;
    if ( *(Class *)((char *)&self->super.super.isa + v81) )
    {
      v60 = objc_retainAutoreleasedReturnValue(objc_msgSend(v57, "body"));
      v61 = (void *)(*(_QWORD **)((char *)&self->super.super.isa + v59))[1];
      objc_release(v60);
      if ( v60 != v61 )
      {
        v62 = objc_retainAutoreleasedReturnValue(objc_msgSend(v57, "body"));
        v63 = v62;
        if ( !v62 )
          v63 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
        objc_storeStrong(*(id **)((char *)&self->super.super.isa + v59) + 1, v63);
        if ( !v62 )
          objc_release(v63);
        objc_release(v62);
        v57 = v83;
      }
    }
    v64 = nghttp3_conn_submit_request(self->h3conn);
    if ( (v64 & 0x80000000) != 0 )
    {
      v69 = v64;
      v70 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
      -[DLWXHTTPSocket closeWithReason:](
        self,
        "closeWithReason:",
        CFSTR("xhttp h3 session <%@> submit headers error: %s"),
        v70,
        nghttp3_strerror(v69));
      v68 = v70;
    }
    else
    {
      v65 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v66 = -[DLWXHTTPConfig isStreamUp](v65, "isStreamUp");
      objc_release(v65);
      if ( v66 )
        objc_msgSend(v6, "setUploadId:", v89);
      -[DLWXHTTP3Socket flushEgress](self, "flushEgress");
      v67 = objc_retainAutoreleasedReturnValue(objc_msgSend(v57, "body"));
      if ( !objc_msgSend(v67, "length") )
      {
        v71 = *(__int64 *)((char *)&self->super.super.isa + v59);
        objc_release(v67);
        if ( v71 )
        {
          v72 = *(unsigned int **)((char *)&self->super.super.isa + v59);
          v73 = v59;
          v74 = v72[6];
          *(Class *)((char *)&self->super.super.isa + v73) = 0;
          objc_release(v72);
          if ( !-[DLWXHTTPSocket closed](self, "closed") )
          {
            v75 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
            v76 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](v75, "delegate"));
            v77 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
            -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](
              v76,
              "muxSession:didWriteDataWithStreamId:",
              v77,
              v74);
            objc_release(v77);
            objc_release(v76);
            objc_release(v75);
          }
          -[DLWXHTTP3Socket maybeDequeueWrite](self, "maybeDequeueWrite");
        }
        goto LABEL_41;
      }
      v68 = (NSString *)v67;
    }
    objc_release(v68);
LABEL_41:
    objc_release(v57);
    objc_release(v79);
    v15 = v80;
    goto LABEL_42;
  }
  v11 = self->currentWrite;
  self->currentWrite = 0;
  objc_release(v11);
  -[DLWXHTTP3Socket maybeDequeueWrite](self, "maybeDequeueWrite");
LABEL_43:
  objc_release(v6);
}
