// -[DLWDobSocket backendReadData:socket:] @ 0x1000a976c size=0x224
id __cdecl -[DLWDobSocket backendReadData:socket:](DLWDobSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x22
  id v7; // x19
  DLWChainSocket *v8; // x21
  unsigned __int8 v9; // w23
  DLWNetworkUsage *v10; // x21
  DLWBackend *v11; // x0
  DLWBackend *v12; // x21
  DLWBackend *v13; // x23
  char v14; // w24
  DLWBackend *v15; // x23
  void *v16; // x21
  DLWBackend *v17; // x22
  unsigned int v18; // w23
  id v19; // x0
  DLWChainSocket *v20; // x22
  unsigned __int8 v21; // w23
  DLWBackend *v22; // x22
  void *v23; // x20
  __int64 v25; // [xsp+8h] [xbp-38h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
  v9 = -[DLWChainSocket supportsMux](v8, "supportsMux");
  objc_release(v8);
  if ( (v9 & 1) == 0 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyInBytes:](v10, "proxyInBytes:", objc_msgSend(v6, "length"));
    objc_release(v10);
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
  if ( v11
    && (v12 = v11,
        v13 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend")),
        v14 = objc_opt_respondsToSelector(v13, "backendReadData:state:"),
        objc_release(v13),
        objc_release(v12),
        (v14 & 1) != 0) )
  {
    v25 = 0;
    v15 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendReadData:state:](v15, "backendReadData:state:", v6, &v25));
    objc_release(v6);
    objc_release(v15);
    if ( v25 == 4 )
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
      v18 = (unsigned int)-[DLWBackend backendHandshake](v17, "backendHandshake");
      objc_release(v17);
      if ( v18 )
        -[DLWDobSocket socketDidHandshake:](self, "socketDidHandshake:", v7);
    }
    else if ( (v25 & 2) != 0 )
    {
      if ( (v25 & 0x10) == 0 )
      {
        v20 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
        v21 = -[DLWChainSocket supportsMux](v20, "supportsMux");
        objc_release(v20);
        if ( (v21 & 1) == 0 )
        {
          v22 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
          -[DLWBackend fallback](v22, "fallback");
          objc_release(v22);
        }
      }
      if ( !objc_msgSend(v16, "length") )
      {
        -[DLWDobSocket closeWithReason:](self, "closeWithReason:", CFSTR("eof"));
        v23 = 0;
        goto LABEL_16;
      }
    }
    v19 = objc_retain(v16);
  }
  else
  {
    v19 = objc_retain(v6);
    v16 = v19;
  }
  v23 = v19;
LABEL_16:
  objc_release(v7);
  objc_release(v16);
  return objc_autoreleaseReturnValue(v23);
}