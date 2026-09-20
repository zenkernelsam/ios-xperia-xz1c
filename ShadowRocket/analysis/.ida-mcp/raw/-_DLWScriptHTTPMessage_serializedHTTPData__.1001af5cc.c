// -[DLWScriptHTTPMessage serializedHTTPData:] @ 0x1001af5cc
id __cdecl -[DLWScriptHTTPMessage serializedHTTPData:](DLWScriptHTTPMessage *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w19
  void *v5; // x21
  NSString *v6; // x22
  NSUInteger v7; // x23
  NSString *v8; // x22
  NSURLComponents *v9; // x23
  __CFString *v10; // x22
  NSString *v11; // x24
  __int64 v12; // x0
  const __CFString *v13; // x8
  NSString *v14; // x23
  NSString *v15; // x24
  NSString *v16; // x24
  NSString *v17; // x0
  void *v18; // x8
  NSString *v19; // x0
  void *v20; // x8
  NSNumber *v21; // x24
  NSString *v22; // x24
  NSNumber *v23; // x25
  NSString *v24; // x0
  void *v25; // x8
  NSString *v26; // x24
  NSString *v27; // x0
  NSString *v28; // x25
  const __CFString *v29; // x8
  id v30; // x22
  _BOOL4 v31; // w23
  JSValue *v32; // x0
  id v33; // x20
  id v34; // x19
  void *v35; // x0
  NSString *v36; // x21
  _QWORD v38[4]; // [xsp+20h] [xbp-E0h] BYREF
  id v39; // [xsp+40h] [xbp-C0h]
  _QWORD *v40; // [xsp+48h] [xbp-B8h]
  __int64 *v41; // [xsp+50h] [xbp-B0h]
  bool v42; // [xsp+58h] [xbp-A8h]
  bool v43; // [xsp+59h] [xbp-A7h]
  _QWORD v44[3]; // [xsp+60h] [xbp-A0h] BYREF
  __int16 v45; // [xsp+78h] [xbp-88h]
  __int64 v46; // [xsp+80h] [xbp-80h] BYREF
  __int64 *v47; // [xsp+88h] [xbp-78h]
  __int64 v48; // [xsp+90h] [xbp-70h]
  __int64 (__fastcall *v49)(); // [xsp+98h] [xbp-68h]
  __int64 (__fastcall *v50)(); // [xsp+A0h] [xbp-60h]
  id v51; // [xsp+A8h] [xbp-58h]

  v3 = a3;
  v46 = 0;
  v47 = &v46;
  v48 = 0x3032000000LL;
  v49 = sub_1001AFBE8;
  v50 = sub_1001AFBF8;
  v51 = 0;
  v44[0] = 0;
  v44[1] = v44;
  v44[2] = 0x2020000000LL;
  v45 = 0;
  v5 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
  if ( v3 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage url](self, "url"));
    v7 = -[NSString length](v6, "length");
    objc_release(v6);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage url](self, "url"));
      v9 = objc_retainAutoreleasedReturnValue(+[NSURLComponents componentsWithString:](&OBJC_CLASS___NSURLComponents, "componentsWithString:", v8));
      objc_release(v8);
      if ( v9 )
      {
        if ( -[NSURLComponents rangeOfPath](v9, "rangeOfPath") == (void *)0x7FFFFFFFFFFFFFFFLL )
        {
          v10 = CFSTR("/");
        }
        else
        {
          v15 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage url](self, "url"));
          v10 = objc_retainAutoreleasedReturnValue(
                  -[NSString substringFromIndex:](
                    v15,
                    "substringFromIndex:",
                    -[NSURLComponents rangeOfPath](v9, "rangeOfPath")));
          objc_release(v15);
        }
        v16 = objc_retainAutoreleasedReturnValue(-[NSURLComponents host](v9, "host"));
        objc_release(v16);
        if ( v16 )
        {
          v17 = objc_retainAutoreleasedReturnValue(-[NSURLComponents host](v9, "host"));
          v18 = (void *)v47[5];
          v47[5] = (__int64)v17;
          objc_release(v18);
          if ( (unsigned int)objc_msgSend((id)v47[5], "containsString:", CFSTR(":")) )
          {
            v19 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]"), v47[5]));
            v20 = (void *)v47[5];
            v47[5] = (__int64)v19;
            objc_release(v20);
          }
          v21 = objc_retainAutoreleasedReturnValue(-[NSURLComponents port](v9, "port"));
          objc_release(v21);
          if ( v21 )
          {
            v22 = objc_retainAutoreleasedReturnValue(-[NSURLComponents host](v9, "host"));
            v23 = objc_retainAutoreleasedReturnValue(-[NSURLComponents port](v9, "port"));
            v24 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%@"), v22, v23));
            v25 = (void *)v47[5];
            v47[5] = (__int64)v24;
            objc_release(v25);
            objc_release(v23);
            objc_release(v22);
          }
        }
      }
      else
      {
        v10 = CFSTR("/");
      }
      objc_release(v9);
    }
    else
    {
      v10 = CFSTR("/");
    }
    v26 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage method](self, "method"));
    v27 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage version](self, "version"));
    v28 = v27;
    v29 = CFSTR("HTTP/1.1");
    if ( v27 )
      v29 = (const __CFString *)v27;
    v14 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("%@ %@ %@\r\n"),
              v26,
              v10,
              v29));
    objc_release(v28);
    objc_release(v26);
    objc_msgSend(v5, "appendString:", v14);
  }
  else
  {
    v10 = (__CFString *)objc_retainAutoreleasedReturnValue(
                          +[NSHTTPURLResponse httpMessageDescriptionForResponseCode:](
                            &OBJC_CLASS___NSHTTPURLResponse,
                            "httpMessageDescriptionForResponseCode:",
                            -[DLWScriptHTTPMessage status](self, "status")));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage version](self, "version"));
    v12 = -[DLWScriptHTTPMessage status](self, "status");
    v13 = CFSTR("HTTP/1.1");
    if ( v11 )
      v13 = (const __CFString *)v11;
    v14 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("%@ %d %@\r\n"),
              v13,
              v12,
              v10));
    objc_release(v11);
    objc_msgSend(v5, "appendString:", v14);
  }
  objc_release(v14);
  objc_release(v10);
  v30 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage bodyData](self, "bodyData"));
  if ( v3 )
  {
    v31 = -[DLWScriptHTTPMessage requiresBody](self, "requiresBody");
  }
  else if ( -[DLWScriptHTTPMessage requiresBody](self, "requiresBody")
         || -[DLWScriptHTTPMessage hasEarlyResponse](self, "hasEarlyResponse") )
  {
    v31 = 1;
  }
  else
  {
    v32 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](self->bodyObject, "value"));
    v31 = v32 != 0;
    objc_release(v32);
  }
  v33 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage headersMap](self, "headersMap"));
  v38[0] = _NSConcreteStackBlock;
  v38[1] = 3254779904LL;
  v38[2] = sub_1001AFC00;
  v38[3] = &unk_10071D7F8;
  v42 = v31;
  v40 = v44;
  v43 = v3;
  v34 = objc_retain(v5);
  v39 = v34;
  v41 = &v46;
  objc_msgSend(v33, "enumerateKeysAndObjectsUsingBlock:", v38);
  if ( v47[5] )
  {
    objc_msgSend(v34, "appendBytes:length:", "Host: ", 6);
    objc_msgSend(v34, "appendString:", v47[5]);
    objc_msgSend(v34, "appendBytes:length:", "\r\n", 2);
  }
  if ( v31 )
  {
    if ( v30 )
      v35 = objc_msgSend(v30, "length");
    else
      v35 = 0;
    v36 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%lu"), v35));
    objc_msgSend(v34, "appendBytes:length:", "Content-Length: ", 16);
    objc_msgSend(v34, "appendString:", v36);
    objc_msgSend(v34, "appendBytes:length:", "\r\n", 2);
    objc_release(v36);
  }
  objc_msgSend(v34, "appendBytes:length:", "\r\n", 2);
  if ( v30 )
    objc_msgSend(v34, "appendData:", v30);
  objc_release(v39);
  objc_release(v33);
  objc_release(v30);
  _Block_object_dispose(v44, 8);
  _Block_object_dispose(&v46, 8);
  objc_release(v51);
  return objc_autoreleaseReturnValue(v34);
}
