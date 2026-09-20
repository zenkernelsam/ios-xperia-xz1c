// -[DLWXHTTP1Socket tcpSocket:didReadData:withTag:] @ 0x1000c7d6c
void __cdecl -[DLWXHTTP1Socket tcpSocket:didReadData:withTag:](
        DLWXHTTP1Socket *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v8; // x19
  id v9; // x20
  DLWNetworkUsage *v10; // x23
  DLWXHTTPConfig *v11; // x23
  DLWChainSocket *v12; // x24
  unsigned int v13; // w25
  DLWLogger *v14; // x22
  DLWXHTTPConfig *v15; // x23

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyInBytes:](v10, "proxyInBytes:", objc_msgSend(v9, "length"));
  objc_release(v10);
  if ( -[DLWXHTTPSocket closed](self, "closed") )
    goto LABEL_10;
  v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  if ( -[DLWXHTTPConfig isStreamOne](v11, "isStreamOne") )
  {
    objc_release(v11);
  }
  else
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket download](self, "download"));
    v13 = -[DLWChainSocket isEqualSocket:](v12, "isEqualSocket:", v8);
    objc_release(v12);
    objc_release(v11);
    if ( !v13 )
    {
LABEL_9:
      objc_msgSend(v8, "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:", 0, 0, 4096, a5 + 1, -1.0);
      goto LABEL_10;
    }
  }
  if ( !(unsigned int)llhttp_execute(
                        &self->parser,
                        objc_msgSend(objc_retainAutorelease(v9), "bytes"),
                        objc_msgSend(v9, "length")) )
    goto LABEL_9;
  if ( byte_100804E10 == 1 )
  {
    v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    -[DLWLogger log:format:](
      v14,
      "log:format:",
      3,
      CFSTR("xhttp http %u response parse <%u> error => %.*s"),
      -[DLWXHTTPConfig httpVersion](v15, "httpVersion"),
      -[DLWXHTTPSocket streamId](self, "streamId"),
      objc_msgSend(v9, "length"),
      objc_msgSend(objc_retainAutorelease(v9), "bytes"));
    objc_release(v15);
    objc_release(v14);
  }
  -[DLWXHTTPSocket closeWithReason:](self, "closeWithReason:", CFSTR("http response parse error"));
LABEL_10:
  objc_release(v9);
  objc_release(v8);
}
