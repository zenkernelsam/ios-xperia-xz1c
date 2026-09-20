// -[DLWOpenConnectSocket tcpSocket:didConnectToHost:port:] @ 0x100120e1c
void __cdecl -[DLWOpenConnectSocket tcpSocket:didConnectToHost:port:](
        DLWOpenConnectSocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  id v6; // x21
  DLWChainSocket *v7; // x20
  unsigned int v8; // w22
  unsigned int v9; // w21
  DLWLogger *v10; // x20
  NSString *v11; // x21

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
  v8 = -[DLWChainSocket isEqualSocket:](v7, "isEqualSocket:", v6);
  objc_release(v6);
  if ( v8 )
  {
    v9 = -[DLWOpenConnectSocket sessionState](self, "sessionState");
    objc_release(v7);
    if ( v9 == 6 )
      return;
    if ( byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
      -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("openconnect <%@> did start, initiating auth"), v11);
      objc_release(v11);
      objc_release(v10);
    }
    v7 = (DLWChainSocket *)objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket generateInitXML](self, "generateInitXML"));
    -[DLWOpenConnectSocket sendRequestWithXML:](self, "sendRequestWithXML:", v7);
    -[DLWOpenConnectSocket setSessionState:](self, "setSessionState:", 2);
    -[DLWOpenConnectSocket continueRead](self, "continueRead");
  }
  objc_release(v7);
}
