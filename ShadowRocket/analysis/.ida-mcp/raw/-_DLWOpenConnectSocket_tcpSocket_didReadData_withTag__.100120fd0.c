// -[DLWOpenConnectSocket tcpSocket:didReadData:withTag:] @ 0x100120fd0
void __cdecl -[DLWOpenConnectSocket tcpSocket:didReadData:withTag:](
        DLWOpenConnectSocket *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v7; // x19
  id v8; // x22
  DLWChainSocket *v9; // x21
  unsigned int v10; // w23
  unsigned int v11; // w22
  DLWNetworkUsage *v12; // x21
  int v13; // w0

  v7 = objc_retain(a4);
  v8 = objc_retain(a3);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
  v10 = -[DLWChainSocket isEqualSocket:](v9, "isEqualSocket:", v8);
  objc_release(v8);
  if ( !v10 )
  {
    objc_release(v9);
    goto LABEL_9;
  }
  v11 = -[DLWOpenConnectSocket sessionState](self, "sessionState");
  objc_release(v9);
  if ( v11 != 6 )
  {
    v12 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyInBytes:](v12, "proxyInBytes:", objc_msgSend(v7, "length"));
    objc_release(v12);
    -[DLWOpenConnectSocket setReading:](self, "setReading:", 0);
    v13 = -[DLWOpenConnectSocket sessionState](self, "sessionState");
    if ( v13 > 3 )
    {
      if ( v13 == 4 )
      {
        if ( !-[DLWOpenConnectSocket handleTunnelData:](self, "handleTunnelData:", v7) )
          goto LABEL_9;
      }
      else if ( v13 == 5 )
      {
        -[DLWOpenConnectSocket processCSTPBuffer](self, "processCSTPBuffer");
      }
    }
    else if ( v13 == 2 )
    {
      if ( !-[DLWOpenConnectSocket handleAuthInitData:](self, "handleAuthInitData:", v7) )
        goto LABEL_9;
    }
    else if ( v13 == 3 && !-[DLWOpenConnectSocket handleAuthReplyData:](self, "handleAuthReplyData:", v7) )
    {
      goto LABEL_9;
    }
    if ( -[DLWOpenConnectSocket sessionState](self, "sessionState") != 6 )
      -[DLWOpenConnectSocket continueRead](self, "continueRead");
  }
LABEL_9:
  objc_release(v7);
}
