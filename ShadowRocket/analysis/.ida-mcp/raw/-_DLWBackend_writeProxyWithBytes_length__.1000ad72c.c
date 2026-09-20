// -[DLWBackend writeProxyWithBytes:length:] @ 0x1000ad72c size=0x124
void __cdecl -[DLWBackend writeProxyWithBytes:length:](DLWBackend *self, SEL a2, const void *a3, unsigned __int64 a4)
{
  DLWBackendDelegate *v7; // x19
  DLWBackendDelegate *v8; // x19
  NSData *v9; // x20
  void *v10; // x21

  v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  objc_release(v7);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    v9 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a3, a4));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v8, "writeProxyWithData:startWriting:", v9, 0);
  }
  else
  {
    if ( byte_100804E10 != 1 )
      return;
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v10 = objc_retainAutoreleasedReturnValue(-[NSData uuid](v9, "uuid"));
    -[DLWBackendDelegate log:format:](
      v8,
      "log:format:",
      3,
      CFSTR("backend <%@> delegate is missing for write proxy data"),
      v10);
    objc_release(v10);
  }
  objc_release(v9);
  objc_release(v8);
}