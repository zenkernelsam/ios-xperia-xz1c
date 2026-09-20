// -[DLWXHTTP2Socket writeData:withTimeout:tag:] @ 0x1000be9a8
void __cdecl -[DLWXHTTP2Socket writeData:withTimeout:tag:](
        DLWXHTTP2Socket *self,
        SEL a2,
        id a3,
        double a4,
        signed __int64 a5)
{
  id v8; // x21
  DLWChainSocket *v9; // x20
  DLWNetworkUsage *v10; // x19
  void *v11; // x20

  v8 = objc_retain(a3);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket socket](self, "socket"));
  -[DLWChainSocket writeData:withTimeout:tag:](v9, "writeData:withTimeout:tag:", v8, a5, a4);
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  v11 = objc_msgSend(v8, "length");
  objc_release(v8);
  -[DLWNetworkUsage proxyOutBytes:](v10, "proxyOutBytes:", v11);
  objc_release(v10);
}
