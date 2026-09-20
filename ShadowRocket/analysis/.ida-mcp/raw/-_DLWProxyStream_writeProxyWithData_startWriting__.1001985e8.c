// -[DLWProxyStream writeProxyWithData:startWriting:] @ 0x1001985e8
void __cdecl -[DLWProxyStream writeProxyWithData:startWriting:](DLWProxyStream *self, SEL a2, id a3, bool a4)
{
  id v5; // x19
  DLWChainSocket *v6; // x21
  DLWChainSocket *v7; // x20
  DLWNetworkUsage *v8; // x20

  v5 = objc_retain(a3);
  -[DLWScriptStream setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  -[DLWProxyStream setPendingRemoteWrite:](
    self,
    "setPendingRemoteWrite:",
    (char *)objc_msgSend(v5, "length") + -[DLWProxyStream pendingRemoteWrite](self, "pendingRemoteWrite"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  -[DLWChainSocket writeData:withTimeout:tag:](v6, "writeData:withTimeout:tag:", v5, objc_msgSend(v5, "length"), -1.0);
  objc_release(v6);
  -[DLWProxyStream readRemoteData](self, "readRemoteData");
  v7 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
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
