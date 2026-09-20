// -[DLWHTTP2Session flushEgress] @ 0x1000fe780 size=0xd0
void __cdecl -[DLWHTTP2Session flushEgress](DLWHTTP2Session *self, SEL a2)
{
  __int64 v3; // x1
  __int64 v4; // x0
  __int64 v5; // x20
  DLWLogger *v6; // x21
  NSString *v7; // x19

  if ( (unsigned int)nghttp2_session_want_write(self->session, a2) )
  {
    v4 = nghttp2_session_send(self->session, v3);
    if ( (_DWORD)v4 )
    {
      if ( byte_100804E10 == 1 )
      {
        v5 = v4;
        v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v6,
          "log:format:",
          0,
          CFSTR("http2 session <%@> send error: %s"),
          v7,
          nghttp2_strerror(v5));
        objc_release(v7);
        objc_release(v6);
      }
    }
  }
}