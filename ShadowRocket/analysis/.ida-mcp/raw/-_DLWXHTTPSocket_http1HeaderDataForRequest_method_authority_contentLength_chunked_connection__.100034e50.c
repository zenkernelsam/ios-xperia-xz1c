// -[DLWXHTTPSocket http1HeaderDataForRequest:method:authority:contentLength:chunked:connection:] @ 0x100034e50
id __cdecl -[DLWXHTTPSocket http1HeaderDataForRequest:method:authority:contentLength:chunked:connection:](
        DLWXHTTPSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        bool a7,
        id a8)
{
  _BOOL4 v9; // w26
  id v14; // x19
  id v15; // x23
  id v16; // x21
  id v17; // x24
  id v18; // x28
  void *v19; // x22
  void *v20; // x0
  void *v21; // x20
  NSString *v22; // x25
  DLWXHTTPConfig *v23; // x28
  NSString *v24; // x21
  DLWXHTTPConfig *v25; // x0
  NSData *v26; // x20
  NSString *v27; // x20
  NSData *v28; // x21
  void *v29; // x20
  NSString *v30; // x20
  NSData *v31; // x21
  void *v32; // x26
  void *v33; // x0
  void *v34; // x28
  __int64 v35; // x23
  void *i; // x24
  void *v37; // x21
  void *v38; // x25
  void *v39; // x25
  void *v40; // x21
  void *v41; // x21
  void *v42; // x20
  NSString *v44; // [xsp+18h] [xbp-148h]
  id v45; // [xsp+20h] [xbp-140h]
  id v46; // [xsp+28h] [xbp-138h]
  id v47; // [xsp+30h] [xbp-130h]
  id v48; // [xsp+38h] [xbp-128h]
  __int128 v49; // [xsp+40h] [xbp-120h] BYREF
  __int128 v50; // [xsp+50h] [xbp-110h]
  __int128 v51; // [xsp+60h] [xbp-100h]
  __int128 v52; // [xsp+70h] [xbp-F0h]
  _BYTE v53[128]; // [xsp+80h] [xbp-E0h] BYREF

  v9 = a7;
  v14 = objc_retain(a3);
  v15 = objc_retain(a4);
  v16 = objc_retain(a5);
  v17 = objc_retain(a6);
  v18 = objc_retain(a8);
  v19 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
  v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "path"));
  v21 = v20;
  v48 = v18;
  v46 = v16;
  if ( v16 )
  {
    v22 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("%@ %@ HTTP/1.1\r\nHost: %@\r\n"),
              v15,
              v20,
              v16));
  }
  else
  {
    v23 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v24 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig authority](v23, "authority"));
    v22 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("%@ %@ HTTP/1.1\r\nHost: %@\r\n"),
              v15,
              v21,
              v24));
    objc_release(v24);
    v25 = v23;
    v18 = v48;
    objc_release(v25);
  }
  objc_release(v21);
  v26 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v22, "dataUsingEncoding:", 4));
  objc_msgSend(v19, "appendData:", v26);
  objc_release(v26);
  if ( v17 )
  {
    v27 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("Content-Length: %@\r\n"),
              v17));
    v28 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v27, "dataUsingEncoding:", 4));
    objc_msgSend(v19, "appendData:", v28);
    objc_release(v28);
    objc_release(v27);
  }
  v47 = v15;
  if ( v9 )
  {
    v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("Transfer-Encoding: chunked\r\n"), "dataUsingEncoding:", 4));
    objc_msgSend(v19, "appendData:", v29);
    objc_release(v29);
  }
  v44 = v22;
  v45 = v17;
  if ( objc_msgSend(v18, "length") )
  {
    v30 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("Connection: %@\r\n"), v18));
    v31 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v30, "dataUsingEncoding:", 4));
    objc_msgSend(v19, "appendData:", v31);
    objc_release(v31);
    objc_release(v30);
  }
  v51 = 0u;
  v52 = 0u;
  v49 = 0u;
  v50 = 0u;
  v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "headers"));
  v33 = objc_msgSend(v32, "countByEnumeratingWithState:objects:count:", &v49, v53, 16);
  if ( v33 )
  {
    v34 = v33;
    v35 = *(_QWORD *)v50;
    do
    {
      for ( i = 0; i != v34; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v50 != v35 )
          objc_enumerationMutation(v32);
        v37 = *(void **)(*((_QWORD *)&v49 + 1) + 8LL * (_QWORD)i);
        v38 = objc_retainAutoreleasedReturnValue(objc_msgSend(v37, "name"));
        objc_msgSend(v19, "appendData:", v38);
        objc_release(v38);
        v39 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR(": "), "dataUsingEncoding:", 4));
        objc_msgSend(v19, "appendData:", v39);
        objc_release(v39);
        v40 = objc_retainAutoreleasedReturnValue(objc_msgSend(v37, "value"));
        objc_msgSend(v19, "appendData:", v40);
        objc_release(v40);
        v41 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("\r\n"), "dataUsingEncoding:", 4));
        objc_msgSend(v19, "appendData:", v41);
        objc_release(v41);
      }
      v34 = objc_msgSend(v32, "countByEnumeratingWithState:objects:count:", &v49, v53, 16);
    }
    while ( v34 );
  }
  objc_release(v32);
  v42 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("\r\n"), "dataUsingEncoding:", 4));
  objc_msgSend(v19, "appendData:", v42);
  objc_release(v42);
  objc_release(v44);
  objc_release(v48);
  objc_release(v45);
  objc_release(v46);
  objc_release(v47);
  objc_release(v14);
  return objc_autoreleaseReturnValue(v19);
}
