// -[DLWAnyTLSSession tcpSocket:didConnectToHost:port:] @ 0x10004b16c size=0x100
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWAnyTLSSession tcpSocket:didConnectToHost:port:](
        DLWAnyTLSSession *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x21
  id v8; // x19
  id v9; // x22
  DLWLogger *v10; // x23
  NSString *v11; // x24

  v5 = a5;
  v8 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v9 = objc_retain(a4);
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v10,
      "log:format:",
      3,
      CFSTR("anytls session <%@> did connect to host => %@:%hu"),
      v11,
      v9,
      v5);
    objc_release(v9);
    objc_release(v11);
    objc_release(v10);
  }
  -[DLWMuxSession setConnected:](self, "setConnected:", 1);
  -[DLWAnyTLSSession sendPasswordFrame](self, "sendPasswordFrame");
  objc_msgSend(v8, "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:", 0, 0, 4096, 1, -1.0);
  objc_release(v8);
}