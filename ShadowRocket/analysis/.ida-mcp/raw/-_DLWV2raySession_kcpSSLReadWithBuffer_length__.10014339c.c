// -[DLWV2raySession kcpSSLReadWithBuffer:length:] @ 0x10014339c size=0x1ac
int __cdecl -[DLWV2raySession kcpSSLReadWithBuffer:length:](
        DLWV2raySession *self,
        SEL a2,
        void *a3,
        unsigned __int64 *a4)
{
  NSMutableData *v7; // x22
  NSUInteger v8; // x23
  NSMutableData *v9; // x22
  NSUInteger v10; // x23
  unsigned __int64 v11; // x24
  NSMutableData *v12; // x0
  NSMutableData *v13; // x22
  NSMutableData *v14; // x22
  NSMutableData *v15; // x19
  NSMutableData *v17; // x21
  void *v18; // x22
  unsigned __int64 v19; // x23
  NSMutableData *v20; // x0
  NSMutableData *v21; // x20

  v7 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcpSSLData](self, "kcpSSLData"));
  v8 = -[NSMutableData length](v7, "length");
  objc_release(v7);
  if ( !v8 )
  {
    *a4 = 0;
    return -9803;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcpSSLData](self, "kcpSSLData"));
  v10 = -[NSMutableData length](v9, "length");
  v11 = *a4;
  objc_release(v9);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcpSSLData](self, "kcpSSLData"));
  v13 = v12;
  if ( v10 < v11 )
  {
    *a4 = -[NSMutableData length](v12, "length");
    objc_release(v13);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcpSSLData](self, "kcpSSLData"));
    memcpy(a3, -[NSMutableData bytes](objc_retainAutorelease(v14), "bytes"), *a4);
    objc_release(v14);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcpSSLData](self, "kcpSSLData"));
    -[NSMutableData setLength:](v15, "setLength:", 0);
    objc_release(v15);
    return -9803;
  }
  memcpy(a3, -[NSMutableData bytes](objc_retainAutorelease(v12), "bytes"), *a4);
  objc_release(v13);
  v17 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcpSSLData](self, "kcpSSLData"));
  v18 = -[NSMutableData length](v17, "length");
  v19 = *a4;
  objc_release(v17);
  v20 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcpSSLData](self, "kcpSSLData"));
  v21 = v20;
  if ( v18 == (void *)v19 )
    -[NSMutableData setLength:](v20, "setLength:", 0);
  else
    -[NSMutableData replaceBytesInRange:withBytes:length:](v20, "replaceBytesInRange:withBytes:length:", 0, *a4, 0, 0);
  objc_release(v21);
  return 0;
}