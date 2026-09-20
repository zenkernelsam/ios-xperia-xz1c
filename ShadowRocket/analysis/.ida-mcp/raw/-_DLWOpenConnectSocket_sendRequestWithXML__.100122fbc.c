// -[DLWOpenConnectSocket sendRequestWithXML:] @ 0x100122fbc
void __cdecl -[DLWOpenConnectSocket sendRequestWithXML:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  void *v4; // x19
  NSString *v5; // x22
  __CFString *v6; // x20
  DLWServer *v7; // x23
  NSString *v8; // x24
  NSMutableString *v9; // x22
  id v10; // x23
  void *v11; // x24
  void *v12; // x25
  DLWChainSocket *v13; // x21
  DLWNetworkUsage *v14; // x21

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "dataUsingEncoding:", 4));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket authPath](self, "authPath"));
  if ( -[NSString length](v5, "length") )
    v6 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket authPath](self, "authPath"));
  else
    v6 = CFSTR("/");
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v7, "host"));
  v9 = objc_retainAutoreleasedReturnValue(
         +[NSMutableString stringWithFormat:](
           &OBJC_CLASS___NSMutableString,
           "stringWithFormat:",
           CFSTR("POST %@ HTTP/1.1\r\nHost: %@\r\nUser-Agent: AnyConnect Apple 4.10.06079\r\n"),
           v6,
           v8));
  objc_release(v8);
  objc_release(v7);
  v10 = objc_retainAutoreleasedReturnValue(
          -[DLWOpenConnectSocket cookieHeaderValueIncludingSessionToken:](
            self,
            "cookieHeaderValueIncludingSessionToken:",
            0));
  if ( objc_msgSend(v10, "length") )
    -[NSMutableString appendFormat:](v9, "appendFormat:", CFSTR("Cookie: %@\r\n"), v10);
  -[NSMutableString appendFormat:](
    v9,
    "appendFormat:",
    CFSTR("X-CSTP-Version: 1\r\nX-Transcend-Version: 1\r\nX-Aggregate-Auth: 1\r\nX-AnyConnect-Platform: ios\r\nX-Cisco-No-Cache: 1\r\nContent-Length: %lu\r\nContent-Type: application/xml\r\n\r\n"),
    objc_msgSend(v4, "length"));
  v11 = objc_retainAutoreleasedReturnValue(-[NSMutableString dataUsingEncoding:](v9, "dataUsingEncoding:", 4));
  v12 = objc_msgSend(v11, "mutableCopy");
  objc_release(v11);
  objc_msgSend(v12, "appendData:", v4);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
  -[DLWChainSocket writeData:withTimeout:tag:](v13, "writeData:withTimeout:tag:", v12, 0, -1.0);
  objc_release(v13);
  v14 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyOutBytes:](v14, "proxyOutBytes:", objc_msgSend(v12, "length"));
  objc_release(v14);
  objc_release(v12);
  objc_release(v10);
  objc_release(v9);
  objc_release(v6);
  objc_release(v4);
}
