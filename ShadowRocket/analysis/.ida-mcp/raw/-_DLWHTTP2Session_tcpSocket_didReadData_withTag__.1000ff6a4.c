// -[DLWHTTP2Session tcpSocket:didReadData:withTag:] @ 0x1000ff6a4 size=0x238
void __cdecl -[DLWHTTP2Session tcpSocket:didReadData:withTag:](
        DLWHTTP2Session *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v6; // x19
  DLWNetworkUsage *v7; // x21
  nghttp2_session *session; // x21
  __int64 v9; // x0
  __int64 v10; // x21
  DLWLogger *v11; // x22
  NSString *v12; // x23
  NSDictionary *v13; // x23
  NSError *v14; // x21
  DLWMuxSessionDelegate *v15; // x22
  NSErrorUserInfoKey v16; // [xsp+18h] [xbp-48h] BYREF
  const __CFString *v17; // [xsp+20h] [xbp-40h] BYREF

  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyInBytes:](v7, "proxyInBytes:", objc_msgSend(v6, "length"));
  objc_release(v7);
  -[DLWHTTP2Session setReading:](self, "setReading:", 0);
  -[DLWHTTP2Session setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  if ( !-[DLWHTTPSession closed](self, "closed") )
  {
    session = self->session;
    if ( session )
    {
      v9 = nghttp2_session_mem_recv2(
             session,
             objc_msgSend(objc_retainAutorelease(v6), "bytes"),
             objc_msgSend(v6, "length"));
      if ( v9 < 0 )
      {
        if ( byte_100804E10 == 1 )
        {
          v10 = v9;
          v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          -[DLWLogger log:format:](
            v11,
            "log:format:",
            0,
            CFSTR("http2 session <%@> nghttp2_session_mem_recv2 error => %s"),
            v12,
            nghttp2_strerror(v10));
          objc_release(v12);
          objc_release(v11);
        }
        v16 = NSLocalizedDescriptionKey;
        v17 = CFSTR("Tear down the connection");
        v13 = objc_retainAutoreleasedReturnValue(
                +[NSDictionary dictionaryWithObjects:forKeys:count:](
                  &OBJC_CLASS___NSDictionary,
                  "dictionaryWithObjects:forKeys:count:",
                  &v17,
                  &v16,
                  1));
        v14 = objc_retainAutoreleasedReturnValue(
                +[NSError errorWithDomain:code:userInfo:](
                  &OBJC_CLASS___NSError,
                  "errorWithDomain:code:userInfo:",
                  CFSTR("GCDAsyncSocketErrorDomain"),
                  8,
                  v13));
        objc_release(v13);
        v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
        -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](
          v15,
          "muxSessionDidDisconnect:withError:",
          self,
          v14);
        objc_release(v15);
        objc_release(v14);
      }
      else
      {
        -[DLWHTTP2Session flushEgress](self, "flushEgress");
        -[DLWHTTP2Session continueRead](self, "continueRead");
      }
    }
  }
  objc_release(v6);
}