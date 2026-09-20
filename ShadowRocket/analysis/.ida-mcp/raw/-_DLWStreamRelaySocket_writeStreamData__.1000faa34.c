// -[DLWStreamRelaySocket writeStreamData:] @ 0x1000faa34
void __cdecl -[DLWStreamRelaySocket writeStreamData:](DLWStreamRelaySocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWBackend *v5; // x0
  DLWBackend *v6; // x21
  DLWBackend *v7; // x22
  char v8; // w23
  DLWBackend *v9; // x21
  void *v10; // x22
  DLWBackend *v11; // x21
  DLWChainSocket *v12; // x21
  unsigned __int8 v13; // w22
  DLWNetworkUsage *v14; // x21
  DLWChainSocket *v15; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
  if ( v5 )
  {
    v6 = v5;
    v7 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
    v8 = objc_opt_respondsToSelector(v7, "backendWriteData:");
    objc_release(v7);
    objc_release(v6);
    if ( (v8 & 1) != 0 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendWriteData:](v9, "backendWriteData:", v4));
      objc_release(v4);
      objc_release(v9);
      v4 = v10;
    }
  }
  if ( objc_msgSend(v4, "length") )
  {
    -[DLWRelaySocket setTransmit:](
      self,
      "setTransmit:",
      (char *)objc_msgSend(v4, "length") + -[DLWRelaySocket transmit](self, "transmit"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
    objc_release(v11);
    if ( v11 )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
      v13 = -[DLWChainSocket supportsMux](v12, "supportsMux");
      objc_release(v12);
      if ( (v13 & 1) != 0 )
      {
LABEL_10:
        v15 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
        -[DLWChainSocket writeData:withTimeout:tag:](v15, "writeData:withTimeout:tag:", v4, 1, -1.0);
        objc_release(v15);
        goto LABEL_11;
      }
      v14 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
      -[DLWNetworkUsage proxyOutBytes:](v14, "proxyOutBytes:", objc_msgSend(v4, "length"));
    }
    else
    {
      v14 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
      -[DLWNetworkUsage directOutBytes:](v14, "directOutBytes:", objc_msgSend(v4, "length"));
    }
    objc_release(v14);
    goto LABEL_10;
  }
LABEL_11:
  objc_release(v4);
}
