// -[DLWXHTTP2Socket tcpSocket:didConnectToHost:port:] @ 0x1000bed94
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWXHTTP2Socket tcpSocket:didConnectToHost:port:](
        DLWXHTTP2Socket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x21
  id v7; // x20
  DLWLogger *v8; // x22
  NSString *v9; // x23

  v5 = a5;
  v7 = objc_retain(a4);
  if ( !-[DLWXHTTPSocket closed](self, "closed") )
  {
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        3,
        CFSTR("xhttp h2 session <%@> connect to host => %@:%hu"),
        v9,
        v7,
        v5);
      objc_release(v9);
      objc_release(v8);
    }
    -[DLWXHTTP2Socket didHandshake](self, "didHandshake");
  }
  objc_release(v7);
}
