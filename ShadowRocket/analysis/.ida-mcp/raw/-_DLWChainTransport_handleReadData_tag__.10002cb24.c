// -[DLWChainTransport handleReadData:tag:] @ 0x10002cb24
void __cdecl -[DLWChainTransport handleReadData:tag:](DLWChainTransport *self, SEL a2, id a3, signed __int64 a4)
{
  id v6; // x22
  DLWBackend *v7; // x0
  DLWBackend *v8; // x21
  DLWBackend *v9; // x23
  char v10; // w24
  unsigned __int8 v11; // w23
  DLWBackend *v12; // x24
  void *v13; // x21
  id v14; // x19
  DLWBackend *v15; // x22
  unsigned int v16; // w23
  __int64 v17; // [xsp+8h] [xbp-38h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
  if ( v7 )
  {
    v8 = v7;
    v9 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
    v10 = objc_opt_respondsToSelector(v9, "backendReadData:state:");
    objc_release(v9);
    objc_release(v8);
    if ( (v10 & 1) != 0 )
    {
      v11 = -[DLWChainTransport transportHandshaked](self, "transportHandshaked");
      v17 = 0;
      v12 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendReadData:state:](v12, "backendReadData:state:", v6, &v17));
      objc_release(v6);
      objc_release(v12);
      if ( (v17 & 2) != 0 )
      {
        v14 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socket](self, "socket"));
        objc_msgSend(v14, "disconnect");
        objc_release(v14);
        goto LABEL_9;
      }
      if ( (v11 & 1) != 0 )
      {
        if ( v17 != 4 )
        {
LABEL_14:
          if ( !objc_msgSend(v13, "length") )
          {
            -[DLWChainTransport readRawDataWithTag:](self, "readRawDataWithTag:", a4);
            goto LABEL_9;
          }
          goto LABEL_8;
        }
      }
      else
      {
        v15 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
        v16 = (unsigned int)-[DLWBackend backendHandshake](v15, "backendHandshake");
        objc_release(v15);
        if ( !v16 )
          goto LABEL_14;
        -[DLWChainTransport setTransportHandshaked:](self, "setTransportHandshaked:", 1);
      }
      -[DLWChainTransport notifyDidConnectIfReady](self, "notifyDidConnectIfReady");
      goto LABEL_14;
    }
  }
  v13 = v6;
LABEL_8:
  -[DLWChainTransport appendPlainData:](self, "appendPlainData:", v13);
LABEL_9:
  objc_release(v13);
}
