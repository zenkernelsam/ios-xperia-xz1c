// -[DLWProxyStream readDebugFile] @ 0x100192570
void __cdecl -[DLWProxyStream readDebugFile](DLWProxyStream *self, SEL a2)
{
  DLWLogger *v3; // x20
  unsigned int v4; // w21
  GCDAsyncSocket *v5; // x20
  void *v6; // x21
  void *v7; // x19

  v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
  v4 = -[DLWLogger enabled](v3, "enabled");
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
  if ( v4 )
  {
    v6 = objc_retainAutoreleasedReturnValue(
           objc_msgSend(
             CFSTR("HTTP/1.1 200 OK\r\nContent-Type: text/plain;charset=utf-8\r\nTransfer-Encoding: chunked\r\n\r\n"),
             "dataUsingEncoding:",
             4));
    -[GCDAsyncSocket writeData:withTimeout:tag:](v5, "writeData:withTimeout:tag:", v6, -12, -1.0);
    objc_release(v6);
    objc_release(v5);
    -[DLWProxyStream resetDebugHandler](self, "resetDebugHandler");
    v5 = objc_retainAutoreleasedReturnValue(+[NSNotificationCenter defaultCenter](&OBJC_CLASS___NSNotificationCenter, "defaultCenter"));
    -[GCDAsyncSocket addObserver:selector:name:object:](
      v5,
      "addObserver:selector:name:object:",
      self,
      "resetDebugHandler",
      CFSTR("DLWLoggerDidRotatedNotification"),
      0);
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(
           objc_msgSend(
             CFSTR("HTTP/1.1 200 OK\r\nContent-Type: text/plain;charset=utf-8\r\nContent-Length: 6\r\n\r\nerror."),
             "dataUsingEncoding:",
             4));
    -[GCDAsyncSocket writeData:withTimeout:tag:](v5, "writeData:withTimeout:tag:", v7, -12, -1.0);
    objc_release(v7);
  }
  objc_release(v5);
}
