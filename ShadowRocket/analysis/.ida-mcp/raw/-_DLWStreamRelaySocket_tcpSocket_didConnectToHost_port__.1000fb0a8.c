// -[DLWStreamRelaySocket tcpSocket:didConnectToHost:port:] @ 0x1000fb0a8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWStreamRelaySocket tcpSocket:didConnectToHost:port:](
        DLWStreamRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x22
  id v8; // x19
  id v9; // x21
  DLWLogger *v10; // x23
  NSString *v11; // x24
  DLWBackend *v12; // x22
  DLWBackend *v13; // x22
  unsigned int v14; // w23
  void *v15; // x22

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
    -[DLWLogger log:format:](
      v10,
      "log:format:",
      3,
      CFSTR("stream relay socket <%@> connect to host => %@:%hu"),
      v11,
      v9,
      v5);
    objc_release(v11);
    objc_release(v10);
  }
  -[DLWRelaySocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  v12 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
  objc_release(v12);
  if ( !v12
    || (v13 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend")),
        v14 = (unsigned int)-[DLWBackend backendHandshake](v13, "backendHandshake"),
        objc_release(v13),
        v14) )
  {
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "connectedAddress"));
    -[DLWStreamRelaySocket markHandshakeCompleteWithAddress:](self, "markHandshakeCompleteWithAddress:", v15);
    objc_release(v15);
  }
  -[DLWStreamRelaySocket readRemoteData](self, "readRemoteData");
  objc_release(v9);
  objc_release(v8);
}
