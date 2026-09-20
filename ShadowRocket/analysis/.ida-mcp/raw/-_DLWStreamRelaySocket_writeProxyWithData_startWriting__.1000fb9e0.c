// -[DLWStreamRelaySocket writeProxyWithData:startWriting:] @ 0x1000fb9e0
void __cdecl -[DLWStreamRelaySocket writeProxyWithData:startWriting:](
        DLWStreamRelaySocket *self,
        SEL a2,
        id a3,
        bool a4)
{
  id v5; // x19
  DLWChainSocket *v6; // x21
  unsigned __int8 v7; // w22
  DLWNetworkUsage *v8; // x21
  DLWChainSocket *v9; // x20

  v5 = objc_retain(a3);
  if ( objc_msgSend(v5, "length") )
  {
    -[DLWRelaySocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
    -[DLWRelaySocket setTransmit:](
      self,
      "setTransmit:",
      (char *)objc_msgSend(v5, "length") + -[DLWRelaySocket transmit](self, "transmit"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
    v7 = -[DLWChainSocket supportsMux](v6, "supportsMux");
    objc_release(v6);
    if ( (v7 & 1) == 0 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
      -[DLWNetworkUsage proxyOutBytes:](v8, "proxyOutBytes:", objc_msgSend(v5, "length"));
      objc_release(v8);
    }
    v9 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
    -[DLWChainSocket writeData:withTimeout:tag:](v9, "writeData:withTimeout:tag:", v5, 3, -1.0);
    objc_release(v9);
  }
  objc_release(v5);
}
