// -[DLWDobSocket writeProxyWithData:startWriting:] @ 0x1000a99a0 size=0xbc
void __cdecl -[DLWDobSocket writeProxyWithData:startWriting:](DLWDobSocket *self, SEL a2, id a3, bool a4)
{
  id v5; // x19
  DLWChainSocket *v6; // x21
  DLWChainSocket *v7; // x20
  DLWNetworkUsage *v8; // x20

  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
  -[DLWChainSocket writeData:withTimeout:tag:](v6, "writeData:withTimeout:tag:", v5, 1, -1.0);
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
  LOBYTE(v6) = -[DLWChainSocket supportsMux](v7, "supportsMux");
  objc_release(v7);
  if ( ((unsigned __int8)v6 & 1) == 0 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyOutBytes:](v8, "proxyOutBytes:", objc_msgSend(v5, "length"));
    objc_release(v8);
  }
  objc_release(v5);
}