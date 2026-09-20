// -[DLWXHTTPSession isDownloadAddressResolved] @ 0x10005c244 size=0xe8
bool __cdecl -[DLWXHTTPSession isDownloadAddressResolved](DLWXHTTPSession *self, SEL a2)
{
  DLWXHTTPConfig *v3; // x21
  NSString *v4; // x19
  DLWXHTTPConfig *v5; // x22
  unsigned int v6; // w21
  bool v7; // w20
  DLWXHTTPConfig *v8; // x21
  NSData *v9; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadTargetHost](v3, "downloadTargetHost"));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
  v6 = -[DLWXHTTPConfig downloadTargetPort](v5, "downloadTargetPort");
  objc_release(v5);
  if ( -[NSString length](v4, "length") || v6 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
    if ( -[DLWXHTTPConfig isStreamOne](v8, "isStreamOne") )
    {
      v7 = 1;
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession downloadAddress](self, "downloadAddress"));
      v7 = -[NSData length](v9, "length") != 0;
      objc_release(v9);
    }
    objc_release(v8);
  }
  else
  {
    v7 = 1;
  }
  objc_release(v4);
  return v7;
}