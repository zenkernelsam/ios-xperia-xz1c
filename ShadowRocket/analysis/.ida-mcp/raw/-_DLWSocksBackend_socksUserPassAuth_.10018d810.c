// -[DLWSocksBackend socksUserPassAuth] @ 0x10018d810 size=0x174
void __cdecl -[DLWSocksBackend socksUserPassAuth](DLWSocksBackend *self, SEL a2)
{
  DLWServer *v3; // x21
  NSString *v4; // x22
  const char *v5; // x20
  DLWServer *v6; // x22
  NSString *v7; // x23
  const char *v8; // x21
  NSMutableData *v9; // x22
  DLWBackendDelegate *v10; // x19
  unsigned __int8 v11; // [xsp+Eh] [xbp-32h] BYREF
  unsigned __int8 v12; // [xsp+Fh] [xbp-31h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer user](v3, "user"));
  v5 = -[NSString UTF8String](objc_retainAutorelease(v4), "UTF8String");
  objc_release(v4);
  objc_release(v3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v6, "password"));
  v8 = -[NSString UTF8String](objc_retainAutorelease(v7), "UTF8String");
  objc_release(v7);
  objc_release(v6);
  v12 = strlen(v5);
  v11 = strlen(v8);
  v9 = objc_retainAutoreleasedReturnValue(
         +[NSMutableData dataWithCapacity:](
           &OBJC_CLASS___NSMutableData,
           "dataWithCapacity:",
           v12 + (unsigned __int64)v11 + 3));
  -[NSMutableData appendBytes:length:](v9, "appendBytes:length:", "\x01", 1);
  -[NSMutableData appendBytes:length:](v9, "appendBytes:length:", &v12, 1);
  -[NSMutableData appendBytes:length:](v9, "appendBytes:length:", v5, v12);
  -[NSMutableData appendBytes:length:](v9, "appendBytes:length:", &v11, 1);
  -[NSMutableData appendBytes:length:](v9, "appendBytes:length:", v8, v11);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackendDelegate writeProxyWithData:startWriting:](v10, "writeProxyWithData:startWriting:", v9, 0);
  objc_release(v10);
  objc_release(v9);
}