// -[DLWTcpStream mitmSSLReadWithBuffer:length:] @ 0x10017dc80
int __cdecl -[DLWTcpStream mitmSSLReadWithBuffer:length:](DLWTcpStream *self, SEL a2, void *a3, unsigned __int64 *a4)
{
  NSMutableData *v7; // x22
  NSUInteger v8; // x23
  unsigned __int64 v9; // x24
  NSMutableData *v10; // x22
  NSUInteger v11; // x23
  NSMutableData *v12; // x22
  NSMutableData *v13; // x22
  unsigned __int64 v15; // x24
  NSMutableData *v16; // x22
  void *v17; // x23
  NSMutableData *v18; // x22
  NSMutableData *v19; // x21
  char *v20; // x22
  unsigned __int64 v21; // x23
  NSMutableData *v22; // x21
  char *v23; // x20
  NSMutableData *v24; // x20

  v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
  v8 = -[NSMutableData length](v7, "length");
  objc_release(v7);
  if ( !v8 )
  {
    *a4 = 0;
    return -9803;
  }
  v9 = *a4;
  v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
  v11 = -[NSMutableData length](v10, "length");
  objc_release(v10);
  if ( v9 > v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
    *a4 = -[NSMutableData length](v12, "length");
    objc_release(v12);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
    -[NSMutableData getBytes:length:](v13, "getBytes:length:", a3, *a4);
    objc_release(v13);
    -[DLWScriptStream setPendingData:](self, "setPendingData:", 0);
    return -9803;
  }
  v15 = *a4;
  v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
  v17 = -[NSMutableData length](v16, "length");
  objc_release(v16);
  v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
  -[NSMutableData getBytes:length:](v18, "getBytes:length:", a3, *a4);
  objc_release(v18);
  if ( (void *)v15 == v17 )
  {
    -[DLWScriptStream setPendingData:](self, "setPendingData:", 0);
  }
  else
  {
    v19 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
    v20 = (char *)-[NSMutableData bytes](objc_retainAutorelease(v19), "bytes");
    v21 = *a4;
    objc_release(v19);
    v22 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
    v23 = (char *)-[NSMutableData length](v22, "length") - *a4;
    objc_release(v22);
    v24 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", &v20[v21], v23));
    -[DLWScriptStream setPendingData:](self, "setPendingData:", v24);
    objc_release(v24);
  }
  return 0;
}
