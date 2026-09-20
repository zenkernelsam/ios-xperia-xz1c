// -[DLWBackend httpRequstWrap:host:] @ 0x1000aced4 size=0x538
void __cdecl -[DLWBackend httpRequstWrap:host:](DLWBackend *self, SEL a2, wa_buf_s *a3, id a4)
{
  NSString *v6; // x19
  uint32_t v7; // w0
  uint32_t v8; // w0
  DLWServer *v9; // x23
  NSString *v10; // x24
  DLWServer *v11; // x25
  __CFString *v12; // x21
  __CFString *v13; // x23
  DLWServer *v14; // x23
  NSString *v15; // x23
  DLWServer *v16; // x23
  NSString *v17; // x25
  unsigned int v18; // w24
  DLWRuleManager *v19; // x23
  DLWServer *v20; // x25
  void *v21; // x23
  DLWServer *v22; // x25
  unsigned int v23; // w26
  NSString *v24; // x23
  void *v25; // x23
  DLWServer *v26; // x25
  id v27; // x26
  void *v28; // x27
  id v29; // x23
  NSData *v30; // x24
  NSString *v31; // x25
  id v32; // x0
  DLWBackendDelegate *v33; // x20
  void *v34; // x22
  _QWORD v35[4]; // [xsp+18h] [xbp-B8h] BYREF
  id v36; // [xsp+38h] [xbp-98h]
  __int64 *v37; // [xsp+40h] [xbp-90h]
  __int64 v38; // [xsp+48h] [xbp-88h] BYREF
  __int64 *v39; // [xsp+50h] [xbp-80h]
  __int64 v40; // [xsp+58h] [xbp-78h]
  char v41; // [xsp+60h] [xbp-70h]
  _BYTE __buf[16]; // [xsp+68h] [xbp-68h] BYREF

  v6 = (NSString *)objc_retain(a4);
  v7 = dword_100801550;
  if ( !dword_100801550 )
    v7 = arc4random_uniform(0x43u);
  dword_100801550 = v7;
  v8 = dword_100801554;
  if ( !dword_100801554 )
    v8 = arc4random_uniform(2u);
  dword_100801554 = v8;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWServer path](v9, "path"));
  if ( -[NSString length](v10, "length") )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServer path](v11, "path"));
    objc_release(v11);
  }
  else
  {
    v12 = CFSTR("/");
  }
  objc_release(v10);
  objc_release(v9);
  if ( ((unsigned int)-[__CFString hasPrefix:](v12, "hasPrefix:", CFSTR("/")) & 1) == 0 )
  {
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("/"), "stringByAppendingString:", v12));
    objc_release(v12);
    v12 = v13;
  }
  if ( !v6 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v6 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWServer randomHost](v14, "randomHost"));
    objc_release(v14);
  }
  if ( -[NSString containsString:](v6, "containsString:", CFSTR(":")) )
  {
    v15 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]"), v6));
    objc_release(v6);
    v6 = v15;
  }
  v16 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v17 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v16, "obfs"));
  v18 = -[NSString isEqualToString:](v17, "isEqualToString:", CFSTR("httpupgrade"));
  objc_release(v17);
  objc_release(v16);
  v19 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  LOBYTE(v17) = -[DLWRuleManager skipHTTPHostPort](v19, "skipHTTPHostPort");
  objc_release(v19);
  if ( ((unsigned __int8)v17 & 1) == 0 )
  {
    v20 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v21 = (void *)-[DLWServer finalPort](v20, "finalPort");
    objc_release(v20);
    v22 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v23 = -[DLWServer supportsBackendTLS](v22, "supportsBackendTLS");
    objc_release(v22);
    if ( v23 )
    {
      if ( (_DWORD)v21 == 443 )
        goto LABEL_20;
    }
    else if ( (_DWORD)v21 == 80 )
    {
      goto LABEL_20;
    }
    v24 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%hu"), v6, v21));
    objc_release(v6);
    v6 = v24;
  }
LABEL_20:
  v25 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
  objc_msgSend(v25, "appendFormat:", CFSTR("GET %@ HTTP/1.1\r\nHost: %@\r\n"), v12, v6);
  v38 = 0;
  v39 = &v38;
  v40 = 0x2020000000LL;
  v41 = 0;
  v26 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v27 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsParams](v26, "obfsParams"));
  v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v27, "headers"));
  v35[0] = _NSConcreteStackBlock;
  v35[1] = 3254779904LL;
  v35[2] = sub_1000AD438;
  v35[3] = &unk_10071A800;
  v29 = objc_retain(v25);
  v36 = v29;
  v37 = &v38;
  objc_msgSend(v28, "enumerateKeysAndObjectsUsingBlock:", v35);
  objc_release(v28);
  objc_release(v27);
  objc_release(v26);
  if ( (v39[3] & 1) == 0 )
    objc_msgSend(
      v29,
      "appendFormat:",
      CFSTR("User-Agent: curl/7.%d.%d\r\n"),
      (unsigned int)dword_100801550,
      (unsigned int)dword_100801554);
  if ( a3 )
    objc_msgSend(v29, "appendFormat:", CFSTR("Content-Length: %ld\r\n"), a3->var2);
  if ( v18 )
  {
    objc_msgSend(v29, "appendFormat:", CFSTR("Upgrade: websocket\r\nConnection: Upgrade\r\n\r\n"));
  }
  else
  {
    arc4random_buf(__buf, 0x10u);
    v30 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              __buf,
              16,
              0));
    v31 = objc_retainAutoreleasedReturnValue(-[NSData base64EncodedStringWithOptions:](v30, "base64EncodedStringWithOptions:", 0));
    objc_msgSend(
      v29,
      "appendFormat:",
      CFSTR("Upgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: %@\r\nSec-WebSocket-Version: 13\r\n\r\n"),
      v31);
    objc_release(v31);
    objc_release(v30);
  }
  llhttp_init(&self->parser101, 2, &unk_10071A830);
  self->parser101.data = self;
  if ( a3 )
  {
    v32 = objc_retainAutorelease(v29);
    sub_1000C1908(a3, objc_msgSend(v29, "UTF8String"), objc_msgSend(v29, "length"));
  }
  else
  {
    v33 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v29, "dataUsingEncoding:", 4));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v33, "writeProxyWithData:startWriting:", v34, 1);
    objc_release(v34);
    objc_release(v33);
  }
  objc_release(v36);
  _Block_object_dispose(&v38, 8);
  objc_release(v29);
  objc_release(v12);
  objc_release(v6);
}