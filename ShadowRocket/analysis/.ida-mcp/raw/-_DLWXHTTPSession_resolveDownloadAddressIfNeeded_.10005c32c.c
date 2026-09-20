// -[DLWXHTTPSession resolveDownloadAddressIfNeeded] @ 0x10005c32c size=0xc0
bool __cdecl -[DLWXHTTPSession resolveDownloadAddressIfNeeded](DLWXHTTPSession *self, SEL a2)
{
  DLWXHTTPConfig *v4; // x20
  NSString *v5; // x21
  DLWXHTTPConfig *v6; // x20
  void *v7; // x22
  bool v8; // w19

  if ( -[DLWXHTTPSession isDownloadAddressResolved](self, "isDownloadAddressResolved") )
    return 1;
  if ( -[DLWXHTTPSession resolvingDownloadAddress](self, "resolvingDownloadAddress") )
    return 0;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadTargetHost](v4, "downloadTargetHost"));
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
  v7 = (void *)-[DLWXHTTPConfig downloadTargetPort](v6, "downloadTargetPort");
  objc_release(v6);
  -[DLWXHTTPSession startResolvingDownloadAddressWithHost:port:](
    self,
    "startResolvingDownloadAddressWithHost:port:",
    v5,
    v7);
  v8 = -[DLWXHTTPSession isDownloadAddressResolved](self, "isDownloadAddressResolved");
  objc_release(v5);
  return v8;
}