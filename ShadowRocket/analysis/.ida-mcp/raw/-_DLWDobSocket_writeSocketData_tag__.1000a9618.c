// -[DLWDobSocket writeSocketData:tag:] @ 0x1000a9618 size=0x154
void __cdecl -[DLWDobSocket writeSocketData:tag:](DLWDobSocket *self, SEL a2, id a3, signed __int64 a4)
{
  id v6; // x20
  DLWBackend *v7; // x0
  DLWBackend *v8; // x22
  DLWBackend *v9; // x23
  char v10; // w24
  DLWBackend *v11; // x22
  void *v12; // x23
  DLWChainSocket *v13; // x22
  unsigned __int8 v14; // w23
  DLWNetworkUsage *v15; // x22
  DLWChainSocket *v16; // x21

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
  if ( v7 )
  {
    v8 = v7;
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
    v10 = objc_opt_respondsToSelector(v9, "backendWriteData:");
    objc_release(v9);
    objc_release(v8);
    if ( (v10 & 1) != 0 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendWriteData:](v11, "backendWriteData:", v6));
      objc_release(v6);
      objc_release(v11);
      v6 = v12;
    }
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
  v14 = -[DLWChainSocket supportsMux](v13, "supportsMux");
  objc_release(v13);
  if ( (v14 & 1) == 0 )
  {
    v15 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyOutBytes:](v15, "proxyOutBytes:", objc_msgSend(v6, "length"));
    objc_release(v15);
  }
  v16 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
  -[DLWChainSocket writeData:withTimeout:tag:](v16, "writeData:withTimeout:tag:", v6, a4, -1.0);
  objc_release(v16);
  objc_release(v6);
}