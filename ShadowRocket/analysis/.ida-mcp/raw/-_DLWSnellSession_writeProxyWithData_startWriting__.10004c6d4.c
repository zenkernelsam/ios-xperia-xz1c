// -[DLWSnellSession writeProxyWithData:startWriting:] @ 0x10004c6d4 size=0x98
void __cdecl -[DLWSnellSession writeProxyWithData:startWriting:](DLWSnellSession *self, SEL a2, id a3, bool a4)
{
  id v5; // x20
  DLWChainSocket *v6; // x19
  DLWNetworkUsage *v7; // x19
  void *v8; // x21

  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession remote](self, "remote"));
  -[DLWChainSocket writeData:withTimeout:tag:](v6, "writeData:withTimeout:tag:", v5, 0, -1.0);
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  v8 = objc_msgSend(v5, "length");
  objc_release(v5);
  -[DLWNetworkUsage proxyOutBytes:](v7, "proxyOutBytes:", v8);
  objc_release(v7);
}