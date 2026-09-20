// -[DLWXHTTP2Socket flushEgress] @ 0x1000bdd70
void __cdecl -[DLWXHTTP2Socket flushEgress](DLWXHTTP2Socket *self, SEL a2)
{
  __int64 v3; // x0
  __int64 v4; // x20
  DLWLogger *v5; // x21
  NSString *v6; // x19

  if ( nghttp2_session_want_write((__int64)self->h2session) )
  {
    v3 = nghttp2_session_send(self->h2session);
    if ( (_DWORD)v3 )
    {
      if ( byte_100804E10 == 1 )
      {
        v4 = v3;
        v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v5,
          "log:format:",
          0,
          CFSTR("http2 session <%@> send error: %s"),
          v6,
          nghttp2_strerror(v4));
        objc_release(v6);
        objc_release(v5);
      }
    }
  }
}
