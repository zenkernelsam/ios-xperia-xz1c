// -[DLWHTTP2Session writeData:tag:] @ 0x1000fe6e4 size=0x9c
void __cdecl -[DLWHTTP2Session writeData:tag:](DLWHTTP2Session *self, SEL a2, id a3, signed __int64 a4)
{
  id v6; // x21
  DLWChainSocket *v7; // x20
  DLWNetworkUsage *v8; // x19
  void *v9; // x20

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Session socket](self, "socket"));
  -[DLWChainSocket writeData:withTimeout:tag:](v7, "writeData:withTimeout:tag:", v6, a4, -1.0);
  objc_release(v7);
  v8 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  v9 = objc_msgSend(v6, "length");
  objc_release(v6);
  -[DLWNetworkUsage proxyOutBytes:](v8, "proxyOutBytes:", v9);
  objc_release(v8);
}