// -[DLWWSBackend websocketWriteHandshakeWithString:] @ 0x1000ab09c size=0x608
void __cdecl -[DLWWSBackend websocketWriteHandshakeWithString:](DLWWSBackend *self, SEL a2, id a3)
{
  id v4; // x19
  NSData *v5; // x20
  NSString *v6; // x21
  unsigned int v7; // w23
  DLWServer *v8; // x0
  DLWServer *v9; // x24
  NSDictionary *v10; // x25
  __CFString *v11; // x23
  DLWServer *v12; // x25
  id v13; // x0
  void *v14; // x24
  NSString *v15; // x25
  DLWRuleManager *v16; // x25
  unsigned __int8 v17; // w26
  DLWServer *v18; // x26
  void *v19; // x25
  DLWServer *v20; // x26
  unsigned int v21; // w27
  NSString *v22; // x25
  unsigned int v23; // w25
  DLWServer *v24; // x0
  DLWServer *v25; // x26
  NSDictionary *v26; // x27
  id v27; // x0
  void *v28; // x25
  void *v29; // x26
  void *v30; // x27
  id v31; // x27
  void *v32; // x27
  void *v33; // x28
  void *v34; // x27
  void *v35; // x27
  DLWBackendDelegate *v36; // x22
  _QWORD v37[4]; // [xsp+18h] [xbp-E8h] BYREF
  id v38; // [xsp+38h] [xbp-C8h]
  __int64 *v39; // [xsp+40h] [xbp-C0h]
  _QWORD *v40; // [xsp+48h] [xbp-B8h]
  _QWORD v41[3]; // [xsp+50h] [xbp-B0h] BYREF
  char v42; // [xsp+68h] [xbp-98h]
  __int64 v43; // [xsp+70h] [xbp-90h] BYREF
  __int64 *v44; // [xsp+78h] [xbp-88h]
  __int64 v45; // [xsp+80h] [xbp-80h]
  char v46; // [xsp+88h] [xbp-78h]
  _BYTE __buf[16]; // [xsp+90h] [xbp-70h] BYREF

  v4 = objc_retain(a3);
  if ( -[DLWWSBackend headerSent](self, "headerSent") )
    goto LABEL_32;
  arc4random_buf(__buf, 0x10u);
  v5 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", __buf, 16));
  v6 = objc_retainAutoreleasedReturnValue(-[NSData base64EncodedStringWithOptions:](v5, "base64EncodedStringWithOptions:", 0));
  v7 = -[DLWWSBackend asPlugin](self, "asPlugin");
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v9 = v8;
  if ( v7 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](v8, "pluginParam"));
    v11 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v10, "objectForKeyedSubscript:", CFSTR("host")));
    objc_release(v10);
    objc_release(v9);
    if ( !-[__CFString length](v11, "length") )
    {
      objc_release(v11);
      v11 = CFSTR("cloudfront.com");
    }
    v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServer ws_pluginEarlyData](v12, "ws_pluginEarlyData"));
  }
  else
  {
    v11 = (__CFString *)objc_retainAutoreleasedReturnValue(-[DLWServer randomHost](v8, "randomHost"));
    objc_release(v9);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServer ws_earlyData](v12, "ws_earlyData"));
  }
  v14 = v13;
  objc_release(v12);
  if ( (unsigned int)-[__CFString containsString:](v11, "containsString:", CFSTR(":")) )
  {
    v15 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]"), v11));
    objc_release(v11);
    v11 = (__CFString *)v15;
  }
  v16 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v17 = -[DLWRuleManager skipHTTPHostPort](v16, "skipHTTPHostPort");
  objc_release(v16);
  if ( (v17 & 1) == 0 )
  {
    v18 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v19 = (void *)-[DLWServer finalPort](v18, "finalPort");
    objc_release(v18);
    if ( -[DLWWSBackend usingTLS](self, "usingTLS")
      || (v20 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server")),
          v21 = -[DLWServer supportsBackendTLS](v20, "supportsBackendTLS"),
          objc_release(v20),
          v21) )
    {
      if ( (_DWORD)v19 == 443 )
        goto LABEL_16;
      goto LABEL_15;
    }
    if ( (_DWORD)v19 != 80 )
    {
LABEL_15:
      v22 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%hu"), v11, v19));
      objc_release(v11);
      v11 = (__CFString *)v22;
    }
  }
LABEL_16:
  v23 = -[DLWWSBackend asPlugin](self, "asPlugin");
  v24 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v25 = v24;
  if ( v23 )
  {
    v26 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](v24, "pluginParam"));
    v27 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v26, "objectForKeyedSubscript:", CFSTR("headers")));
  }
  else
  {
    v26 = (NSDictionary *)objc_retainAutoreleasedReturnValue(-[DLWServer obfsParams](v24, "obfsParams"));
    v27 = objc_retainAutoreleasedReturnValue(-[NSDictionary headers](v26, "headers"));
  }
  v28 = v27;
  objc_release(v26);
  objc_release(v25);
  v29 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
  if ( v4 && (unsigned int)objc_msgSend(v14, "via") == 1 )
  {
    v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "path"));
    objc_msgSend(v29, "appendFormat:", CFSTR("GET %@%@ HTTP/1.1\r\nHost: %@\r\n"), v30, v4, v11);
  }
  else
  {
    v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "path"));
    objc_msgSend(v29, "appendFormat:", CFSTR("GET %@ HTTP/1.1\r\nHost: %@\r\n"), v30, v11);
  }
  objc_release(v30);
  v43 = 0;
  v44 = &v43;
  v45 = 0x2020000000LL;
  v46 = 0;
  v41[0] = 0;
  v41[1] = v41;
  v41[2] = 0x2020000000LL;
  v42 = 0;
  if ( !v28 )
    goto LABEL_25;
  v37[0] = _NSConcreteStackBlock;
  v37[1] = 3254779904LL;
  v37[2] = sub_1000AB6D8;
  v37[3] = &unk_100718BE0;
  v39 = &v43;
  v38 = objc_retain(v29);
  v40 = v41;
  objc_msgSend(v28, "enumerateKeysAndObjectsUsingBlock:", v37);
  objc_release(v38);
  if ( (v44[3] & 1) == 0 )
  {
LABEL_25:
    v31 = objc_retainAutoreleasedReturnValue(+[NSURLSession browserUserAgent](&OBJC_CLASS___NSURLSession, "browserUserAgent"));
    objc_msgSend(v29, "appendFormat:", CFSTR("User-Agent: %@\r\n"), v31);
    objc_release(v31);
  }
  objc_msgSend(v29, "appendString:", CFSTR("Connection: Upgrade\r\n"));
  if ( v4 && (unsigned int)objc_msgSend(v14, "via") == 2 )
  {
    v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "name"));
    v33 = objc_msgSend(v32, "length");
    objc_release(v32);
    if ( v33 )
    {
      v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "name"));
      objc_msgSend(v29, "appendFormat:", CFSTR("%@: %@\r\n"), v34, v4);
      objc_release(v34);
    }
    else
    {
      objc_msgSend(v29, "appendFormat:", CFSTR("Sec-WebSocket-Protocol: %@\r\n"), v4);
    }
  }
  objc_msgSend(v29, "appendFormat:", CFSTR("Sec-WebSocket-Key: %@\r\n"), v6);
  objc_msgSend(v29, "appendString:", CFSTR("Sec-WebSocket-Version: 13\r\n"));
  objc_msgSend(v29, "appendString:", CFSTR("Upgrade: websocket\r\n"));
  objc_msgSend(v29, "appendString:", CFSTR("\r\n"));
  -[DLWWSBackend setHeaderSent:](self, "setHeaderSent:", 1);
  v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v29, "dataUsingEncoding:", 4));
  v36 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackendDelegate writeProxyWithData:startWriting:](v36, "writeProxyWithData:startWriting:", v35, 0);
  objc_release(v36);
  objc_release(v35);
  _Block_object_dispose(v41, 8);
  _Block_object_dispose(&v43, 8);
  objc_release(v29);
  objc_release(v28);
  objc_release(v14);
  objc_release(v11);
  objc_release(v6);
  objc_release(v5);
LABEL_32:
  objc_release(v4);
}