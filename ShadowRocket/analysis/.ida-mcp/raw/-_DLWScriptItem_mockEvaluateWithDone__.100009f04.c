// -[DLWScriptItem mockEvaluateWithDone:] @ 0x100009f04
id __cdecl -[DLWScriptItem mockEvaluateWithDone:](DLWScriptItem *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  id v6; // x22
  DLWDNSMessage *v7; // x21
  NSData *v8; // x22
  id v9; // x22
  NSDictionary *v10; // x22
  id v11; // x22
  NSDictionary *v12; // x24
  NSData *v13; // x24
  id v14; // x26
  DLWHTTPResponseMessage *v15; // x24
  NSDictionary *v16; // x22
  NSData *v17; // x22
  id v18; // x22
  id v19; // x20
  DLWHTTPResponseMessage *v20; // x0
  DLWHTTPResponseMessage *v21; // x22
  const __CFString *v23; // [xsp+8h] [xbp-C8h] BYREF
  const __CFString *v24; // [xsp+10h] [xbp-C0h] BYREF
  _QWORD v25[3]; // [xsp+18h] [xbp-B8h] BYREF
  _QWORD v26[3]; // [xsp+30h] [xbp-A0h] BYREF
  _QWORD v27[3]; // [xsp+48h] [xbp-88h] BYREF
  _QWORD v28[3]; // [xsp+60h] [xbp-70h] BYREF

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem scriptPath](self, "scriptPath"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("script test => %@"), v6);
    objc_release(v6);
    objc_release(v5);
  }
  if ( -[DLWScriptItem isDns](self, "isDns") )
  {
    v7 = objc_retainAutoreleasedReturnValue(
           +[DLWDNSMessage messageWithDomain:](
             &OBJC_CLASS___DLWDNSMessage,
             "messageWithDomain:",
             CFSTR("www.example.com")));
    v8 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWScriptItem name](self, "name"));
    -[DLWScriptMessage setName:](v7, "setName:", v8);
LABEL_10:
    objc_release(v8);
    v21 = (DLWHTTPResponseMessage *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
    v19 = objc_retainAutoreleasedReturnValue(
            -[DLWScriptItem evaluateWithQueue:request:response:done:](
              self,
              "evaluateWithQueue:request:response:done:",
              v21,
              v7,
              0,
              v4));
    v20 = v21;
    goto LABEL_11;
  }
  if ( -[DLWScriptItem isHTTPRequest](self, "isHTTPRequest") )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem name](self, "name"));
    v7 = objc_retainAutoreleasedReturnValue(+[DLWScriptMessage messageWithName:](&OBJC_CLASS___DLWHTTPRequestMessage, "messageWithName:", v9));
    objc_release(v9);
    -[DLWDNSMessage setRequiresBody:](v7, "setRequiresBody:", -[DLWScriptItem requiresBody](self, "requiresBody"));
    -[DLWDNSMessage setVersion:](v7, "setVersion:", CFSTR("HTTP/1.1"));
    -[DLWDNSMessage setUrl:](v7, "setUrl:", CFSTR("http://www.example.com/"));
    -[DLWDNSMessage setMethod:](v7, "setMethod:", CFSTR("GET"));
    v27[0] = CFSTR("X-Foo-Request");
    v27[1] = CFSTR("Host");
    v28[0] = CFSTR("test");
    v28[1] = CFSTR("www.example.com");
    v27[2] = CFSTR("User-Agent");
    v28[2] = CFSTR("Shadowrocket");
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              v28,
              v27,
              3));
    -[DLWDNSMessage setHeaders:](v7, "setHeaders:", v10);
    objc_release(v10);
    v8 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", "hello", 5));
    -[DLWDNSMessage setData:](v7, "setData:", v8);
    goto LABEL_10;
  }
  if ( !-[DLWScriptItem isHTTPResponse](self, "isHTTPResponse") )
  {
    v8 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWScriptItem name](self, "name"));
    v7 = objc_retainAutoreleasedReturnValue(+[DLWScriptMessage messageWithName:](&OBJC_CLASS___DLWScriptMessage, "messageWithName:", v8));
    goto LABEL_10;
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem name](self, "name"));
  v7 = objc_retainAutoreleasedReturnValue(+[DLWScriptMessage messageWithName:](&OBJC_CLASS___DLWHTTPRequestMessage, "messageWithName:", v11));
  objc_release(v11);
  -[DLWDNSMessage setRequiresBody:](v7, "setRequiresBody:", -[DLWScriptItem requiresBody](self, "requiresBody"));
  -[DLWDNSMessage setVersion:](v7, "setVersion:", CFSTR("HTTP/1.1"));
  -[DLWDNSMessage setUrl:](v7, "setUrl:", CFSTR("http://www.example.com/"));
  -[DLWDNSMessage setMethod:](v7, "setMethod:", CFSTR("GET"));
  v25[0] = CFSTR("X-Foo-Request");
  v25[1] = CFSTR("Host");
  v26[0] = CFSTR("test");
  v26[1] = CFSTR("www.example.com");
  v25[2] = CFSTR("User-Agent");
  v26[2] = CFSTR("Shadowrocket");
  v12 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v26,
            v25,
            3));
  -[DLWDNSMessage setHeaders:](v7, "setHeaders:", v12);
  objc_release(v12);
  v13 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", "hello", 5));
  -[DLWDNSMessage setData:](v7, "setData:", v13);
  objc_release(v13);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem name](self, "name"));
  v15 = objc_retainAutoreleasedReturnValue(+[DLWScriptMessage messageWithName:](&OBJC_CLASS___DLWHTTPResponseMessage, "messageWithName:", v14));
  objc_release(v14);
  -[DLWScriptHTTPMessage setRequiresBody:](v15, "setRequiresBody:", -[DLWScriptItem requiresBody](self, "requiresBody"));
  -[DLWScriptHTTPMessage setVersion:](v15, "setVersion:", CFSTR("HTTP/1.1"));
  -[DLWScriptHTTPMessage setUrl:](v15, "setUrl:", CFSTR("http://www.example.com/"));
  -[DLWScriptHTTPMessage setStatus:](v15, "setStatus:", 200);
  v23 = CFSTR("X-Foo-Response");
  v24 = CFSTR("test");
  v16 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            &v24,
            &v23,
            1));
  -[DLWScriptHTTPMessage setHeaders:](v15, "setHeaders:", v16);
  objc_release(v16);
  v17 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", "hello", 5));
  -[DLWScriptHTTPMessage setData:](v15, "setData:", v17);
  objc_release(v17);
  v18 = objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
  v19 = objc_retainAutoreleasedReturnValue(
          -[DLWScriptItem evaluateWithQueue:request:response:done:](
            self,
            "evaluateWithQueue:request:response:done:",
            v18,
            v7,
            v15,
            v4));
  objc_release(v18);
  v20 = v15;
LABEL_11:
  objc_release(v20);
  objc_release(v7);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v19);
}
