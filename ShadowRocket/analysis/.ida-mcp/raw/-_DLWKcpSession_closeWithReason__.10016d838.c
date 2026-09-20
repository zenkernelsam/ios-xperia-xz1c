// -[DLWKcpSession closeWithReason:] @ 0x10016d838 size=0x194
void __cdecl -[DLWKcpSession closeWithReason:](DLWKcpSession *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  NSString *v6; // x22
  DLWMuxSessionDelegate *v7; // x21
  NSDictionary *v8; // x23
  NSError *v9; // x22
  NSErrorUserInfoKey v10; // [xsp+18h] [xbp-48h] BYREF
  id v11; // [xsp+20h] [xbp-40h] BYREF

  v4 = objc_retain(a3);
  if ( (self->flags & 0x40) == 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("kcp session <%@> close reason => %@"), v6, v4);
      objc_release(v6);
      objc_release(v5);
    }
    -[DLWKcpSession cleanup](self, "cleanup");
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    if ( v7 )
    {
      v10 = NSLocalizedDescriptionKey;
      v11 = v4;
      v8 = objc_retainAutoreleasedReturnValue(
             +[NSDictionary dictionaryWithObjects:forKeys:count:](
               &OBJC_CLASS___NSDictionary,
               "dictionaryWithObjects:forKeys:count:",
               &v11,
               &v10,
               1));
      v9 = objc_retainAutoreleasedReturnValue(
             +[NSError errorWithDomain:code:userInfo:](
               &OBJC_CLASS___NSError,
               "errorWithDomain:code:userInfo:",
               CFSTR("DLWKcpSessionError"),
               -1,
               v8));
      objc_release(v8);
      -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v7, "muxSessionDidDisconnect:withError:", self, v9);
      objc_release(v9);
    }
    objc_release(v7);
  }
  objc_release(v4);
}