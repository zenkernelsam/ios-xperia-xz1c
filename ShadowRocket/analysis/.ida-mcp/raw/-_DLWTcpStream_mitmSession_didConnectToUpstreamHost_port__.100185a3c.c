// -[DLWTcpStream mitmSession:didConnectToUpstreamHost:port:] @ 0x100185a3c size=0xc0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpStream mitmSession:didConnectToUpstreamHost:port:](
        DLWTcpStream *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v6; // x20
  id v7; // x22
  DLWLogger *v8; // x21
  NSNumber *v9; // x23

  if ( byte_100804E10 == 1 )
  {
    v6 = a5;
    v7 = objc_retain(a4);
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](
      v8,
      "log:format:",
      3,
      CFSTR("tcp stream <%@> http2 connected to upstream: %@:%hu"),
      v9,
      v7,
      v6);
    objc_release(v7);
    objc_release(v9);
    objc_release(v8);
  }
  -[DLWTcpStream flushTcpRecved](self, "flushTcpRecved");
}