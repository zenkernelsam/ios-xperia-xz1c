// -[DLWXHTTP2Socket tcpSocket:didReadData:withTag:] @ 0x1000bee5c
void __cdecl -[DLWXHTTP2Socket tcpSocket:didReadData:withTag:](
        DLWXHTTP2Socket *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v6; // x19
  __int64 v7; // x0
  __int64 v8; // x21
  NSString *v9; // x22
  DLWNetworkUsage *v10; // x20

  v6 = objc_retain(a4);
  if ( !-[DLWXHTTPSocket closed](self, "closed") )
  {
    -[DLWXHTTP2Socket setReading:](self, "setReading:", 0);
    -[DLWXHTTP2Socket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
    -[DLWXHTTP2Socket lastActive](self, "lastActive");
    -[DLWXHTTP2Socket setLastIngressActive:](self, "setLastIngressActive:");
    -[DLWXHTTP2Socket setPingOutstanding:](self, "setPingOutstanding:", 0);
    v7 = nghttp2_session_mem_recv2(
           (__int64)self->h2session,
           (char *)objc_msgSend(objc_retainAutorelease(v6), "bytes"),
           (size_t)objc_msgSend(v6, "length"));
    if ( v7 < 0 )
    {
      v8 = v7;
      v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
      -[DLWXHTTPSocket closeWithReason:](
        self,
        "closeWithReason:",
        CFSTR("xhttp h2 session <%@> nghttp2_session_mem_recv2 error => %s"),
        v9,
        nghttp2_strerror(v8));
      objc_release(v9);
    }
    else
    {
      -[DLWXHTTP2Socket flushEgress](self, "flushEgress");
      -[DLWXHTTP2Socket continueRead](self, "continueRead");
    }
    v10 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyInBytes:](v10, "proxyInBytes:", objc_msgSend(v6, "length"));
    objc_release(v10);
  }
  objc_release(v6);
}
