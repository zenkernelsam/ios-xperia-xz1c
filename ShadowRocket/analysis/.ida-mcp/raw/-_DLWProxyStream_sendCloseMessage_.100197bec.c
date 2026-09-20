// -[DLWProxyStream sendCloseMessage] @ 0x100197bec
void __cdecl -[DLWProxyStream sendCloseMessage](DLWProxyStream *self, SEL a2)
{
  GCDAsyncSocket *v3; // x19
  void *v4; // x20
  void *v5; // x0
  NSData *v6; // x20
  GCDAsyncSocket *v7; // x19

  if ( (-[DLWBaseStream flags](self, "flags") & 0x10000000) != 0 )
  {
    if ( -[DLWProxyStream socks5Request](self, "socks5Request") )
    {
      -[DLWProxyStream socks5ResponseConnectWithStatus:tag:](self, "socks5ResponseConnectWithStatus:tag:", 1, -18);
      return;
    }
    v6 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", "\x05\x01", 2));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
    -[GCDAsyncSocket writeData:withTimeout:tag:](v7, "writeData:withTimeout:tag:", v6, -18, -1.0);
    objc_release(v7);
    v5 = v6;
  }
  else
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
    v4 = objc_retainAutoreleasedReturnValue(
           objc_msgSend(
             CFSTR("HTTP/1.1 503 Service Unavailable\r\nContent-Length: 0\r\nProxy-Connection: close\r\nConnection: close\r\n\r\n"),
             "dataUsingEncoding:",
             4));
    -[GCDAsyncSocket writeData:withTimeout:tag:](v3, "writeData:withTimeout:tag:", v4, -18, -1.0);
    objc_release(v4);
    v5 = v3;
  }
  objc_release(v5);
}
