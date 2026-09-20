// -[DLWUdpRelaySocket writePayload:host:port:] @ 0x1000b4244
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWUdpRelaySocket writePayload:host:port:](
        DLWUdpRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x22
  id v8; // x19
  id v9; // x20
  DLWServer *v10; // x0
  DLWServer *v11; // x23
  DLWRelay *v12; // x24
  DLWRelay *v13; // x23
  void *v14; // x22
  DLWUdpSocket *v15; // x22
  DLWServer *v16; // x22
  DLWNetworkUsage *v17; // x21
  void *v18; // x2

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
  if ( v10 )
  {
    v11 = v10;
    v12 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket relay](self, "relay"));
    objc_release(v12);
    objc_release(v11);
    if ( v12 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket relay](self, "relay"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWRelay encryptData:host:port:](v13, "encryptData:host:port:", v8, v9, v5));
      objc_release(v8);
      objc_release(v13);
      v8 = v14;
    }
  }
  -[DLWRelaySocket setTransmit:](
    self,
    "setTransmit:",
    (char *)objc_msgSend(v8, "length") + -[DLWRelaySocket transmit](self, "transmit"));
  v15 = objc_retainAutoreleasedReturnValue(-[DLWUdpRelaySocket socket](self, "socket"));
  -[DLWUdpSocket writeData:](v15, "writeData:", v8);
  objc_release(v15);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
  objc_release(v16);
  v17 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  v18 = objc_msgSend(v8, "length");
  if ( v16 )
    -[DLWNetworkUsage proxyOutBytes:](v17, "proxyOutBytes:", v18);
  else
    -[DLWNetworkUsage directOutBytes:](v17, "directOutBytes:", v18);
  objc_release(v17);
  objc_release(v9);
  objc_release(v8);
}
