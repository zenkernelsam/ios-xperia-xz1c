// -[DLWProxyStream rejectProxyShareAuthentication] @ 0x100193994
void __cdecl -[DLWProxyStream rejectProxyShareAuthentication](DLWProxyStream *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSNumber *v4; // x21
  NSString *v5; // x22
  GCDAsyncSocket *v6; // x19
  void *v7; // x20

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream srcIP](self, "srcIP"));
    -[DLWLogger log:format:](
      v3,
      "log:format:",
      3,
      CFSTR("proxy stream <%@> proxy share authentication required from %@"),
      v4,
      v5);
    objc_release(v5);
    objc_release(v4);
    objc_release(v3);
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
  v7 = objc_retainAutoreleasedReturnValue(
         objc_msgSend(
           CFSTR("HTTP/1.1 407 Proxy Authentication Required\r\nProxy-Authenticate: Basic realm=\"WWW-Authenticate\"\r\nContent-Length: 0\r\nProxy-Connection: close\r\nConnection: close\r\n\r\n"),
           "dataUsingEncoding:",
           4));
  -[GCDAsyncSocket writeData:withTimeout:tag:](v6, "writeData:withTimeout:tag:", v7, -18, -1.0);
  objc_release(v7);
  objc_release(v6);
}
