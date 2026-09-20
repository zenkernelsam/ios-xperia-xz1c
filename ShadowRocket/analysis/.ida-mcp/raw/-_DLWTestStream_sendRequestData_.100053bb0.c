// -[DLWTestStream sendRequestData] @ 0x100053bb0
void __cdecl -[DLWTestStream sendRequestData](DLWTestStream *self, SEL a2)
{
  NSData *pendingData; // x0
  NSData *v4; // x0
  NSData *v5; // x19
  DLWLogger *v6; // x21
  NSString *v7; // x22
  DLWBackend *v8; // x0
  DLWBackend *v9; // x21
  DLWBackend *v10; // x22
  char v11; // w23
  DLWBackend *v12; // x21
  NSData *v13; // x22
  DLWChainSocket *v14; // x21
  DLWNetworkUsage *v15; // x20

  pendingData = self->_pendingData;
  if ( pendingData )
    v4 = objc_retain(pendingData);
  else
    v4 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWTestStream generateRequestData](self, "generateRequestData"));
  v5 = v4;
  if ( byte_100804E10 == 1 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
    -[DLWLogger log:format:](
      v6,
      "log:format:",
      3,
      CFSTR("%@ http request => %.*s"),
      v7,
      -[NSData length](v5, "length"),
      -[NSData bytes](objc_retainAutorelease(v5), "bytes"));
    objc_release(v7);
    objc_release(v6);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  if ( v8 )
  {
    v9 = v8;
    v10 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    v11 = objc_opt_respondsToSelector(v10, "backendWriteData:");
    objc_release(v10);
    objc_release(v9);
    if ( (v11 & 1) != 0 )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendWriteData:](v12, "backendWriteData:", v5));
      objc_release(v5);
      objc_release(v12);
      v5 = v13;
    }
  }
  -[DLWTestStream markRequestStartTime](self, "markRequestStartTime");
  v14 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  -[DLWTestStream timeout](self, "timeout");
  -[DLWChainSocket writeData:withTimeout:tag:](v14, "writeData:withTimeout:tag:", v5, 2);
  objc_release(v14);
  v15 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyOutBytes:](v15, "proxyOutBytes:", -[NSData length](v5, "length"));
  objc_release(v15);
  objc_release(v5);
}
