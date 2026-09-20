// -[DLWTestStream writeProxyWithData:startWriting:] @ 0x1000549c4
void __cdecl -[DLWTestStream writeProxyWithData:startWriting:](DLWTestStream *self, SEL a2, id a3, bool a4)
{
  id v5; // x20
  DLWNetworkUsage *v6; // x21
  DLWChainSocket *v7; // x21

  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyOutBytes:](v6, "proxyOutBytes:", objc_msgSend(v5, "length"));
  objc_release(v6);
  if ( -[DLWTestStream pendingRequestWrite](self, "pendingRequestWrite") )
  {
    -[DLWTestStream markRequestStartTime](self, "markRequestStartTime");
    -[DLWTestStream setPendingRequestWrite:](self, "setPendingRequestWrite:", 0);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  -[DLWTestStream timeout](self, "timeout");
  -[DLWChainSocket writeData:withTimeout:tag:](v7, "writeData:withTimeout:tag:", v5, 2);
  objc_release(v7);
  -[DLWTestStream readRemoteData](self, "readRemoteData");
  objc_release(v5);
}
