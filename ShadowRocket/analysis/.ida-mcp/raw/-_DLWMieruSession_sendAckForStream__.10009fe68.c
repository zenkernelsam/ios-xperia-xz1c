// -[DLWMieruSession sendAckForStream:] @ 0x10009fe68 size=0x17c
void __cdecl -[DLWMieruSession sendAckForStream:](DLWMieruSession *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned int v5; // w0
  DLWDispatchUDPSocket *v6; // x21
  unsigned int v7; // w22
  __int64 v8; // x1
  void *v9; // x21
  __int64 v10; // x2
  NSData *v11; // x22
  id v12; // x22
  DLWNetworkUsage *v13; // x20

  v4 = objc_retain(a3);
  v5 = -[DLWMieruSession udpTransport](self, "udpTransport");
  if ( v4 )
  {
    if ( v5 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession udpSocket](self, "udpSocket"));
      v7 = -[DLWDispatchUDPSocket isConnected](v6, "isConnected");
      objc_release(v6);
      if ( v7 )
      {
        v9 = (void *)objc_opt_new(&OBJC_CLASS___DLWMieruSegment, v8);
        objc_msgSend(v9, "setProtocolType:", 8);
        objc_msgSend(v9, "setSessionId:", objc_msgSend(v4, "protocolSessionId"));
        if ( (unsigned int)objc_msgSend(v4, "nextSendSeq") )
          v10 = (unsigned int)objc_msgSend(v4, "nextSendSeq") - 1;
        else
          v10 = 0;
        objc_msgSend(v9, "setSeq:", v10);
        objc_msgSend(v9, "setUnAckSeq:", objc_msgSend(v4, "nextRecvSeq"));
        objc_msgSend(v9, "setWindowSize:", 0xFFFF);
        v11 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
        objc_msgSend(v9, "setPayload:", v11);
        objc_release(v11);
        v12 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession serializeSegment:](self, "serializeSegment:", v9));
        if ( v12 && -[DLWMieruSession sendUdpWireData:](self, "sendUdpWireData:", v12) )
        {
          v13 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
          -[DLWNetworkUsage proxyOutBytes:](v13, "proxyOutBytes:", objc_msgSend(v12, "length"));
          objc_release(v13);
        }
        objc_release(v12);
        objc_release(v9);
      }
    }
  }
  objc_release(v4);
}