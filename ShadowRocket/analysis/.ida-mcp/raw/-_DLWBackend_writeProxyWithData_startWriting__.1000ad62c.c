// -[DLWBackend writeProxyWithData:startWriting:] @ 0x1000ad62c size=0x100
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWBackend writeProxyWithData:startWriting:](DLWBackend *self, SEL a2, id a3, bool a4)
{
  _BOOL8 v4; // x22
  id v6; // x19
  DLWBackendDelegate *v7; // x20
  DLWBackendDelegate *v8; // x20
  DLWServer *v9; // x21
  NSString *v10; // x22

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  objc_release(v7);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v8, "writeProxyWithData:startWriting:", v6, v4);
LABEL_5:
    objc_release(v8);
    goto LABEL_6;
  }
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v9, "uuid"));
    -[DLWBackendDelegate log:format:](
      v8,
      "log:format:",
      3,
      CFSTR("backend <%@> delegate is missing for write proxy data"),
      v10);
    objc_release(v10);
    objc_release(v9);
    goto LABEL_5;
  }
LABEL_6:
  objc_release(v6);
}