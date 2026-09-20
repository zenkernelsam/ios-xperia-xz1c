// -[DLWXHTTP3Socket nextAddress] @ 0x1001c91e8
id __cdecl -[DLWXHTTP3Socket nextAddress](DLWXHTTP3Socket *self, SEL a2)
{
  unsigned int v3; // w20
  DLWXHTTPSession *v4; // x0
  DLWXHTTPSession *v5; // x19
  NSData *v6; // x0
  NSData *v7; // x20
  NSData *v8; // x21
  DLWXHTTPSession *v9; // x22

  v3 = -[DLWXHTTP3Socket downloadSide](self, "downloadSide");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
  v5 = v4;
  if ( v3 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession downloadAddress](v4, "downloadAddress"));
    v7 = v6;
    if ( v6 )
    {
      v8 = objc_retain(v6);
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
      v8 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWMuxSession address](v9, "address"));
      objc_release(v9);
    }
    objc_release(v7);
  }
  else
  {
    v8 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWMuxSession address](v4, "address"));
  }
  objc_release(v5);
  return objc_autoreleaseReturnValue(v8);
}
