// -[DLWProxyStream mitmSession:didConnectToUpstreamHost:port:] @ 0x10019b188 size=0xe8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWProxyStream mitmSession:didConnectToUpstreamHost:port:](
        DLWProxyStream *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x22
  id v8; // x19
  id v9; // x21
  DLWLogger *v10; // x23
  NSNumber *v11; // x24

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](
      v10,
      "log:format:",
      3,
      CFSTR("proxy stream <%@> http2 connected to upstream: %@:%hu"),
      v11,
      v9,
      v5);
    objc_release(v11);
    objc_release(v10);
  }
  if ( (-[DLWBaseStream flags](self, "flags") & 0x1000000) == 0 )
    -[DLWProxyStream readLocalDataWithTag:maxLength:](self, "readLocalDataWithTag:maxLength:", -16, 2048);
  objc_release(v9);
  objc_release(v8);
}