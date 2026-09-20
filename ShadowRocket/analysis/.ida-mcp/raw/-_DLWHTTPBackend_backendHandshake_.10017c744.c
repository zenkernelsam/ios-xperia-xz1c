// -[DLWHTTPBackend backendHandshake] @ 0x10017c744 size=0x1d8
bool __cdecl -[DLWHTTPBackend backendHandshake](DLWHTTPBackend *self, SEL a2)
{
  __CFString *v3; // x20
  NSString *v5; // x21
  NSString *v6; // x22
  DLWServer *v7; // x22
  __int64 v8; // x24
  __int64 v9; // x23
  __int64 v10; // x0
  NSString *v11; // x0
  NSString *v12; // x22
  DLWBackendDelegate *v13; // x19
  NSData *v14; // x23
  __int64 v15; // [xsp+28h] [xbp-38h]

  if ( !-[DLWBackend isConnect](self, "isConnect") || (-[DLWBackend flags](self, "flags") & 1) != 0 )
    return 1;
  if ( (-[DLWBackend flags](self, "flags") & 2) == 0 )
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 2);
    if ( (-[DLWBackend flags](self, "flags") & 0x40) != 0 )
      v3 = (__CFString *)objc_retainAutoreleasedReturnValue(-[DLWHTTPBackend generatePaddingString](self, "generatePaddingString"));
    else
      v3 = &stru_100735290;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
    if ( -[NSString containsString:](v5, "containsString:", CFSTR(":")) )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]"), v5));
      objc_release(v5);
      v5 = v6;
    }
    v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v8 = *(_QWORD *)-[DLWServer settings](v7, "settings");
    objc_release(v7);
    v9 = -[DLWBackend port](self, "port");
    v10 = -[DLWBackend port](self, "port");
    if ( v8 )
      v11 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("CONNECT %@:%hu HTTP/1.1\r\nHost: %@:%hu\r\nProxy-Authorization: Basic %s\r\nUser-Agent: curl/7.54.0\r\n%@Proxy-Connection: Keep-Alive\r\n\r\n"),
              v5,
              v9,
              v5,
              v10,
              v8,
              v3);
    else
      v11 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("CONNECT %@:%hu HTTP/1.1\r\nHost: %@:%hu\r\nUser-Agent: curl/7.54.0\r\n%@Proxy-Connection: Keep-Alive\r\n\r\n"),
              v5,
              v9,
              v5,
              v10,
              v3,
              v15);
    v12 = objc_retainAutoreleasedReturnValue(v11);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    v14 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v12, "dataUsingEncoding:", 4));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v13, "writeProxyWithData:startWriting:", v14, 0);
    objc_release(v14);
    objc_release(v13);
    objc_release(v5);
    objc_release(v3);
    objc_release(v12);
  }
  return 0;
}