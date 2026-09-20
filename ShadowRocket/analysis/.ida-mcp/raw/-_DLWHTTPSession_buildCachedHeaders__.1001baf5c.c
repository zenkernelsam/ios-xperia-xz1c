// -[DLWHTTPSession buildCachedHeaders:] @ 0x1001baf5c size=0x694
void __cdecl -[DLWHTTPSession buildCachedHeaders:](DLWHTTPSession *self, SEL a2, bool a3)
{
  DLWServer *v5; // x20
  NSString *v6; // x19
  DLWServer *v7; // x21
  void *v8; // x20
  NSString *v9; // x0
  NSString *v10; // x20
  char *v11; // x25
  DLWServer *v12; // x20
  id v13; // x21
  void *v14; // x24
  __int64 v15; // x1
  void *v16; // x20
  id v17; // x21
  DLWServer *v18; // x21
  id v19; // x26
  void *v20; // x27
  id v21; // x20
  _QWORD *v22; // x21
  unsigned int v23; // w0
  void (__fastcall *v24)(_QWORD *, const char *, const char *); // x8
  const char *v25; // x2
  const char *v26; // x1
  unsigned int v27; // w26
  void *v28; // x0
  __int64 v29; // x8
  unsigned __int64 v30; // x0
  char *v31; // x0
  _QWORD *v32; // x23
  unsigned int v33; // w0
  void (__fastcall *v34)(_QWORD *, const char *, const char *); // x8
  const char *v35; // x2
  const char *v36; // x1
  _QWORD *v37; // x22
  __int64 v38; // [xsp+8h] [xbp-1B8h]
  _QWORD v39[4]; // [xsp+18h] [xbp-1A8h] BYREF
  id v40; // [xsp+38h] [xbp-188h]
  _QWORD v41[7]; // [xsp+40h] [xbp-180h] BYREF
  bool v42; // [xsp+78h] [xbp-148h]
  _QWORD v43[4]; // [xsp+80h] [xbp-140h] BYREF
  _QWORD v44[4]; // [xsp+A0h] [xbp-120h] BYREF
  _QWORD v45[5]; // [xsp+C0h] [xbp-100h] BYREF
  _QWORD v46[5]; // [xsp+E8h] [xbp-D8h] BYREF
  __int64 v47; // [xsp+110h] [xbp-B0h] BYREF
  __int64 *v48; // [xsp+118h] [xbp-A8h]
  __int64 v49; // [xsp+120h] [xbp-A0h]
  __int64 v50; // [xsp+128h] [xbp-98h]
  _QWORD v51[4]; // [xsp+130h] [xbp-90h] BYREF
  id v52; // [xsp+150h] [xbp-70h]

  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v6 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWServer HTTP2Authority](v5, "HTTP2Authority"));
  objc_release(v5);
  if ( -[NSString isValidIp6Address](v6, "isValidIp6Address") )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v8 = (void *)-[DLWServer finalPort](v7, "finalPort");
    objc_release(v7);
    if ( (_DWORD)v8 && (_DWORD)v8 != 443 )
      v9 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]:%hu"), v6, v8);
    else
      v9 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]"), v6, v38);
    v10 = objc_retainAutoreleasedReturnValue(v9);
    objc_release(v6);
    v6 = v10;
  }
  v11 = -[NSString UTF8String](objc_retainAutorelease(v6), "UTF8String");
  v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWServer HTTP2Path](v12, "HTTP2Path"));
  v14 = objc_msgSend(objc_retainAutorelease(v13), "UTF8String");
  objc_release(v13);
  objc_release(v12);
  v16 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v15);
  v17 = objc_retainAutoreleasedReturnValue(+[NSURLSession browserUserAgent](&OBJC_CLASS___NSURLSession, "browserUserAgent"));
  objc_msgSend(v16, "setObject:forKeyedSubscript:", v17, CFSTR("user-agent"));
  objc_release(v17);
  v18 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v19 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsParams](v18, "obfsParams"));
  v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "headers"));
  v51[0] = _NSConcreteStackBlock;
  v51[1] = 3254779904LL;
  v51[2] = sub_1001BB62C;
  v51[3] = &unk_100718398;
  v21 = objc_retain(v16);
  v52 = v21;
  objc_msgSend(v20, "enumerateKeysAndObjectsUsingBlock:", v51);
  objc_release(v20);
  objc_release(v19);
  objc_release(v18);
  v47 = 0;
  v48 = &v47;
  v49 = 0x2020000000LL;
  v50 = 0;
  v46[0] = _NSConcreteStackBlock;
  v46[1] = 3254779904LL;
  v46[2] = sub_1001BB6D0;
  v46[3] = &unk_10071D9A8;
  v46[4] = &v47;
  v22 = objc_retainBlock(v46);
  v23 = -[DLWHTTPSession grpc](self, "grpc");
  v24 = (void (__fastcall *)(_QWORD *, const char *, const char *))v22[2];
  if ( v23 )
  {
    v24(v22, ":method", "POST");
    ((void (__fastcall *)(_QWORD *, const char *, const char *))v22[2])(v22, ":scheme", "https");
    ((void (__fastcall *)(_QWORD *, const char *, char *))v22[2])(v22, ":authority", v11);
    ((void (__fastcall *)(_QWORD *, const char *, void *))v22[2])(v22, ":path", v14);
    ((void (__fastcall *)(_QWORD *, const char *, const char *))v22[2])(v22, "accept-encoding", "identity");
    ((void (__fastcall *)(_QWORD *, const char *, const char *))v22[2])(v22, "grpc-encoding", "identity");
    ((void (__fastcall *)(_QWORD *, const char *, const char *))v22[2])(v22, "content-type", "application/grpc");
    v25 = "trailers";
    v26 = "te";
  }
  else
  {
    v24(v22, ":method", "PUT");
    ((void (__fastcall *)(_QWORD *, const char *, const char *))v22[2])(v22, ":scheme", "https");
    ((void (__fastcall *)(_QWORD *, const char *, char *))v22[2])(v22, ":authority", v11);
    ((void (__fastcall *)(_QWORD *, const char *, void *))v22[2])(v22, ":path", v14);
    v25 = "identity";
    v26 = "accept-encoding";
  }
  ((void (__fastcall *)(_QWORD *, const char *, const char *))v22[2])(v22, v26, v25);
  v45[0] = _NSConcreteStackBlock;
  v45[1] = 3254779904LL;
  v45[2] = sub_1001BB730;
  v45[3] = &unk_10071D9D8;
  v45[4] = &v47;
  objc_msgSend(v21, "enumerateKeysAndObjectsUsingBlock:", v45);
  v27 = -[DLWHTTPSession grpc](self, "grpc");
  v28 = objc_msgSend(v21, "count");
  v29 = 5;
  if ( v27 )
    v29 = 8;
  v30 = (unsigned __int64)v28 + v29;
  self->cachedHeadersCount = v30;
  self->cachedHeaders = ($9592BBB71E94C00E471CE818D902B353 *)calloc(v30, 0x28u);
  v31 = (char *)calloc(1u, v48[3]);
  self->cachedHeaderBuffer = v31;
  v44[0] = 0;
  v44[1] = v44;
  v44[2] = 0x2020000000LL;
  v44[3] = v31;
  v43[0] = 0;
  v43[1] = v43;
  v43[2] = 0x2020000000LL;
  v43[3] = 0;
  v41[0] = _NSConcreteStackBlock;
  v41[1] = 3254779904LL;
  v41[2] = sub_1001BB7B8;
  v41[3] = &unk_10071DA08;
  v41[4] = self;
  v41[5] = v43;
  v42 = a3;
  v41[6] = v44;
  v32 = objc_retainBlock(v41);
  v33 = -[DLWHTTPSession grpc](self, "grpc");
  v34 = (void (__fastcall *)(_QWORD *, const char *, const char *))v32[2];
  if ( v33 )
  {
    v34(v32, ":method", "POST");
    ((void (__fastcall *)(_QWORD *, const char *, const char *))v32[2])(v32, ":scheme", "https");
    ((void (__fastcall *)(_QWORD *, const char *, char *))v32[2])(v32, ":authority", v11);
    ((void (__fastcall *)(_QWORD *, const char *, void *))v32[2])(v32, ":path", v14);
    ((void (__fastcall *)(_QWORD *, const char *, const char *))v32[2])(v32, "accept-encoding", "identity");
    ((void (__fastcall *)(_QWORD *, const char *, const char *))v32[2])(v32, "grpc-encoding", "identity");
    ((void (__fastcall *)(_QWORD *, const char *, const char *))v32[2])(v32, "content-type", "application/grpc");
    v35 = "trailers";
    v36 = "te";
  }
  else
  {
    v34(v32, ":method", "PUT");
    ((void (__fastcall *)(_QWORD *, const char *, const char *))v32[2])(v32, ":scheme", "https");
    ((void (__fastcall *)(_QWORD *, const char *, char *))v32[2])(v32, ":authority", v11);
    ((void (__fastcall *)(_QWORD *, const char *, void *))v32[2])(v32, ":path", v14);
    v35 = "identity";
    v36 = "accept-encoding";
  }
  ((void (__fastcall *)(_QWORD *, const char *, const char *))v32[2])(v32, v36, v35);
  v39[0] = _NSConcreteStackBlock;
  v39[1] = 3254779904LL;
  v39[2] = sub_1001BB8DC;
  v39[3] = &unk_10071DA38;
  v37 = objc_retain(v32);
  v40 = v37;
  objc_msgSend(v21, "enumerateKeysAndObjectsUsingBlock:", v39);
  objc_release(v40);
  objc_release(v37);
  _Block_object_dispose(v43, 8);
  _Block_object_dispose(v44, 8);
  objc_release(v22);
  _Block_object_dispose(&v47, 8);
  objc_release(v52);
  objc_release(v21);
  objc_release(v6);
}