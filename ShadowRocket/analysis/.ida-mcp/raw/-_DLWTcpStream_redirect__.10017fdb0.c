// -[DLWTcpStream redirect:] @ 0x10017fdb0
void __cdecl -[DLWTcpStream redirect:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTPParser *v5; // x21
  DLWHTTPParser *v6; // x22
  unsigned int v7; // w23
  const char *v8; // x23
  DLWLogger *v9; // x21
  NSNumber *v10; // x22
  NSString *v11; // x21
  OpenSSLContext *mitmSSLRef; // x23
  const char *v13; // x22
  void *v14; // x3
  DLWNetworkUsage *v15; // x20

  v4 = objc_retain(a3);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFF7FFFF);
  -[DLWTcpStream ackTcpRecved:](self, "ackTcpRecved:", 0);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
  if ( -[DLWHTTPParser method](v5, "method") == 2 )
  {
    objc_release(v5);
LABEL_4:
    v8 = "302 Found";
    goto LABEL_6;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
  v7 = -[DLWHTTPParser method](v6, "method");
  objc_release(v6);
  objc_release(v5);
  if ( v7 == 1 )
    goto LABEL_4;
  v8 = "307 Temporary Redirect";
LABEL_6:
  if ( byte_100804E10 == 1 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](v9, "log:format:", 3, CFSTR("tcp stream <%@> redirect => %s, [%@]"), v10, v8, v4);
    objc_release(v10);
    objc_release(v9);
  }
  v11 = objc_retainAutoreleasedReturnValue(
          +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("HTTP/1.1 %s\r\nContent-Type: text/html\r\nLocation: %@\r\nContent-Length: 1\r\nProxy-Connection: close\r\nConnection: close\r\n\r\n "),
            v8,
            v4));
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 1);
  mitmSSLRef = self->mitmSSLRef;
  v13 = -[NSString UTF8String](objc_retainAutorelease(v11), "UTF8String");
  v14 = -[NSString length](v11, "length");
  if ( mitmSSLRef )
    -[DLWTcpStream mitmSendToClientWithBytes:length:](self, "mitmSendToClientWithBytes:length:", v13, v14);
  else
    -[DLWTcpStream sendToClientWithBytes:length:](self, "sendToClientWithBytes:length:", v13, v14);
  -[DLWTcpStream updateRequestInfo](self, "updateRequestInfo");
  v15 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage direct](v15, "direct");
  objc_release(v15);
  objc_release(v11);
  objc_release(v4);
}
