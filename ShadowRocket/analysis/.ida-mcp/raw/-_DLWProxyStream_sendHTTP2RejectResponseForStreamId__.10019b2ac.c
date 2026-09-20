// -[DLWProxyStream sendHTTP2RejectResponseForStreamId:] @ 0x10019b2ac
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWProxyStream sendHTTP2RejectResponseForStreamId:](DLWProxyStream *self, SEL a2, int a3)
{
  __int64 v3; // x19
  DLWLogger *v5; // x21
  NSNumber *v6; // x22
  DLWHTTP2MitmSession *v7; // x20

  v3 = *(_QWORD *)&a3;
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](
      v5,
      "log:format:",
      3,
      CFSTR("proxy stream <%@> http2 sending reject response for stream %d"),
      v6,
      v3);
    objc_release(v6);
    objc_release(v5);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream http2Session](self, "http2Session"));
  -[DLWHTTP2MitmSession sendRejectResponseForStreamId:statusCode:](
    v7,
    "sendRejectResponseForStreamId:statusCode:",
    v3,
    403);
  objc_release(v7);
}
