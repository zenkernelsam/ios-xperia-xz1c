// -[DLWProxyStream rejectWithResult:] @ 0x1001920e8
void __cdecl -[DLWProxyStream rejectWithResult:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  NSNumber *v6; // x22
  NSString *v7; // x23
  DLWNetworkUsage *v8; // x21
  id v9; // x21
  GCDAsyncSocket *v10; // x20

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("proxy stream <%@> reject => %@"), v6, v7);
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
  }
  v8 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage reject](v8, "reject");
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectDataWithResult:](self, "rejectDataWithResult:", v4));
  -[DLWProxyStream updateRequestInfo](self, "updateRequestInfo");
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
    -[GCDAsyncSocket writeData:withTimeout:tag:](v10, "writeData:withTimeout:tag:", v9, -18, -1.0);
    objc_release(v10);
  }
  else
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x4000);
    -[DLWProxyStream readLocalData](self, "readLocalData");
  }
  objc_release(v9);
  objc_release(v4);
}
