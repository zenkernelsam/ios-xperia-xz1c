// -[DLWOpenConnectSocket udpSocket:didReceiveData:] @ 0x1001240bc
void __cdecl -[DLWOpenConnectSocket udpSocket:didReceiveData:](DLWOpenConnectSocket *self, SEL a2, id a3, id a4)
{
  DLWUdpSocket *v6; // x19
  id v7; // x21
  DLWUdpSocket *v8; // x22
  DLWNetworkUsage *v9; // x22
  int v10; // w0
  __int64 v11; // x22
  DLWLogger *v12; // x23
  NSString *v13; // x24
  char v14; // [xsp+18h] [xbp-848h]
  _BYTE v15[2047]; // [xsp+19h] [xbp-847h] BYREF

  v6 = (DLWUdpSocket *)objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsSocket](self, "dtlsSocket"));
  objc_release(v8);
  if ( v8 == v6 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyInBytes:](v9, "proxyInBytes:", objc_msgSend(v7, "length"));
    objc_release(v9);
    sub_1002A323C(self->_dtls_rbio, objc_msgSend(objc_retainAutorelease(v7), "bytes"), objc_msgSend(v7, "length"));
    if ( !-[DLWOpenConnectSocket dtlsHandshaked](self, "dtlsHandshaked") )
    {
      -[DLWOpenConnectSocket doDTLSHandshake](self, "doDTLSHandshake");
      goto LABEL_13;
    }
    v10 = sub_10035C250(self->_dtls_ssl);
    if ( v10 >= 1 )
    {
      do
      {
        v11 = (unsigned int)(v10 - 1);
        if ( v10 == 1 || v14 )
        {
          if ( v14 == 3 )
            -[DLWOpenConnectSocket sendDTLSFrameWithType:payload:](self, "sendDTLSFrameWithType:payload:", 4, 0);
        }
        else
        {
          if ( !-[DLWOpenConnectSocket validateIPWithBytes:length:](self, "validateIPWithBytes:length:", v15, v11) )
          {
            if ( byte_100804E10 == 1 )
            {
              v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v13 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
              -[DLWLogger log:format:](
                v12,
                "log:format:",
                0,
                CFSTR("openconnect <%@> invalid DATA packet size %d"),
                v13,
                v11);
              objc_release(v13);
              objc_release(v12);
            }
            -[DLWOpenConnectSocket closeWithReason:](self, "closeWithReason:", CFSTR("invalid DATA packet size"));
            break;
          }
          -[DLWLowSocket handleIncomingIPPacketWithBytes:length:](
            self,
            "handleIncomingIPPacketWithBytes:length:",
            v15,
            v11);
        }
        v10 = sub_10035C250(self->_dtls_ssl);
      }
      while ( v10 > 0 );
    }
  }
LABEL_13:
  objc_release(v7);
  objc_release(v6);
}
