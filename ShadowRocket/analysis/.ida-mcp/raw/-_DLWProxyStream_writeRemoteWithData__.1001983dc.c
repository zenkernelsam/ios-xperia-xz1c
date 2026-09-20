// -[DLWProxyStream writeRemoteWithData:] @ 0x1001983dc
void __cdecl -[DLWProxyStream writeRemoteWithData:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWNetworkUsage *v5; // x21
  DLWBackend *v6; // x21
  char v7; // w22
  DLWBackend *v8; // x21
  void *v9; // x22
  DLWChainSocket *v10; // x21
  unsigned __int8 v11; // w22
  DLWNetworkUsage *v12; // x21
  DLWChainSocket *v13; // x20

  v4 = objc_retain(a3);
  if ( (-[DLWBaseStream flags](self, "flags") & 0x2000) == 0 )
  {
    -[DLWProxyStream setPendingRemoteWrite:](
      self,
      "setPendingRemoteWrite:",
      (char *)objc_msgSend(v4, "length") + -[DLWProxyStream pendingRemoteWrite](self, "pendingRemoteWrite"));
    v5 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage directOutBytes:](v5, "directOutBytes:", objc_msgSend(v4, "length"));
    objc_release(v5);
LABEL_9:
    v13 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    -[DLWChainSocket writeData:withTimeout:tag:](
      v13,
      "writeData:withTimeout:tag:",
      v4,
      objc_msgSend(v4, "length"),
      -1.0);
    objc_release(v13);
    goto LABEL_10;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  v7 = objc_opt_respondsToSelector(v6, "backendWriteData:");
  objc_release(v6);
  if ( (v7 & 1) != 0 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendWriteData:](v8, "backendWriteData:", v4));
    objc_release(v4);
    objc_release(v8);
    v4 = v9;
  }
  if ( objc_msgSend(v4, "length") )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    v11 = -[DLWChainSocket supportsMux](v10, "supportsMux");
    objc_release(v10);
    if ( (v11 & 1) == 0 )
    {
      v12 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
      -[DLWNetworkUsage proxyOutBytes:](v12, "proxyOutBytes:", objc_msgSend(v4, "length"));
      objc_release(v12);
    }
    -[DLWProxyStream setPendingRemoteWrite:](
      self,
      "setPendingRemoteWrite:",
      (char *)objc_msgSend(v4, "length") + -[DLWProxyStream pendingRemoteWrite](self, "pendingRemoteWrite"));
    goto LABEL_9;
  }
LABEL_10:
  objc_release(v4);
}
