// -[DLWSnellSession tcpSocket:didConnectToHost:port:] @ 0x10004c338 size=0x17c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWSnellSession tcpSocket:didConnectToHost:port:](
        DLWSnellSession *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x22
  id v8; // x19
  id v9; // x20
  DLWLogger *v10; // x23
  NSString *v11; // x24
  DLWServer *v12; // x22
  NSMutableIndexSet *v13; // x23
  void *v14; // x22
  DLWMuxSessionDelegate *v15; // x23

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v10,
      "log:format:",
      3,
      CFSTR("snell session <%@> did connect to host => %@:%hu"),
      v11,
      v9,
      v5);
    objc_release(v11);
    objc_release(v10);
  }
  -[DLWMuxSession setConnected:](self, "setConnected:", 1);
  -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  -[DLWServer setFails:](v12, "setFails:", 0);
  objc_release(v12);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  v14 = -[NSMutableIndexSet firstIndex](v13, "firstIndex");
  objc_release(v13);
  if ( v14 != (void *)0x7FFFFFFFFFFFFFFFLL )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSession:didHandshakeWithStreamId:](
      v15,
      "muxSession:didHandshakeWithStreamId:",
      self,
      v14);
    objc_release(v15);
  }
  objc_msgSend(v8, "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:", 0, 0, 4096, 1, -1.0);
  objc_release(v9);
  objc_release(v8);
}