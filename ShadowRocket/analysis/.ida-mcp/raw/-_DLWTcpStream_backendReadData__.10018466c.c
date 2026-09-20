// -[DLWTcpStream backendReadData:] @ 0x10018466c
id __cdecl -[DLWTcpStream backendReadData:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x21
  DLWNetworkUsage *v5; // x20
  DLWBackend *v6; // x20
  char v7; // w22
  DLWBackend *v8; // x22
  void *v9; // x20
  DLWChainSocket *v10; // x21
  unsigned __int8 v11; // w22
  DLWBackend *v12; // x21
  id v13; // x19
  __int64 v15; // [xsp+8h] [xbp-28h] BYREF

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyInBytes:](v5, "proxyInBytes:", objc_msgSend(v4, "length"));
    objc_release(v5);
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  v7 = objc_opt_respondsToSelector(v6, "backendReadData:state:");
  objc_release(v6);
  if ( (v7 & 1) != 0 )
  {
    v15 = 0;
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendReadData:state:](v8, "backendReadData:state:", v4, &v15));
    objc_release(v4);
    objc_release(v8);
    if ( (v15 & 2) != 0 )
    {
      if ( (v15 & 0x10) == 0 )
      {
        v10 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
        v11 = -[DLWChainSocket supportsMux](v10, "supportsMux");
        objc_release(v10);
        if ( (v11 & 1) == 0 )
        {
          v12 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
          -[DLWBackend fallback](v12, "fallback");
          objc_release(v12);
        }
      }
      if ( !objc_msgSend(v9, "length") )
      {
        -[DLWTcpStream close](self, "close");
        v13 = 0;
        goto LABEL_14;
      }
      -[DLWTcpStream backendClose](self, "backendClose");
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 1);
    }
    else if ( v15 == 4 )
    {
      -[DLWTcpStream backendHandshake](self, "backendHandshake");
    }
  }
  else
  {
    v9 = v4;
  }
  v13 = objc_retain(v9);
  v9 = v13;
LABEL_14:
  objc_release(v9);
  return objc_autoreleaseReturnValue(v13);
}
