// -[DLWProxyStream sendDataToRemoteWithData:] @ 0x100197cdc
void __cdecl -[DLWProxyStream sendDataToRemoteWithData:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWBackend *v5; // x21
  char v6; // w22
  DLWBackend *v7; // x21
  void *v8; // x22
  DLWChainSocket *v9; // x20

  v4 = objc_retain(a3);
  if ( (-[DLWBaseStream flags](self, "flags") & 0x2000) != 0 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    v6 = objc_opt_respondsToSelector(v5, "backendWriteData:");
    objc_release(v5);
    if ( (v6 & 1) != 0 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendWriteData:](v7, "backendWriteData:", v4));
      objc_release(v4);
      objc_release(v7);
      v4 = v8;
    }
  }
  if ( objc_msgSend(v4, "length") )
  {
    -[DLWProxyStream setPendingRemoteWrite:](
      self,
      "setPendingRemoteWrite:",
      (char *)objc_msgSend(v4, "length") + -[DLWProxyStream pendingRemoteWrite](self, "pendingRemoteWrite"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    -[DLWChainSocket writeData:withTimeout:tag:](v9, "writeData:withTimeout:tag:", v4, objc_msgSend(v4, "length"), -1.0);
    objc_release(v9);
  }
  objc_release(v4);
}
