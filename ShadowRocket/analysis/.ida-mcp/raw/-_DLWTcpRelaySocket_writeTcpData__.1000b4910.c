// -[DLWTcpRelaySocket writeTcpData:] @ 0x1000b4910
bool __cdecl -[DLWTcpRelaySocket writeTcpData:](DLWTcpRelaySocket *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned __int64 v5; // x21
  DLWLogger *v6; // x21
  NSString *v7; // x22
  bool v8; // w20
  DLWChainSocket *v9; // x20

  v4 = objc_retain(a3);
  if ( !objc_msgSend(v4, "length") )
    goto LABEL_7;
  v5 = -[DLWTcpRelaySocket pendingWriteBytes](self, "pendingWriteBytes");
  if ( (unsigned __int64)objc_msgSend(v4, "length") + v5 <= 0x40000 )
  {
    -[DLWTcpRelaySocket setPendingWriteBytes:](
      self,
      "setPendingWriteBytes:",
      (char *)objc_msgSend(v4, "length") + -[DLWTcpRelaySocket pendingWriteBytes](self, "pendingWriteBytes"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
    -[DLWChainSocket writeData:withTimeout:tag:](v9, "writeData:withTimeout:tag:", v4, objc_msgSend(v4, "length"), -1.0);
    objc_release(v9);
LABEL_7:
    v8 = 1;
    goto LABEL_8;
  }
  if ( byte_100804E10 == 1 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
    -[DLWLogger log:format:](
      v6,
      "log:format:",
      1,
      CFSTR("relay socket <%@> pending writes overflow => %lu"),
      v7,
      -[DLWTcpRelaySocket pendingWriteBytes](self, "pendingWriteBytes"));
    objc_release(v7);
    objc_release(v6);
  }
  -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose");
  -[DLWTcpRelaySocket close](self, "close");
  v8 = 0;
LABEL_8:
  objc_release(v4);
  return v8;
}
